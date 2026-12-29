// The world lock serializes commands and clock updates. Each round (including
// its final score) is one row update. There is no separate reward or time skip.
namespace
{
string eventTime(int minute)
{
    const int h = minute % 1440 / 60, m = minute % 60;
    return CityDay::forDay(minute / 1440).dateLabel() + (h < 10 ? " 0" : " ") + to_string(h) +
           (m < 10 ? ":0" : ":") + to_string(m);
}

struct EventSlot
{
    int start, end;
    string venue, title;
};

EventSlot nextSlot(const string& kind, int minute)
{
    const int today = minute / 1440;
    if (kind == "dinner")
    {
        const int day = today + int(minute % 1440 >= 20 * 60);
        return {day * 1440 + 19 * 60, day * 1440 + 20 * 60, "Road 5 tong", kind};
    }
    if (kind == "cup" || kind == "festival")
    {
        for (int day = today; day <= today + 365; ++day)
        {
            auto e = CityDay::forDay(day).festival;
            if (e.end && e.cricket == (kind == "cup") && day * 1440 + e.end > minute)
                return {day * 1440 + e.start, day * 1440 + e.end, e.venue ? e.venue : "Banasree", e.name};
        }
        throw std::runtime_error("Missing city calendar event");
    }
    return {minute, minute + 60, "Road 5 tong", kind};
}
} // namespace

struct OnlineStore::Fixture
{
    string number, host, guest, kind, venue, state, winner, left, right;
    int start, end, home, away, round, a, b, hostArrived, guestArrived;

    bool member(const string& id) const { return id == host || id == guest; }
    bool casual() const { return kind == "cricket" || kind == "badminton" || kind == "carrom"; }
    bool active() const { return state == "invited" || state == "planned" || state == "live"; }

    string label() const
    {
        const auto title = "#" + number + " " + kind + " " + state + " / " + left;
        return kind == "dinner" || kind == "festival" ? title + " and " + right :
               title + " " + to_string(home) + " - " + to_string(away) + " " + right;
    }

    void depart(bool hostLeft, bool guestLeft)
    {
        if (hostLeft && guestLeft)
            state = "abandoned";
        else
        {
            state = "forfeit";
            winner = hostLeft ? guest : host;
        }
    }

    void resolve()
    {
        // Alternate the striker each ball. The defender reads the lane blind.
        const bool first = round % 2;
        int& attack = first ? home : away;
        int& defence = first ? away : home;
        if (kind == "badminton")
            ++(a == b ? defence : attack);
        else if (a != b)
        {
            const int lane = first ? a : b;
            attack += kind == "carrom" ? 1 : (lane == 2 ? 2 : 4);
        }
        a = b = 0;
        ++round;
        if (kind == "badminton" ? std::max(home, away) == 3 : round > 6)
        {
            state = "score";
            if (home != away)
                winner = home > away ? host : guest;
        }
    }
};

vector<OnlineStore::Fixture> OnlineStore::fixtures(const string& filter, const vector<string>& parameters)
{
    // Only internal constant filters. All user values are libpq parameters.
    const string sql =
        "SELECT event_id,host,guest,kind,venue,state,winner,h.name,g.name,starts,ends,"
        "home_points,away_points,round_no,home_pick,away_pick,coalesce(host_arrived,-1),"
        "coalesce(guest_arrived,-1) FROM dhaka.events e "
        "JOIN dhaka.characters h ON h.character_id=host JOIN dhaka.characters g ON g.character_id=guest "
        "WHERE e.world=$1 AND " + filter;
    vector<Fixture> result;
    for (const auto& r : db->query(sql.c_str(), parameters))
        result.push_back({r[0],r[1],r[2],r[3],r[4],r[5],r[6],r[7],r[8],std::stoi(r[9]),std::stoi(r[10]),
                          std::stoi(r[11]),std::stoi(r[12]),std::stoi(r[13]),std::stoi(r[14]),std::stoi(r[15]),
                          std::stoi(r[16]),std::stoi(r[17])});
    return result;
}

