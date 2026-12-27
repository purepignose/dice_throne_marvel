// Rank only visible combinations. No access to either deck, hidden dice or the other hand.
static int abilityScore(int h, const string &key, int sub) {
    if (key == "slot8" || key == "wakanda_forever") return 15;
    if (key == "claw_strike") return 3 + sub;
    if (key == "meteor_strike") return 4 + 2 * sub;
    if (key == "heart_shaped_herb" || key == "reflex") return 3;
    if (key == "slot0" && h != Doctor)
        return h == Witch ? 2 * sub - 2 : sub + 2;
    if ((h == Witch || h == Loki || h == Doctor) && key == "slot2") return 3;
    if ((h == Witch || h == Doctor) && key == "slot3") return sub == 5 ? 9 : 7;
    if (key == "slot4" || key == "slot5") return 9;
    return 7;
}

static int choosePlay(const json &j, int hero, bool discardHammer = false) {
    const int active = j["active"], attacker = j["heroes"][active];
    const bool offense = !j["effectRolling"] && (j["phase"] == Roll || j["phase"] == Declare);
    static Game probe;
    int original = -1;
    auto evaluate = [&](int index, int face) {
        if (original < 0) {
            probe.active = 0;
            probe.heroes[0] = attacker;
            probe.foreignDie = j["foreign"];
            auto &player = j["players"][active];
            probe.pile[0].upgrades = player["up"].get<set<int>>();
            probe.seals[0] = player["seals"].get<map<string, string>>();
        }
        probe.faces = j["dice"].get<Cards>();
        if (index >= 0) probe.faces.at(index) = face;
        int score = 0;
        for (auto &key : probe.matches())
            score = max(score, abilityScore(attacker, key[0], stoi(key[1])));
        return score;
    };
    auto &m = j["moves"];
    const int me = j["me"];
    const string question = j["question"];
    const bool myDice = j["roller"] == me;
    int best = -1, score = -1;
    for (int i = 0; i < int(m.size()); i++) {
        int g = m[i][0], v = 0;
        string s = str(m[i][1]);
        if (g == -5 || g == -7)
            v = 100;
        if (g == -7 && s.find("随机翻") != string::npos)
            v = 110;
        if (g == -6 && s.find("即视感") == string::npos)
            v = 92;
        if (g == -1)
            v = 60;
        if (g == 0)
            v = 50;
        if (g > 0 && m[i][2] != -1)
            v = editsDie(hero, g) ? 95 : g >= 19 ? 89 : 80;
        if (g == -3 || g == -4)
            v = 90;
        if (g > 0 && m[i][2] == -1 && j["phase"] == Discard)
            v = 85;
        // Score only information visible to this seat. Never heal or shield the opponent.
        if (g == -7 && question.find("诡计多端 · 为") == 0) {
            string other = j["players"][1 - me]["name"];
            bool enemy = question.find(other) != string::npos;
            if (s.find(enemy ? "受到" : "治疗") == 0)
                v = 111;
        }
        if (g == -7 && question.find("宇宙光束") == 0 && s.find('+') != string::npos)
            v += stoi(s.substr(s.find('+') + 1));
        if (g == -7 && question.find("连锁闪电") == 0 && s.find('=') != string::npos)
            v += stoi(s.substr(s.find('=') + 1));
        if (g == 10 && m[i][2] != me && m[i][2] != -1)
            v = 0;
        if (g == -6 && s.find("爆裂 · 攻击 +0") == 0)
            v = 0;
        if (!discardHammer && hero == Thor && g == -6 && s.find(" · 弃 ") != string::npos)
            v = 0; // keep cards for their printed effects
        if (g == -2) {
            int power = abilityScore(hero, str(m[i][4]), m[i][5]);
            v = power >= 15 ? 125 : power <= 3 ? 56 : 65 + power;
        }
        bool probability = g == -6 && s.find("操控概率 · 骰 ") == 0;
        if (probability || (g > 0 && editsDie(hero, g) && m[i][2] != -1 && j["extra"] == 0)) {
            v = 0;
            if (offense) {
                if (original < 0) original = evaluate(-1, 0);
                int index = probability ? stoi(s.substr(s.find("骰 ") + string("骰 ").size())) - 1
                                        : m[i][2].get<int>();
                int value = probability ? s.back() - '0' : m[i][3].get<int>();
                int delta = 0;
                for (int f = 1; f <= 6; ++f)
                    delta += evaluate(index, value ? value : f) - original;
                if (!myDice) delta = -delta;
                if (delta > 0) v = 94 + delta / 6;
            }
        }
        // Some cards enumerate seat 0 first. Break target ties relative to the acting player.
        bool target = g == 1 || g == 2 || g == 4 || g == 7 || g == 10 || (hero == Loki && g == 31);
        int prefer = g == 10 ? j["me"].get<int>() : 1 - j["me"].get<int>();
        if (v > score || (target && v == score && best >= 0 && m[best][0] == g &&
                          m[i][2] == prefer && m[best][2] != prefer)) {
            best = i;
            score = v;
        }
    }
    return best;
}
