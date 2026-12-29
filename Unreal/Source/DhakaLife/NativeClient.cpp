#include "DhakaMode.h"
#include "NativeWire.h"
#include "NativeStreet.h"
#include "VoiceFrame.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Stage.h"

#if PLATFORM_MAC || PLATFORM_LINUX
#include <arpa/inet.h>
#include <cerrno>
#include <fcntl.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

void ADhakaController::CloseNative()
{
#if PLATFORM_MAC || PLATFORM_LINUX
    if (NativeSocket >= 0)
        ::close(NativeSocket);
#endif
    NativeSocket = -1;
    Native.Reset();
    NativeConnected = NativeJoined = false;
}

void ADhakaController::FailNative(const TCHAR* Reason)
{
    UE_LOG(LogTemp, Error, TEXT("Dhaka connection ended. %s"), Reason);
    EnableVoice(false);
    CloseNative();
    if (Stage)
    {
        Stage->Stop();
        Stage.Reset();
    }
    NativeStatus = Reason;
    NativeDeadline = FPlatformTime::Seconds() + 6;
    if (FParse::Param(FCommandLine::Get(), TEXT("DhakaProbe")))
        FPlatformMisc::RequestExitWithStatus(false, 1);
}

void ADhakaController::StartNative(const FString& Address)
{
#if PLATFORM_MAC || PLATFORM_LINUX
    if (!FParse::Param(FCommandLine::Get(), TEXT("DhakaWalk")) && !FParse::Param(FCommandLine::Get(), TEXT("DhakaProbe")))
        return FailNative(TEXT("Use -DhakaWalk to join the city."));
    // Only accept literal tailnet or loopback addresses. Never resolve a
    // hostname or send the ticket via a fallback address.
    sockaddr_in Remote{};
    Remote.sin_family = AF_INET;
    Remote.sin_port = htons(7777);
    if (::inet_pton(AF_INET, TCHAR_TO_UTF8(*Address), &Remote.sin_addr) != 1)
        return FailNative(TEXT("Enter the server's Tailscale IPv4 address."));
    uint32 Host = ntohl(Remote.sin_addr.s_addr);
    if ((Host & 0xffc00000u) != 0x64400000u && (Host >> 24) != 127)
        return FailNative(TEXT("Only Tailscale and loopback addresses are allowed."));
    if (FPlatformMisc::GetEnvironmentVariable(TEXT("DHAKA_TICKET")).Len() != 64)
        return FailNative(TEXT("A fresh city ticket is required."));
    NativeSocket = ::socket(AF_INET, SOCK_STREAM, 0);
    int Enabled = 1;
    if (NativeSocket < 0 || ::fcntl(NativeSocket, F_SETFL, O_NONBLOCK) < 0 ||
        ::fcntl(NativeSocket, F_SETFD, FD_CLOEXEC) < 0 ||
#if PLATFORM_MAC
        ::setsockopt(NativeSocket, SOL_SOCKET, SO_NOSIGPIPE, &Enabled, sizeof(Enabled)) < 0 ||
#endif
        ::setsockopt(NativeSocket, IPPROTO_TCP, TCP_NODELAY, &Enabled, sizeof(Enabled)) < 0)
        return FailNative(TEXT("Could not open a city connection."));
    if (::connect(NativeSocket, reinterpret_cast<sockaddr*>(&Remote), sizeof(Remote)) < 0 && errno != EINPROGRESS)
        return FailNative(TEXT("Cannot reach the city. Check Tailscale and the server."));
    Native = MakeShared<Dhaka::Wire::Channel>();
    NativeStatus = TEXT("Connecting to Dhaka...");
    NativeDeadline = FPlatformTime::Seconds() + 12;
#else
    FailNative(TEXT("This platform does not support native city connections."));
#endif
}

