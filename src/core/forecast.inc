// Read only public counters and the acting player's legal option. Never run
// callbacks or advance the RNG to find out what a pending choice would do.
json Game::forecast(const Move &m) {
    int a = actor, h = heroes[a], id = m.group, x = m.x;
    json out = json::array();
    auto row = [&](int seat, string key, int from, int to) {
        out.push_back({seat, key, from, to});
    };
    auto status = [&](int seat, string key, int delta) {
        int old = countStatus(seat, key);
        auto &limits = p[seat].limits;
        int n = max(0, old + delta);
        if (limits.count(key)) n = min(n, limits.at(key));
        if (key == energy && delta > 0 && n >= limits.at(key)) {
            n = 0;
            int cp = p[seat].cp - (seat == a ? cardInfo(h, id).cp : 0);
            row(seat, "cp", cp, min(p[seat].cp_max, cp + 2));
        }
        row(seat, key, old, n);
        if ((key == "target" || key == "shadow") && bursts.empty() && seat != active &&
            phase >= Attack && phase <= Final && !ultimate) {
            auto hit = exchange.incoming[seat];
            hit.shadowed = shadowsProtect(seat);
            int current = hit.shadowed ? 0 : hit.total() + exchange.collateral[seat];
            if (key == "target") hit.syncTarget(n);
            else hit.shadowed = n > 0;
            int later = hit.shadowed ? 0 : hit.total() + exchange.collateral[seat];
            if (current != later) row(seat, "hit", current, later);
        }
        if (key == "bolt" && seat == active && bursts.empty()) {
            auto hit = exchange.incoming[1 - seat];
            int current = hit.total();
            hit.syncBolts(n);
            if (current != hit.total()) row(1 - seat, "hit", current, hit.total());
        }
    };
    auto reduce = [&](int seat, int points, bool half = false) {
        Hit hit = exchange.incoming[seat];
        if (!bursts.empty()) {
            hit = {burstDamage, Kind::Undefendable, false};
            hit.halves = burstHalves;
        }
        int start = hit.total();
        if (points < 0) hit.all = true;
        else hit.blocked += points;
        if (half) hit.halves++;
        row(seat, half ? "chance" : "hit", start, hit.total());
    };
    if (id == -3) {
        reduce(a, 3);
        status(a, suit, -1);
    }
    if (id == -6 || id == -7) {
        const auto &o = id == -6 ? actions.at(x) : pending.front().options.at(x);
        if (o.spend=="cp") row(a,"cp",p[a].cp,p[a].cp-o.quantity);
        else if (o.quantity) status(a, o.spend, -o.quantity);
        if (id==-6 && o.spend=="sapling")
            row(a,"cp",p[a].cp,min(p[a].cp_max,p[a].cp+(o.first.find("抽")!=string::npos?-1:1)));
        if (id==-6 && o.spend=="chi" && o.first.find("抵挡")!=string::npos) reduce(a,o.quantity);
        if (id==-6 && o.spend=="guard") {
            auto hit=exchange.incoming[a];
            if (!bursts.empty()) {
                hit={burstDamage,Kind::Undefendable,false};
                hit.halves=burstHalves;
            }
            int start=hit.total();
            hit.halves++;
            row(a,"hit",start,hit.total());
        }
        if (o.damage >= 0) {
            Hit hit{o.damage, Kind::Collateral, false};
            hit.halves = o.halves;
            int start = hit.total();
            hit.blocked = o.prevent;
            if (o.spend == "agile" || o.spend == "guard") hit.halves++;
            row(a, o.spend == "agile" ? "chance" : "hit", start, hit.total());
        }
        if (o.spend == "agile" && id == -6) reduce(a, 0, true);
        id = o.card;
    }
    if (id <= 0 || extraCard) return out;
    int cp = p[a].cp;
    int fee = this->fee(a, id);
    if (x == -1) {
        row(a, "cp", cp, min(cp + 1, p[a].cp_max));
        return out;
    }
    if (h == Captain && id == 27) fee += x;
    if (h == Loki && id == 28) fee += x;
    if (h == Pyromancer && id == 30) fee += x;
    int gain = id == 9 ? 2 : h == Panther && id == 27 ? 3 : 0;
    if (h == Thor && (id == 31 || id == 33)) gain++;
    if (h == ShadowThief && id == 30) gain = 2 + countStatus(a,"shadow");
    if (id == 3) {
        row(a, "cpRange", cp, min(p[a].cp_max, cp - fee + 1));
        out.back().push_back(min(p[a].cp_max, cp - fee + 3));
    } else if (fee || gain) row(a, "cp", cp, min(cp - fee + gain, p[a].cp_max));
    if (h==ShadowThief) {
        if (id==29) status(a,"shadow",1);
        if (id==32) status(1-a,"poison",1);
        if (id==33) status(a,"sneak",1);
    }
    if (h==Monk) {
        if (id==29 || id==30) status(a,"chi",id==29?5:2);
        if (id==31 || id==32) status(1-a,"knockdown",1);
        if (id==32) for (auto key:{"chi","purify","evade"}) status(a,key,1);
    }
    if (h==Treant && id==28) status(x,"well",1);
    if (h==Ninja && id==27) status(a,"ninjutsu",1);
    if (h==Ninja && id==30) status(1-a,"delayedPoison",1);
    if (h==Ninja && id==32 && m.group==-7) status(a,"smoke",1);
    if (m.group == -7 && id != 32) return out;
    if (id == 10 || (id == 31 && h == Panther)) reduce(x, 6);
    if (id == 31 && h == Panther) status(a, suit, -1);
    if (h == Panther && (id == 27 || id == 32)) {
        status(a, energy, -2);
        if (id == 32) status(a, suit, 1);
    }
    if (id == 1 || id == 4 || id == 7) {
        const auto key = statusTarget(m.y);
        status(x, key, -1);
        if (id == 1) status(1 - x, key, 1);
    }
    if (id == 2)
        for (auto &[key, n] : p[x].statuses)
            if (n && (key == suit || key == energy || (tokens.count(key) && tokens.at(key).removable)))
                status(x, key, -n);
    if (h == Loki && id == 28) status(a, "illusion", x ? 2 : 1);
    if (h == Doctor && id == 28) status(a, "foresight", 2);
    if (h == Witch && (id == 31 || id == 32)) status(a, "prob", 30 - id);
    if (h == Captain) {
        if (id == 27) status(a, "flare", x);
        if (id == 28) status(a, "beam", 1);
        if (id == 31) {
            status(a, "light", -x);
            reduce(a, 3 * x);
        }
        if (id == 32) status(a, "light", 1);
    }
    if (h==Paladin && (id==31 || id==32)) {
        status(x,"critical",1);
        if (id==32) for (auto key:{"guard","parry","accuracy"}) status(x,key,1);
    }
    if (h == Pyromancer && id == 30) status(a, "fire", 1 + x);
    if (h == MoonElf && id == 32 && m.group != -7) status(x, "evade", 1);
    if (h == Miles) {
        if (id == 28 || id == 30) status(a, "stealth", -1);
        if (id == 30) reduce(a, 3);
        if (id == 31 || id == 32) status(a, id == 31 ? "stealth" : "combo", 1);
    }
    if ((h == Thor || h == Widow) && id == 29) {
        if (h == Thor) status(a, "bolt", -2);
        reduce(a, -1);
    }
    if (h == Witch && id == 28) status(a, "magic", 1);
    if (h == Thor && id == 33) {
        status(a, "break", 1);
        status(a, "bolt", 1);
    }
    if (h == Thor && (id == 31 || id == 32)) status(a, "bolt", 2);
    if (h == Widow && id == 32) status(a, "agile", 2);
    return out;
}
