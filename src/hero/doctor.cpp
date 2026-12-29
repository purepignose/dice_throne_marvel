#include "../core/game.h"
namespace {
const bool initDoctor = [] {
    kits[Doctor] = {{{"法尔特之焰", 0},
                     {"罗格达之戒", 0},
                     {"瓦尔托尔之汽", 0},
                     {"博萨特之雷", 0},
                     {"瓦图姆之风", 0},
                     {"墨菲斯之雾", 0},
                     {"克拉坎之链", 0},
                     {"法瑞拉之牙", 0},
                     {"艾坎之形", 0},
                     {"洞悉未来", 0},
                     {"寒冰藤蔓", 1},
                     {"塞拉芬之盾", 1},
                     {"移星换斗", 0},
                     {"时间循环", 2},
                     {"霍戈斯之主", 0}},
                    {"预兆", "星际侵入", "宇宙感知", "秘术雷击", "束缚术", "瓦图姆魔杖", "维山帝之书",
                     "悬浮斗篷", "全知之眼"},
                    2};
    tokens["bands"] = {"深红系带", "持有者下次进攻投掷开始后不能出牌，仍可用能力和状态。该次投掷阶段结束时移除。", Doctor,
                       1, 13};
    tokens["foresight"] = {"预感", "收入时花费 1 或 3 预感抽取更多牌，将其中一张放在牌顶或牌底。", Doctor, 3,
                           21};
    tokens["again"] = {"即视感", "进攻能力激活前可结束当前进攻投掷，开始新的进攻投掷阶段。", Doctor, 1, 14};
    return true;
}();
} // namespace
void Game::doctorActions(int a) {
    if (active == a && (phase == Roll || phase == Declare) && countStatus(a, "again") && bursts.empty())
        offerCost("again", 1, "即视感 · 重新开始进攻投掷", [=] {
            p[a].lostStatus("again", 1);
            clearSeal(a);
            changed = false;
            announcedSkill.clear();
            sub = 0;
            enterRoll();
            // 重开会撤掉原骰池。保留其他瞬时行动，等优先响应完成后按新局面复核。
            if (inReply()) {
                auto &r = replies.back();
                if (editsDie(heroes[r.owner], r.intent.group)) {
                    note(r.name + " · 进攻已重开，原改骰取消，保留手牌");
                    replies.pop_back();
                } else {
                    r.phase = phase;
                    r.savedPasses = 0;
                }
            }
        });
}
void Game::doctorMoves(vector<Strings> &out) {
    int r = 0, b = 0, c = 0, s = 0;
    for (int f : natural()) {
        r += f <= 2;
        b += f == 3 || f == 4;
        c += f == 5;
        s += f == 6;
    }
    auto mv = [&](int k, int sub = 0, string title = "") {
        out.push_back({"slot" + to_string(k), to_string(sub), title.empty() ? kits[Doctor].names[k] : title});
    };
    if (b >= 2 && s >= 2)
        mv(0);
    if (r && b && c && s)
        mv(1);
    if (b >= 4)
        mv(2);
    if (straight() == 5)
        mv(3, 5, "秘术雷击 · 大顺");
    if (straight() >= 4)
        mv(3, 4, "秘术雷击 · 小顺");
    if (r >= 2 && c >= 2)
        mv(4);
    if (s >= 4)
        mv(5);
    if (s == 5)
        mv(8);
}
void Game::doctorSkill() {
    int a = active, k = skill[4] - '0';
    switch (k) {
    case 0:
        add(a, "again");
        startAttack(8);
        break;
    case 1:
        rollFor(a, 2, [=](Cards v) {
            bool r = false, b = false, c = false, s = false;
            for (int f : v) {
                r |= f <= 2;
                b |= f == 3 || f == 4;
                c |= f == 5;
                s |= f == 6;
            }
            if (b)
                add(a, "foresight");
            if (c)
                add(1 - a, "bands");
            startAttack(6 + 3 * r);
            if (s)
                chooseSpell(a, 0, 1, {}, [] {}, false);
        });
        break;
    case 2:
        draw(a, 1);
        add(a, "again");
        add(a, "foresight", 2);
        stage(After, a);
        chooseSpell(a, 2, 1, {}, [] {}, false);
        break;
    case 3:
        startAttack(sub == 5 ? 9 : 6);
        chooseSpell(a, 0, 1, {}, [] {}, false);
        break;
    case 4:
        add(1 - a, "bands");
        startAttack(9);
        break;
    case 5:
        add(1 - a, "bands");
        startAttack(5, Kind::Undefendable);
        chooseSpell(a, 2, 1, {}, [=] { chooseSpell(a, 0, 2, {}, [] {}); }, false);
        break;
    case 8: {
        ultimate = true;
        auto &d = pile[a].deck;
        Cards top;
        while (top.size() < 5 && !d.empty()) {
            top.push_back(d.back());
            d.pop_back();
        }
        eye(a, top, 2);
        break;
    }
    }
}
void Game::doctorDefense(int d) {
    bool r = false, b = false, c = false, s = false;
    for (int f : faces) {
        r |= f <= 2;
        b |= f == 3 || f == 4;
        c |= f == 5;
        s |= f == 6;
    }
    if (b)
        add(d, "foresight");
    if (c)
        exchange.incoming[d].block(2, "防御骰");
    counter(d, r + 3 * s);
}
void Game::doctorCard(int a, int id, bool options, vector<Move> &out, Move) {
    bool main = a == active && (phase == Main || phase == After);
    if (options) {
        if (id <= 27) {
            if (main && !flags[a]["prepared"])
                out.push_back({id, "准备到维山帝之书"});
        } else if ((main && (id == 28 || id == 33)) || id == 32 ||
                   ((id == 29 || (id == 31 && !book[a].empty())) && active == a &&
                    (phase == Attack || phase == Final)) ||
                   (id == 30 && phase == Final && active != a && exchange.incoming[a].attack &&
                    exchange.incoming[a].preventable()))
            out.push_back({id, "打出"});
        return;
    }
    if (id <= 27) {
        flags[a]["prepared"] = 1;
        prepare(a, id, [] {});
        return;
    }
    if (id == 28)
        add(a, "foresight", 2);
    if (id == 31)
        chooseSpell(a, 0, 1, {}, [] {}, false);
    if (id == 32)
        targetHero(a, "时间循环 · 选择获得即视感的英雄", [=](int i) { add(i, "again"); });
    if (id == 33)
        rollFor(a, 1, cardInfo(heroes[a], id).name, [=](Cards v) {
            if (v[0] == 6) {
                add(a, "again");
                add(a, "foresight", 2);
            } else
                draw(a, 1);
        });
    if (id == 29 || id == 30)
        rollFor(a, 2, cardInfo(heroes[a], id).name, [=](Cards v) {
            bool r = false, b = false, c = false, s = false;
            for (int f : v) {
                r |= f <= 2;
                b |= f == 3 || f == 4;
                c |= f == 5;
                s |= f == 6;
            }
            if (id == 29) {
                exchange.incoming[1 - a].modify(r + 2 * c, cardInfo(heroes[a], id).name);
                auto finish = [=] {
                    if (s)
                        add(1 - a, "bands");
                };
                if (b)
                    chooseSpell(a, 0, 1, {}, finish, false);
                else
                    finish();
            } else {
                exchange.incoming[a].block(r + 2 * b + 3 * c, cardInfo(heroes[a], id).name);
                if (s)
                    add(a, "foresight");
            }
        });
}
