#include "Pavement.h"

namespace Dhaka
{
namespace
{
// Elevated parts have one owner. Only their ground fixtures go into the
// walk, camera and crowd index. Local +Z runs along the span.
void span(City& city, int id, V2 a, V2 b, float base)
{
    auto p = (a + b) * .5f;
    auto& tile = city.blocks.at({int(std::floor(p.X / 16)), int(std::floor(p.Y / 16))});
    tile.spans.push_back({id, at(p, base), (b - a).yaw(), (b - a).length()});
}

bool clearBase(const City& city, const Site& pad)
{
    V2 f = forward(pad.yaw);
    int steps = int(std::ceil(pad.d / .12f));
    for (int j = 0; j <= steps; ++j)
        for (float x : {-.5f, 0.f, .5f})
        {
            V2 p = pad.point + f * (pad.d * (float(j) / steps - .5f)) + f.side() * (x * pad.w);
            if (city.streetHeight(p) != PavingHeight)
                return false;
        }
    return clearPad(city, pad);
}

// Step past any narrow median to the outside pavement. Use the last
// asphalt sample as the kerb so the .32 walking line stays open.
bool verge(const City& city, V2 p, V2 out, V2 along, int id, Site& pad)
{
    float edge = 0;
    for (int i = 1; i <= 100; ++i)
    {
        float t = i * .04f;
        if (isAsphalt(city.streetHeight(p + out * t)))
            edge = t;
        if (t > edge + .75f)
            break;
    }
    if (!edge || edge > 3.7f)
        return false;
    V3 size = city.meshes.at(id).size;
    V2 centre = p + out * (edge + .61f);
    if (id == BridgeStairs)
        centre = centre + along * .89f;
    pad = {centre, along.yaw(), size.X, size.Y, size.Z, id};
    return clearBase(city, pad);
}

void raisedRoute(City& city, const char* name, int model, std::initializer_list<std::pair<int,int>> links)
{
    // One carriageway of each paired road, in travel order. Validate
    // names, joins and bridge flags against the bundled street graph.
    Route path{name, {}, {}, {}};
    for (auto [first, last] : links)
        for (int i = first; i <= last; ++i)
        {
            if (i >= int(city.streets.size()))
                return;
            int a = city.edges[3*i], b = city.edges[3*i+1], flags = city.edges[3*i+2];
            if (city.roads.at(flags >> 8) != name || (model == FlyoverDeck && !(flags & 8)))
                return;
            if (path.nodes.empty())
                path.nodes.push_back(a);
            if (a != path.nodes.back())
                return;
            path.nodes.push_back(b);
        }
    path.measure(city.nodes);
    float gap = 6;
    for (size_t i = 1; i < path.nodes.size(); ++i)
    {
        V2 a = city.nodes[path.nodes[i-1]] * Units, b = city.nodes[path.nodes[i]] * Units;
        float length = (b - a).length();
        V2 f = (b - a).unit();
        int count = int(std::ceil(length / 5));
        for (int j = 0; j < count; ++j)
            span(city, model, a + f * (length*j/count - .025f), a + f * (length*(j+1)/count + .025f), DeckHeight);

        // Cantilever from either kerb. Never put a column in a junction
        // or the driving lane just to maintain regular support spacing.
        int samples = int(std::ceil(length / .34f));
        for (int j = 0; j < samples; ++j)
        {
            gap += length / samples;
            if (gap < 5)
                continue;
            V2 p = a + f * (length * (j+.5f) / samples);
            for (int side : {-1, 1})
            {
                Site leg{};
                V2 n = f.side() * side;
                if (!verge(city, p, n, f, ViaductPier, leg))
                    continue;
                addPad(city, leg);
                span(city, PierCap, leg.point + n * .14f, p - n * .6f, DeckHeight - .22f);
                gap = 0;
                break;
            }
        }
    }
    if (model == MetroDeck)
        city.viaducts.push_back(std::move(path));
}

bool crossing(City& city, const Street& s, bool rail)
{
    V2 f = s.along, n = f.side();
    if (!rail)
        for (int edge : city.blocks.at({int(std::floor(s.start.X / 16)), int(std::floor(s.start.Y / 16))}).edges)
            if (city.edges[edge+2] & 8)
            {
                const auto& other = city.streets[edge/3];
                V2 d = (s.start + s.end) * .5f - other.start;
                if ((d - other.along * std::clamp(d.dot(other.along), 0.f, other.length)).length() < 6)
                    return false;
            }
    int base = rail ? RailGate : BridgeStairs;
    for (float t = .5f; t < .92f; t += .025f)
        for (float along : {t, 1-t})
        {
            V2 p = s.start + f * (along * s.length);
            Site left{}, right{};
            // Both flights descend away from the deck, on opposite sides.
            float offset = rail ? .45f : 0;
            if (!verge(city, p + f * offset, n, f, base, right) ||
                !verge(city, p - f * offset, n * -1, f * -1, base, left))
                continue;
            float shift = rail ? offset : .89f;
            V2 a = left.point + f * shift, b = right.point - f * shift;
            if (rail)
            {
                // Inlaid sleepers sit just proud of the road, ending at the
                // raised paving. No change to tyre or pedestrian heights.
                float h = city.streetHeight(p);
                if (!isAsphalt(h))
                    continue;
                span(city, RailCrossing, a + n * .59f, b - n * .59f, h);
            }
            else
                span(city, Footbridge, a - n * .11f, b + n * .11f, 2.1f);
            addPad(city, left);
            addPad(city, right);
            return true;
        }
    return false;
}
} // namespace

void City::fitSkyline()
{
    raisedRoute(*this, "Begum Rokeya Sharani", MetroDeck, {{998,1019}, {949,974}, {119156,119165}});
    raisedRoute(*this, "Kazi Nazrul Islam Avenue", MetroDeck, {{86134,86140}});
    raisedRoute(*this, "Kazi Nazrul Islam Avenue", MetroDeck, {{13001,13005}, {97631,97648}, {1231,1238}});
    raisedRoute(*this, "Mohakhali Flyover", FlyoverDeck, {{12003,12010}});
    raisedRoute(*this, "Tejgaon Link Flyover", FlyoverDeck, {{12209,12216}});
    raisedRoute(*this, "Khilgaon Flyover", FlyoverDeck, {{28919,28933}});
    raisedRoute(*this, "Jatrabari-Gulistan Flyover", FlyoverDeck, {{102057,102065}, {39365,39385}, {39546,39554}});

    vector<V2> walks;
    for (int i = 0; i < int(streets.size()); ++i)
    {
        const auto& s = streets[i];
        int flags = edges[3*i+2];
        const auto& name = roads.at(flags >> 8);
        if (flags & 8)
        {
            if (s.length < 5 || name.find("Bridge") == string::npos)
                continue;
            for (int side : {-1, 1})
            {
                if (side < 0 ? std::min(s.widths[0].X, s.widths[1].X) < s.width
                             : std::min(s.widths[0].Y, s.widths[1].Y) < s.width)
                    continue;
                V2 n = s.along.side() * side;
                int count = int(std::ceil(s.length / 8));
                float run = s.length / count;
                for (int j = 0; j < count; ++j)
                {
                    V2 p = s.start + s.along * ((j+.5f)*run) + n * (s.width + .59f);
                    Site bow{p, s.along.yaw(), .172f, 1.96f, run - .12f, LakeArch};
                    if (!walkableGround(*this, p + n * .85f) && clearBase(*this, bow))
                        addPad(*this, bow);
                }
            }
        }
        else if (name == "Malibag Railgate" || (name == "Rail Gate Road" && i == 20400) ||
                 (name == "Atish Depankar Road" && i == 92497))
            crossing(*this, s, true);
        else if (s.length >= 9 && !s.parkingSide &&
                 (name == "New Airport Road" || name == "Mirpur Road" || name == "Airport Road" ||
                  name == "DIT Road" || name == "Pragati Sarani" || name == "Kurmitola Road" ||
                  name == "Purbachal Link Road" || name == "Madani Avenue" || name == "Satmasjid Road" ||
                  name == "Shahid Tajuddin Ahmad Avenue" || name == "Outer Circular Road" ||
                  name == "Sonargaon Janapath" || name == "Mazar Road" || name == "DIT Road, Rampura" || name == "Dhaka-Mymensingh Highway"))
        {
            V2 p = (s.start + s.end) * .5f;
            if (std::none_of(walks.begin(), walks.end(), [p](V2 other) { return (p-other).length() < 36; }) &&
                crossing(*this, s, false))
                walks.push_back(p);
        }
    }
}
} // namespace Dhaka
