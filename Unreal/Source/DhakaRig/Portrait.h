#pragma once
#include "../DhakaLife/LifeTypes.h"

// Editor only. Work on a copy of the Studio bind pose so the same source can
// always be imported again. All distances here are metres, with Y vertical.
namespace Dhaka::Portrait
{
inline float ramp(float low, float high, float x)
{
    float t = std::clamp((x-low)/(high-low), 0.f, 1.f);
    return t*t*(3-2*t);
}

inline float bell(float x) { return std::exp(-x*x); }
inline V3 cross(V3 a, V3 b)
{
    return {a.Y*b.Z-a.Z*b.Y,a.Z*b.X-a.X*b.Z,a.X*b.Y-a.Y*b.X};
}
inline V3 unit(V3 a) { return a*(1/std::sqrt(std::max(1.e-12f,a.dot(a)))); }

inline V3 shape(V3 p, bool masculine, bool original)
{
    float h = p.Y, x = std::abs(p.X);
    // Shoulders slope away from the neck. Taper upper arms, keep the elbow
    // and wrist pivots fixed and curl the relaxed fingers towards the palm.
    float shoulder = bell((h-1.392f)/.064f)*ramp(.055f,.20f,x);
    float upper = bell((h-1.267f)/.107f)*ramp(.134f,.192f,x);
    float wrist = bell((h-.835f)/.058f)*ramp(.144f,.18f,x);
    float fingers = ramp(.14f,.165f,x)*(1-ramp(.69f,.775f,h))*ramp(.64f,.665f,h);
    float mid = bell((h-1.035f)/.128f)*(1-ramp(.13f,.188f,x));
    float chest = bell((h-1.284f)/.124f)*(1-ramp(.125f,.187f,x));
    float calf = bell((h-.337f)/.109f);
    p.Y -= shoulder*.018f;
    p.X += (p.X<0 ? -1.f : 1.f)*(-.011f*fingers-.008f*upper-.005f*wrist);
    p.X *= 1+shoulder*(masculine?.041f:-.027f)-.063f*mid+.041f*calf;
    p.Z *= 1-.086f*upper-.117f*wrist-.079f*mid+.063f*calf+.044f*chest;
    p.Z += .009f*fingers+.009f*calf-.006f*chest;

    if (original)
    {
        // Ease the sleeve cap into the shoulder, raise the collar and
        // carry shallow folds through both the tunic and its piping.
        float yoke = bell((h - 1.40f) / .079f);
        p.Y += yoke * (.018f - .032f * ramp(.067f, .244f, x) + .009f * bell((x - .157f) / .032f));
        p.X *= 1 - .055f * yoke * ramp(.16f, .25f, x);
        float chestFold = bell((h - 1.19f) / .18f) * ramp(.035f, .12f, std::abs(p.Z));
        float phase = 43 * h + 12 * p.X + 2 * std::sin(20 * p.X + h * 7);
        p.Z *= 1 + .037f * chestFold * std::sin(phase);
    }

    // A shaped nape, mandibular angle, chin, cheek pad and nasal bridge.
    float neck = bell((h-1.462f)/.038f);
    p.X *= 1 + (masculine?.105f:-.07f)*neck;
    float jaw = bell((h-1.515f)/.041f);
    float cheek = bell((h-1.58f)/.027f)*bell((x-.066f)/.032f);
    float bridge = bell(x/.018f)*bell((h-1.59f)/.033f);
    float mouth = bell((h-1.54f)/.018f)*bell(x/.044f);
    float brow = bell((h-1.642f)/.013f)*bell((x-.045f)/.036f);
    float face = 1-ramp(-.092f,-.025f,p.Z);
    p.Z -= face*(.006f*jaw+.004f*cheek+.0045f*bridge+.004f*mouth+.004f*brow);
    p.X *= 1+jaw*(masculine?.087f:.032f)+.039f*cheek+face*mouth*.14f;
    // Ease the outsized cartoon crown into the skull without flattening buns.
    p.Y -= .016f*ramp(1.661f,1.801f,h);
    return p;
}

// Fit the painted eye layers to the actual skin surface. Preserve separation
// between cornea, iris and lashes, then roll an eyelid over the outer rim.
inline void eyelids(Mesh& mesh, bool original)
{
    vector<int> skin;
    vector<int> eyes;
    Tint skinTone{};
    for (size_t i=0;i<mesh.verts.size();i++)
    {
        const auto& p = mesh.verts[i];
        if ((mesh.weights[i][0]>>11)==3)
            eyes.push_back(int(i));
        else if (mesh.colors[i].A == 255 && p.Y>1.60f && p.Y<(original ? 1.656f : 1.65f) &&
                 p.Z<-.06f && std::abs(p.X)<.085f &&
                 mesh.colors[i].R<90 && (mesh.weights[i][0]>>11)==2)
        {
            // Soften the brow's painted edge.
            auto& c = mesh.colors[i];
            float centre = 1.641f-.008f*bell((std::abs(p.X)-.079f)/.018f);
            // The original brow strip reaches 1.652 m. Shape the entire
            // strip, including its upper edge, and taper the inner end.
            float blend = original ? .46f + .31f * (1-ramp(.017f,.034f,std::abs(p.X))) : .33f;
            mesh.verts[i].Y += blend*(centre-p.Y);
            c = {uint8_t(c.R+32),uint8_t(c.G+19),uint8_t(c.B+11),255};
        }
    }
    if (eyes.empty())
        return;
    for (size_t i=0; i<mesh.tris.size(); i+=3)
    {
        int a=mesh.tris[i];
        auto c=mesh.colors[a];
        V3 p=mesh.verts[a];
        if (p.Z<-.04f && p.Y>1.55f && p.Y<1.68f && (mesh.weights[a][0]>>11)==2 &&
            c.R>125 && c.G>65 && c.R>c.G+30 && c.G>c.B)
        {
            skin.push_back(int(i));
            skinTone=c;
        }
    }
    if (skin.empty())
        return;
    auto surface = [&](V3 p)
    {
        float depth=0;
        for (int i:skin)
        {
            auto a=mesh.verts[mesh.tris[i]];
            auto b=mesh.verts[mesh.tris[i+1]]-a, c=mesh.verts[mesh.tris[i+2]]-a;
            auto d=p-a;
            float det=b.X*c.Y-b.Y*c.X;
            if (std::abs(det)<1.e-10f)
                continue;
            float u=(d.X*c.Y-d.Y*c.X)/det, v=(b.X*d.Y-b.Y*d.X)/det;
            if (u>=0 && v>=0 && u+v<=1)
                depth=std::min(depth,a.Z+b.Z*u+c.Z*v);
        }
        return depth;
    };
    for (int side : {-1,1})
    {
        vector<int> edge;
        V3 centre{};
        for (int i:eyes)
        {
            auto c=mesh.colors[i];
            if (mesh.verts[i].X*side>0 && c.R==204 && c.G==194 && c.B==183)
            {
                edge.push_back(i);
                centre=centre+mesh.verts[i];
            }
        }
        if (edge.size()<8)
            continue;
        centre=centre*(1.f/edge.size());
        for (int i:eyes)
        {
            auto& p=mesh.verts[i];
            if (p.X*side<=0)
                continue;
            float depth=surface(p);
            if (depth<-.05f)
            {
                // Compress the old extrusion. Keep a convex cap above the lids.
                float cap=bell((p.X-centre.X)/.017f)*bell((p.Y-centre.Y)/.013f);
                float target = depth-.0023f-.0025f*cap;
                p.Z=target+.34f*(p.Z-target);
            }
        }
        auto angle=[&](int i)
        {
            V3 d=mesh.verts[i]-centre;
            return std::atan2(d.Y,d.X);
        };
        std::sort(edge.begin(),edge.end(),[&](int a,int b){return angle(a)<angle(b);});
        int first=int(mesh.verts.size());
        for (int i:edge)
        {
            V3 p=mesh.verts[i], d=p-centre;
            V3 outward=unit({d.X*.34f,d.Y,0});
            float width=.0048f+.0035f*std::abs(outward.Y);
            for (int step=0;step<4;step++)
            {
                float t=step/3.f;
                V3 q=p+outward*(width*t);
                float depth=surface(q);
                if (depth>-.04f)
                    depth=p.Z+.007f;
                q.Z=(1-t)*p.Z+t*(depth+.004f)-.0026f*std::sin(3.141593f*t);
                mesh.verts.push_back(q);
                mesh.normals.push_back(unit({p.X*7+outward.X*(t-.33f),outward.Y*(t-.33f),-1}));
                float tone = step==0 ? .56f : step==1 ? .94f : 1;
                mesh.colors.push_back({uint8_t(skinTone.R*tone),uint8_t(skinTone.G*tone),uint8_t(skinTone.B*tone),255});
                mesh.dye.push_back({});
                mesh.weights.push_back({uint16_t(3*2048+2047),0,0,0});
            }
        }
        for (int j=0;j<int(edge.size());j++)
            for (int k=0;k<3;k++)
            {
                int a=first+j*4+k,b=first+((j+1)%int(edge.size()))*4+k;
                if ((mesh.verts[a]-mesh.verts[b]).dot(mesh.verts[a]-mesh.verts[b])>1.e-12f)
                    mesh.tris.insert(mesh.tris.end(),{a,b,b+1,b+1,a+1,a});
            }
    }
}

// The four original Studio outfits predate the two garment masks. Recover
// the tunic and contrast cloth from their palettes before adding hair UVs.
// Exclude jewellery, shoes, buttons and skin, including the warmer skin on 3.
inline V2 studioDye(int design, Tint c, int bone)
{
    if (bone == 2 || bone == 3 || bone >= 8)
        return {};
    bool main = false, trim = false;
    switch (design)
    {
    case 0:
        main = c.R >= 173 && c.G <= 22;
        trim = c.R >= 210 && c.B <= 32;
        break;
    case 1:
        main = c.R <= 24 && c.B >= 128;
        trim = c.G >= 188 && c.B >= 194;
        break;
    case 2:
        main = c.R <= 17 && c.G >= 101;
        trim = c.R >= 186 && c.G <= 78;
        break;
    case 3:
        main = c.R >= 166 && c.G <= 70;
        trim = c.R >= 245 && c.G <= 190 && c.B <= 87;
        break;
    }
    return {float(main), float(trim)};
}

inline Mesh sculpt(const Mesh& source, int design)
{
    Mesh mesh = source;
    mesh.dye.resize(mesh.verts.size());
    bool masculine = design%2;
    auto sculptPoint = [&](V3 p) { return shape(p, masculine, design < 4); };
    vector<float> area;
    vector<size_t> patches;
    float total = 0;
    // Some Studio details (nostrils, eyes, lip rims) have no imported
    // normals. Reconstruct them from incident faces before deforming.
    vector<V3> accumulated(source.verts.size(),V3{});
    for (size_t i=0; i<source.tris.size(); i+=3)
    {
        int a=source.tris[i], b=source.tris[i+1], c=source.tris[i+2];
        V3 n=cross(source.verts[b]-source.verts[a],source.verts[c]-source.verts[a]);
        if (n.dot(source.normals[a]+source.normals[b]+source.normals[c])<0)
            n=n*(-1.f);
        for (int vertex : {a,b,c})
            accumulated[vertex]=accumulated[vertex]+n;
    }
    for (size_t i=0; i<mesh.verts.size(); ++i)
    {
        V3 p = source.verts[i], n = source.normals[i];
        if (n.dot(n)<.001f)
        {
            n = unit(accumulated[i]*10000);
            if (n.dot(n)<.5f)
                n = {0,0,-1};
        }
        mesh.verts[i] = sculptPoint(p);
        // Transport normals through the same nonuniform deformation.
        V3 t = unit(cross(n,std::abs(n.Y)<.86f ? V3{0,1,0} : V3{1,0,0}));
        V3 b = cross(n,t);
        auto tangent = [&](V3 v) { return sculptPoint(p+v*.001f)-sculptPoint(p-v*.001f); };
        mesh.normals[i] = unit(cross(tangent(t)*500,tangent(b)*500));
        auto& c = mesh.colors[i];
        if (design < 4)
            mesh.dye[i] = studioDye(design, c, mesh.weights[i][0] >> 11);
        bool dark = c.R<105 && c.G<78 && c.B<80;
        bool scalp = (mesh.weights[i][0]>>11)==2 && dark && (p.Z>-.060f || p.Y>1.661f);
        bool beard = (mesh.weights[i][0]>>11)==2 && dark && p.Y<1.574f && c.R>45 && c.B<55;
        c.A = beard ? 150 : scalp ? 70 : 255;
    }
    // Area sampling keeps the distribution independent of mesh tessellation.
    for (size_t i=0; i<mesh.tris.size(); i+=3)
    {
        int a=mesh.tris[i], b=mesh.tris[i+1], c=mesh.tris[i+2];
        if (mesh.colors[a].A==255 || mesh.colors[b].A!=mesh.colors[a].A || mesh.colors[c].A!=mesh.colors[a].A)
            continue;
        V3 v = cross(mesh.verts[b]-mesh.verts[a],mesh.verts[c]-mesh.verts[a]);
        total += std::sqrt(v.dot(v));
        area.push_back(total);
        patches.push_back(i);
    }
    uint32_t seed = 8701u+design;
    auto random = [&](){ seed=1664525u*seed+1013904223u; return float(seed>>8)/16777216.f; };
    int locks = design < 4 ? std::min(1150, int(total * 3800)) : std::min(460, int(total * 1640));
    for (int j=0; j<locks; ++j)
    {
        size_t index = std::lower_bound(area.begin(),area.end(),total*(j+random())/locks)-area.begin();
        size_t i = patches[std::min(index,patches.size()-1)];
        int a=mesh.tris[i], b=mesh.tris[i+1], c=mesh.tris[i+2];
        float u=random(), v=random();
        if (u+v>1) { u=1-u; v=1-v; }
        auto sample = [&](const vector<V3>& values){return values[a]*(1-u-v)+values[b]*u+values[c]*v;};
        V3 root=sample(mesh.verts), n=unit(sample(mesh.normals));
        bool beard = mesh.colors[a].A==150;
        // Sweep back from the temples and over the crown, down at the nape.
        V3 flow = beard ? V3{0,-1,.16f} :
            V3{(masculine?.57f:-.25f)+.22f*(random()-.5f),-.38f-6*(root.Z-.04f),1.f};
        V3 across=unit(cross(n,flow)), along=cross(across,n);
        float width=(beard?.00085f:.00195f)*(.5f+random());
        if (design < 4)
            width *= .66f;
        float length=(beard?.008f:.029f)*(.57f+.62f*random());
        float curl=(random()-.5f)*.24f;
        float lift=(beard?.0012f:.0038f)*(.45f+random());
        int first=int(mesh.verts.size());
        auto tint = mesh.colors[a];
        float shine=.81f+.72f*random();
        tint.R=uint8_t(tint.R*shine);
        tint.G=uint8_t(tint.G*shine);
        tint.B=uint8_t(tint.B*shine);
        for (int k=0; k<=4; ++k)
        {
            float t=.25f*k;
            V3 centre = root+along*(length*t)+across*(curl*length*t*t)
                         +n*(lift*(3.3f*t-3.55f*t*t)-.0006f);
            for (int side : {-1,1})
            {
                mesh.verts.push_back(centre+across*(side*width*(1-.985f*t*t)));
                mesh.normals.push_back(unit(n+across*(side*.31f)+along*(.72f*t-.27f)));
                mesh.colors.push_back(tint);
                mesh.weights.push_back(source.weights[a]);
                // Negative UVs are strand coordinates, outside both dye masks.
                mesh.dye.push_back({side<0?-2.f:-1.f,-t});
            }
            if (k)
            {
                int q = first+2*k;
                mesh.tris.insert(mesh.tris.end(),{q-2,q-1,q,q,q-1,q+1});
            }
        }
    }
    eyelids(mesh, design < 4);
    // Drop collapsed cap triangles before the skeletal tangent pass.
    size_t valid=0;
    for (size_t i=0; i<mesh.tris.size(); i+=3)
    {
        int a=mesh.tris[i], b=mesh.tris[i+1], c=mesh.tris[i+2];
        V3 n=cross(mesh.verts[b]-mesh.verts[a],mesh.verts[c]-mesh.verts[a]);
        if (n.dot(n)<1.e-20f)
            continue;
        for (int vertex : {a,b,c})
            mesh.tris[valid++]=vertex;
    }
    mesh.tris.resize(valid);
    return mesh;
}
}
