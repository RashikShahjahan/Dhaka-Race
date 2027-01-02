#pragma once
#include "Road5.h"
#include "Simulation.h"

namespace Dhaka
{
struct Scene;
// Populate only the render cache for an existing site near the player's home.
void prepareStreetFittings(Scene& scene, int site, vector<int>& meshes);
}

namespace Dhaka::RoadEdges
{
// One cached exterior mesh per reviewed frontage. X follows the kerb,
// Z points from the gutter into the lot. Never append to a road or Site.
struct Approach
{
    int id;
    V2 kerb, inward, door, face;
};

inline Approach approach(const Site& lot, int gate)
{
    using namespace Banasree;
    const bool tea = teaHouse(lot);
    if (!tea && !gate) return {};
    const int turn = tea ? 0 : (gate - FirstGate) % 4;
    const int id = tea ? Tea : Tiled + (gate - FirstGate) / 4;
    // Restrict each design to its pilot address, regardless of site order.
    constexpr float along[] = {52.86f, 30.37f, 78.38f, 79.60f};
    V2 kerb = street(along[id - Tiled], tea ? 4.5f : -4.5f);
    V2 inward = axis(1).side() * (tea ? 1.f : -1.f);
    V2 face = forward(lot.yaw - 90.f * turn);
    V2 door = lot.point - face * (.5f * (turn % 2 ? lot.w : lot.d));
    // entrances.py shares face zero with the shop. The other reveals
    // and Shital's single counter are centred on their respective walls.
    if (!tea && !turn) door = door - face.side() * (1.25f * lot.w / 15);
    V2 delta = door - kerb;
    if (face.dot(inward) < .99f || std::abs(delta.dot(inward.side())) > .16f ||
        delta.dot(inward) < .5f || delta.dot(inward) > 1.f)
        return {};
    return {id, kerb, inward, door, face};
}

inline Mesh paint(const City& city, const Approach& a)
{
    Mesh m;
    const V2 d = a.door - a.kerb;
    const float run = d.dot(a.inward), offset = d.dot(a.inward.side());
    const bool tiled = a.id == Tiled, stair = a.id == Stair, tea = a.id == Tea;
    const float width = tiled ? .24f : stair ? .196f : tea ? .32f : .16f;
    const float end = tea ? .31f : stair ? .217f : .20f;
    m.size = {1.4f, .12f, run + .09f};
    // Thin colour layers on the actual support. Keep even the last ink
    // stroke below the .004 street actor allowance.
    auto quad = [&](V2 p, V2 q, V2 r, V2 s, float height, int colour)
    {
        int first = int(m.verts.size());
        for (V2 v : {p, q, r, s})
        {
            m.verts.push_back({v.X, height, v.Y});
            m.normals.push_back({0, 1, 0});
            m.colors.push_back(rgb(colour, 83));
            m.uv.push_back({-2, 0});
        }
        for (int k : {0, 1, 2, 0, 2, 3}) m.tris.push_back(first + k);
    };
    auto strip = [&](float x, float z, float w, float depth, float y, int colour)
    {
        quad({x,z}, {x+w,z}, {x+w,z+depth}, {x,z+depth}, y, colour);
    };
    constexpr float base = PavingHeight + .00045f;
    // Two setbacks extend beyond the raised pavement. Locate the drop
    // on this side of the street and resume the paint on the lower ground.
    float lip = run;
    if (city.streetHeight(a.door) == TerrainHeight)
    {
        float lo = .3f, hi = run;
        for (int i = 0; i < 16; ++i)
        {
            float mid = (lo + hi) * .5f;
            if (city.streetHeight(a.kerb + a.inward * mid) == PavingHeight) lo = mid;
            else hi = mid;
        }
        lip = lo - .0003f;
        strip(offset-end, lip+.001f, end*2, run-lip-.001f, TerrainHeight+.0006f, 0x714633);
        for (int i = 0; i < 8; ++i)
            strip(offset-end+i*end*.25f, lip+.002f, end*.23f, run-lip-.002f,
                  TerrainHeight+.0011f, i%3 == 0 ? 0x92452E : 0xAB6E49);
    }
    // The concrete pour fans out to the width of the opening. Clip
    // the far corners to the actual wall line of the rotated stair.
    auto point = [&](float x, float t)
    {
        float u = width + (end-width)*t;
        float slope = a.face.side().dot(a.inward) / a.face.dot(a.inward);
        return V2{offset*t + x*u, t*(lip + x*end*slope)};
    };
    auto panel = [&](float l, float r, float z, float h, int colour, float layer)
    {
        quad(point(l,z), point(r,z), point(r,h), point(l,h), base+layer, colour);
    };
    panel(-1,1,.002f,1, stair ? 0x733B32 : tiled ? 0x807062 : tea ? 0x694338 : 0x806853, 0);
    if (tiled)
    {
        // Carry the two wheel tracks up from the existing grooved wedge.
        for (float side : {-1.f,1.f})
        {
            panel(.87f*side, side, .002f, 1, 0xC5A36A, .0004f);
            panel(.27f*side, .87f*side, .002f, 1, side < 0 ? 0x95826D : 0x9C8674, .0004f);
            panel(.68f*side, .77f*side, .44f, .90f, 0x785F4F, .0008f);
        }
    }
    if (stair || tea)
    {
        // Short runs of re-laid brick with staggered joints.
        for (int row = 0; row < 5; ++row)
            for (int i = -1; i < 5; ++i)
            {
                float x = -1 + .4f*i + (row%2)*.2f;
                if (x + .4f <= -.99f || x >= .99f) continue;
                float z = .34f + row*.132f;
                constexpr int brick[] = {0x954C30, 0xBD754B, 0x87412D, 0xB05D39, 0x9B573A};
                panel(std::max(-.99f,x+.01f), std::min(.99f,x+.39f), z, z+.124f,
                      brick[(3*i+row*row+7)%5], .0005f);
            }
    }
    // The channel is fully backed. Paired lifting sockets are painted
    // on solid lids. At home this closes the gap between the G12 runs.
    const float half = tiled ? .268f : stair ? .50f : tea ? .44f : .32f;
    const int count = tiled ? 4 : tea ? 5 : stair ? 7 : 3;
    strip(-half,.056f,2*half,.144f,base+.001f,0x524136);
    for (int i = 0; i < count; ++i)
    {
        float w = 2*half/count, x = -half + i*w;
        strip(x+.003f,.061f,w-.006f,.134f,base+.0013f,0xC5AB85);
        strip(x+.005f,.066f,w-.010f,.127f,base+.0016f,
              (i+a.id)%3 ? 0x998874 : 0x72665C);
        for (float z : {.079f,.163f})
            strip(x+w*.45f,z,.013f,.009f,base+.002f,0x403735);
    }
    // A few short strokes break the clean edge of the cast covers.
    for (int i = 0; i < count; ++i)
    {
        float x = -half + (i+.19f)*2*half/count;
        float z = i%2 ? .068f : .177f;
        quad({x,z}, {x+.043f,z}, {x+.028f,z+.005f}, {x+.006f,z+.009f}, base+.002f, 0x716255);
    }
    // A dogleg repair across the join of two pours, with one pale lip.
    float joint = stair ? .74f : tea ? .64f : .58f;
    for (int i = 0; i < 3; ++i)
    {
        constexpr float xs[] = {-1,-.3f,-.19f,1}, dz[] = {0,.022f,-.05f,-.067f};
        for (int k : {0,1})
        {
            float z = joint+dz[i]+k*.011f, t = joint+dz[i+1]+k*.011f;
            quad(point(xs[i],z), point(xs[i+1],t), point(xs[i+1],t+.011f), point(xs[i],z+.011f),
                 base+.0014f, k ? 0xE7CBA5 : 0x5C4435);
        }
    }
    if (tea || a.id == Garden)
    {
        // Scalloped silt, laterite chips and a few light brush marks
        // beside the hard apron. Keep the walking line and gutter legible.
        for (int side : {-1,1})
        {
            float prev = .04f;
            for (int i = 0; i < 12; ++i)
            {
                auto seed = weatherSeed(31*a.id + 17*side + i);
                float span = .09f + .002f*(seed%83);
                float t = .48f+i*.043f, u = t+.043f;
                V2 p = point(side,t), q = point(side,u);
                quad(p, p+V2{side*prev,0}, q+V2{side*span,0}, q, base, i%3 ? 0x825338 : 0x916440);
                quad(p+V2{side*prev*.68f,0}, p+V2{side*(prev+.019f),0},
                     q+V2{side*(span+.019f),0}, q+V2{side*span*.68f,0}, base+.0004f, 0xAF8154);
                float x = p.X + side*(.017f+.00045f*(seed%60));
                strip(x-.011f,p.Y+.009f,.024f,.008f,base+.0008f, i%4 ? 0xC79461 : 0x593626);
                strip(p.X+side*(prev+.035f),p.Y,.009f+.0003f*(seed%35),.005f,base+.0005f,0x96613B);
                prev = span;
            }
        }
    }
    return m;
}
}