int OnlineStore::rampuraDistrict() const
{
    for (size_t i = 0; i < city.city.places.size(); ++i)
        if (city.city.places[i].kind == "district" && city.city.places[i].name == "Rampura")
            return int(i);
    throw std::runtime_error("Missing Rampura district");
}

bool OnlineStore::atEvent(const string& id, const Fixture& f) const
{
    if (!players.contains(id) || room(id) || player(id).avatar.ride)
        return false;
    const V2 point = player(id).origin();
    if (f.venue == "Road 5 tong")
        return (point - city.shops.counter().point).length() <= 50 * Units;
    if (f.venue == "Rampura kitchen")
        return (point - city.city.suppliers.at(rampuraDistrict()).kitchen.point).length() <= 50 * Units;
    StreetEvent e = CityDay::forDay(f.start / 1440).festival;
    e.venue = f.venue.c_str();
    return city.city.gathering(e, point).contains(point);
}

void OnlineStore::saveEvent(const Fixture& f)
{
    if (db->query("UPDATE dhaka.events SET state=$3,home_points=$4,away_points=$5,round_no=$6,"
                  "home_pick=$7,away_pick=$8,winner=NULLIF($9,'')::uuid,finished=NULLIF($10,'')::int,"
                  "host_arrived=NULLIF($11::int,-1),guest_arrived=NULLIF($12::int,-1) "
                  "WHERE world=$1 AND event_id=$2 AND finished IS NULL RETURNING event_id",
                  {world, f.number, f.state, to_string(f.home), to_string(f.away), to_string(f.round),
                   to_string(f.active() ? f.a : 0), to_string(f.active() ? f.b : 0), f.winner,
                   f.active() ? "" : to_string(city.sim.clock), to_string(f.hostArrived),
                   to_string(f.guestArrived)}).empty())
        throw std::runtime_error("Event already closed");
}

void OnlineStore::serveCrowd()
{
    // Persist the minute before asking the stall. If the process exits after
    // the sale but before this acknowledgement, the stall deduplicates it.
    for (auto& row : db->query("SELECT event_id,crowd_minute FROM dhaka.events WHERE world=$1 "
                               "AND crowd_minute IS NOT NULL AND NOT served ORDER BY crowd_minute", {world}))
    {
        crowdSale(std::stoi(row[1]));
        db->query("UPDATE dhaka.events SET served=true WHERE world=$1 AND event_id=$2", {world, row[0]});
    }
}

void OnlineStore::advanceEvents()
{
    const int now = city.sim.clock;
    serveCrowd();
    for (auto& f : fixtures("finished IS NULL", {world}))
    {
        if (!canContact(f.host, f.guest))
            f.state = "withdrawn";
        else if (now >= f.end)
            f.state = f.state == "live" ? "timeout" : "expired";
        else if (f.state == "live")
        {
            const bool a = atEvent(f.host, f), b = atEvent(f.guest, f);
            if (a && b)
                continue;
            f.depart(!a, !b);
        }
        else if (f.state == "planned" && now >= f.start)
        {
            const bool a = atEvent(f.host, f), b = atEvent(f.guest, f);
            if (a && b)
                f.state = f.kind == "cup" ? "live" : "met";
            else if ((!a || f.hostArrived >= 0) && (!b || f.guestArrived >= 0))
                continue;
            if (a && f.hostArrived < 0)
                f.hostArrived = now;
            if (b && f.guestArrived < 0)
                f.guestArrived = now;
        }
        else
            continue;
        saveEvent(f);
    }
}

void OnlineStore::leaveEvents(const string& id)
{
    for (auto& f : fixtures("state='live' AND $2 IN (host,guest)", {world, id}))
    {
        f.depart(id == f.host, id == f.guest);
        saveEvent(f);
    }
}

