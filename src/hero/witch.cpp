#include "../core/game.h"
namespace {
const bool initWitch = [] {
    kits[Witch] = {{{"魔法球 II", 2, 0},
                    {"厄运缠身 II", 2, 6},
                    {"黑暗神书 II", 2, 2},
                    {"心灵震爆 II", 2, 1},
                    {"改变现实 II", 2, 3},
                    {"致命魔法 II", 1, 4},
                    {"绝对混沌 II", 2, 5},
                    {"双重麻烦 II", 2, 7},
                    {"爆裂响指", 1},
                    {"咒语", 1},
                    {"魔法盾", 1},
                    {"扭转乾坤", 1},
                    {"骰其所好", 1},
                    {"掌控混沌", 1},
                    {"道高魔重", 0}},
                   {"魔法球", "心灵震爆", "黑暗神书", "改变现实", "致命魔法", "绝对混沌", "厄运缠身",
                    "双重麻烦", "汝命休矣"},
                   5};
    tokens["twist"] = {"扭曲现实", "下次进攻投掷开始时移除，换用一颗女巫骰。点数照常，只有女巫能使用其符号。",
                       Witch, 1, 24};
    tokens["prob"] = {"操控概率", "花费 1 枚，将自己的 2 或 4 增减 1 点，6 只能改为 5。", Witch, 2, 22};
    tokens["magic"] = {"终极魔法", "主要阶段选择场上英雄的正面状态或施加扭曲现实，每回合限一次。", Witch, 1,
                       8};
    tokens["blast"] = {"爆裂", "攻击时按持有的正负面状态数量加伤，单次最多 3，每回合最多两次。", Witch, 3,
                       12};
    return true;
}();
bool positive(string id) {
    return id=="bell" || id=="nog" || id=="blood" || id=="hypnosis" || id=="flight" || id=="synth" || id == "bond" || id == "advantage" || id == "honor" || id == "riposte" || id == "reload" || id == "well" || id == "smoke" || id == "ninjutsu" || id == "chi" || id == "purify" || id == "guard" || id == "parry" || id == "critical" || id == "accuracy" ||
           id == "shadow" || id == "sneak" || id == "fire" || id == "evade" || id == "agile" || id == "bolt" || id == "break" || id == "light" || id == "flare" || id == "prob" ||
           id == "magic" || id == "blast" || id == "foresight" || id == "again" || id == "trick" ||
           id == energy;
}
bool negative(string id) {
    return id=="coal" || id=="glare" || id=="nano" || id=="keg" || id=="truce" || id=="wither" || id == "bleed" || id == "constrict" || id == "dishonor" || id == "bounty" || id == "vines" || id == "delayedPoison" || id == "poison" || id == "burn" || id == "knockdown" || id == "blind" || id == "entangle" || id == "target" || id == "concussion" || id == "stun" || id == "twist" || id == "web" || id == "bomb1" || id == "bomb2" || id == "bands";
}
} // namespace
void Game::witchActions(int a) {
    if (a == roller && countStatus(a, "prob") && diceOpen()) {
        // 双重麻烦 II 花费相同的标记，但有独立的目标和次数。
        // 例如 4 → 5 两种来源都可以选，只有选择升级技能才会用掉它的机会。
        auto offerEdit = [&](int k, int n, bool defense) {
            string source = defense ? cardInfo(Witch, 26).name : tokens.at("prob").name;
            auto &opt = offerCost("prob", 1, source + " · 骰 " + to_string(k + 1) + " 改为 " + to_string(n), [=] {
                if (defense) flags[a]["witchDef"] = 1;
                p[a].lostStatus("prob", 1);
                edit(0, k, n, p[a].name + "  " + source);
                if (defense)
                    history.front().push_back({{"seat", a}, {"skill", "slot7"}, {"up", visibleUpgrades(a)},
                                               {"title", source}});
            });
            opt.diceMask = 1 << k;
            opt.targetFace = n;
            if (defense) {
                opt.previewSeat = a;
                opt.skill = "slot7";
            }
        };
        for (int k = 0; k < int(faces.size()); ++k) {
            int face = faces[k];
            if (face != 2 && face != 4 && face != 6) continue;
            offerEdit(k, face - 1, false);
            if (face < 6) offerEdit(k, face + 1, false);
        }
        if (!rollDone && phase == Defense && heroes[a] == Witch && up(a, 7) && !flags[a]["witchDef"])
            for (int k = 0; k < int(faces.size()); ++k)
                for (int n = 1; n <= 6; ++n)
                    if (n != faces[k]) offerEdit(k, n, true);
    }
    if (rollDone || active != a || !bursts.empty())
        return;
    if (countStatus(a, "magic") && (phase == Main || phase == After) && !flags[a]["magic"]) {
        auto pay = [=] {
            flags[a]["magic"] = 1;
            p[a].lostStatus("magic", 1);
        };
        offerCost("magic", 1, "终极魔法 · 施加扭曲现实", [=] {
            pay();
            add(1 - a, "twist");
        });
        auto choose = [=](string key, string name) {
            offerCost("magic", 1, "终极魔法 · 获得" + name, [=] {
                pay();
                int d = 1 - a;
                auto grant = [=] {
                    if (key == "trick")
                        trick(a, 1, heroes[a] == Loki ? a : d);
                    else
                        add(a, key);
                };
                if (pile[d].hand.empty()) {
                    grant();
                    return;
                }
                vector<Option> opts = {{"允许获得", grant}};
                for (int c : pile[d].hand) {
                    opts.push_back({"弃置 " + cardInfo(heroes[d], c).name, [=] {
                                        auto &b = pile[d];
                                        b.hand.erase(find(b.hand.begin(), b.hand.end(), c));
                                        b.discarded.push_back(c);
                                    }});
                    opts.back().showCard(c, "弃牌阻止");
                }
                ask(d, "阻止对方获得" + name + "？", opts);
            });
        };
        // 从本局两张英雄提示卡中选取，无需该英雄已持有此标记。
        for (auto &[id, t] : tokens)
            if ((heroes[0] == t.hero || heroes[1] == t.hero ||
                 (id=="evade" && (heroes[0]==Monk || heroes[1]==Monk)) ||
                 (id=="purify" && (heroes[0]==Seraph || heroes[1]==Seraph)) ||
                 (id=="guard" && (heroes[0]==Tactician || heroes[1]==Tactician))) && positive(id))
                choose(id, t.name);
        if (heroes[0] == Panther || heroes[1] == Panther)
            choose(energy, "动能");
    }
    const auto &hit = exchange.incoming[1 - a];
    if ((phase == Attack || phase == Defense || phase == Final) && countStatus(a, "blast") &&
        flags[a]["blast"] < 2 && hit.attack && hit.amount > 0 && hit.kind != Kind::Pure &&
        hit.kind != Kind::Collateral) {
        // 花费前先扣除本枚爆裂。女巫 FAQ 特别列举了进攻投掷结束前尚未移走的封印。
        int n = -1;
        for (auto &[key, num] : p[a].statuses)
            if (positive(key) || negative(key) || key == "seal")
                n += num;
        n = min(3, n);
        offerCost("blast", 1, "爆裂 · 攻击 +" + to_string(n), [=] {
            p[a].lostStatus("blast", 1);
            flags[a]["blast"]++;
            exchange.incoming[1 - a].modify(n, "爆裂");
        });
    }
}
void Game::witchMoves(vector<Strings> &out) {
    int a = active, t = 0, c = 0, m = 0, s = 0;
    for (int f : natural()) {
        t += f <= 3;
        c += f == 4;
        m += f == 5;
        s += f == 6;
    }
    auto mv = [&](int k, int v = 0, string title = "") {
        out.push_back({"slot" + to_string(k), to_string(v), title.empty() ? kits[Witch].names[k] : title});
    };
    if (t >= 3)
        mv(0, t);
    if (t && c && m && s)
        mv(1);
    if (m >= 2)
        mv(2);
    if (straight() == 5)
        mv(3, 5, "改变现实 · 大顺");
    if (straight() >= 4)
        mv(3, 4, "改变现实 · 小顺");
    if (t && s >= 3)
        mv(4);
    if (s >= 4)
        mv(5);
    if (t >= 2 && c >= 2)
        mv(6);
    if (s == 5)
        mv(8);
    if (up(a, 0) && t >= 2 && m)
        mv(0, 1, "终极法师");
    if (up(a, 4) && c >= 2 && m)
        mv(4, 1, "能量吸取");
    if (up(a, 5) && s >= 3)
        mv(5, 1, "混沌");
}
void Game::curseRoll(int a, int n, int bonus) {
    rollFor(a, n, [=](Cards v) {
        int plus = bonus, again = 0, low = 0, four = 0;
        for (int f : v) {
            low += f <= 3;
            four += f == 4;
            if (f == 5)
                add(1 - a, "twist");
            if (f == 6)
                again++;
        }
        if (!up(a, 6))
            again = min(1, again);
        plus += 2 * (up(a, 6) ? low : int(low > 0)) + again;
        add(a, "prob", up(a, 6) ? four : int(four > 0));
        if (again)
            curseRoll(a, again, plus);
        else
            startAttack(6 + plus);
    });
}
void Game::witchSkill() {
    int a = active, k = skill[4] - '0', u = up(a, k);
    if (sub == 1) {
        if (k == 4) {
            int n = min(3, p[1 - a].hp);
            p[1 - a].loseHP(n);
            p[a].healHP(n);
            if (!finished())
                stage(After, a);
        } else {
            add(a, "magic");
            if (k == 0)
                startAttack(2, Kind::Pure);
            else {
                add(a, "prob");
                add(a, "blast", 2);
                stage(After, a);
            }
        }
        return;
    }
    switch (k) {
    case 0:
        if (u)
            for (int f : faces)
                if (count(faces.begin(), faces.end(), f) >= 4) {
                    add(1 - a, "twist");
                    break;
                }
        startAttack(2 * sub - 2 + u);
        break;
    case 1:
        add(a, "blast", 1 + u);
        rollFor(a, 1, [=](Cards v) {
            if (v[0] % 2 == 0)
                add(a, "prob");
            startAttack(v[0] % 2 ? 8 + u : 5, Kind::Pure);
        });
        break;
    case 2:
        draw(a, 1);
        p[a].addCP(1 + u);
        add(a, "blast", 1 + u);
        add(a, "prob", 1 + u);
        stage(After, a);
        break;
    case 3:
        if (sub == 5)
            add(1 - a, "twist");
        else
            add(a, "prob");
        startAttack(2 * sub - 1 + u);
        break;
    case 4:
        add(a, "magic");
        startAttack(9 + u);
        break;
    case 5:
        add(a, "magic");
        add(1 - a, "twist");
        startAttack(6 + u, Kind::Undefendable);
        break;
    case 6:
        curseRoll(a, 2, 0);
        break;
    case 8:
        ultimate = true;
        add(a, "magic");
        add(a, "prob");
        add(1 - a, "twist");
        startAttack(12, Kind::Ultimate);
        break;
    }
}
void Game::witchDefense(int d) {
    int t = 0, c = 0, m = 0, s = 0;
    for (int f : faces) {
        t += f <= 3;
        c += f == 4;
        m += f == 5;
        s += f == 6;
    }
    if (t >= 2)
        add(d, "blast", 1 + (up(d, 7) && t >= 3));
    if (c >= 2)
        add(d, "prob");
    if (m >= 2)
        add(d, "magic");
    if (s >= 2)
        counter(d, 4);
}
void Game::witchCard(int a, int id, bool options, vector<Move> &out, Move m) {
    if (options) {
        if ((id == 27 || id == 28 || id == 33) && active == a && (phase == Main || phase == After))
            out.push_back({id, "打出"});
        if (id == 29 && phase == Final && active != a && exchange.incoming[a].attack &&
            exchange.incoming[a].preventable())
            out.push_back({id, "打出"});
        if (id >= 30 && id <= 32 && rollPhase() && diceOpen()) {
            if ((id == 30 && roller != a) || (id == 31 && roller == a) || countStatus(a, "prob") < id - 30)
                return;
            for (int i = 0; i < int(faces.size()); i++)
                for (int f = 1; f <= (id == 30 ? 3 : id == 31 ? 1 : 6); f++)
                    if (f != faces[i])
                        out.push_back({id, "骰 " + to_string(i + 1) + " 改为 " + to_string(f), i, f});
        }
        return;
    }
    if (id == 28)
        add(a, "magic");
    else if (id >= 30 && id <= 32) {
        p[a].lostStatus("prob", id - 30);
        edit(id, m.x, m.y);
    } else
        rollFor(a, id == 29 ? 5 : 1, cardInfo(heroes[a], id).name, [=](Cards d) {
            if (id == 27)
                add(a, "blast", 1 + d[0] % 2);
            if (id == 29) {
                int prevented = count_if(d.begin(), d.end(), [](int f){ return f <= 3; });
                exchange.incoming[a].block(prevented, cardInfo(heroes[a], id).name);
                if (count(d.begin(), d.end(), 6) >= 2)
                    add(1 - a, "twist");
            }
            if (id == 33) {
                if (d[0] == 6) {
                    add(a, "magic");
                    add(a, "prob");
                    add(a, "blast");
                } else
                    draw(a, 1);
            }
        });
}
