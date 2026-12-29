#include "DhakaMode.h"
#include "NativeWire.h"
#include "Engine/World.h"
#include "Stage.h"
#include "VoiceFrame.h"

#if !UE_SERVER
#include "Components/AudioComponent.h"
#include "Engine/GameViewportClient.h"
#include "Misc/App.h"
#include "UnrealClient.h"
#include "VoiceModule.h"
#endif

class FDhakaVoice
{
  public:
#if !UE_SERVER
    struct FSpeaker
    {
        TWeakObjectPtr<UAudioComponent> Output;
        TWeakObjectPtr<USoundWaveProcedural> Wave;
        double Last = 0;

        void Stop()
        {
            if (Output.IsValid())
                Output->DestroyComponent();
        }
    };

    TMap<int32, FSpeaker> Channels;
    TSharedPtr<IVoiceCapture> Mic;
    TArray<int16> Captured;
    TArray<uint8> Packet;

    void ReleaseMic()
    {
        if (Mic && Mic->IsCapturing())
            Mic->Stop();
        Mic.Reset();
        Packet.Reset();
        Captured.Reset();
    }

    ~FDhakaVoice()
    {
        ReleaseMic();
        for (auto& Entry : Channels)
            Entry.Value.Stop();
    }

    bool Transmit(ADhakaController& Owner)
    {
        namespace Codec = Dhaka::Speech;
        if (!Mic)
        {
            Mic = FVoiceModule::Get().CreateVoiceCapture(TEXT(""), Codec::Rate, 1);
            if (!Mic || !Mic->Start())
                return false;
            Captured.SetNumUninitialized(32768);
        }
        uint32 Bytes = 0;
        const auto State = Mic->GetVoiceData(reinterpret_cast<uint8*>(Captured.GetData()),
                                              Captured.Num() * sizeof(int16), Bytes);
        if (State == EVoiceCaptureState::NoData)
            return true;
        if (State != EVoiceCaptureState::Ok || Bytes > Captured.Num() * sizeof(int16))
            return false;
        int32 Count = Bytes / sizeof(int16);
        // Keep old speech from accumulating through a game thread stall.
        for (int32 I = FMath::Max(0, Count - 4 * Codec::Samples); I < Count; ++I)
        {
            Packet.Add(Codec::encode(Captured[I]));
            if (Packet.Num() == Codec::Samples)
            {
                Owner.ServerVoice(Packet);
                Packet.Reset();
            }
        }
        return true;
    }

    void Receive(ADhakaController& Owner, int32 Speaker, float Gain, const TArray<uint8>& Frame)
    {
        namespace Codec = Dhaka::Speech;
        if (Frame.Num() != Codec::Samples || Gain <= 0 || !FMath::IsFinite(Gain))
            return;
        if (Channels.Num() >= 8 && !Channels.Contains(Speaker))
            return;
        auto& Channel = Channels.FindOrAdd(Speaker);
        if (!Channel.Output.IsValid() || !Channel.Wave.IsValid())
        {
            auto* Output = NewObject<UAudioComponent>(&Owner);
            Output->bAutoActivate = false;
            Output->bAllowSpatialization = false;
            Output->RegisterComponent();
            auto* Wave = NewObject<USoundWaveProcedural>(Output);
            Wave->SetSampleRate(Codec::Rate);
            Wave->NumChannels = 1;
            Wave->Duration = INDEFINITELY_LOOPING_DURATION;
            Output->SetSound(Wave);
            Channel.Output = Output;
            Channel.Wave = Wave;
        }
        Channel.Last = FPlatformTime::Seconds();
        int16 Samples[Codec::Samples];
        for (int32 I = 0; I < Codec::Samples; ++I)
            Samples[I] = Codec::decode(Frame[I]);
        if (Channel.Wave->GetAvailableAudioByteCount() > int32(sizeof(Samples)) * 4)
            Channel.Wave->ResetAudio();
        Channel.Wave->QueueAudio(reinterpret_cast<const uint8*>(Samples), sizeof(Samples));
        Channel.Output->SetVolumeMultiplier(FMath::Min(Gain, 1.f));
        if (!Channel.Output->IsPlaying())
            Channel.Output->Play();
    }
#endif
};

void ADhakaController::EnableVoice(bool Enabled)
{
    Proximity.Reset();
#if !UE_SERVER
    if (Stage && Stage->OnlineView)
    {
        auto& View = *Stage->OnlineView;
        View.voiceOn = Enabled && FApp::CanEverRenderAudio();
        View.speaking = false;
        View.speaker = 0;
        if (View.voiceOn)
            Proximity = MakeShared<FDhakaVoice>();
    }
#endif
}

void ADhakaController::TickVoice(bool AllowMic)
{
#if !UE_SERVER
    if (!Proximity || !Stage || !Stage->OnlineView)
        return;
    auto& View = *Stage->OnlineView;
    double Now = FPlatformTime::Seconds();
    View.speaker = 0;
    for (auto It = Proximity->Channels.CreateIterator(); It; ++It)
    {
        if (Now - It.Value().Last > .4)
        {
            It.Value().Stop();
            It.RemoveCurrent();
        }
        else
            View.speaker = It.Key();
    }
    const auto* Viewport = GetWorld()->GetGameViewport();
    if (!AllowMic || !Viewport || !Viewport->Viewport || !Viewport->Viewport->HasFocus() ||
        !FApp::HasFocus() || !IsInputKeyDown(EKeys::LeftAlt))
    {
        Proximity->ReleaseMic();
        View.speaking = false;
        return;
    }
    // Require a fresh press after enabling, focus changes or typing.
    if (!View.speaking && !WasInputKeyJustPressed(EKeys::LeftAlt))
        return;
    View.speaking = Proximity->Transmit(*this);
    if (!View.speaking)
    {
        Proximity->ReleaseMic();
        View.notify("Microphone unavailable. Check device and microphone permission.");
    }
#endif
}

void ADhakaController::ServerVoice_Implementation(const TArray<uint8>& Frame)
{
    if (Native)
    {
        if (Frame.Num() == Dhaka::Speech::Samples && Speech.take(FPlatformTime::Seconds()))
            Native->send(Dhaka::Wire::Type::Voice, std::vector<uint8_t>(Frame.GetData(), Frame.GetData() + Frame.Num()));
        return;
    }
    if (auto* Mode = GetWorld()->GetAuthGameMode<ADhakaServerMode>())
        Mode->RelayVoice(this, Frame);
}

void ADhakaController::ClientVoice_Implementation(int32 Speaker, float Gain, const TArray<uint8>& Frame)
{
#if !UE_SERVER
    if (Proximity && Stage)
        Proximity->Receive(*this, Speaker, Gain * Stage->Game.levels.dialogue * .01f, Frame);
#endif
}
