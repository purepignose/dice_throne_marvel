#include "../../core/game.h"

namespace {
const bool initPaladin = [] {
    kits[Paladin] = {
        {upgrade("教会税",3,0,29), upgrade("神力信徒",2,1,23), upgrade("反击",1,2,28),
         upgrade("神圣攻击",2,3,27), upgrade("圣光术",2,4,22), upgrade("正义祷告",2,5,26),
         upgrade("正义战法",2,6,25), upgrade("正义战法",4,6,24,3),
         upgrade("神圣防御",3,7,21), upgrade("神圣防御",4,7,20,3),
         actionCard("赦免",1,18,ReceiveHit,"被攻击后投一骰。长剑反击 3 点，头盔挡 3 点，生命挡 5 点，祷告挡 2 点并获 2 CP。"),
         actionCard("神佑",1,19,MainAction,"投一骰。长剑抽两张，头盔治疗 3 点，生命治疗 4 点，祷告获得 3 CP。"),
         actionCard("威势",1,30,MainAction,"选择一名玩家获得暴击。"),
         actionCard("祝圣",4,31,MainAction,"选择一名玩家获得守护、弹反、暴击和精准。"),
         actionCard("神的恩宠",0,32,MainAction,"投一骰。祷告获得 4 CP，否则抽一张牌。")},
        {"教会税","神力信徒","反击","神圣攻击","圣光术","正义祷告","正义战法","神圣防御","坚定不移"},
        3,{6,4,8,12,17,14,15,16,13,1,33,7,11,3,2,5,10,9},"blessing"};
    tokens["parry"]={"弹反","被攻击后花费，让攻击者受到伤害小计的一半，向上取整。守护不减少弹反的伤害。",Paladin,1,40};
    tokens["critical"]={"暴击","自己的能力在攻击修正前至少造成 5 点伤害时，可花费使攻击伤害增加 4 点。",Paladin,1,41};
    tokens["guard"]={"守护","花费一枚，防止即将受到的伤害小计的一半，向上取整。多枚守护基于同一小计。",Paladin,1,42};
    tokens["accuracy"]={"精准","进攻投掷结束时花费，将自己的普通攻击变为不可防御。",Paladin,1,43};
    tokens["blessing"]={"神圣祝福","生命值降至 0 后自动移除，将生命值恢复为 1。对终极能力有效，不能被其他方式移除或转移。",Paladin,1,71,false,false};
    return true;
}();
} // namespace

void Game::paladinMoves(vector<Strings> &out) {
    FaceCounts f(natural());
    int sword=f(1,2),helm=f(3,4);
    SkillList mv{Paladin,out};
    if (sword>=3 && f[6]) mv(1);
    if (up(active,1) && sword>=2 && f[6]) mv(1,1,"进攻姿态");
    if (helm>=3 && f[6]) mv(2);
    if (up(active,2) && sword && helm && f[5] && f[6]) mv(2,1,"复仇");
    if (straight()>=4) mv(3,straight());
    if (f[5]>=2) mv(4,f[5]);
    if (f[6]>=4) mv(5);
    if (up(active,5) && f[6]>=3) mv(5,1,"繁盛");
    if (sword>=3 && helm>=2) mv(6);
    if (tier(active,6)==3 && sword>=2 && helm) mv(6,1,"执着");
    if (f[6]==5) mv(8);
}

