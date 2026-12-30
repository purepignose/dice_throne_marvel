#include "../../core/game.h"

namespace {
const bool initSeraph=[]{
    kits[Seraph]={
        {upgrade("圣刃",2,0,32),upgrade("圣刃",3,0,28,3),upgrade("神圣惩戒",2,1,21),
         upgrade("圣洁光辉",2,2,27),upgrade("凯旋归来",2,3,26),upgrade("天使长之志",2,4,23),
         upgrade("无上之力",2,5,20),upgrade("神圣净化",2,6,22),upgrade("天使斗篷",2,7,25),upgrade("天使斗篷",3,7,24,3),
         actionCard("神圣重击",1,18,AttackBoost,"投五骰。每把炽炎剑增加 1 点伤害。有圣洁吊坠施加眩光。"),
         actionCard("天使战法",1,19,AttackBoost,"投一骰。炽炎剑增加 3 点伤害，双翼获得飞行，十字获得净化，圣洁吊坠获得神圣降临。"),
         actionCard("神圣仲裁",4,29,MainAction,"获得神圣降临，分别选择玩家施加眩光、获得 2 飞行、获得净化。"),
         actionCard("至高圣洁",0,30,MainAction,"投一骰。圣洁吊坠获得 2 飞行和 2 净化，否则抽一张牌。"),
         actionCard("飞升",1,31,MainAction,"一名玩家获得飞行。")},
        {"圣刃","神圣惩戒","圣洁光辉","凯旋归来","天使长之志","无上之力","神圣净化","天使斗篷","天堂断晓斩"},
        1,{6,4,8,12,17,14,15,16,13,1,33,7,11,3,2,5,10,9},"flight"};
    tokens["flight"]={"飞行","投掷阶段花费并投两骰。有 6 则进攻变为不可防御，防御时避免所有即将受到的伤害。可多次尝试，不能避免终极伤害。",Seraph,3,37};
    tokens["glare"]={"眩光","下次进攻投掷结束时移除并投一骰。1 能力失效，2–3 攻击伤害减少一半，向上取整。终极能力仅移除，不受影响。",Seraph,1,66};
    tokens["presence"]={"神圣降临","自己维持阶段，每枚对所有对手造成 1 点伤害。可移除，不可转移。",Seraph,2,73,false,true};
    return true;
}();
}
void Game::seraphMoves(vector<Strings>& out){
    FaceCounts f(natural());
    int s=f(1,3);
    SkillList mv{Seraph,out};
    if(s>=3)mv(0,s);
    if(up(active,0) && s>=3 && f[6])mv(0,1,tier(active,0)==3?"智天使 II":"智天使");
    if(s && f[4] && f[5] && f[6])mv(1);
    if(up(active,1) && s>=3 && f[5])mv(1,1,"神圣指令");
    if(s>=3 && f[4])mv(2);
    if(up(active,2) && s && f[4]>=2)mv(2,1,"起飞");
    if(straight()>=4)mv(3);
    if(straight()==5)mv(4);
    if(up(active,4) && s && f[5]>=2)mv(4,1,"神之庇佑");
    if(f[6]>=4)mv(5);
    if(up(active,5) && f[6]>=3)mv(5,1,"福音临世");
    if(f[5]>=2 && f[6])mv(6);
    if(f[6]==5)mv(8);
}
void Game::seraphSkill(){
    int a=active,d=1-a,k=skill[4]-'0',t=tier(a,k);
    bool better=t>1;
    switch(k){
    case 0:
        if(sub==1){
            if(t==3)add(a,"purify");
            add(a,"flight");add(a,"presence");stage(After,a);break;
        }
        if(t==3 && FaceCounts(faces).same>=4)add(d,"glare");
        startAttack(t==3?2*sub-1:sub+2+better);break;
    case 1:
        if(sub){exchange.healing[a]++;startAttack(4,Kind::Undefendable);break;}
        rollFor(a,4,[=](Cards v){
            FaceCounts f(v);
            add(a,"flight",better?f[4]:int(f[4]>0));
            add(a,"purify",better?f[5]:int(f[5]>0));
            if(f[6])add(d,"glare");
            if(f(1,3))startAttack(2*f(1,3),Kind::Undefendable);
            else stage(After,a);
        });break;
    case 2:
        if(sub){
            targetHero(a,"起飞 · 获得飞行",[=](int i){
                add(i,"flight");startAttack(3,Kind::Undefendable);
            });break;
        }
        add(a,"flight");startAttack(6+better);break;
    case 3:
        rollFor(a,1,[=](Cards v){
            int f=v[0],bonus=f==6?0:f<=3?1:f-2;
            startAttack(6+2*better+bonus,f==6?Kind::Undefendable:Kind::Normal);
        });break;
    case 4:
        if(sub){
            targetHero(a,"神之庇佑 · 获得 2 净化和 2 飞行",[=](int i){
                add(i,"purify",2);add(i,"flight",2);stage(After,a);
            });break;
        }
        add(a,"flight");add(d,"glare");startAttack(8+better);break;
    case 5:
        add(a,"presence");add(a,"flight",1+sub);add(d,"glare");
        if(sub){add(a,"purify",2);stage(After,a);}
        else startAttack(8+2*better);
        break;
    case 6:
        targetHero(a,"神圣净化 · 治疗自己或攻击对手",[=](int i){
            if(i==a){
                p[a].healHP(4+better);stage(After,a);
            }else startAttack(5+better,Kind::Undefendable);
            chooseCleanse(i,"神圣净化 · 可移除一个状态",false,a);
        });break;
    case 8:
        ultimate=true;add(a,"flight");add(a,"presence");add(a,"blessing");
        startAttack(13,Kind::Ultimate);break;
    }
}
void Game::seraphDefense(int d){
    int f=faces[0],t=tier(d,7);
    if(f<=3)counter(d,t==1?2:3);
    else if(f==4 && t>=2)add(d,"flight");
    else exchange.incoming[d].block(f-3+(t==3 && f==6),"天使斗篷");
}
void Game::seraphCard(int a,int id,bool options,vector<Move>& out,Move){
    int d=1-a;
    if(options){
        if(id<31?attackBoost(a):mainAction(a))out.push_back({id,"打出"});
        return;
    }
    string name=cardInfo(Seraph,id).name;
    if(id==29)rollFor(a,5,name,[=](Cards v){
        FaceCounts f(v);
        exchange.incoming[d].modify(f(1,3),name);
        if(f[6])add(d,"glare");
    });
    if(id==30)rollFor(a,1,name,[=](Cards v){
        int n=v[0];
        if(n<=3)exchange.incoming[d].modify(3,name);
        else add(a,n==4?"flight":n==5?"purify":"presence");
    });
    if(id==31){
        add(a,"presence");
        targetHero(a,"神圣仲裁 · 施加眩光",[=](int i){
            add(i,"glare");
            targetHero(a,"神圣仲裁 · 获得 2 飞行",[=](int j){
                add(j,"flight",2);
                targetHero(a,"神圣仲裁 · 获得净化",[=](int u){add(u,"purify");});
            });
        });
    }
    if(id==32)rollFor(a,1,name,[=](Cards v){
        if(v[0]==6){add(a,"flight",2);add(a,"purify",2);}
        else draw(a,1);
    });
    if(id==33)targetHero(a,name+" · 获得飞行",[=](int i){add(i,"flight");});
}
void Game::flightActions(int a){
    if(!countStatus(a,"flight") || !rollPhase() || !bursts.empty() || ultimate || stunned(a))return;
    bool attack=a==active && (phase==Roll || phase==Declare || phase==Extra ||
         (phase==Attack && exchange.incoming[1-a].canDefend())) && !flags[a]["flying"];
    bool defense=a!=active && (phase==Attack || phase==Defense || phase==Final) &&
         exchange.incoming[a].attack && exchange.incoming[a].total()>0;
    if(!attack && !defense)return;
    offerCost("flight",1,attack?"飞行 · 尝试使攻击不可防御":"飞行 · 尝试避免全部伤害",[=]{
        p[a].lostStatus("flight",1);
        if(rollDone)suspendRoll();
        rollFor(a,2,"飞行",[=](Cards v){
            if(!FaceCounts(v)[6])return;
            if(attack){
                flags[a]["flying"]=1;
                auto &hit=exchange.incoming[1-a];
                if(phase==Attack && hit.canDefend())hit.kind=Kind::Undefendable;
                note("飞行 · 本次攻击不可防御");
            }else{
                exchange.incoming[a].cancel("飞行");
                exchange.collateral[a]=0;
                note("飞行 · 避免本次伤害");
            }
        });
    });
}
