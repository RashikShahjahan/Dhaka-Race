// The dedicated server owns the only writer for this world. Keep access
// checks in memory, including for each listener of every voice packet.
void OnlineStore::loadCommunity()
{
    for (const auto& row : db->query(
        "SELECT owner,peer FROM dhaka.contacts WHERE world=$1 AND (blocked OR muted)", {world}))
        quiet.emplace(row[0], row[1]);
    for (const auto& row : db->query("SELECT subject,action FROM dhaka.sanctions WHERE world=$1", {world}))
        (row[1] == "suspend" ? suspensions : silenced).insert(row[0]);
}

void OnlineStore::leaveCommunity(const string& id)
{
    listeners.erase(id);
    kicks.erase(id);
}

bool OnlineStore::suspended(const string& id) const { return suspensions.contains(id); }
bool OnlineStore::removed(const string& id) const { return kicks.contains(id) || suspended(id); }

bool OnlineStore::canContact(const string& id, const string& peer) const
{
    return !id.empty() && !peer.empty() && id != peer && !removed(id) && !removed(peer) &&
           !silenced.contains(id) && !silenced.contains(peer) &&
           !quiet.contains({id, peer}) && !quiet.contains({peer, id});
}

float OnlineStore::voiceGain(const string& speaker, const string& listener) const
{
    if (!listeners.contains(speaker) || !listeners.contains(listener) || !canContact(speaker, listener) ||
        room(speaker) != room(listener))
        return 0;
    const auto& a = player(speaker);
    const auto& b = player(listener);
    if (a.avatar.ride != b.avatar.ride)
        return 0;
    float metres = room(speaker) ? (a.avatar.home.pos.flat() - b.avatar.home.pos.flat()).length() :
                                   (a.origin() - b.origin()).length() / Units;
    return std::clamp(1.f - metres / 16.f, 0.f, 1.f);
}

namespace
{
// Only pass decimal identifiers to PostgreSQL after ruling out overflow.
bool phoneNumber(const string& s)
{
    int64_t value = 0;
    return !s.empty() && s.size() <= 19 && s.front() != '0' &&
           s.find_first_not_of("0123456789") == string::npos &&
           std::from_chars(s.data(), s.data() + s.size(), value).ec == std::errc{};
}
}

// A bare number is the current street session. A c-number is a private,
// durable handle, usable when the contact is offline or has a new session.
string OnlineStore::contact(const string& id, const string& target)
{
    if (target.starts_with('c') && phoneNumber(target.substr(1)))
    {
        auto rows = db->query("SELECT peer FROM dhaka.contacts WHERE world=$1 AND owner=$2 AND number=$3",
                              {world, id, target.substr(1)});
        return rows.empty() ? string{} : rows.front()[0];
    }
    if (phoneNumber(target))
        for (const auto& [peer, actor] : players)
            if (peer != id && target == to_string(actor->actorId) && room(peer) == room(id) &&
                (actor->origin() - player(id).origin()).length() <= 16)
                return peer;
    return {};
}