vector<string> OnlineStore::events(const string& id, const string& command)
{
    std::istringstream input(command);
    string action, extra;
    input >> action;
    const int now = city.sim.clock;
    if (action.empty() || action == "help")
        return {"Meet within 50 m of Road 5 tong. Use play list for invites and matches.",
                "play cricket 2   /   invite nearby session 2. Also carrom or badminton.",
                "play calendar   /   plan with play dinner 2, play festival 2 or play cup 2",
                "play dinner 2 rampura   /   use Rampura kitchen. Friends can use c-numbers.",
                "play accept 8   /   accept event #8. play leave 8 cancels or forfeits.",
                "play watch 8   /   refresh score, time and venue. Spectators walk freely.",
                "play shot 8 1 3   /   event 8, round 1, lane 3. Both choose in secret.",
                "Host attacks odd rounds. Match the lane to defend. Lanes 1 left 2 mid 3 right.",
                "Cricket gives 4 on either side or 2 mid. Carrom gives 1 per pot. Six turns.",
                "Badminton ends at 3 points. Score on a return or unblocked shot.",
                "Safety   /   social mute 2, social block 2, social report 2 reason"};
    if (action == "calendar")
    {
        vector<string> lines{"Now " + eventTime(now) + " / plan with play <kind> <session>"};
        for (string kind : {"cup", "festival", "dinner"})
        {
            auto slot = nextSlot(kind, now);
            lines.push_back(kind == "dinner" ? "dinner / Road 5 tong or play dinner 2 rampura" :
                                              kind + " / " + slot.title + " / " + slot.venue);
            lines.push_back(eventTime(slot.start) + " to " + eventTime(slot.end));
        }
        return lines;
    }
    advanceEvents();
    if (action == "list")
    {
        vector<string> lines{"Your events and live games / play watch <event> for details"};
        string before;
        if ((input >> before) && (!phoneNumber(before) || (input >> extra)))
            return {"Use play list or play list <event> for older entries"};
        auto page = fixtures("($2 IN (host,guest) OR state='live') AND event_id<$3 "
                             "ORDER BY event_id DESC LIMIT 12", {world, id, before.empty() ? "9223372036854775807" : before});
        for (const auto& f : page)
            if ((f.host == id || canContact(id, f.host)) && (f.guest == id || canContact(id, f.guest)))
                lines.push_back(f.member(id) ? f.label() : "#" + f.number + " live " + f.kind + " / " + f.venue);
        if (page.size() == 12)
            lines.push_back("Older entries   /   play list " + page.back().number);
        return lines;
    }
    string key, venue;
    int round = 0, lane = 0;
    input >> key;
    if (action == "dinner")
        input >> venue;
    if ((!venue.empty() && venue != "rampura") ||
        (action == "shot" && (!(input >> round >> lane) || lane < 1 || lane > 3)) || (input >> extra))
        return {"Check the event, session or shot. Type play for help."};
    if (action == "cricket" || action == "carrom" || action == "badminton" ||
        action == "cup" || action == "festival" || action == "dinner")
    {
        const auto peer = contact(id, key);
        if (!canContact(id, peer))
            return {"Cannot invite this player"};
        if (key.starts_with('c') && db->query(
            "SELECT 1 FROM dhaka.contacts a JOIN dhaka.contacts b ON (a.world,a.owner,a.peer)=(b.world,b.peer,b.owner) "
            "WHERE a.world=$1 AND a.owner=$2 AND a.peer=$3 AND a.wanted AND b.wanted", {world, id, peer}).empty())
            return {"Add each other first or invite a nearby player"};
        auto slot = nextSlot(action, now);
        if (venue == "rampura")
            slot.venue = "Rampura kitchen";
        auto result = db->query("INSERT INTO dhaka.events(world,host,guest,kind,venue,starts,ends) "
                                "VALUES ($1,$2,$3,$4,$5,$6,$7) ON CONFLICT DO NOTHING RETURNING event_id",
                                {world, id, peer, action, slot.venue, to_string(slot.start), to_string(slot.end)});
        if (result.empty())
            return {"Already invited or playing. Check play list."};
        key = result[0][0];
        action = "watch";
    }
    if (!phoneNumber(key))
        return {"Check the event number. Type play for help."};
    auto rows = fixtures("event_id=$2", {world, key});
    if (rows.empty())
        return {"Event unavailable"};
    auto& f = rows[0];
    const bool participant = f.member(id);
    if (!participant)
    {
        const bool visible = f.state == "live" || ((f.state == "score" || f.state == "forfeit") && now < f.end);
        if (action != "watch" || !visible || !atEvent(id, f) ||
            !canContact(id, f.host) || !canContact(id, f.guest))
            return {"Only participants or nearby spectators"};
        if (f.state == "live" && f.casual() &&
            !db->query("UPDATE dhaka.events SET crowd_minute=$3 WHERE world=$1 AND event_id=$2 "
                       "AND crowd_minute IS NULL RETURNING event_id", {world, key, to_string(now)}).empty())
            serveCrowd();
    }
    if (action == "accept")
    {
        if (f.guest != id || f.state != "invited" || !canContact(id, f.host))
            return {"No open invitation"};
        if (f.casual() && (!atEvent(id, f) || !atEvent(f.host, f)))
            return {"Both players must be outside near Road 5 tong"};
        if (!db->query("SELECT 1 FROM dhaka.events WHERE world=$1 AND state IN ('planned','live') "
                       "AND (host IN ($2,$3) OR guest IN ($2,$3)) AND starts<$4 AND ends>$5 LIMIT 1",
                       {world, f.host, f.guest, to_string(f.end), to_string(f.start)}).empty())
            return {"One player already has plans then"};
        f.state = f.casual() ? "live" : "planned";
        saveEvent(f);
        if (!f.casual())
        {
            advanceEvents();
            f = fixtures("event_id=$2", {world, key}).at(0);
        }
    }
    else if (action == "leave" && f.active())
    {
        if (f.state == "live")
            f.depart(id == f.host, id == f.guest);
        else
            f.state = "withdrawn";
        saveEvent(f);
    }
    else if (action == "shot")
    {
        if (f.state != "live" || f.round != round)
            return {"Round closed. Refresh with play watch " + key};
        int& pick = id == f.host ? f.a : f.b;
        if (pick)
            return {"Shot locked. Waiting for opponent."};
        pick = lane;
        if (f.a && f.b)
            f.resolve();
        saveEvent(f);
    }
    else if (action != "watch" && action != "leave")
        return {"Type play for help"};

    vector<string> lines{f.label(), f.venue + " / " + eventTime(f.start) + " to " + eventTime(f.end)};
    if (f.state == "live")
    {
        lines.push_back("Round " + to_string(f.round) + " / " + (f.round % 2 ? f.left : f.right) + " attacks");
        if (participant)
            lines.push_back((id == f.host ? f.a : f.b) ? "Shot locked. Waiting for opponent." :
                            "play shot " + key + " " + to_string(f.round) + " <lane 1-3>");
    }
    if (f.state == "invited" && id == f.guest)
        lines.push_back("play accept " + key + " or play leave " + key);
    if (f.state == "planned")
        lines.push_back("Both arrive on foot during the listed time. Check again with play watch " + key);
    if (f.kind == "dinner")
    {
        if (f.hostArrived >= 0)
            lines.push_back(f.left + " arrived " + eventTime(f.hostArrived));
        if (f.guestArrived >= 0)
            lines.push_back(f.right + " arrived " + eventTime(f.guestArrived));
        if (f.state == "met" && now < f.end)
            lines.push_back("Use day for prices. Within 7.5 m order with day dinner " + key + " <price>.");
    }
    if (!f.winner.empty())
        lines.push_back("Winner / " + (f.winner == f.host ? f.left : f.right));
    else if (f.state == "score")
        lines.push_back("Draw");
    return lines;
}
