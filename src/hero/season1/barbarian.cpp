#include "../../core/game.h"

namespace {
const bool initBarbarian = [] {
    kits[Barbarian] = {
        {upgrade("重击", 2, 0, 28), upgrade("重击", 3, 0, 26, 3),
         upgrade("力大无穷", 2, 1, 27), upgrade("坚毅重击", 1, 2, 22),
         upgrade("坚毅重击", 2, 2, 23, 3), upgrade("神力重击", 2, 3, 30),
         upgrade("悍然不顾", 2, 4, 29), upgrade("撼地重击", 2, 5, 19),
         upgrade("百折不挠", 2, 6, 21), upgrade("皮糙肉厚", 3, 7, 20),
         actionCard("大吉大利", 0, 18, InstantAction, "投掷三骰，治疗 1 点，每个生命再治疗 2 点。"),
         actionCard("再来点儿", 2, 24, AttackBoost, "投掷五骰，每把长剑加 1 点伤害，并施加脑震荡。"),
         actionCard("当头棒喝", 1, 25, MainAction, "对对手施加脑震荡，跳过其下一次收入。"),
         actionCard("头晕目眩", 0, 31, PostHit, "对手防御后，实际造成至少 8 点伤害时可施加脑震荡。"),
         actionCard("精力充沛", 0, 32, MainAction, "投一骰，6 则治疗 2 点并施加脑震荡，否则抽一张牌。")},
        {"重击", "力大无穷", "坚毅重击", "神力重击", "悍然不顾", "撼地重击", "百折不挠", "皮糙肉厚", "狂怒"},
        3, {6,4,8,12,17,14,15,16,13,1,33,7,11,3,2,5,10,9}, "stun"};
    tokens["concussion"] = {"脑震荡", "跳过下次收入，不获得 CP，也不抽牌。然后移除此标记。", Barbarian, 1, 95};
    tokens["stun"] = {"眩晕", "无法行动、发动被动或防御。攻击结束时移除，进攻者立即再进行一次进攻投掷。", Barbarian, 1, 96};
    return true;
}();
} // namespace

void Game::barbarianMoves(vector<Strings> &out) {
    FaceCounts f(natural());
    int sword = f(1, 3), heart = f(4, 5), smash = f[6];
    SkillList mv{Barbarian, out};
    if (sword >= 3) mv(0, sword);
    if (sword >= 3 && smash >= 2) mv(1);
    if (up(active, 1) && sword >= 2 && heart >= 2) mv(1, 1, "战吼");
    if (sword >= 2 && smash >= 2) mv(2);
    if (straight() >= 4) mv(3);
    if (straight() == 5) mv(4);
    if (smash >= 4) mv(5);
    if (up(active, 5) && smash >= 3) mv(5, 1, "粉碎重击");
    if (heart >= 3) mv(6, heart);
    if (smash == 5) mv(8);
}

void Game::barbarianSkill() {
    int a = active, d = 1 - a, k = skill[4] - '0', level = tier(a, k);
    bool better = level >= 2;
    switch (k) {
    case 0:
        startAttack(2 * sub - 2 + level - 1, better && FaceCounts(faces).same >= 4 ? Kind::Undefendable : Kind::Normal);
        break;
    case 1:
        if (sub == 1) {
            exchange.healing[a] += 2;
            startAttack(2, Kind::Undefendable);
        } else {
            rollFor(a, 3, [=](Cards v) {
                int total = FaceCounts(v).sum;
                if (total >= (better ? 10 : 14)) add(d, "concussion");
                startAttack(total);
            });
        }
        break;
    case 2: startAttack(3 + level, Kind::Undefendable); break;
    case 3: startAttack(better ? 8 : 9, better ? Kind::Undefendable : Kind::Normal); break;
    case 4:
        flags[a]["recoil"] = better ? 5 : 4;
        startAttack(better ? 20 : 15);
        break;
    case 5:
        if (sub == 1) {
            add(d, "concussion");
            startAttack(2, Kind::Undefendable);
        } else {
            add(d, "stun");
            startAttack(better ? 7 : 5, Kind::Undefendable);
        }
        break;
    case 6:
        p[a].healHP(sub + level);
        note("百折不挠 · 治疗 " + to_string(sub + level) + " 点");
        if (better && FaceCounts(faces).same >= 3) chooseCleanse(a, "百折不挠 · 可移除一个自身状态");
        stage(After, a);
        break;
    case 8:
        ultimate = true;
        add(d, "stun");
        startAttack(15, Kind::Ultimate);
        break;
    }
}
void Game::barbarianDefense(int d) {
    int heart = FaceCounts(faces)(4, 5);
    exchange.healing[d] += 2 * heart;
    if (heart >= 2 && up(d, 7)) flags[d]["wardStatus"] = 1;
}
void Game::barbarianCard(int a, int id, bool options, vector<Move> &out, Move) {
    int d = 1 - a;
    if (options) {
        bool main = active == a && (phase == Main || phase == After);
        if (id == 29 || ((id == 31 || id == 33) && main) ||
            (id == 30 && a == active && (phase == Attack || phase == Final) &&
             exchange.incoming[d].attack && exchange.incoming[d].kind != Kind::Pure))
            out.push_back({id, "打出"});
        return;
    }
    auto name = cardInfo(Barbarian, id).name;
    if (id == 29) {
        rollFor(a, 3, name, [=](Cards v) {
            int n = 1 + 2 * FaceCounts(v)(4, 5);
            if (phase == Attack || phase == Defense || phase == Final) exchange.healing[a] += n;
            else p[a].healHP(n);
            note("大吉大利 · 治疗 " + to_string(n) + " 点");
        });
    } else if (id == 30) {
        rollFor(a, 5, name, [=](Cards v) {
            exchange.incoming[d].modify(FaceCounts(v)(1, 3), name);
            add(d, "concussion");
        });
    } else if (id == 31) add(d, "concussion");
    else if (id == 33) {
        rollFor(a, 1, name, [=](Cards v) {
            if (v[0] == 6) {
                p[a].healHP(2);
                add(d, "concussion");
            } else draw(a, 1);
        });
    }
}
