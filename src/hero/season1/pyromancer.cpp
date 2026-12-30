#include "../../core/game.h"

namespace {
const bool initPyromancer = [] {
    kits[Pyromancer] = {
        {upgrade("火球术", 1, 0, 29), upgrade("燃烧殆尽", 2, 1, 25),
         upgrade("燃烧之灵", 1, 2, 26), upgrade("炽热波纹", 2, 3, 24),
         upgrade("引燃", 2, 4, 23), upgrade("流星火雨", 2, 5, 22),
         upgrade("炎爆术", 2, 6, 28), upgrade("炎爆术", 3, 6, 27, 3),
         upgrade("熔火铠甲", 1, 7, 21), upgrade("熔火铠甲", 3, 7, 20, 3),
         actionCard("火焰张天", 3, 30, MainAction, "火焰专精上限永久提升 1，再获得 2 枚。"),
         actionCard("急剧升温", 0, 31, MainAction, "先获得 1 火焰专精，再自行选择每花 1 CP 多获得 1 枚。"),
         actionCard("火之高兴", 1, 18, AttackBoost, "投一骰，按骰面加伤、施加灼烧、获得火焰专精或施加倒地。"),
         actionCard("红热", 1, 19, AttackBoost, "每有 1 火焰专精，增加 1 点攻击伤害。"),
         actionCard("炼狱拥怀", 0, 32, MainAction, "投一骰，6 则将火焰专精补至上限，否则抽一张牌。")},
        {"火球术", "燃烧殆尽", "燃烧之灵", "炽热波纹", "引燃", "流星火雨", "炎爆术", "熔火铠甲", "焚尽大地"},
        5, {6,4,8,12,17,14,15,16,13,1,33,7,11,3,2,5,10,9}, "fire"};
    tokens["knockdown"] = {"倒地", "进入进攻投掷前支付 2 CP 起身，或跳过本次进攻投掷。随后移除。", Pyromancer, 1, 98};
    tokens["burn"] = {"灼烧", "每次维持阶段受到 2 点伤害，结算后仍保留。", Pyromancer, 1, 97};
    tokens["fire"] = {"火焰专精", "每次维持阶段移除 1 枚。可提高技能伤害，顺子不消耗专精。", Pyromancer, 5, 99};
    return true;
}();
} // namespace

