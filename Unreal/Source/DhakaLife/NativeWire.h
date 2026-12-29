#pragma once
// Private TCP transport for an authenticated overlay network. Both supported
// platforms use little-endian scalars. Never send struct padding or pointers.
#include <bit>
#include <cerrno>
#include <cstdint>
#include <cstring>
#include <string>
#include <type_traits>
#include <vector>
#if defined(__linux__) || defined(__APPLE__)
#include <sys/socket.h>
#endif

namespace Dhaka::Wire
{
static_assert(std::endian::native == std::endian::little);
enum class Type : uint8_t {
    Login = 1, Walk, Dress, Rest, Greet, Home, Ride, Market, Phone, BuyTea, Voice,
    Character, JoinedCity, Notice, Receipts, TeaReceipt, Street, Reply
};
struct Invalid {};
using Bytes = std::vector<uint8_t>;
constexpr uint32_t Protocol = 0x014b4844; // DHK, version 1
constexpr size_t MaxFrame = 2 * 1024 * 1024;

struct Writer
{
    Bytes data;
    Writer() = default;
    explicit Writer(Type t) { put(t); }
    template<typename T> void field(T value) requires (std::is_arithmetic_v<T> || std::is_same_v<T, Type>)
    {
        const auto* p = reinterpret_cast<const uint8_t*>(&value);
        data.insert(data.end(), p, p + sizeof(value));
    }
    void field(const std::string& s)
    {
        field(uint32_t(s.size()));
        data.insert(data.end(), s.begin(), s.end());
    }
    void field(const Bytes& b)
    {
        field(uint32_t(b.size()));
        data.insert(data.end(), b.begin(), b.end());
    }
    void field(const std::vector<std::string>& strings)
    {
        field(uint32_t(strings.size()));
        for (const auto& s : strings)
            field(s);
    }
    template<typename... T> void put(const T&... values) { (field(values), ...); }
};

struct Reader
{
    const uint8_t* cursor;
    size_t left;
    const uint8_t* take(size_t n)
    {
        if (n > left)
            throw Invalid{};
        auto* begin = cursor;
        cursor += n;
        left -= n;
        return begin;
    }
    template<typename T> void field(T& value) requires (std::is_arithmetic_v<T> || std::is_same_v<T, Type>)
    {
        const auto* p = take(sizeof(value));
        if constexpr (std::is_same_v<T, bool>)
            if (*p > 1)
                throw Invalid{};
        std::memcpy(&value, p, sizeof(value));
    }
    uint32_t count()
    {
        uint32_t n;
        field(n);
        return n;
    }
    void field(std::string& s)
    {
        auto n = count();
        s.assign(reinterpret_cast<const char*>(take(n)), n);
        if (s.find('\0') != std::string::npos)
            throw Invalid{};
    }
    void field(Bytes& b)
    {
        auto n = count();
        auto* p = take(n);
        b.assign(p, p + n);
    }
    void field(std::vector<std::string>& strings)
    {
        auto n = count();
        if (n > 4096)
            throw Invalid{};
        strings.resize(n);
        for (auto& s : strings)
            field(s);
    }
    template<typename... T> void get(T&... values) { (field(values), ...); }
    void finish() const { if (left) throw Invalid{}; }
};

struct Channel
{
    Bytes input, output;
    bool closed = false;
    size_t limit = MaxFrame;
    void send(const Writer& message)
    {
        if (closed || message.data.size() > MaxFrame || output.size() + message.data.size() + 8 > 2 * MaxFrame)
        {
            closed = true;
            return;
        }
        Writer header;
        header.put(Protocol, uint32_t(message.data.size()));
        output.insert(output.end(), header.data.begin(), header.data.end());
        output.insert(output.end(), message.data.begin(), message.data.end());
    }
    template<typename... T> void send(Type t, const T&... values)
    {
        Writer message(t);
        message.put(values...);
        send(message);
    }
#if defined(__linux__) || defined(__APPLE__)
    template<typename Callback> void pump(int fd, Callback receive)
    {
        if (closed)
            return;
        // Per-dispatch bounds prevent a flooding peer from stalling the city.
        uint8_t buf[16384];
        auto n = ::recv(fd, buf, sizeof(buf), MSG_DONTWAIT);
        if (n > 0)
            input.insert(input.end(), buf, buf + n);
        else if (!n || (errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR))
            closed = true;
        size_t offset = 0;
        try
        {
            while (!closed && input.size() - offset >= 8)
            {
                Reader frame{input.data() + offset, input.size() - offset};
                uint32_t magic, size;
                frame.get(magic, size);
                if (magic != Protocol || !size || size > limit)
                    throw Invalid{};
                if (frame.left < size)
                    break;
                Reader payload{frame.cursor, size};
                if (!receive(payload))
                    closed = true;
                offset += 8 + size;
            }
        }
        catch (const Invalid&) { closed = true; }
        if (offset)
            input.erase(input.begin(), input.begin() + offset);
        if (closed || output.empty())
            return;
        n = ::send(fd, output.data(), output.size(), MSG_DONTWAIT | MSG_NOSIGNAL);
        if (n > 0)
            output.erase(output.begin(), output.begin() + n);
        else if (!n || (errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR))
            closed = true;
    }
#endif
};
}
