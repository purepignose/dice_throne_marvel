#include "../../core/game.h"

namespace {
const bool initSanta=[]{
    kits[Santa]={
        {upgrade("送树上门",2,0,19),upgrade("乖不乖啊",2,1,23),upgrade("圣诞欢宴",2,2,20),
         upgrade("喜气满面",2,3,21),upgrade("驯鹿游戏",2,4,24),upgrade("笑口常开",2,5,22),upgrade("来杯蛋酒",2,7,25),
         actionCard("圣诞老人的助手",0,26,MainAction,"弃置 5 蛋酒，治疗 2 点，抽一张牌，获得圣诞铃铛，再独立造成 2 点不可防御伤害。"),
         actionCard("白象礼物",0,27,MainAction,"秘密选择一只手藏礼物。对手猜中空手时，你获得 1 圣诞铃铛和 3 蛋酒。"),
         actionCard("淘气十足",0,28,AttackBoost,"乖不乖啊判定对手不乖后，使攻击不可防御。对手可以道歉，否则伤害 +2。"),
         actionCard("鹿力同心",1,29,AttackBoost,"投五骰。每个斧头伤害 +1，至少两个铃铛获得 1 圣诞铃铛。"),
         actionCard("鲁莽的鲁道夫",1,30,AttackBoost,"每枚自己的圣诞铃铛增加 1 点伤害。"),
         actionCard("把酒言欢",1,31,InstantAction,"获得 5 蛋酒。已有的蛋酒可在获得前花费。"),
         actionCard("吼，吼，吼",1,32,InstantAction,"投一骰，获得点数一半的圣诞铃铛，向上取整。"),
         actionCard("圣诞降临",0,33,MainAction,"投一骰。星星获得 2 圣诞铃铛和 4 蛋酒，否则抽一张牌。")},
        {"送树上门","乖不乖啊","圣诞欢宴","喜气满面","驯鹿游戏","笑口常开","炉边畅谈","来杯蛋酒","圣诞快乐"},
        4,{},"bell"};
    tokens["bell"]={"圣诞铃铛","投出自己的骰子后，可花费 1 枚重投其中一颗，或花费 3 枚把其中一颗改为 6。",Santa,3,51};
    tokens["nog"]={"蛋酒","随时花费 3 枚投一骰。斧头独立造成 2 点不可防御伤害，铃铛治疗 2 点并获得 1 CP，星星治疗 2 点并抽一张牌。",Santa,5,52};
    return true;
}();
}
void Game::drinkNog(int a,Task done){
    p[a].lostStatus("nog",3);
    if(rollDone)suspendRoll();
    rollFor(a,1,"蛋酒",[=](Cards v){
        if(v[0]<=3)return independent(1-a,2,done);
        p[a].healHP(2);
        if(v[0]==6)draw(a,1);else p[a].addCP(1);
        note(p[a].name+(v[0]==6?" · 蛋酒治疗 2 点并抽一张牌":" · 蛋酒治疗 2 点并获得 1 CP"));
        if(done)done();
    });
}
void Game::giveNog(int a,int n,Task done){
    int old=countStatus(a,"nog");
    auto gainAll=[=]{add(a,"nog",n);if(done)done();};
    // 必须一次接收整批，只有之前持有的蛋酒能拿来腾出空位。
    if(old>=3 && old+n>5 && !stunned(a) && (!ultimate || a==active)){
        ask(a,"即将获得 "+to_string(n)+" 蛋酒 · 超过上限",{
            {"先花费 3 蛋酒",[=]{drinkNog(a,gainAll);}},
            {"放弃超出上限的部分",gainAll}
        });
    }else gainAll();
}
void Game::santaActions(int a){
    if(stunned(a) || (ultimate && a!=active))return;
    if(countStatus(a,"nog")>=3 && bursts.empty())
        offerCost("nog",3,"蛋酒 · 投一骰",[=]{drinkNog(a);});
    int n=countStatus(a,"bell");
    if(n && diceOpen() && roller==a){
        for(int k=0;k<int(faces.size());++k){
            auto &o=offerCost("bell",1,"圣诞铃铛 · 重投骰 "+to_string(k+1),[=]{
                p[a].lostStatus("bell",1);edit(0,k,0);
            });
            o.diceMask=1<<k;
            if(n>=3 && faces[k]!=6){
                auto &six=offerCost("bell",3,"圣诞铃铛 · 骰 "+to_string(k+1)+" 改为 6",[=]{
                    p[a].lostStatus("bell",3);edit(0,k,6,"圣诞铃铛");
                });
                six.diceMask=1<<k;six.targetFace=6;
            }
        }
    }
}
void Game::santaMoves(vector<Strings>& out){
    FaceCounts f(natural());
    int axes=f(1,3),bells=f(4,5);
    SkillList mv{Santa,out};
    if(axes>=3)mv(0,axes);
    if(axes>=2 && bells>=2 && f[6])mv(1);
    if(axes>=3 && f[6]>=2)mv(2);
    if(straight()>=4)mv(3);
    if(straight()==5)mv(4);
    if(up(active,4) && axes>=2 && bells>=2)mv(4,1,"槲寄生");
    if(f[6]>=4)mv(5);
    if(up(active,5) && f[6]>=3)mv(5,1,"圣树轰击");
    if(bells>=4)mv(6);
    if(f[6]==5)mv(8);
}
void Game::santaSkill(){
    int a=active,d=1-a,k=skill[4]-'0';
    bool better=up(a,k);
    auto attack=[=](int n){return [=]{startAttack(n);};};
    switch(k){
    case 0:
        giveNog(a,better && FaceCounts(faces).same>=4,attack(2*sub-2+better));break;
    case 1:
        rollFor(a,1,[=](Cards v){
            bool bad=v[0]>(better?3:4);
            flags[a]["naughty"]=bad;
            if(bad)add(d,"bell");else p[d].addCP(1);
            note(bad?"不乖 · 对手获得圣诞铃铛":"很乖 · 对手获得 1 CP");
            startAttack(10+better+2*bad);
        });break;
    case 2:
        giveNog(a,2+better,[=]{
            p[d].addCP(1);p[a].addCP(1);startAttack(7+better+2);
        });break;
    case 3:
        add(a,"bell");
        giveNog(a,better,[=]{startAttack(6+better+countStatus(a,"bell"));});break;
    case 4:
        if(sub){
            targetHero(a,"槲寄生 · 第一枚圣诞铃铛",[=](int i){
                add(i,"bell");
                targetHero(a,"槲寄生 · 第二枚圣诞铃铛",[=](int j){
                    add(j,"bell");startAttack(2,Kind::Undefendable);
                });
            });break;
        }
        add(a,"bell");giveNog(a,2,[=]{
            startAttack(4+countStatus(a,"nog")+(1+better)*countStatus(a,"bell"));
        });break;
    case 5:
        add(a,"bell",sub?1:2+better);
        giveNog(a,sub?5:3,[=]{
            if(sub)stage(After,a);else startAttack(6+better,Kind::Undefendable);
        });break;
    case 6:
        rollFor(a,1,"炉边畅谈 · 圣诞老人",[=](Cards first){
            rollFor(d,1,"炉边畅谈 · 对手（需超过 "+to_string(first[0])+"）",[=](Cards v){
                if(first[0]>=v[0]){add(a,"bell");startAttack(6,Kind::Undefendable);}
                else giveNog(a,1,attack(8));
            });
        });break;
    case 8:
        ultimate=true;
        giveNog(a,4,[=]{
            startAttack(10,Kind::Ultimate);
            if(phase==Attack)flags[a]["comboNow"]=1;
        });break;
    }
}
void Game::santaDefense(int d){
    FaceCounts f(faces);
    if(f[6])add(d,"bell");
    giveNog(d,f(4,5));
}
void Game::santaCard(int a,int id,bool options,vector<Move>& out,Move){
    int d=1-a;
    if(options){
        if(id==26 && countStatus(a,"nog")<5)return;
        if(id==28 && (phase!=Attack || skill!="slot1" || !flags[a]["naughty"]))return;
        if(id==30 && !countStatus(a,"bell"))return;
        if(id==31 || id==32 || ((id>=28 && id<=30)?attackBoost(a):mainAction(a)))out.push_back({id,"打出"});
        return;
    }
    string name=cardInfo(Santa,id).name;
    switch(id){
    case 26:
        p[a].lostStatus("nog",5);p[a].healHP(2);draw(a,1);add(a,"bell");independent(d,2);break;
    case 27:{
        auto hide=[=](int hand){
            auto guess=[=](int pick){
                if(pick==hand){note("白象礼物 · 被猜中，未获得礼物");return;}
                note("白象礼物 · 对手猜中空手");
                add(a,"bell");giveNog(a,3);
            };
            ask(d,"白象礼物 · 猜礼物在哪只手",{
                {"左手",[=]{guess(0);}},{"右手",[=]{guess(1);}}
            });
        };
        ask(a,"白象礼物 · 秘密藏好礼物",{
            {"左手",[=]{hide(0);}},{"右手",[=]{hide(1);}}
        });break;
    }
    case 28:
        exchange.incoming[d].kind=Kind::Undefendable;
        ask(d,"淘气十足 · 是否道歉？",{
            {"对不起，我错了",[=]{note(p[d].name+" · 对不起，我错了");}},
            {"拒绝道歉 · 伤害 +2",[=]{exchange.incoming[d].modify(2,name);}}
        });break;
    case 29:rollFor(a,5,name,[=](Cards v){
        FaceCounts f(v);exchange.incoming[d].modify(f(1,3),name);
        if(f(4,5)>=2)add(a,"bell");
    });break;
    case 30:exchange.incoming[d].modify(countStatus(a,"bell"),name);break;
    case 31:giveNog(a,5);break;
    case 32:rollFor(a,1,name,[=](Cards v){add(a,"bell",(v[0]+1)/2);});break;
    case 33:rollFor(a,1,name,[=](Cards v){
        if(v[0]==6){add(a,"bell",2);giveNog(a,4);}else draw(a,1);
    });break;
    }
}
