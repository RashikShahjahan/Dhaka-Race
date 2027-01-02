#pragma once
#include "LifeTypes.h"

namespace Dhaka::Boundary
{
// The pavement and centre line can cross the district edge at different
// distances. Longitudinal distances are map metres, kerb offsets game units.
struct Route
{
    int link;
    const char *first, *last;
    float walkStart, walkEnd, offset, driveStart, driveEnd;

    V2 point(const Street& road, float distance, bool driving = false) const
    {
        auto centre = road.start + road.along * (distance * Units);
        if (driving) return centre;
        return centre + road.along.side() * (offset + (offset < 0 ? -road.width : road.width));
    }
};

inline constexpr Route routes[] = {
    {58619, "Aftabnagar", "Banasree", 24.384f, 50.383f, -0.250f, 5.512f, 74.322f},
    {40102, "Rampura", "Moghbazar", 3.988f, 29.988f, -0.320f, 2.000f, 38.965f},
    {14427, "Gulshan 1", "Merul Badda", 51.231f, 77.231f, 0.320f, 20.401f, 77.057f},
    {7906, "Shahjahanpur", "Sabujbagh", 13.404f, 39.404f, -0.320f, 2.279f, 68.178f},
    {109442, "Satarkul", "Aftabnagar", 132.946f, 158.946f, -0.190f, 111.722f, 181.448f},
    {36665, "Old Dhaka", "Shankhari Bazar", 76.550f, 102.550f, -0.320f, 62.152f, 132.152f},
    {25493, "Azimpur", "Hazaribagh", 24.236f, 50.236f, -0.320f, 2.000f, 69.133f},
    {19668, "Azimpur", "New Market", 200.758f, 226.758f, -0.320f, 177.693f, 247.693f},
    {55678, "Jatrabari", "Gandaria", 30.345f, 56.345f, 0.320f, 2.453f, 72.453f},
    {21612, "Lalbagh", "Keraniganj", 53.466f, 79.466f, 0.320f, 36.187f, 106.187f},
    {34990, "Mirpur 11", "Kazipara", 40.911f, 66.911f, -0.320f, 4.139f, 74.139f},
    {3796, "Mohammadpur", "Shyamoli", 16.215f, 42.215f, -0.320f, 8.314f, 78.314f},
    {127401, "Nabisco", "Kafrul", 39.763f, 65.763f, 0.320f, 6.492f, 76.492f},
    {106207, "Cantonment", "Bhashantek", 61.827f, 87.827f, -0.320f, 39.987f, 109.987f},
    {131032, "Birulia", "Mirpur DOHS", 39.937f, 65.937f, -0.250f, 16.220f, 86.220f},
    {22975, "Dhaka Uddyan", "Mohammadpur", 48.184f, 74.184f, 0.320f, 30.184f, 100.185f},
    {92135, "New Market", "Hazaribagh", 52.405f, 78.405f, -0.320f, 34.413f, 104.413f},
    {70790, "Hazaribagh", "Kamrangirchar", 28.195f, 54.195f, 0.320f, 3.593f, 73.593f},
    {7108, "New Market", "Elephant Road", 31.710f, 57.710f, -0.320f, 9.658f, 79.658f},
    {5913, "Hatirjheel", "Tejgaon Industrial Area", 24.860f, 50.860f, -0.320f, 3.338f, 60.032f},
    {97963, "Ramna", "Kakrail", 56.690f, 82.690f, 0.320f, 22.547f, 92.547f},
    {749, "Banani", "Gulshan", 55.534f, 81.534f, 0.320f, 32.211f, 102.211f},
    {132381, "Kawla", "Nikunja", 19.111f, 45.111f, -0.250f, 11.496f, 81.496f},
    {138674, "Bhatara", "Satarkul", 65.529f, 91.529f, 0.320f, 52.919f, 122.919f},
    {125634, "Kamalapur", "Motijheel", 34.486f, 60.486f, 0.320f, 7.311f, 72.813f},
    {32690, "Kadamtali", "Rayerbag", 53.983f, 79.983f, -0.320f, 41.741f, 111.741f},
    {73520, "Rayerbag", "Shiddhirganj", 89.128f, 115.128f, -0.320f, 66.771f, 136.771f},
    {68729, "Uttara", "Uttara West", 30.434f, 56.434f, 0.390f, 11.894f, 81.894f},
    {107594, "Kanchkura", "Purbachal", 45.906f, 71.906f, -0.320f, 21.472f, 91.472f},
    {82501, "Shuvadda", "Keraniganj", 24.567f, 50.568f, 0.320f, 2.000f, 71.274f},
    {124836, "Fatullah", "Shiddhirganj", 51.830f, 77.830f, -0.320f, 25.188f, 95.188f},
    {110688, "Purbachal", "Dumni", 38.901f, 64.901f, -0.320f, 6.927f, 76.927f},
};
}