void Game::paladinSkill() {
    int a=active,k=skill[4]-'0',level=tier(a,k);
    bool better=level>=2;
    if (up(a,0) && (k==1 || k==2 || k==5 || k==8)) {
        p[a].addCP(1);
        note("教会税 II · 使用祷告，获得 1 CP");
    }
    auto then=[&](Task reward){
        if(phase==Attack)exchange.reward=std::move(reward);
        else if(phase!=Over)reward(); // 休战等效果跳过攻击，仍保留技能的后半段。
    };
    switch(k) {
    case 1:
        if (!sub) {
            startAttack(3+better,Kind::Undefendable);
            then([=]{add(a,"critical");add(a,"accuracy");});
        } else {
            startAttack(2,Kind::Undefendable);
            then([=]{
                ask(a,"进攻姿态 · 选择获得的状态",
                    {{"暴击",[=]{add(a,"critical");}},{"精准",[=]{add(a,"accuracy");}}});
            });
        }
        break;
    case 2:
        if (sub) {
            add(a,"parry");
            exchange.healing[a]++;
            startAttack(3,Kind::Undefendable);
        } else {
            stage(After,a);
            targetHero(a,"反击 · 选择获得弹反的玩家",[=](int i){
                add(i,"parry");
                p[a].addCP(3+better);
            });
        }
        break;
    case 3:
        exchange.healing[a] += sub==5 ? 2 : 1;
        startAttack((sub==5 ? 8 : 6)+better);
        break;
    case 4:
        p[a].healHP(sub);
        rollFor(a,better?3:2,[=](Cards v){
            FaceCounts f(v);
            if (f(1,2)) add(a,"critical");
            if (f(3,4)) add(a,"guard");
            if (f[5]) draw(a,better ? f[5] : 1);
            if (f[6]) p[a].addCP(better ? 2*f[6] : 2);
            stage(After,a);
        });
        break;
    case 5:
        if (sub) {
            p[a].addCP(4);
            stage(After,a);
        } else {
            startAttack(8,better?Kind::Undefendable:Kind::Normal);
            then([=]{
                add(a,"critical");
                p[a].addCP(2);
                note("正义祷告 · 伤害结算后获得 2 CP");
            });
        }
        break;
    case 6:
        if (sub) {
            exchange.healing[a]+=2;
            startAttack(2,Kind::Undefendable);
        } else rollFor(a,better?3:2,[=](Cards v){
            FaceCounts f(v);
            exchange.healing[a]+=2*f[5];
            p[a].addCP(f[6]);
            startAttack(5+(level==3)+f(3,4)+2*f(1,2));
        });
        break;
    case 8:
        ultimate=true;
        add(a,"blessing");
        exchange.healing[a]+=5;
        startAttack(10,Kind::Ultimate);
        break;
    }
}

void Game::paladinDefense(int d) {
    FaceCounts f(faces);
    int level=tier(d,7);
    counter(d,level==1 ? int(f(1,2)>0) : f(1,2));
    exchange.incoming[d].block(f(3,4)+2*f[5],"神圣防御");
    p[d].addCP(f[6]);
    if (level==3 && f(3,4)>=2 && f[6]) add(d,"guard");
}

void Game::paladinCard(int a,int id,bool options,vector<Move> &out,Move m) {
    if (options) {
        if (id==29 && phase==Final && active!=a && exchange.incoming[a].attack && exchange.incoming[a].preventable())
            out.push_back({id,"打出"});
        if (a!=active || (phase!=Main && phase!=After)) return;
        if (id==31 || id==32) {
            for (int seat:{a,1-a}) out.push_back({id,seat==a?"我方":"对方",seat});
        } else if (id==30 || id==33) out.push_back({id,"打出"});
        return;
    }
    if (id==31 || id==32) {
        add(m.x,"critical");
        if (id==32) {
            add(m.x,"guard");
            add(m.x,"parry");
            add(m.x,"accuracy");
        }
        return;
    }
    rollFor(a,1,cardInfo(Paladin,id).name,[=](Cards v){
        int n=v[0];
        if (id==29) {
            if (n<=2) {
                auto &counter=exchange.incoming[1-a];
                counter.attack=false;
                counter.amount+=3;
            } else {
                exchange.incoming[a].block(n<=4 ? 3 : n==5 ? 5 : 2,"赦免");
                if (n==6) p[a].addCP(2);
            }
        } else if (id==30) {
            if (n<=2) draw(a,2);
            else if (n<=5) p[a].healHP(n==5?4:3);
            else p[a].addCP(3);
        } else if (n==6) p[a].addCP(4);
        else draw(a,1);
    });
}

// 被动作用于自己的任意一颗骰子，包括卡牌、技能和状态的额外投掷。
void Game::churchTax(int a) {
    if (heroes[a]!=Paladin || stunned(a)) return;
    if (roller==a && diceOpen() && p[a].cp) {
        for (int k=0;k<int(faces.size());++k) {
            auto &o=offerCost("cp",1,"教会税 · 重投骰 "+to_string(k+1),[=]{
                p[a].spendCP(1);
                note("教会税 · 花费 1 CP 重投骰 "+to_string(k+1));
                edit(0,k,0);
            });
            o.previewSeat=a;
            o.skill="slot0";
            o.diceMask=1<<k;
        }
    }
    int cost=up(a,0)?2:3;
    if (p[a].cp>=cost && (!pile[a].deck.empty() || !pile[a].discarded.empty())) {
        auto &o=offerCost("cp",cost,"教会税 · 花费 "+to_string(cost)+" CP 抽一张牌",[=]{
            p[a].spendCP(cost);
            draw(a,1);
        });
        o.previewSeat=a;
        o.skill="slot0";
    }
}
