// Included in World.cpp beside the other generated street fittings.
namespace VehicleArt
{
namespace
{
using namespace Palette;

void panel(Mesh &m, V3 a, V3 b, V3 c, V3 d, V3 normal, int colour)
{
    int base = int(m.verts.size());
    for (V3 p : {a, b, c, d})
    {
        m.verts.push_back(p);
        m.normals.push_back(normal);
        m.colors.push_back(rgb(colour, 245));
        m.uv.push_back({-2, 0});
    }
    for (int i : {0, 1, 2, 0, 2, 3})
        m.tris.push_back(base + i);
}

// Follow the two outer folds in Tools/Blender/rickshaws.py. The centre
// diamonds, rear painting, hand rail and entire lining remain exposed.
void hood(Mesh &m, int style)
{
    constexpr int cloth[][3] = {{Jade, Bottle, Butter}, {Plum, Rose, Mint}, {River, Indigo, Mango}};
    auto bow = [](float t, float a, float relief) {
        float s = std::sin(a), fold = std::sin(180 * Rad * t);
        float r = .162f + .006f * fold + (.009f * t + .005f * fold) * s * s + relief;
        return V3{r * std::cos(a), .39f + (r + .016f + .003f * t) * s, -.337f + .244f * t + .026f * t * s};
    };
    for (float t : {.071f, .709f})
        for (int i = 0; i < 32; ++i)
        {
            float a = i * 5.625f * Rad, b = (i + 1) * 5.625f * Rad;
            V3 n{std::cos((a + b) / 2), std::sin((a + b) / 2), 0};
            int tint = cloth[style][(i / (2 + style)) % 2];
            for (int k : {0, 1})
            {
                float u = t + .109f * k;
                panel(m, bow(u, a, .005f), bow(u, b, .005f), bow(u + .109f, b, .005f), bow(u + .109f, a, .005f), n,
                      tint);
            }
            // Sawtooth binding, with a longer drop on every other rib.
            float v = t + .173f - (i % 2) * .062f, w = t + .111f + (i % 2) * .062f;
            panel(m, bow(v, a, .0065f), bow(w, b, .0065f), bow(w + .025f, b, .0065f), bow(v + .025f, a, .0065f), n,
                  cloth[style][2]);
        }
}

void grille(Mesh &m, int style)
{
    // Openwork over the rear seat. Keep the step-through and the two
    // indicator lenses at +/- .119 free, including the deepest brass rib.
    for (float s : {-1.f, 1.f})
    {
        auto bar = [&](float y, float z, float h, float d, int colour) {
            appendBox(m, {s * .160f - .0025f, y, z}, .005f, h, d, colour, 75);
        };
        int enamel = style == 0 ? Butter : style == 1 ? Coral : Sky;
        for (float y : {.241f, .365f})
            bar(y, -.218f, .008f, .140f, enamel);
        for (float z : {-.212f, -.088f})
            bar(.247f, z, .12f, .005f, Mango);
        if (style == 0)
            for (float z : {-.197f, -.164f, -.132f, -.100f})
                bar(.247f, z, .12f, .004f, Cream);
        else if (style == 1)
            for (float y : {.269f, .288f, .321f, .340f})
                bar(y, -.21f, .005f, .126f, Butter);
        else
            for (int i = 0; i < 4; ++i)
            {
                float z = -.210f + i * .031f, x = .162f * s;
                float a = i % 2 ? .364f : .25f, b = .614f - a;
                panel(m, {x, a, z}, {x, b, z + .031f}, {x, b, z + .037f}, {x, a, z + .006f}, {s, 0, 0}, Mint);
            }
    }
    for (int i = -2; i <= 2; ++i)
        appendBox(m, {i * .020f - .003f, .136f, -.2965f}, .006f, .038f, .003f, style == 1 ? Coral : Mango, 75);
}

void repair(Mesh &m, int style)
{
    constexpr int patches[] = {0x77b5a2, 0xe48075, 0x7789ba, 0xe7ac59, 0xa67697, 0x86ab7b};
    int paint = patches[style];
    // Short uneven brush ends on solid skirt bays beyond the wheel arches.
    for (int side : {-1, 1})
    {
        float s = float(side), z = (style + side + 1) % 3 ? -.701f : .694f;
        for (int i = 0; i < 6; ++i)
        {
            float y = .109f + i * .019f, x = .247f * s;
            float left = z - .049f + .004f * ((i + style) % 4), right = z + .044f + .004f * ((3 * i + style) % 3);
            panel(m, {x, y, left}, {x, y + .019f, left + .004f}, {x, y + .019f, right}, {x, y, right - .003f},
                  {s, 0, 0}, i == style ? Cream : paint);
        }
        appendBox(m, {s * .247f - .001f, .092f, -.337f}, .002f, .029f, .11f + .018f * style, paint);
        appendBox(m, {s * .248f - .001f, .103f, -.33f}, .002f, .006f, .082f, Butter);
        // The original front and rear Bangla masks occupy |x| <= .18.
        for (float x : {-.194f, .183f})
            appendBox(m, {x, .481f, s * .835f - .003f}, .011f, .076f, .006f, style % 2 ? paint : Mango);
        appendBox(m, {-.194f, .554f, s * .836f - .003f}, .388f, .006f, .006f, style % 2 ? Butter : paint);
    }
}

void load(Mesh &m, int style)
{
    float roof = style >= 2 ? .496f : .436f;
    for (float x : {-.104f, .104f})
        appendBox(m, {x - .008f, roof - .028f, -.320f}, .016f, .042f, .459f, Ink);
    for (float z : {-.313f, -.107f, .116f})
        appendBox(m, {-.148f, roof + .014f, z}, .296f, .012f, .021f, Chai);
    float y = roof + .026f;
    if (style % 2)
    {
        // A low canvas bundle over a pallet with contrasting folded ends.
        appendBox(m, {-.135f, y, -.31f}, .27f, .062f, .438f, Bottle);
        appendBox(m, {-.122f, y + .062f, -.296f}, .244f, .019f, .405f, Peacock);
        for (float x : {-.084f, .07f})
            appendBox(m, {x, y, -.313f}, .014f, .084f, .445f, Butter);
    }
    else
    {
        for (int i : {0, 1})
        {
            float z = -.305f + .217f * i, h = i ? .072f : .105f;
            appendBox(m, {-.127f, y, z}, .254f, h, .200f, i ? Chai : 0xca8946);
            appendBox(m, {-.129f, y + h - .018f, z - .002f}, .258f, .016f, .204f, Butter);
            appendBox(m, {-.133f, y, z + .088f}, .266f, h + .004f, .016f, Indigo);
            appendBox(m, {-.049f, y + .017f, z - .003f}, .098f, .031f, .004f, Cream);
        }
    }
}

void parcel(Mesh &m, bool bundle)
{
    // Rear carrier on the existing kickstand bicycle. The basket, pedals
    // and both tyres remain intact, including the outer handlebar bounds.
    if (bundle)
    {
        for (int i = 0; i < 3; ++i)
            appendBox(m, {-.753f, .792f + i * .054f, -.132f}, .335f, .054f, .264f, i == 1 ? Papaya : Plum);
        appendBox(m, {-.613f, .787f, -.14f}, .035f, .174f, .28f, Butter);
    }
    else
    {
        appendBox(m, {-.755f, .792f, -.12f}, .34f, .221f, .24f, Chai);
        for (float y : {.797f, .89f, .98f})
            appendBox(m, {-.763f, y, -.13f}, .356f, .026f, .26f, Mango);
        for (float x : {-.72f, -.49f})
            appendBox(m, {x, .79f, -.14f}, .025f, .229f, .28f, Bottle);
    }
}

// A small enamel tab with twin cream bars. Use the same mark above the
// handlebar, above the steps and on the household car when on foot.
void tab(Mesh &m, V3 p, float size)
{
    auto layer = [&](float w, float h, float d, float y, int colour) {
        V3 extent = V3{w, h, d} * size;
        appendBox(m, p + V3{0, y * size, 0} - extent * .5f, extent.X, extent.Y, extent.Z, colour);
    };
    layer(1, .55f, .14f, 0, Mango);
    layer(.91f, .46f, .16f, 0, Bottle);
    for (float y : {-.09f, .09f})
        layer(.64f, .085f, .175f, y, Cream);
}

void destination(Mesh &m, const string &name)
{
    // Five columns per stencil. A row of connected pixels is one stroke.
    static constexpr uint8_t letters[][7] = {
        {14, 17, 17, 31, 17, 17, 17}, {30, 17, 17, 30, 17, 17, 30}, {15, 16, 16, 16, 16, 16, 15},
        {30, 17, 17, 17, 17, 17, 30}, {31, 16, 16, 30, 16, 16, 31}, {31, 16, 16, 30, 16, 16, 16},
        {15, 16, 16, 23, 17, 17, 15}, {17, 17, 17, 31, 17, 17, 17}, {14, 4, 4, 4, 4, 4, 14},
        {7, 2, 2, 2, 2, 18, 12},      {17, 18, 20, 24, 20, 18, 17}, {16, 16, 16, 16, 16, 16, 31},
        {17, 27, 21, 21, 17, 17, 17}, {17, 25, 25, 21, 19, 19, 17}, {14, 17, 17, 17, 17, 17, 14},
        {30, 17, 17, 30, 16, 16, 16}, {14, 17, 17, 17, 21, 18, 13}, {30, 17, 17, 30, 20, 18, 17},
        {15, 16, 16, 14, 1, 1, 30},   {31, 4, 4, 4, 4, 4, 4},       {17, 17, 17, 17, 17, 17, 14},
        {17, 17, 17, 17, 17, 10, 4},  {17, 17, 17, 21, 21, 21, 10}, {17, 17, 10, 4, 10, 17, 17},
        {17, 17, 10, 4, 4, 4, 4},     {31, 1, 2, 4, 8, 16, 31},     {14, 17, 19, 21, 25, 17, 14},
        {4, 12, 4, 4, 4, 4, 14},      {14, 17, 1, 2, 4, 8, 31},     {30, 1, 1, 14, 1, 1, 30},
        {2, 6, 10, 18, 31, 2, 2},     {31, 16, 16, 30, 1, 1, 30},   {14, 16, 16, 30, 17, 17, 14},
        {31, 1, 2, 4, 8, 8, 8},       {14, 17, 17, 14, 17, 17, 14}, {14, 17, 17, 15, 1, 1, 14},
        {0, 0, 0, 14, 0, 0, 0},       {0, 0, 0, 0, 0, 4, 8}};
    appendBox(m, {-.196f, .56f, .80f}, .392f, .066f, .038f, Ink);
    appendBox(m, {-.194f, .621f, .837f}, .388f, .005f, .003f, Mango);
    float dx = std::min(.007f, .36f / (6 * name.size())), dy = .0066f;
    float x = (6 * name.size() - 1) * dx * .5f;
    for (char ch : name)
    {
        if (ch >= 'a' && ch <= 'z')
            ch -= 'a' - 'A';
        int letter = ch >= 'A' && ch <= 'Z'   ? ch - 'A'
                     : ch >= '0' && ch <= '9' ? 26 + ch - '0'
                     : ch == '-'              ? 36
                     : ch == ','              ? 37
                                              : -1;
        if (letter >= 0)
            for (int row = 0; row < 7; ++row)
            {
                int bits = letters[letter][row];
                float y = .568f + dy * (6 - row);
                for (int i = 0; i < 5;)
                {
                    if (!(bits & (16 >> i)))
                    {
                        ++i;
                        continue;
                    }
                    int begin = i++;
                    while (i < 5 && (bits & (16 >> i)))
                        ++i;
                    float a = x - begin * dx, b = x - i * dx;
                    panel(m, {a, y, .84f}, {b, y, .84f}, {b, y + dy, .84f}, {a, y + dy, .84f}, {0, 0, 1}, Cream);
                }
            }
        x -= 6 * dx;
    }
}

Mesh makePart(const City &city, int id)
{
    Mesh m;
    if (id <= -100)
        destination(m, city.places.at(-100 - id).name);
    else if (id < Grille)
        hood(m, id - Hood);
    else if (id < Repair)
        grille(m, id - Grille);
    else if (id < Rack)
        repair(m, id - Repair);
    else if (id < Parcel)
        load(m, id - Rack);
    else if (id < Hire)
        parcel(m, id - Parcel);
    else if (id == Hire)
    {
        appendBox(m, {-.005f, .296f, .255f}, .01f, .068f, .01f, Ink);
        tab(m, {0, .367f, .26f}, .112f);
    }
    else if (id == Door)
    {
        for (float s : {-1.f, 1.f})
        {
            size_t start = m.verts.size();
            tab(m, {.22f, .587f, .239f}, .14f);
            for (size_t i = start; i < m.verts.size(); ++i)
            {
                std::swap(m.verts[i].X, m.verts[i].Z);
                std::swap(m.normals[i].X, m.normals[i].Z);
                m.verts[i].X *= s;
                m.normals[i].X *= s;
            }
        }
    }
    else if (id == Car)
        tab(m, {0, .342f, 0}, .107f);
    V3 lo = m.verts.front(), hi = lo;
    for (V3 p : m.verts)
    {
        lo = {std::min(lo.X, p.X), std::min(lo.Y, p.Y), std::min(lo.Z, p.Z)};
        hi = {std::max(hi.X, p.X), std::max(hi.Y, p.Y), std::max(hi.Z, p.Z)};
    }
    m.size = hi - lo;
    m.pivot = {(hi.X + lo.X) / 2, lo.Y, (hi.Z + lo.Z) / 2};
    return m;
}
} // namespace

void attach(Scene &scene, size_t body, int part)
{
    if (!scene.city.meshes.contains(part))
        scene.city.meshes.emplace(part, makePart(scene.city, part));
    Draw detail = scene.draws.at(body);
    detail.Id = part;
    detail.Texture = 0;
    scene.draws.push_back(detail);
}

void traffic(Scene &scene, size_t body, int model, unsigned seed, bool school)
{
    if (model == 21)
        attach(scene, body, Hood + seed % 3);
    if (model == 36)
        attach(scene, body, Grille + seed % 3);
    if (model >= 30 && model <= 35)
        attach(scene, body, Repair + model - 30);
    if ((model == 39 && !school) || model == 41)
        attach(scene, body, Rack + (model == 41 ? 2 : 0) + seed % 2);
}

void service(Scene &scene, size_t body, const Bus &bus, bool available)
{
    attach(scene, body, Repair + (scene.draws[body].Id % 100) - 30);
    attach(scene, body, board(terminal(scene.city, bus)));
    if (available)
        attach(scene, body, Door);
}
} // namespace VehicleArt
