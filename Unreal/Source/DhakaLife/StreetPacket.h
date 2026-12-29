#pragma once

#include "Walking.h"
#if __has_include("Serialization/MemoryReader.h")
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"
#endif

// Keep unreliable packets below the fragmentation threshold. Clients swap
// in whole frames only, so a lost fragment cannot remove half a street.
namespace DhakaStreet
{
constexpr int Chunk = 800;

constexpr int MaxVisible = 1024, MaxEnvironment = 1024 * 1024;

// Both FMemoryWriter and the standalone little-endian writer use this layout.
template<class Archive>
inline void Serialize(Archive& Ar, Dhaka::StreetFrame& Frame)
{
    int32_t Cars = int32_t(Frame.traffic.size()), People = int32_t(Frame.people.size());
    Ar << Cars << People;
    if (Cars < 0 || Cars > 4096 || People < 0 || People > 16384)
    {
        Ar.SetError();
        return;
    }
    Frame.traffic.resize(Cars);
    Frame.people.resize(People);
    for (auto& V : Frame.traffic)
    {
        auto& D = V.driver;
        uint8_t Model = V.model, Riders = V.riders;
        uint8_t Flags = int(D.braking) | (int(D.schoolRun) << 1) | (int(D.wantsHorn()) << 2) |
                      ((D.indicator + 1) << 3);
        Ar << V.route << Model << Riders << Flags << V.pos.X << V.pos.Y << V.dir.X << V.dir.Y
           << D.rolling << D.velocity << D.acceleration;
        if (Model >= 30 && Model <= 35)
            Ar << V.distance << D.dwell;
        if (Ar.IsLoading())
        {
            V.model = Model;
            V.riders = Riders;
            D.braking = Flags & 1;
            D.schoolRun = Flags & 2;
            D.conflict = (Flags & 4) ? 1 : 0;
            D.indicator = int(Flags >> 3) - 1;
        }
    }
    for (auto& P : Frame.people)
    {
        uint8_t Leg = uint8_t(P.leg), Clip = uint8_t(P.clip), Gesture = uint8_t(P.gesture), Umbrella = P.umbrella;
        Ar << P.id << P.shop << P.pos.X << P.pos.Y << P.facing.X << P.facing.Y
           << Leg << Clip << Gesture << Umbrella << P.progress << P.distance;
        if (Leg == uint8_t(Dhaka::JourneyStage::Bargain))
            Ar << P.bike.X << P.bike.Y << P.bikeDir.X << P.bikeDir.Y;
        if (Ar.IsLoading())
        {
            P.leg = Dhaka::JourneyStage(Leg);
            P.clip = Dhaka::Clip(Clip);
            P.gesture = Dhaka::Gesture(Gesture);
            P.umbrella = Umbrella;
        }
    }
}
}