vector<string> OnlineStore::community(const string& id, const string& command)
{
    if (!players.contains(id) || removed(id))
        return {"Session unavailable"};
    if (command.size() > 128 ||
        std::any_of(command.begin(), command.end(), [](unsigned char c) { return c < 32 || c > 126; }))
        return {"Use one short line of plain text"};
    string action, target, body;
    std::istringstream input(command);
    input >> action >> target;
    std::getline(input >> std::ws, body);
    if (body.size() > 76)
        return {"Keep the message or reason to 76 characters"};
    vector<string> lines;
    if (action.empty() || action == "help")
        return {"Start each command with social. Use a nearby number or a contact like c8.",
                "near    friends    add 2    add c8 to accept    forget c8 to decline",
                "send c8 hello    invite c8 tea at five    inbox    sent",
                "accept 4 or decline 4 for invitation 4. Use inbox 4 for older mail.",
                "voice on    Hold Left Alt to speak nearby. Use voice off to leave.",
                "mute 2    unmute 2    block 2    unblock 2    report 2 reason",
                "flag 4 reason to report mail 4    status    appeal 3 reason    staff"};
    if (action == "near")
    {
        for (const auto& [peer, actor] : players)
            if (peer != id && room(peer) == room(id) && (actor->origin() - player(id).origin()).length() <= 16)
                lines.push_back(to_string(actor->actorId) + "   " + actor->household.profile.name);
        lines.push_back("social add 2    mute 2    block 2    report 2 reason");
        return lines;
    }
    if (action == "voice")
    {
        if (target == "off")
            listeners.erase(id);
        else if (target == "on" && !silenced.contains(id))
            listeners.insert(id);
        if (silenced.contains(id))
            return {"Voice muted by staff. Use social status."};
        return {listeners.contains(id) ? "Nearby voice on. Hold Left Alt to talk. Use social voice off to leave." :
                                        "Voice off. Use social voice on to join nearby voice for this session."};
    }
    bool book = action == "friends", inbox = action == "inbox";
    if (book || inbox || action == "sent")
    {
        if ((!target.empty() && !phoneNumber(target)) || !body.empty())
            return {"Use a number for older entries"};
        const auto before = target.empty() ? "9223372036854775807" : target;
        string cursor;
        if (book)
        {
            auto rows = db->query(
                "SELECT a.number,c.name,a.wanted,b.wanted,a.muted,a.blocked,a.peer FROM dhaka.contacts a "
                "JOIN dhaka.contacts b ON (a.world,a.owner,a.peer)=(b.world,b.peer,b.owner) "
                "JOIN dhaka.characters c ON c.character_id=a.peer "
                "WHERE a.world=$1 AND a.owner=$2 AND a.number<$3 AND (a.wanted OR b.wanted OR a.muted OR a.blocked) "
                "ORDER BY a.number DESC LIMIT 10", {world, id, before});
            for (const auto& row : rows)
            {
                string state = row[2] == "t" ? (row[3] == "t" ? "friend" : "requested") :
                               row[3] == "t" ? "add to accept" : "";
                if (row[4] == "t") state += " muted";
                if (row[5] == "t") state += " blocked";
                if (row[2] == "t" && row[3] == "t" && canContact(id, row[6]))
                    state += players.contains(row[6]) ? " online" : " offline";
                lines.push_back("c" + row[0] + "   " + row[1] + "   " + state);
            }
            if (rows.size() == 10)
                cursor = rows.back()[0];
        }
        else
        {
            // Claim only the page requested by this recipient. Reopening
            // the inbox after a dropped response returns the same letters.
            auto rows = db->query(
                inbox ?
                "WITH page AS (SELECT mail FROM dhaka.messages WHERE world=$1 AND recipient=$2 "
                "AND mail<$3 AND NOT cancelled ORDER BY mail DESC LIMIT 5), "
                "seen AS (UPDATE dhaka.messages SET opened=clock_timestamp() WHERE opened IS NULL "
                "AND mail IN (SELECT mail FROM page)) "
                "SELECT m.mail,a.number,c.name,m.invitation,m.body,coalesce(m.reply,'received') "
                "FROM dhaka.messages m JOIN page USING(mail) JOIN dhaka.contacts a "
                "ON (m.world,m.recipient,m.sender)=(a.world,a.owner,a.peer) "
                "JOIN dhaka.characters c ON c.character_id=a.peer ORDER BY m.mail DESC" :
                "SELECT m.mail,a.number,c.name,m.invitation,m.body,coalesce(m.reply,CASE WHEN m.cancelled "
                "THEN 'cancelled' WHEN m.opened IS NULL THEN 'queued' ELSE 'delivered' END) "
                "FROM dhaka.messages m JOIN dhaka.contacts a ON (m.world,m.sender,m.recipient)=(a.world,a.owner,a.peer) "
                "JOIN dhaka.characters c ON c.character_id=a.peer WHERE m.world=$1 AND m.sender=$2 AND mail<$3 "
                "ORDER BY mail DESC LIMIT 5", {world, id, before});
            for (const auto& row : rows)
            {
                lines.push_back(row[0] + (row[3] == "t" ? " invite  " : " mail  ") + "c" + row[1] +
                                " " + row[2] + "   " + row[5]);
                lines.push_back("  " + row[4]);
            }
            if (rows.size() == 5)
                cursor = rows.back()[0];
        }
        if (lines.empty())
            return {"No entries here"};
        if (!cursor.empty())
            lines.push_back("Older entries    social " + action + " " + cursor);
        return lines;
    }
    if (action == "accept" || action == "decline")
    {
        if (phoneNumber(target) && body.empty())
        {
            auto rows = db->query("SELECT sender FROM dhaka.messages WHERE world=$1 AND recipient=$2 "
                                  "AND mail=$3 AND invitation AND NOT cancelled AND reply IS NULL",
                                  {world, id, target});
            if (!rows.empty() && canContact(id, rows.front()[0]))
            {
                string reply = action == "accept" ? "accepted" : "declined";
                db->query("UPDATE dhaka.messages SET reply=$2,opened=coalesce(opened,clock_timestamp()) WHERE mail=$1",
                          {target, reply});
                return {"Invitation " + reply};
            }
        }
        return {"Invitation unavailable"};
    }

    bool letter = action == "invite" || action == "send", add = action == "add";
    bool controls = action == "mute" || action == "unmute" || action == "block" || action == "unblock";
    if (!letter && !add && !controls && action != "forget" && action != "report" && action != "flag")
        return moderation(id, action, target, body);
    string peer;
    if (action == "flag" && phoneNumber(target))
    {
        auto mail = db->query("SELECT sender FROM dhaka.messages WHERE world=$1 AND recipient=$2 AND mail=$3",
                              {world, id, target});
        if (!mail.empty())
            peer = mail.front()[0];
    }
    else if (action != "flag")
        peer = contact(id, target);
    if (peer.empty())
        return {"Use a number from social near, social friends or social inbox"};
    if (action == "report" || action == "flag")
    {
        if (body.empty()) return {"Include a reason for the report"};
        auto row = db->query("INSERT INTO dhaka.reports(world,reporter,subject,reason,mail) "
                             "VALUES($1,$2,$3,$4,nullif($5,'')::bigint) RETURNING report",
                             {world, id, peer, body, action == "flag" ? target : ""});
        return {"Report " + row[0][0] + " filed. You can also mute or block this contact."};
    }
    if ((letter || add) && !canContact(id, peer))
        return {"Contact unavailable"};
    if (letter)
    {
        if (body.empty()) return {"Include a message"};
        auto row = db->query("INSERT INTO dhaka.messages(world,sender,recipient,body,invitation) "
                             "SELECT $1,$2,$3,$4,$5 WHERE (SELECT count(*) FROM dhaka.contacts WHERE world=$1 "
                             "AND wanted AND ((owner=$2 AND peer=$3) OR (owner=$3 AND peer=$2)))=2 RETURNING mail",
                             {world, id, peer, body, action == "invite" ? "true" : "false"});
        if (row.empty()) return {"Both players must add each other first"};
        return {"Queued " + row[0][0] + ". Check social sent for delivery."};
    }
    if (!body.empty()) return {"Supply just one player"};
    db->query("BEGIN");
    db->query("INSERT INTO dhaka.contacts(world,owner,peer) VALUES ($1,$2,$3),($1,$3,$2) ON CONFLICT DO NOTHING",
              {world, id, peer});
    const bool clear = action == "forget" || action == "block";
    if (clear)
        db->query("UPDATE dhaka.contacts SET wanted=false WHERE world=$1 "
                  "AND ((owner=$2 AND peer=$3) OR (owner=$3 AND peer=$2))", {world, id, peer});
    if (clear || action == "mute")
        db->query("UPDATE dhaka.messages SET cancelled=true WHERE world=$1 AND NOT cancelled AND "
                  "(opened IS NULL OR (invitation AND reply IS NULL)) AND "
                  "((sender=$2 AND recipient=$3) OR (sender=$3 AND recipient=$2))", {world, id, peer});
    if (action == "mute" || action == "block")
        db->query("UPDATE dhaka.stalls SET invitee=NULL,expiry=NULL WHERE world=$1 AND "
                  "((owner=$2 AND invitee=$3) OR (owner=$3 AND invitee=$2))", {world, id, peer});
    auto flags = db->query(
        "UPDATE dhaka.contacts SET wanted=(wanted OR $4='add'),"
        "muted=CASE $4 WHEN 'mute' THEN true WHEN 'unmute' THEN false ELSE muted END,"
        "blocked=CASE $4 WHEN 'block' THEN true WHEN 'unblock' THEN false ELSE blocked END "
        "WHERE world=$1 AND owner=$2 AND peer=$3 RETURNING number,muted OR blocked", {world, id, peer, action});
    db->query("COMMIT");
    if (flags[0][1] == "t")
        quiet.emplace(id, peer);
    else
        quiet.erase({id, peer});
    if (!canContact(id, peer) && deals.contains(id) && deals.at(id).peer == peer)
        cancel(id);
    if (action == "mute" || action == "block")
        advanceEvents();
    if (add) return {"Added c" + flags[0][0] + ". See social friends for mutual status."};
    if (clear && !controls) return {"Contact removed"};
    return {"Updated c" + flags[0][0] + ". See social friends for mute and block status."};
}

