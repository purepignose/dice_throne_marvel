#include "../../core/game.h"

namespace {
const bool initNinja = [] {
    kits[Ninja] = {
        {upgrade("斩击",2,0,21), upgrade("烟雾阵",2,1,27), upgrade("一往无前",2,2,20),
         upgrade("毒刃",1,3,29), upgrade("影牙",2,4,28), upgrade("暗影步",2,5,22),
         upgrade("死亡盛放",2,6,30), upgrade("瞬身",2,7,19),
         actionCard("训练",0,18,InstantAction,"获得一枚忍术。"),
         actionCard("手里剑",1,23,AttackBoost,"投五骰。可重投至多五颗一次，每个手里剑增加 1 点伤害。"),
         actionCard("脱身",0,24,ReceiveHit,"被攻击后投一骰，忍刀抵挡 1 点，手里剑抵挡 2 点，面具获得烟雾弹。"),
         actionCard("毒镖",2,25,MainAction,"对对手施加一枚慢性中毒。"),
         actionCard("刀扇",2,26,MainAction,"在双人局中对同一名对手造成三次 1 点不可防御伤害，一起结算。"),
         actionCard("雾隐",0,31,InstantAction,"另弃一张手牌，选择一名玩家获得烟雾弹。"),
         actionCard("道场",0,32,MainAction,"投一骰。面具获得烟雾弹和 2 忍术，否则抽一张牌。")},
        {"斩击","烟雾阵","一往无前","毒刃","影牙","暗影步","死亡盛放","瞬身","忍杀"},
        3,{6,4,8,12,17,14,15,16,13,1,33,7,11,3,2,5,10,9},"ninjutsu"};
    tokens["delayedPoison"]={"慢性中毒","自己的回合结束时移除全部，每枚造成 3 点伤害。合并结算，一次成功的闪避或烟雾弹可避免全部。",Ninja,2,88};
    tokens["smoke"]={"烟雾弹","即将受伤时花费，投出 1–3 避免本次全部伤害。其他效果仍生效，终极能力例外。",Ninja,1,87};
    tokens["ninjutsu"]={"忍术","花费并投一骰。1–3 加 1 点伤害，4–5 加 2 点。6 可选加 2 点、施加慢性中毒或在防御前变为不可防御。",Ninja,3,89};
    return true;
}();
} // namespace

void Game::ninjaMoves(vector<Strings> &out) {
    FaceCounts f(natural());
    int blade=f(1,3),star=f(4,5);
    SkillList mv{Ninja,out};
    if (blade>=3) mv(0,blade);
    if (blade && star>=2 && f[6]) mv(1);
    if (up(active,1) && star>=3 && f[6]>=2) mv(1,1,"九字切");
    if (star>=4) mv(2);
    if (up(active,2) && star>=3) mv(2,1,"刀尖舔血");
    if (straight()>=4) mv(3);
    if (straight()==5) mv(4);
    if (up(active,4) && blade>=2 && f[6]>=2) mv(4,1,"诓惑");
    if (f[6]>=4) mv(5);
    if (up(active,5) && f[6]>=3) mv(5,1,"勒杀");
    if (blade>=3 && star>=2) mv(6);
    if (f[6]==5) mv(8);
}
void Game::ninjaSkill() {
    int a=active,d=1-a,k=skill[4]-'0';
    bool better=up(a,k);
    switch (k) {
    case 0:
        startAttack(better ? 2*sub-2 : sub+2);
        if (better && FaceCounts(faces).same>=3) add(a,"ninjutsu");
        break;
    case 1:
        if (sub) startAttack(8,Kind::Pure);
        else {
            stage(After,a);
            targetHero(a,"烟雾阵 · 选择获得烟雾弹和忍术的玩家",[=](int i){
                add(i,"smoke");
                add(i,"ninjutsu",2+better);
                add(d,"delayedPoison");
            });
        }
        break;
    case 2:
        if (sub) rollFor(a,1,[=](Cards v){startAttack(v[0],Kind::Pure);});
        else {
            rollFor(a,2,[=](Cards v){
                int sum=v[0]+v[1];
                startAttack(sum,sum<=6?Kind::Undefendable:Kind::Normal);
            });
            singleReroll=effectReroll=better;
        }
        break;
    case 3:
        if (better) rollFor(a,1,[=](Cards v){
            add(d,"delayedPoison",1+(v[0]>=4));
            startAttack(5);
        });
        else {
            add(d,"delayedPoison");
            startAttack(5);
        }
        break;
    case 4:
        if (sub || better) add(a,"smoke");
        if (sub) startAttack(2,Kind::Undefendable);
        else {
            startAttack(8);
            add(a,"ninjutsu",2);
        }
        break;
    case 5:
        if (sub) {
            add(a,"ninjutsu",3);
            add(d,"delayedPoison",2);
            stage(After,a);
        } else {
            add(a,"smoke");
            add(d,"delayedPoison",1+better);
            startAttack(6-better,Kind::Undefendable);
        }
        break;
    case 6:
        rollFor(a,5,[=](Cards v){
            FaceCounts f(v);
            if (better && f[6]>=2) add(d,"delayedPoison");
            startAttack(f(1,3)+2*f(4,5),f[6]?Kind::Undefendable:Kind::Normal);
        });
        if (better) {
            effectReroll=true;
            limitedReroll=2;
        }
        break;
    case 8:
        ultimate=true;
        add(d,"delayedPoison",2);
        add(a,"smoke");
        startAttack(10,Kind::Ultimate);
        break;
    }
}
void Game::ninjaDefense(int d) {
    FaceCounts f(faces);
    counter(d,(up(d,7)?f(1,3):int(f(1,3)>0))+2*(f(4,5)>0));
    if (f[6]>=2) add(d,"smoke");
}

