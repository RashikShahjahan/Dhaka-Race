#pragma once

#include "Portrait.h"
#include <fstream>
#include <stdexcept>

// The Studio wardrobe supplies the body and the animation skeleton.
// The two textured heads come from Mint. See MODEL_CREDITS.md.
namespace Dhaka::Leads
{
using Portrait::bell;
using Portrait::ramp;
using Portrait::unit;
using Portrait::cross;

inline Mesh outfit(const Mesh& source, int design)
{
    Mesh studio = Portrait::sculpt(source, design), body;
    vector<int> remap(studio.verts.size(), -1);
    for (size_t i = 0; i < studio.verts.size(); ++i)
    {
        int bone = studio.weights[i][0] >> 11;
        // The original neck has two skin rings above the collar.
        if (bone == 2 || bone == 3 || (bone == 1 && source.verts[i].Y > 1.44f))
            continue;
        // Retire the narrow orange sash, high piping and pendant on the
        // red Studio tunic. Leave the sleeves and skirt hem intact.
        Tint c = studio.colors[i];
        if (!design && bone<=1 && studio.verts[i].Y>.69f &&
            (studio.dye[i].Y>.5f || c.G>180 || (c.R<170 && c.G<55 && c.B>39)))
            continue;
        remap[i] = int(body.verts.size());
        // Raise the collar and round the shoulder line. Move embroidery,
        // necklace and fabric together, fading out above the elbows.
        V3 v = studio.verts[i], n = studio.normals[i];
        const float yoke = ramp(1.205f,1.405f,v.Y);
        const float slope = 1-ramp(.045f,.235f,std::abs(v.X));
        const float lift = design ? .009f : .006f;
        const float t = std::clamp((std::abs(v.X)-.045f)/.19f,0.f,1.f);
        n.X += (v.X<0?-1:1)*n.Y*yoke*lift*6*t*(1-t)/.19f;
        v.Y += lift*yoke*slope;
        v.X *= 1 + (design?.008f:-.036f)*yoke;
        // Mark only the two leads' clothing in UV1. Crowd and alternate
        // wardrobe meshes use the same player material with their own UVs.
        body.uv.push_back({design ? -2.f : -1.f, 0});
        body.verts.push_back(v);
        body.normals.push_back(unit(n));
        if (bone<10 && c.R>170 && c.R<210 && c.G>95 && c.G<136 && c.B>61 && c.B<95)
            c=rgb(design ? 0xab6d50 : 0xb47859);
        body.colors.push_back(c);
        body.weights.push_back(studio.weights[i]);
        body.dye.push_back(studio.dye[i]);
    }
    for (size_t i = 0; i < studio.tris.size(); i += 3)
    {
        int a = remap[studio.tris[i]], b = remap[studio.tris[i+1]], c = remap[studio.tris[i+2]];
        if (a >= 0 && b >= 0 && c >= 0)
            body.tris.insert(body.tris.end(), {a,b,c});
    }
    return body;
}

inline void vertex(Mesh& m, V3 p, V3 n, Tint colour, float region, bool male)
{
    // UV0.x below -3 selects the lead surface in the player material.
    m.verts.push_back(p*.01f);
    m.normals.push_back(n);
    m.uv.push_back({});
    m.colors.push_back(colour);
    m.dye.push_back({region, male ? -1.f : 0.f});
    int head = int(2047*ramp(144,151,p.Y));
    m.weights.push_back({uint16_t((2<<11)|head),uint16_t((1<<11)|(2047-head)),0,0});
}

// Interpolate the sari cross sections in centimetres.
inline V3 guide(const vector<V3>& points, float t)
{
    const int last = int(points.size())-1;
    float s = std::clamp(t,0.f,1.f)*last;
    int i = std::min(last-1,int(s));
    float f = s-i;
    V3 a=points[std::max(0,i-1)], b=points[i], c=points[i+1], d=points[std::min(last,i+2)];
    return b+((c-a)+((a*2-b*5+c*4-d)+(b*3-a-c*3+d)*f)*f)*(.5f*f);
}

// Wrap the pallu over the shoulder and fan it out around the bust.
// Guide coordinates are centimetres: left edge, right edge and vertical
// position. The reverse panel falls behind the shoulder.
inline void sari(Mesh& m)
{
    constexpr int rows=58, columns=47;
    const vector<V3> sections={{-13,4,96},{-16,8,108},{-17,13,119},
        {-11,16,128},{.7f,17,137},{5.4f,16.8f,143},{6,16,143.7f},
        {5,15,141},{2,16,134},{-1,14,121},{-6,10,106},{-9,8,95}};
    auto cloth = [&](float t, float u)
    {
        V3 g = guide(sections,t);
        float s = t*(sections.size()-1);
        float x = g.X + (g.Y-g.X)*u;
        float y = g.Z + (.6f-2.7f*u*u)*bell((s-5.5f)/1.55f);
        float fold = .48f*std::sin(18*u+3*t)+.24f*std::sin(32*u-5*t)+.09f*std::sin(57*u+t);
        float depth = 13.65f + 4.6f*bell((y-125)/8) - 3.4f*ramp(130,142,y);
        if (s>5.5f) depth=14.1f-4.6f*ramp(130,144,y);
        float arc = std::sqrt(std::max(.07f,1-x*x/(19.6f*19.6f)));
        float z = (depth*arc + fold + 1.1f)*(2*ramp(4.45f,6.8f,s)-1);
        z *= ramp(94,103,y);
        return V3{x,y+fold*bell((s-5.6f)/.74f),z};
    };
    int start = int(m.verts.size());
    for(int j=0;j<=rows;j++)
        for(int k=0;k<=columns;k++)
        {
            float t=float(j)/rows, u=float(k)/columns;
            V3 p=cloth(t,u);
            V3 normal=unit(cross(cloth(t+.001f,u)-cloth(t-.001f,u),cloth(t,u+.001f)-cloth(t,u-.001f)));
            vertex(m,p,normal,{153,30,42,255},-10,false);
            m.uv.back()={u,t};
            int spine=int(2047*ramp(96,115,p.Y));
            m.weights.back()={uint16_t(2048+spine),uint16_t(2047-spine),0,0};
            int b=start+j*(columns+1)+k;
            if(j && k)
                m.tris.insert(m.tris.end(),{b-columns-2,b-columns-1,b,b-columns-2,b,b-1});
        }
}

inline void accessories(Mesh& m, const V3 (&lobe)[2])
{
    auto bead = [&](V3 centre, V3 radii)
    {
        int base = int(m.verts.size());
        int rings = 7, sides = 12;
        for (int j=0; j<=rings; ++j)
        {
            float v = Rad*180*j/rings;
            for (int i=0; i<sides; ++i)
            {
                float u = Rad*360*i/sides;
                V3 n{std::sin(v)*std::cos(u),std::cos(v),std::sin(v)*std::sin(u)};
                V3 point{n.X*radii.X,n.Y*radii.Y,n.Z*radii.Z};
                V3 normal = unit({n.X/radii.X,n.Y/radii.Y,n.Z/radii.Z});
                int a = base+j*sides+i, b = base+j*sides+(i+1)%sides;
                vertex(m,centre+point,normal,rgb(0xf3bf63),-8,false);
                if (j>1)
                    m.tris.insert(m.tris.end(),{a-sides,b-sides,a});
                if (j && j<rings)
                    m.tris.insert(m.tris.end(),{a,b,b-sides});
            }
        }
    };
    for (V3 ear : lobe)
    {
        bead(ear,{.48f,.48f,.45f});
        bead(ear+V3{0,-.72f,0},{.11f,.69f,.11f});
        bead(ear+V3{0,-1.52f,0},{.77f,.68f,.77f});
        bead(ear+V3{0,-1.81f,0},{.96f,.17f,.96f});
        for (int i=0; i<8; ++i)
        {
            float a = Rad*45*i;
            bead(ear+V3{.8f*std::sin(a),-2.12f,.8f*std::cos(a)},{.135f,.21f,.135f});
        }
    }
}

// Sweep tapered, elliptical sections along the parting and over the shoulder.
// The last two coordinates of each key give the width and depth radii.
// UV1 follows the flow of the hair so highlights stay on the same ridges.
struct HairKey
{
    float X, Y, Z, Width, Depth;
};

inline void lockOfHair(Mesh& m, bool male, std::initializer_list<HairKey> keys)
{
    vector<V3> path, shape;
    for (auto k : keys)
    {
        path.push_back({k.X,k.Y,k.Z});
        shape.push_back({k.Width,k.Depth,0});
    }
    constexpr int sides = 16;
    const int rows = 6*(int(keys.size())-1);
    const int start = int(m.verts.size());
    for (int j=0; j<=rows; ++j)
    {
        float t=float(j)/rows;
        V3 p=guide(path,t), size=guide(shape,t);
        V3 axis=unit(guide(path,t+.002f)-guide(path,t-.002f));
        V3 wide=unit(cross(axis,{0,0,1})), deep=unit(cross(wide,axis));
        float a=std::max(.012f,size.X), b=std::max(.012f,size.Y);
        for (int i=0; i<=sides; ++i)
        {
            const float u=float(i)/sides, angle=Rad*360*u;
            float c=std::cos(angle), s=std::sin(angle);
            float relief=1+.028f*std::sin(6*angle+7*t)+.012f*std::sin(11*angle-4*t);
            V3 normal=unit(wide*(c/a)+deep*(s/b));
            V3 position=p+(wide*(a*c)+deep*(b*s))*relief;
            vertex(m,position,normal,rgb(0x211922),-6,male);
            m.uv.back()={u,t};
            int v=start+j*(sides+1)+i;
            if (i && j)
                m.tris.insert(m.tris.end(),{v-sides-2,v-sides-1,v,v-sides-2,v,v-1});
        }
    }
}

inline void hairstyle(Mesh& m, bool male)
{
    if (male)
    {
        // Offset quiff with a shorter, broken curl on the forehead.
        lockOfHair(m,true,{{4,170,-7,0,0},{1.6f,172,-8,1.85f,1.55f},{-2,172.1f,-8,2.3f,2.4f},
            {-5.6f,170,-7.3f,2.1f,2.3f},{-7.4f,169,-5,1.6f,1.9f},{-7.7f,165,-2,0,0}});
        lockOfHair(m,true,{{2,171,-8,0,0},{.1f,171,-9.5f,1.22f,1.26f},{-2.6f,169,-9.88f,1.38f,1.3f},
            {-5.3f,168,-8.4f,1.25f,1.44f},{-8,167,-6,.74f,.87f},{-8.6f,164,-4,0,0}});
        lockOfHair(m,true,{{.3f,171,-9.7f,0,0},{-2,169.9f,-10.41f,.58f,.67f},
            {-3.2f,167.6f,-10.17f,.48f,.68f},{-2.8f,165.9f,-10.52f,0,0}});
        lockOfHair(m,true,{{3,169,-7,0,0},{5.7f,170.3f,-7.5f,1.6f,1.92f},
            {7.64f,168,-5.6f,1.37f,1.45f},{8,164,-3,0,0}});
        return;
    }
    // Maya's hair falls over the free shoulder, clear of the sari border.
    lockOfHair(m,false,{{-3,171,-4,0,0},{-6,167,-4,3.36f,4.15f},{-8.1f,160,-3,3.12f,4.7f},
        {-8.3f,153,-5,3.98f,5.1f},{-9.3f,146,-10,4.1f,4.1f},{-7.61f,139,-14,3.91f,3.63f},
        {-10,133,-15.7f,2.32f,2.61f},{-8,127,-17.3f,0,0}});
    lockOfHair(m,false,{{2.6f,170,-8,0,0},{-.3f,172,-9.3f,2.34f,2.48f},{-4.6f,170,-8.2f,2.8f,2.82f},
        {-7.45f,165,-7.12f,2.5f,2.9f},{-7.81f,160,-7,1.86f,2.76f},
        {-10.41f,154,-7.3f,2.19f,2.82f},{-10.91f,149,-10,2.66f,2.82f},
        {-8.65f,142,-14.7f,2.47f,3.16f},{-10.67f,137,-16,2.2f,2.86f},
        {-12.4f,132,-16.1f,1.47f,1.64f},{-10,127,-17,0,0}});
    lockOfHair(m,false,{{2,170,-9,0,0},{-.3f,170,-10.56f,1.21f,1.36f},{-4.58f,167.8f,-9.42f,1.44f,1.63f},
        {-6.85f,163.72f,-8.66f,1.16f,1.18f},{-6.99f,158,-8.45f,.88f,.98f},
        {-8.76f,154,-10.2f,1.23f,1.45f},{-8.9f,150,-12.1f,1.56f,1.7f},
        {-6.57f,145,-14.2f,1.78f,1.86f},{-6,141,-16.7f,1.47f,1.6f},
        {-8.5f,136,-18.3f,1.17f,1.48f},{-8.85f,132,-18.3f,.78f,.96f},{-6.32f,128,-18,0,0}});
    lockOfHair(m,false,{{1.19f,170,-10,0,0},{-2.73f,168.82f,-11,.34f,.37f},
        {-5.7f,166,-9.65f,.44f,.47f},{-6.32f,162,-9,.32f,.38f},{-6.2f,158,-8.3f,.21f,.23f},
        {-7.54f,153,-9.6f,0,0}});
    lockOfHair(m,false,{{2,170,-7,0,0},{4.86f,170.1f,-8,1.94f,2.12f},
        {7.49f,166,-5.6f,1.92f,2.41f},{8.13f,162,-1.8f,1.41f,2},{7,157,3,0,0}});
    lockOfHair(m,false,{{3.71f,169,-8,0,0},{5.87f,166.3f,-8.45f,.37f,.53f},
        {6.65f,163.8f,-7.11f,.32f,.46f},{6.34f,160,-7,0,0}});
}

// Read only the pinned, tightly packed streams emitted by lead_models.py.
// The two busts face +Z in glTF. Studio faces -Z, with Y vertical.
inline void attachHead(Mesh& m, bool male, const string& folder)
{
    std::ifstream file(folder + (male ? "/man.bin" : "/woman.bin"), std::ios::binary);
    auto read = [&](auto* data, size_t count) {
        if (!file.read(reinterpret_cast<char*>(data), sizeof(*data)*count))
            throw std::runtime_error("Missing or truncated head. Run python3 lead_models.py");
    };
    uint32_t count, indices;
    read(&count,1);
    read(&indices,1);
    if (count != (male ? 12309u : 12138u) || indices != (male ? 57798u : 56838u))
        throw std::runtime_error("Unexpected head topology");
    static_assert(sizeof(V3)==12 && sizeof(V2)==8);
    vector<V3> points(count), normals(count);
    vector<V2> coords(count);
    vector<uint32_t> triangles(indices);
    read(points.data(),count);
    read(normals.data(),count);
    read(coords.data(),count);
    read(triangles.data(),indices);

    const float scale = male ? 16.8f : 21.f;
    const float eyeY = male ? .148f : .292f;
    const int base = int(m.verts.size());
    for (uint32_t i=0; i<count; ++i)
    {
        const auto v=points[i], n=normals[i];
        V3 p{v.X*scale, 161.6f+(v.Y-eyeY)*scale, -v.Z*scale-(male ? .96f : .48f)};
        V3 normal=unit({n.X,n.Y,-n.Z});
        // Sink the sloping cut of each bust below its collar. Ease the
        // shoulder flares into a round throat without moving the jaw.
        float collar=(1-ramp(146,154,p.Y))*(1-ramp(5,8,-p.Z));
        float depth=p.Z-(male ? 1.06f : 3.6f);
        float radius=std::max(.01f,std::sqrt(p.X*p.X+depth*depth));
        V3 radial={p.X/radius,0,depth/radius};
        float neck=male ? 4.93f : 4.23f;
        float height=141.f+(p.Y-141.f)*(male ? 1.05f : .97f);
        height -= (male ? 4.65f : 2.15f)*(1-ramp(144,150,p.Y));
        p=p*(1-collar)+(radial*neck+V3{0,height,.28f})*collar;
        normal=unit(normal*(1-collar)+radial*collar);
        // Both irises move in the surface shader. A single continuous
        // weight across the head keeps the original eyelids in register.
        vertex(m,p,normal,rgb(male ? 0xab6d50 : 0xb47859),-4,male);
        m.uv.back()=coords[i];
    }
    for (uint32_t index : triangles)
    {
        if (index>=count) throw std::runtime_error("Invalid head triangle");
        m.tris.push_back(base+int(index));
    }
    if (!male)
    {
        const V3 lobes[2]={{-7.38f,157.68f,-1.84f},{7.38f,157.68f,-1.84f}};
        accessories(m,lobes);
    }
}

inline Mesh build(const Mesh& source, int design, const string& folder)
{
    Mesh m=outfit(source,design);
    attachHead(m,design==1,folder);
    hairstyle(m,design==1);
    if (!design) sari(m);
    return m;
}
}
