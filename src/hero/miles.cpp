#include "../core/game.h"
namespace {
const bool initMiles = [] {
    kits[Miles] = {
        {{"重拳 II", 2, 0},
         {"连连连连击 II", 2, 2},
         {"诱捕 II", 2, 3},
         {"毒液重拳 II", 2, 5},
         {"我爱奶昔", 1},
         {"钱包到账", 0},
         {"蛛网发射器", 1},
         {"赞爆", 1},
         {"飞荡脱身", 1},
         {"奇袭", 0},
         {"隐形重拳", 1},
         {"想的美", 0},
         {"啊呀", 1},
         {"放射性血液", 3},
         {"头皮发麻", 0}},
        {"重拳", "蜘蛛反射", "连连连连击", "诱捕", "反击", "毒液重拳", "墙上爬行", "蜘蛛感应", "毒液冲击波"},
        3};
    tokens["web"] = {"落网", "受到独立 2 点伤害，下次普通攻击变为不可防御，然后移除。", Miles, 1, 29};
    tokens["stealth"] = {"隐形", "面对不可防御攻击可消耗以发动防御。", Miles, 1, 18, false};
    tokens["combo"] = {"连击", "本次攻击结算后，对同一对手再进行一次进攻投掷，每回合限一次。", Miles, 1, 7,
                       false};
    return true;
}();
} // namespace
void Game::web(int a) {
    if (!countStatus(1 - a, "web")) {
        add(1 - a, "web");
        independent(1 - a, 2);
    }
}
void Game::milesActions(int a) {
    if (!bursts.empty())
        return;
    if (phase == Final && a == active && countStatus(a, "combo") && !flags[a]["comboUsed"] &&
        exchange.incoming[1 - a].attack) {
        offerCost("combo", 1, "连击 · 追加进攻投掷", [=] {
            p[a].lostStatus("combo", 1);
            flags[a]["comboUsed"] = flags[a]["comboNow"] = 1;
        });
    }
    if (phase == Defense && roller == a && heroes[a] == Miles && defenseMode && countStatus(a, "stealth") &&
        !faces.empty() && !flags[a]["extraSense"])
        offerCost("stealth", 1, "隐形 · 额外投掷一次", [=] {
            p[a].lostStatus("stealth", 1);
            defRolls++;
            flags[a]["extraSense"] = 1;
        });
}
void Game::milesMoves(vector<Strings> &out) {
    int a = active, h = 0, w = 0, s = 0;
    for (int f : natural()) {
        h += f <= 3;
        w += f == 4 || f == 5;
        s += f == 6;
    }
    auto mv = [&](int k, int v = 0, string name = "") {
        out.push_back({"slot" + to_string(k), to_string(v), name.empty() ? kits[Miles].names[k] : name});
    };
    if (h >= 3)
        mv(0, h);
    if (h && w >= 2 && s)
        mv(1);
    if (h >= 2 && s >= 2)
        mv(2);
    int run = straight();
    if (run == 5)
        mv(3, 5, "诱捕 · 大顺");
    if (run >= 4)
        mv(3, 4, "诱捕 · 小顺");
    if (s >= 4)
        mv(5);
    if (h >= 2 && w >= 3)
        mv(6);
    if (s == 5)
        mv(8);
    if (up(a, 2) && w >= 2 && s)
        mv(2, 1, "蛛网射击");
    if (up(a, 5) && s >= 3)
        mv(5, 1, "连击大师");
}
void Game::milesSkill() {
    int a = active, k = skill[4] - '0', u = up(a, k);
    switch (k) {
    case 0:
        if (u)
            for (int f : faces)
                if (count(faces.begin(), faces.end(), f) >= 4) {
                    add(a, "combo");
                    break;
                }
        startAttack(sub + 1 + u);
        break;
    case 1:
        rollFor(a, 2, [=](Cards v) {
            int n = v[0] + v[1];
            if (n <= 5)
                add(a, "combo");
            startAttack(n);
        });
        break;
    case 2:
        if (sub) {
            add(a, "stealth");
            stage(After, a);
            web(a);
        } else {
            add(a, "combo");
            startAttack(5 + u);
        }
        break;
    case 3:
        if (sub == 5)
            draw(a, 1);
        startAttack((sub == 5 ? 8 : 5) + u);
        web(a);
        break;
    case 5:
        if (sub) {
            add(a, "combo");
            startAttack(2, Kind::Undefendable);
        } else {
            add(a, "stealth");
            startAttack(7 + u, Kind::Undefendable);
        }
        break;
    case 6:
        add(a, "stealth");
        startAttack(7);
        break;
    case 8:
        ultimate = true;
        add(a, "stealth");
        web(a);
        startAttack(13, Kind::Ultimate);
        break;
    }
}
void Game::milesDefense(int d) {
    int hit = 0;
    bool evade = false;
    for (int f : faces) {
        hit += f <= 3;
        evade |= flags[d]["webSense"] ? (f == 4 || f == 5) : f == 6;
    }
    if (!defenseMode)
        counter(d, hit);
    else if (evade) {
        auto &hit = exchange.incoming[d];
        int before = hit.total();
        hit.halve("蜘蛛感应");
        flags[d]["sense"] = hit.total() < before;
    }
}
void Game::milesCard(int a, int id, bool options, vector<Move> &out, Move) {
    auto &h = exchange.incoming[a];
    if (options) {
        bool main = a == active && (phase == Main || phase == After);
        if ((main && ((id >= 23 && id <= 26) || id == 33)) || id == 31 || id == 32 ||
            (id == 27 && a == roller && phase == Defense && defenseMode && !flags[a]["webSense"]) ||
            (id == 28 && a == active && (phase == Attack || phase == Final) && countStatus(a, "stealth") &&
             exchange.incoming[1 - a].kind != Kind::Pure) ||
            (id == 29 && phase == Final && h.attack && flags[a]["sense"]) ||
            (id == 30 && phase == Final && h.attack && h.preventable() && countStatus(a, "stealth")))
            out.push_back({id, "打出"});
        return;
    }
    if (id == 23)
        p[a].healHP(3);
    if (id == 24)
        p[a].addCP(2);
    if (id == 25)
        web(a);
    if (id == 26 || id == 33)
        rollFor(a, 1, cardInfo(heroes[a], id).name, [=](Cards v) {
            if (id == 33 && v[0] != 6) {
                draw(a, 1);
                return;
            }
            if (id == 33 || v[0] <= 3)
                add(a, "stealth");
            if (v[0] == 6)
                add(a, "combo");
            else if (v[0] > 3)
                web(a);
        });
    if (id == 27)
        flags[a]["webSense"] = 1;
    if (id == 28) {
        p[a].lostStatus("stealth", 1);
        exchange.incoming[1 - a].modify(3, cardInfo(heroes[a], id).name);
    }
    if (id == 29)
        exchange.incoming[1 - a] = {3, Kind::Undefendable, false};
    if (id == 30) {
        p[a].lostStatus("stealth", 1);
        h.block(3, cardInfo(heroes[a], id).name);
    }
    if (id == 31)
        add(a, "stealth");
    if (id == 32)
        add(a, "combo");
}