void Game::smokeDiscard(int a,Task next) {
    vector<Option> opts;
    for (int id:pile[a].hand) {
        opts.push_back({cardInfo(heroes[a],id).name,[=]{
            auto &b=pile[a];
            b.hand.erase(find(b.hand.begin(),b.hand.end(),id));
            b.discarded.push_back(id);
            noteCard(p[a].name+" 雾隐 · 弃掉 "+cardInfo(heroes[a],id).name,a,id);
            next();
        }});
        opts.back().showCard(id,"弃掉");
    }
    ask(a,"雾隐 · 选择弃掉的手牌",std::move(opts));
}
void Game::ninjaCard(int a,int id,bool options,vector<Move> &out,Move) {
    int d=1-a;
    if (options) {
        bool main=a==active && (phase==Main || phase==After);
        if (id==27 || (id==32 && pile[a].hand.size()>1) ||
            (main && (id==30 || id==31 || id==33)) ||
            (id==28 && active==a && (phase==Attack || phase==Final) && exchange.incoming[d].kind!=Kind::Pure) ||
            (id==29 && active!=a && phase==Final && exchange.incoming[a].attack && exchange.incoming[a].preventable()))
            out.push_back({id,"打出"});
        return;
    }
    switch (id) {
    case 27: add(a,"ninjutsu"); break;
    case 28:
        rollFor(a,5,"手里剑",[=](Cards v){exchange.incoming[d].modify(FaceCounts(v)(4,5),"手里剑");});
        effectReroll=true;
        break;
    case 29:
        rollFor(a,1,"脱身",[=](Cards v){
            if (v[0]==6) add(a,"smoke");
            else exchange.incoming[a].block(v[0]<=3 ? 1 : 2,"脱身");
        });
        break;
    case 30: add(d,"delayedPoison"); break;
    case 31: independent(d,3); break;
    case 32:
        smokeDiscard(a,[=]{targetHero(a,"雾隐 · 选择获得烟雾弹的玩家",[=](int i){add(i,"smoke");});});
        break;
    case 33:
        rollFor(a,1,"道场",[=](Cards v){
            if (v[0]==6) {
                add(a,"smoke");
                add(a,"ninjutsu",2);
            } else draw(a,1);
        });
        break;
    }
}

void Game::useNinjutsu(int a,int refill) {
    p[a].lostStatus("ninjutsu",1);
    int d=1-a;
    rollFor(a,1,"忍术",[=](Cards v){
        // 一次可获得多枚。等这次判定和六点选择完成，再为剩余的新忍术腾位置。
        auto finish=[=]{if (refill) add(a,"ninjutsu",refill);};
        if (v[0]!=6) {
            exchange.incoming[d].modify(v[0]<=3?1:2,"忍术");
            return finish();
        }
        vector<Option> opts={{"攻击 +2",[=]{exchange.incoming[d].modify(2,"忍术");}},
                             {"施加慢性中毒",[=]{add(d,"delayedPoison");}}};
        if (phase==Attack && exchange.incoming[d].canDefend())
            opts.push_back({"变为不可防御",[=]{exchange.incoming[d].kind=Kind::Undefendable;}});
        if (refill)
            for (auto &o:opts) o.second=[=,use=o.second]{use();finish();};
        ask(a,"忍术 · 选择效果",std::move(opts));
    });
}