void Game::pyromancerMoves(vector<Strings> &out) {
    FaceCounts f(natural());
    int flame = f(1,3);
    SkillList mv{Pyromancer, out};
    if (flame >= 3) mv(0, flame);
    if (flame && f[4] && f[5] && f[6]) mv(1);
    if (f[5] >= 2) mv(2, f[5]);
    if (straight() >= 4) mv(3);
    if (up(active,3) && flame >= 2 && f[4] >= 2) mv(3,1,"焚灭");
    if (straight() == 5) mv(4);
    if (up(active,4) && f[4] >= 2 && f[5] >= 2) mv(4,1,"炙热之魂");
    if (f[6] >= 4) mv(5);
    if (up(active,5) && f[6] >= 3) mv(5,1,"星火流");
    if (flame >= 3 && f[6]) mv(6);
    if (f[6] == 5) mv(8);
}
void Game::fireCap(int a) {
    note(p[a].name + " 火焰专精上限提升至 " + to_string(++p[a].limits["fire"]));
}
void Game::pyroRoll(int a, int level, bool card) {
    int d = 1-a;
    string name = card ? "火之高兴" : "炎爆术";
    rollFor(a, level > 1 ? 2 : 1, name, [=](Cards v) {
        FaceCounts f(v);
        if (f[4]) add(d,"burn");
        if (f[5]) add(a,"fire",f[5]*2);
        if (f[6]) add(d,"knockdown");
        int bonus = 3*f(1,3);
        if (card) exchange.incoming[d].modify(bonus,name);
        else startAttack(6+bonus);
    });
    singleReroll = effectReroll = level == 3;
}
void Game::pyromancerSkill() {
    int a = active, d = 1-a, k = skill[4]-'0', level = tier(a,k);
    bool better = level >= 2;
    switch (k) {
    case 0:
        add(a,"fire",level);
        startAttack(2*sub-2);
        break;
    case 1: {
        add(a,"fire");
        vector<Option> opts;
        int rate = better ? 4 : 3;
        for (int n=min(4,countStatus(a,"fire"));n>=0;--n) {
            if (n==0) opts.push_back({"保留全部火焰专精", [=] { stage(After,a); }});
            else {
                opts.push_back({"移除 "+to_string(n)+" 火焰专精 · "+to_string(rate*n)+" 点不可防御伤害", [=] {
                    p[a].lostStatus("fire",n);
                    startAttack(n*rate,Kind::Undefendable);
                }});
                opts.back().spend="fire";
                opts.back().quantity=n;
            }
        }
        ask(a,"燃烧殆尽 · 选择消耗数量",std::move(opts));
        break;
    }
    case 2:
        if (better && sub >= 3) add(d,"burn");
        if (better && sub >= 4) fireCap(a);
        add(a,"fire",2*sub);
        independent(d,sub,[=] { stage(After,a); });
        break;
    case 3:
        add(a,"fire",2);
        if (sub) {
            add(d,"burn");
            startAttack(6);
        } else startAttack(5+better+countStatus(a,"fire"));
        break;
    case 4:
        if (sub) {
            fireCap(a);
            add(a,"fire",5);
            add(d,"knockdown");
            stage(After,a);
        } else {
            add(a,"fire",2);
            if (better) add(d,"burn");
            startAttack(4+better+2*countStatus(a,"fire"));
        }
        break;
    case 5:
        if (sub) {
            add(d,"knockdown");
            add(d,"burn");
            add(d,"stun");
            clearSeal(a);
            // 星火流不发起攻击，仍要在追加进攻投掷之前结算本轮刺藤。
            independent(a,clearVines(),[=]{finishAttack();});
        } else {
            add(a,"fire",2);
            add(d,"stun");
            startAttack(countStatus(a,"fire"),Kind::Undefendable);
            exchange.collateral[d] += 2+better;
        }
        break;
    case 6: pyroRoll(a, level, false); break;
    case 8:
        ultimate=true;
        add(a,"fire",3);
        add(d,"knockdown");
        add(d,"burn");
        startAttack(12,Kind::Ultimate);
        exchange.collateral[d] += 2;
        break;
    }
}
void Game::pyromancerDefense(int d) {
    FaceCounts f(faces);
    int level=tier(d,7), extra=level==3 ? f[6] : 0;
    add(d,"fire",f[5]+extra);
    if (level>=2 && f(1,3) && f[4]) add(1-d,"burn");
    counter(d,f(1,3)+extra);
}
void Game::pyromancerCard(int a,int id,bool options,vector<Move> &out,Move m) {
    int d=1-a;
    if (options) {
        if (active!=a) return;
        if (phase==Main || phase==After) {
            if (id==29 || id==33) out.push_back({id,"打出"});
            if (id==30) {
                int room=max(0,p[a].limits["fire"]-countStatus(a,"fire")-1);
                out.push_back({id,"获得 1 火焰专精"});
                for (int n=1;n<=min(p[a].cp,room);++n)
                    out.push_back({id,"花费 "+to_string(n)+" CP · 共获得 "+to_string(n+1)+" 火焰专精",n});
            }
        } else if ((phase==Attack || phase==Final) && (id==31 || (id==32 && countStatus(a,"fire"))) &&
                   exchange.incoming[d].kind!=Kind::Pure)
            out.push_back({id,"打出"});
        return;
    }
    if (id==29) {
        fireCap(a);
        add(a,"fire",2);
    } else if (id==30) {
        p[a].spendCP(m.x);
        add(a,"fire",1+m.x);
    } else if (id==31) pyroRoll(a,1,true);
    else if (id==32) exchange.incoming[d].modify(countStatus(a,"fire"),"红热");
    else if (id==33) rollFor(a,1,"炼狱拥怀",[=](Cards v) {
        if (v[0]==6) add(a,"fire",p[a].limits["fire"]);
        else draw(a,1);
    });
}
