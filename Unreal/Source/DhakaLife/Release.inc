// Called only from the world's single writer. Refresh before every login so
// maintenance can stop admissions without waiting for the next status report.
void OnlineStore::refreshRelease()
{
    const auto release = db->query("SELECT mode,capacity,notice,support FROM dhaka.releases WHERE world=$1", {world});
    if (!release.empty())
    {
        mode = release[0][0];
        capacity = std::stoi(release[0][1]);
        notice = release[0][2];
        support = release[0][3];
    }
    if (players.empty())
        return;
    string ids = "{";
    for (const auto& [id, generation] : generations)
        ids += (ids.size() > 1 ? "," : "") + id;
    auto active = db->query("SELECT character_id,generation FROM dhaka.characters "
                            "WHERE world=$1 AND character_id=ANY($2::uuid[])", {world, ids + "}"});
    for (const auto& r : active)
        if (generations.at(r[0]) != r[1])
            invalidated.insert(r[0]);
}

bool OnlineStore::revoked(const string& id) const
{
    return invalidated.contains(id);
}

bool OnlineStore::admitted(const string& id)
{
    if (mode == "maintenance" || (capacity && int(players.size()) >= capacity))
        return false;
    if (mode == "invited" && db->query("SELECT 1 FROM dhaka.invitations WHERE world=$1 AND character_id=$2",
                                       {world, id}).empty())
        return false;
    invalidated.erase(id);
    return true;
}

vector<string> OnlineStore::services(const string& id, const string& command)
{
    if (!players.contains(id) || removed(id) || revoked(id) || command.size() > 192 ||
        std::any_of(command.begin(), command.end(), [](unsigned char c) { return c < 32 || c > 126; }))
        return {"Unavailable"};
    const auto pos = command.find(' ');
    const auto app = command.substr(0, pos);
    const auto args = pos == string::npos ? "" : command.substr(pos + 1);
    if (app == "day")
        return daily(id, args);
    if (app == "work")
        return business(id, args);
    if (app == "play")
        return events(id, args);
    if (app == "social")
    {
        auto lines = community(id, args);
        if (deals.contains(id) && !canContact(id, deals.at(id).peer))
            cancel(id);
        return lines;
    }
    const auto& actor = player(id);
    if (app == "nearby")
    {
        vector<string> lines{"Players nearby   /   Use their number in an invitation"};
        for (const auto& [other, peer] : players)
            if (id != other && room(id) == room(other) && (actor.origin() - peer->origin()).length() <= 16)
                lines.push_back(to_string(peer->actorId) + "   " + peer->household.profile.name);
        if (lines.size() == 1)
            lines.push_back("No other players in sight");
        return lines;
    }
    const int flat = homes(id).owned;
    vector<string> lines{world + "   /   " + mode + "   /   " + to_string(players.size()) +
                         (capacity ? " of " + to_string(capacity) : "") + " online"};
    if (!notice.empty())
        lines.push_back(notice);
    auto mail = db->query("SELECT count(*) FROM dhaka.messages WHERE world=$1 AND recipient=$2 "
                          "AND opened IS NULL AND NOT cancelled", {world, id});
    if (mail[0][0] != "0")
        lines.push_back("Unread mail   /   " + mail[0][0] + "   /   Type social inbox");
    lines.push_back(flat ? "Your Road 5 flat is " + Housing::door(flat) + ". Press B at the gate to enter." :
                    "Home in " + city.city.places[actor.household.profile.district].name + ". Press B at the Road 5 gate to lease a flat.");
    lines.push_back("Type a service name and press Enter for its options.");
    lines.push_back("day       Meals, groceries and life at home");
    lines.push_back("work      Run a tea stall or take a shift on Road 5");
    lines.push_back("social    Friends, messages, optional voice, mute, block and report");
    lines.push_back("play      Calendar, dinner, matches and scores");
    lines.push_back("nearby    Find player numbers in this room or on the street");
    lines.push_back("status    Refresh this page and any maintenance notice");
    lines.push_back("On the street use Z for fares and rides to Hatirjheel, I for receipts.");
    if (!support.empty())
        lines.push_back("Support   /   " + support);
    return lines;
}