// Run only on the game thread. Socket reads and writes are bounded by the
// channel and never wait for a whole frame or for the kernel send queue.
bool ADhakaController::TickNative()
{
    const double Now = FPlatformTime::Seconds();
    if (!Native)
    {
        if (Now >= NativeDeadline)
            FPlatformMisc::RequestExitWithStatus(false, 1);
        return false;
    }
    if (Now >= NativeDeadline)
    {
        FailNative(TEXT("The city connection timed out. Check Tailscale and reconnect."));
        return false;
    }
#if PLATFORM_MAC || PLATFORM_LINUX
    if (!NativeConnected)
    {
        pollfd Status{NativeSocket, POLLOUT, 0};
        int Ready = ::poll(&Status, 1, 0);
        if (!Ready || (Ready < 0 && errno == EINTR))
            return false;
        int Failure = 0;
        socklen_t Size = sizeof(Failure);
        if (Ready < 0 || !(Status.revents & POLLOUT) ||
            ::getsockopt(NativeSocket, SOL_SOCKET, SO_ERROR, &Failure, &Size) < 0 || Failure)
        {
            FailNative(TEXT("Cannot reach the city. Check Tailscale and the server."));
            return false;
        }
        NativeConnected = true;
        NativeStatus = TEXT("Signing in to Dhaka...");
        ServerRedeemTicket_Implementation(FPlatformMisc::GetEnvironmentVariable(TEXT("DHAKA_TICKET")), true);
    }
    Native->pump(NativeSocket, [this](Dhaka::Wire::Reader& Message) { return ReceiveNative(Message); });
    if (Native->closed)
    {
        FailNative(NativeJoined ? TEXT("Disconnected from Dhaka. Rejoin with a fresh ticket.") :
                                TEXT("City login failed. Check your ticket and admission status."));
        return false;
    }
#endif
    return true;
}

bool ADhakaController::ReceiveNative(Dhaka::Wire::Reader& Message)
{
    using Dhaka::Wire::Type;
    Type Kind;
    Message.get(Kind);
    switch (Kind)
    {
    case Type::Character:
    {
        std::string Id, Name, Home;
        int32 Design, Funds;
        std::vector<std::string> Items;
        Message.get(Id, Name, Home, Design, Funds, Items);
        Message.finish();
        TArray<FString> Bag;
        for (const auto& Item : Items)
            Bag.Add(UTF8_TO_TCHAR(Item.c_str()));
        ClientCharacter_Implementation(UTF8_TO_TCHAR(Id.c_str()), UTF8_TO_TCHAR(Name.c_str()),
                                       UTF8_TO_TCHAR(Home.c_str()), Design, Funds, Bag);
        return true;
    }
    case Type::JoinedCity:
    {
        std::string Instance;
        int64 TickNumber;
        Message.get(Instance, TickNumber);
        Message.finish();
        if (NativeJoined)
            return false;
        NativeJoined = true;
        NativeStatus = TEXT("Loading the street...");
        ClientJoinedCity_Implementation(UTF8_TO_TCHAR(Instance.c_str()), TickNumber);
        return true;
    }
    case Type::Street:
        Dhaka::Wire::street(Message, *this);
        NativeDeadline = FPlatformTime::Seconds() + 18;
        NativeStatus.Empty();
        return true;
    case Type::Notice:
    {
        std::string Text;
        Message.get(Text);
        Message.finish();
        ClientNotice_Implementation(UTF8_TO_TCHAR(Text.c_str()));
        return true;
    }
    case Type::Receipts:
    case Type::Reply:
    {
        std::vector<std::string> Text;
        Message.get(Text);
        Message.finish();
        TArray<FString> Lines;
        for (const auto& Line : Text)
            Lines.Add(UTF8_TO_TCHAR(Line.c_str()));
        if (Kind == Type::Reply)
            ClientPhone_Implementation(Lines);
        else
            ClientReceipts_Implementation(Lines);
        return true;
    }
    case Type::TeaReceipt:
    {
        std::string Key, Receipt, Item;
        int32 Price, Balance;
        int64 TickNumber;
        Message.get(Key, Receipt, Item, Price, Balance, TickNumber);
        Message.finish();
        FGuid Request;
        if (!FGuid::ParseExact(UTF8_TO_TCHAR(Key.c_str()), EGuidFormats::Digits, Request))
            return false;
        ClientTeaReceipt_Implementation(Request, UTF8_TO_TCHAR(Receipt.c_str()), UTF8_TO_TCHAR(Item.c_str()),
                                        Price, Balance, TickNumber);
        return true;
    }
    case Type::Voice:
    {
        int32 Speaker;
        float Gain;
        std::vector<uint8_t> Frame;
        Message.get(Speaker, Gain, Frame);
        Message.finish();
        if (Frame.size() != Dhaka::Speech::Samples)
            return false;
        TArray<uint8> Audio(Frame.data(), Dhaka::Speech::Samples);
        ClientVoice_Implementation(Speaker, Gain, Audio);
        return true;
    }
    default:
        return false;
    }
}
