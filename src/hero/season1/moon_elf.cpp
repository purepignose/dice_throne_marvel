#include "../../core/game.h"

namespace {
const bool initMoonElf = [] {
    kits[MoonElf] = {
        {upgrade("长弓", 2, 0, 21), upgrade("长弓", 3, 0, 28, 3),
         upgrade("爆炸射击", 2, 1, 23), upgrade("爆炸射击", 3, 1, 27, 3),
         upgrade("赐死射击", 2, 2, 26), upgrade("缠绕射击", 2, 3, 31),
         upgrade("致盲射击", 2, 4, 29), upgrade("星蚀", 2, 5, 25),
         upgrade("隐蔽射击", 2, 6, 30), upgrade("打不到我", 3, 7, 19),
         actionCard("月光魔法", 4, 22, MainAction, "获得闪避，对对手施加致盲、缠绕和锁定。"),
         actionCard("看箭", 0, 18, AttackBoost, "投一骰，箭矢加 2 点伤害，绝尘施加缠绕，皎月施加致盲。"),
         actionCard("万箭齐发", 1, 20, AttackBoost, "投掷五骰，每个箭矢加 1 点伤害，并施加缠绕。"),
         actionCard("闪躲", 1, 24, InstantAction, "选择一名玩家获得一个闪避。"),
         actionCard("月影袭人", 0, 32, MainAction, "投出皎月则施加致盲、缠绕和锁定，否则抽一张牌。")},
        {"长弓", "爆炸射击", "赐死射击", "缠绕射击", "致盲射击", "星蚀", "隐蔽射击", "打不到我", "月盈则食"},
        5, {6,4,8,12,17,14,15,16,13,1,33,7,11,3,2,5,10,9}, "target"};
    tokens["blind"] = {"致盲", "下次进攻投掷结束时移除并投一骰。1–2 则本次能力完全失效，终极能力除外。", MoonElf, 1, 91};
    tokens["entangle"] = {"缠绕", "下次进攻投掷少一次投掷机会，该阶段结束时移除。", MoonElf, 1, 92};
    tokens["evade"] = {"闪避", "花费一枚投一骰，1–2 避免本次全部伤害。可连续尝试，无法避免终极伤害。", MoonElf, 3, 93};
    tokens["target"] = {"锁定", "持续生效。受到的攻击伤害增加 2 点。真实伤害、反击及独立伤害除外。", MoonElf, 1, 94};
    return true;
}();
} // namespace

void Game::moonElfMoves(vector<Strings> &out) {
    FaceCounts f(natural());
    int arrow = f(1, 3), foot = f(4, 5), moon = f[6];
    SkillList mv{MoonElf, out};
    if (arrow >= 3) mv(0, arrow);
    if (arrow && moon >= 3) mv(1);
    if (arrow >= 3 && moon >= 2) mv(2);
    if (up(active, 2) && arrow >= 2 && moon) mv(2, 1, "专注");
    if (straight() >= 4) mv(3);
    if (straight() == 5) mv(4);
    if (up(active, 4) && arrow && foot >= 2 && moon) mv(4, 1, "月之祝福");
    if (moon >= 4) mv(5);
    if (up(active, 5) && moon >= 3) mv(5, 1, "暗月");
    if (arrow >= 2 && foot >= 3) mv(6);
    if (up(active, 6) && foot >= 3) mv(6, 1, "销声匿迹");
    if (moon == 5) mv(8);
}
void Game::moonCurse(int d) {
    add(d, "blind");
    add(d, "entangle");
    add(d, "target");
}
void Game::moonElfSkill() {
    int a = active, d = 1 - a, k = skill[4] - '0', level = tier(a, k);
    bool better = level > 1;
    switch (k) {
    case 0: {
        const int hits[][3] = {{4,5,7}, {4,6,8}, {5,7,9}};
        if (better && FaceCounts(faces).same >= 6 - level) add(d, "entangle");
        startAttack(hits[level-1][sub-3]);
        break;
    }
    case 1:
        rollFor(a, 5, [=](Cards v) {
            FaceCounts dice(v);
            p[d].cp = max(0, p[d].cp - dice[6]);
            add(d, "blind");
            if (level == 3) add(d, "entangle");
            startAttack(3 + dice(1,3) + (1 + better) * dice(4,5));
        });
        break;
    case 2:
        add(d, "target");
        if (sub) {
            add(d, "entangle");
            stage(After, a);
        } else startAttack(better ? 6 : 4);
        break;
    case 3:
        add(d, "entangle");
        startAttack(better ? 9 : 7);
        break;
    case 4:
        if (sub) {
            add(a, "evade", 3);
            add(d, "entangle");
            stage(After, a);
        } else {
            add(d, "blind");
            add(a, "evade");
            startAttack(better ? 10 : 8);
        }
        break;
    case 5:
        if (sub) add(a, "evade");
        moonCurse(d);
        if (sub) stage(After, a);
        else startAttack(better ? 9 : 7);
        break;
    case 6:
        if (sub) {
            targetHero(a, "销声匿迹 · 选择获得闪避的玩家", [=](int i) {
                add(i, "evade");
                startAttack(2, Kind::Undefendable);
            });
        } else {
            add(a, "evade");
            startAttack(better ? 9 : 7);
        }
        break;
    case 8:
        ultimate = true;
        add(a, "evade");
        moonCurse(d);
        startAttack(12, Kind::Ultimate);
        break;
    }
}
void Game::moonElfDefense(int d) {
    FaceCounts f(faces);
    if (f(4,5) >= 2) exchange.incoming[d].halve("打不到我");
    counter(d, f(1,3) / (up(d, 7) ? 1 : 2));
}
void Game::moonElfCard(int a, int id, bool options, vector<Move> &out, Move m) {
    int d = 1 - a;
    if (options) {
        if (id == 32) {
            for (int i : {a, d}) if (countStatus(i,"evade") < 3)
                out.push_back({id, i == a ? "我方获得闪避" : "对方获得闪避", i});
        } else if (a == active &&
                   (((phase == Main || phase == After) && (id == 29 || id == 33)) ||
                    ((phase == Attack || phase == Final) && (id == 30 || id == 31) &&
                     exchange.incoming[d].kind != Kind::Pure)))
            out.push_back({id, "打出"});
        return;
    }
    if (id == 29) {
        add(a, "evade");
        moonCurse(d);
    } else if (id == 32) add(m.x, "evade");
    else {
        auto name = cardInfo(MoonElf, id).name;
        rollFor(a, id == 31 ? 5 : 1, name, [=](Cards v) {
            if (id == 33) {
                if (v[0] == 6) moonCurse(d);
                else draw(a, 1);
            } else if (id == 31) {
                exchange.incoming[d].modify(FaceCounts(v)(1,3), name);
                add(d, "entangle");
            } else if (v[0] <= 3) exchange.incoming[d].modify(2, name);
            else add(d, v[0] == 6 ? "blind" : "entangle");
        });
    }
}