vector<string> OnlineStore::moderation(const string& id, const string& action,
                                       const string& number, const string& reason)
{
    const bool valid = phoneNumber(number);
    vector<string> lines;
    if (action == "status")
    {
        lines.push_back(silenced.contains(id) ? "Your communications are muted" : "No active mute");
        for (const auto& row : db->query(
            "SELECT l.report,l.action,l.reason FROM dhaka.case_log l JOIN dhaka.reports r USING(world,report) "
            "WHERE r.world=$1 AND r.subject=$2 AND l.action NOT IN ('review','close') ORDER BY entry DESC LIMIT 5",
            {world, id}))
        {
            lines.push_back("Case " + row[0] + "   " + row[1]);
            lines.push_back("  " + row[2]);
        }
        lines.push_back("Use social appeal 3 reason for case 3");
        return lines;
    }
    if (action == "appeal")
    {
        if (!valid || reason.empty())
            return {"Use social appeal NUMBER REASON"};
        auto row = db->query(
            "WITH reopened AS (UPDATE dhaka.reports r SET closed=false WHERE world=$1 AND subject=$2 AND report=$3 "
            "AND EXISTS (SELECT FROM dhaka.case_log WHERE report=r.report AND action IN ('silence','remove','suspend')) "
            "RETURNING report) INSERT INTO dhaka.case_log(world,report,actor,action,reason) "
            "SELECT $1,report,$2,'appeal',$4 FROM reopened RETURNING report", {world, id, number, reason});
        return {row.empty() ? "Case unavailable" : "Appeal filed"};
    }

    // Never trust a role from a client. Revoking a grant takes effect on the
    // next command, including when a moderator is already reviewing a case.
    auto grant = db->query("SELECT role FROM dhaka.moderators WHERE world=$1 AND character_id=$2", {world, id});
    if (grant.empty()) return {"Unavailable. Use social for help."};
    const auto& role = grant[0][0];
    if (action == "staff")
        return {"Role   " + role + "    Prefix commands with social.",
                "cases    review 3    Review case 3 before acting. Include a reason.",
                "silence 3 reason    unsilence 3 reason    remove 3 reason    close 3 reason",
                "Admins can also suspend 3 reason or restore 3 reason."};
    if (action == "cases" && (number.empty() || valid))
    {
        auto queue = db->query(
            "SELECT r.report,c.name,coalesce((SELECT action FROM dhaka.case_log l WHERE l.report=r.report "
            "ORDER BY entry DESC LIMIT 1),'new') FROM dhaka.reports r JOIN dhaka.characters c "
            "ON c.character_id=r.subject WHERE r.world=$1 AND NOT closed AND r.report<$2 AND r.subject<>$3 "
            "AND r.reporter<>$3 ORDER BY r.report DESC LIMIT 10",
            {world, number.empty() ? "9223372036854775807" : number, id});
        for (const auto& row : queue)
            lines.push_back("Case " + row[0] + "   " + row[1] + "   " + row[2]);
        if (lines.empty()) lines.push_back("No open cases");
        if (queue.size() == 10) lines.push_back("Older cases    social cases " + queue.back()[0]);
        return lines;
    }
    if (!valid) return {"Use social staff for help"};
    auto report = db->query(
        "SELECT r.subject,c.name,r.reason,m.body,r.closed,EXISTS(SELECT FROM dhaka.moderators t "
        "WHERE t.world=$1 AND t.character_id=r.subject) FROM dhaka.reports r "
        "JOIN dhaka.characters c ON c.character_id=r.subject LEFT JOIN dhaka.messages m ON m.mail=r.mail "
        "WHERE r.world=$1 AND r.report=$2 AND r.reporter<>$3 AND r.subject<>$3", {world, number, id});
    if (report.empty()) return {"Case unavailable"};
    const auto& r = report[0];
    const string& subject = r[0];
    if (action == "review")
    {
        lines = {"Case " + number + "   " + r[1] + (r[4] == "t" ? "   closed" : "   open"), "  " + r[2]};
        if (!r[3].empty())
        {
            lines.push_back("Reported message");
            lines.push_back("  " + r[3]);
        }
        for (const auto& log : db->query(
            "SELECT c.name,l.action,l.reason FROM dhaka.case_log l JOIN dhaka.characters c "
            "ON c.character_id=l.actor WHERE l.world=$1 AND report=$2 AND action<>'review' "
            "ORDER BY entry DESC LIMIT 8", {world, number}))
        {
            lines.push_back(log[0] + "   " + log[1]);
            lines.push_back("  " + log[2]);
        }
        db->query("INSERT INTO dhaka.case_log(world,report,actor,action,reason) "
                  "VALUES($1,$2,$3,'review','Opened report for review')", {world, number, id});
        return lines;
    }

    bool admin = role == "admin";
    bool impose = action == "silence" || action == "suspend";
    bool lift = action == "unsilence" || action == "restore";
    if (role == "reviewer" || (!impose && !lift && action != "remove" && action != "close") ||
        (!admin && (action == "suspend" || action == "restore" || r[5] == "t")))
        return {"Permission denied"};
    if (reason.empty()) return {"Give a reason"};
    if (r[4] == "t" && !lift) return {"Case closed"};
    if (db->query("SELECT FROM dhaka.case_log WHERE world=$1 AND report=$2 AND actor=$3 AND action='review' "
                  "AND entry>coalesce((SELECT max(entry) FROM dhaka.case_log WHERE report=$2 AND action='appeal'),0) "
                  "LIMIT 1", {world, number, id}).empty())
        return {"Review the case first"};
    if (action == "remove" && (!players.contains(subject) || removed(subject)))
        return {"Player offline"};

    // Enforcement and its audit trail commit together. An unrelated case
    // cannot lift an existing sanction, even for the same subject.
    db->query("BEGIN");
    if (impose || lift)
    {
        string sanction = action == "silence" || action == "unsilence" ? "silence" : "suspend";
        auto changed = db->query(
            impose ? "INSERT INTO dhaka.sanctions(world,subject,report,action) VALUES($1,$2,$3,$4) "
                     "ON CONFLICT DO NOTHING RETURNING report" :
                     "DELETE FROM dhaka.sanctions WHERE world=$1 AND subject=$2 AND report=$3 AND action=$4 RETURNING report",
            {world, subject, number, sanction});
        if (changed.empty())
        {
            db->query("ROLLBACK");
            return {"No change. Check the original case."};
        }
        if (impose)
        {
            db->query("UPDATE dhaka.messages SET cancelled=true WHERE world=$1 AND sender=$2 AND NOT cancelled "
                      "AND (opened IS NULL OR (invitation AND reply IS NULL))", {world, subject});
            db->query("UPDATE dhaka.stalls SET invitee=NULL,expiry=NULL WHERE world=$1 AND $2 IN (owner,invitee)",
                      {world, subject});
        }
    }
    if (action == "close")
        db->query("UPDATE dhaka.reports SET closed=true WHERE world=$1 AND report=$2", {world, number});
    db->query("INSERT INTO dhaka.case_log(world,report,actor,action,reason) VALUES($1,$2,$3,$4,$5)",
              {world, number, id, action, reason});
    db->query("COMMIT");
    if (action == "silence") silenced.insert(subject);
    if (action == "unsilence") silenced.erase(subject);
    if (action == "suspend") suspensions.insert(subject);
    if (action == "restore") suspensions.erase(subject);
    if (action == "remove") kicks.insert(subject);
    if (impose || action == "remove")
    {
        cancel(subject);
        listeners.erase(subject);
        advanceEvents();
    }
    return {"Recorded " + action + " on case " + number};
}
