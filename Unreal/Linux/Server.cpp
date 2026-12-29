// Private, invitation-only native simulation host. Run as a foreground service.
#include "World.h"
#include <arpa/inet.h>
#include <chrono>
#include <csignal>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <netinet/tcp.h>
#include <poll.h>
#include <unistd.h>

namespace
{
volatile std::sig_atomic_t stopping = 0;
void shutdownRequested(int) { stopping = 1; }
using Dhaka::Wire::World;
using Clock = std::chrono::steady_clock;
double seconds() { return std::chrono::duration<double>(Clock::now().time_since_epoch()).count(); }
bool tailnet(in_addr address) { return (ntohl(address.s_addr) >> 22) == (0x64400000u >> 22); } // 100.64/10

void report(World& world, const char* state)
{
    const std::string path = "Saved/Server/7777.json";
    std::ofstream file;
    file.exceptions(std::ios::badbit | std::ios::failbit);
    file.open(path + ".tmp");
    file << R"({"world":"dhaka","engine":"native","port":7777,"tick_hz":16,"durable":true)"
         << R"(,"instance":")" << world.instance << R"(","state":")" << state
         << R"(","admission":")" << world.store.mode << R"(","capacity":)" << world.store.capacity
         << R"(,"pid":)" << getpid() << R"(,"connected":)" << world.joins - world.leaves
         << R"(,"joins":)" << world.joins << R"(,"leaves":)" << world.leaves
         << R"(,"tick":)" << world.clock.completed << R"(,"minute":)" << world.city.sim.clock
         << R"(,"residents":)" << world.city.population.people.size() << "}\n";
    file.close();
    std::filesystem::rename(path + ".tmp", path);
}
}

int main(int argc, char** argv)
try
{
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(7777);
    if (argc != 2 || inet_pton(AF_INET, argv[1], &addr.sin_addr) != 1 || !tailnet(addr.sin_addr))
        throw std::runtime_error("Expected this host's Tailscale IPv4 address");
    std::signal(SIGTERM, shutdownRequested);
    std::signal(SIGINT, shutdownRequested);
    const int listener = socket(AF_INET, SOCK_STREAM | SOCK_NONBLOCK | SOCK_CLOEXEC, 0);
    int one = 1;
    if (listener < 0 || setsockopt(listener, SOL_SOCKET, SO_REUSEADDR, &one, sizeof(one)) ||
        setsockopt(listener, SOL_SOCKET, SO_BINDTODEVICE, "tailscale0", sizeof("tailscale0")) ||
        bind(listener, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) || listen(listener, 8))
        throw std::system_error(errno, std::generic_category(), "Private listener");
    std::filesystem::create_directories("Saved/Server");
    World world("Content/Runtime/Dhaka.dhk");
    if (!(std::ifstream("/proc/sys/kernel/random/uuid") >> world.instance))
        throw std::runtime_error("Missing instance ID");
    std::map<int, double> activity;
    double last = seconds(), next = last;
    while (!stopping)
    {
        std::vector<pollfd> pending{{listener, POLLIN, 0}};
        for (auto& [fd, peer] : world.peers)
            pending.push_back({fd, short(POLLIN | (peer.channel.output.empty() ? 0 : POLLOUT)), 0});
        if (poll(pending.data(), pending.size(), 10) < 0 && errno != EINTR)
            throw std::system_error(errno, std::generic_category(), "poll");
        double now = seconds();
        if (pending.front().revents & POLLIN)
        {
            sockaddr_in remote{};
            socklen_t len = sizeof(remote);
            int fd = accept4(listener, reinterpret_cast<sockaddr*>(&remote), &len, SOCK_CLOEXEC | SOCK_NONBLOCK);
            if (fd >= 0)
            {
                if (!tailnet(remote.sin_addr) || world.peers.size() >= 12)
                    close(fd);
                else
                {
                    setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &one, sizeof(one));
                    world.peers.try_emplace(fd).first->second.channel.limit = 512;
                    activity[fd] = now;
                }
            }
        }
        for (auto& event : pending)
        {
            int fd = event.fd;
            if (fd == listener)
                continue;
            auto& peer = world.peers.at(fd);
            if (event.revents)
                peer.channel.pump(fd, [&](Dhaka::Wire::Reader& r) {
                    activity[fd] = now;
                    return world.receive(fd, r, now);
                });
            if (peer.channel.closed || now - activity.at(fd) > (peer.id.empty() ? 10 : 60))
            {
                world.drop(fd);
                activity.erase(fd);
                close(fd);
            }
        }
        world.tick(now - last);
        last = now;
        if (now >= next)
        {
            report(world, "running");
            next = now + 1;
        }
    }
    close(listener);
    while (!world.peers.empty())
    {
        auto fd = world.peers.begin()->first;
        world.drop(fd);
        close(fd);
    }
    world.store.checkpoint();
    report(world, "stopped");
    return 0;
}
catch (const std::exception& e)
{
    std::cerr << "World stopped: " << e.what() << '\n';
    return 1;
}
