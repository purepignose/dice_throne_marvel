#include "../../core/game.h"

namespace {
const bool initSamurai=[] {
    kits[Samurai]={
        {upgrade("侍刀斩",2,0,31),upgrade("侍刀斩",3,0,32,3),upgrade("默思",2,1,28),
         upgrade("胁差击",1,2,30),upgrade("胁差击",2,2,29,3),upgrade("武道",2,3,27),
         upgrade("政宗后裔",2,4,26),upgrade("叶隐",2,5,25),upgrade("千仞无枝",3,7,24),
         actionCard("死而后已",1,18,AttackBoost,"投 5 骰，每把武士刀增加 1 点伤害，并施加一枚耻辱。"),
         actionCard("玉碎",1,19,AttackBoost,"投一骰。武士刀增加 2 点伤害，头盔施加 2 耻辱，旭日获得反击。"),
         actionCard("永不后退",1,20,MainAction,"获得反击。"),
         actionCard("舍生奉公",1,21,MainAction,"获得 2 荣耀。"),
         actionCard("屈节辱命",1,22,MainAction,"对一名对手施加 2 耻辱。"),
         actionCard("剑圣",0,23,MainAction,"投一骰。旭日获得反击和 2 荣耀，否则抽一张牌。")},
        {"侍刀斩","默思","胁差击","武道","政宗后裔","叶隐","武士道","千仞无枝","将军令"},
        3,{6,4,8,12,17,14,15,16,13,1,33,7,11,3,2,5,10,9},"honor"};
    tokens["honor"]={"荣耀","攻击时花费一枚增加 1 点伤害，或同时花费两枚增加 3 点伤害。",Samurai,2,45};
    tokens["dishonor"]={"耻辱","发动造成伤害的进攻能力时，移除所有耻辱，每枚减少 1 点攻击伤害。终极伤害不减少。",Samurai,2,61};
    tokens["riposte"]={"反击","受到进攻投掷造成的非终极攻击伤害时，花费并投一骰。对攻击者造成点数一半的伤害，向上取整。",Samurai,1,2};
    return true;
}();
}
void Game::samuraiMoves(vector<Strings>& out){
    FaceCounts f(natural());
    int blade=f(1,3),helm=f(4,5);
    SkillList mv{Samurai,out};
    if(blade>=3)mv(0,blade);
    if(blade>=2 && helm>=3)mv(1);
    if(up(active,1) && helm>=3)mv(1,1,"自省");
    if(blade>=2 && f[6]>=2)mv(2);
    if(straight()>=4)mv(3);
    if(straight()==5)mv(4);
    if(up(active,4) && blade && helm && f[6])mv(4,1,"军令在身");
    if(f[6]>=4)mv(5);
    if(up(active,5) && f[6]>=3)mv(5,1,"常住死身");
    if(f[6]==5)mv(8);
}
void Game::samuraiSkill(){
    int a=active,d=1-a,k=skill[4]-'0',t=tier(a,k);
    bool better=t>=2;
    switch(k){
    case 0:
        if(better && FaceCounts(faces).same>=6-t)add(d,"dishonor");
        startAttack(sub+2+better);break;
    case 1:
        add(d,"dishonor",1+better);
        if(sub)stage(After,a);
        else startAttack(7+better);
        break;
    case 2:
        add(a,"riposte");
        if(t==3)add(d,"dishonor");
        startAttack(3+better,Kind::Undefendable);break;
    case 3:
        add(a,"honor");startAttack(6+2*better);break;
    case 4:
        if(sub){add(a,"riposte");stage(After,a);break;}
        rollFor(a,4+better,[=](Cards v){
            FaceCounts f(v);
            if(f[6])add(a,"riposte");
            if(f(4,5))add(d,"dishonor",f(4,5));
            startAttack(7+f(1,3));
        });break;
    case 5:
        add(a,"honor");add(d,"dishonor",2);
        if(!sub)add(a,"riposte");
        startAttack(sub?2:5+2*better,Kind::Undefendable);break;
    case 8:
        ultimate=true;add(a,"honor");add(d,"dishonor",2);
        startAttack(13,Kind::Ultimate);break;
    }
}
void Game::samuraiDefense(int d){
    FaceCounts f(faces);
    counter(d,f(1,3));
    exchange.incoming[d].block(f(4,5)+2*(f[6]>0),"千仞无枝");
    if(!up(d,7)){
        if(f[6])add(d,"riposte");
        else if(!f(4,5))add(d,"dishonor");
    }
}
void Game::samuraiCard(int a,int id,bool options,vector<Move> &out,Move){
    int d=1-a;
    if(options){
        if(id<30?attackBoost(a):mainAction(a))out.push_back({id,"打出"});
        return;
    }
    string name=cardInfo(Samurai,id).name;
    if(id==28)rollFor(a,5,name,[=](Cards v){
        exchange.incoming[d].modify(FaceCounts(v)(1,3),name);
        add(d,"dishonor");
    });
    if(id==29)rollFor(a,1,name,[=](Cards v){
        if(v[0]<=3)exchange.incoming[d].modify(2,name);
        else if(v[0]<=5)add(d,"dishonor",2);
        else add(a,"riposte");
    });
    if(id==30)add(a,"riposte");
    if(id==31)add(a,"honor",2);
    if(id==32)add(d,"dishonor",2);
    if(id==33)rollFor(a,1,name,[=](Cards v){
        if(v[0]==6){add(a,"riposte");add(a,"honor",2);}
        else draw(a,1);
    });
}
void Game::samuraiActions(int a){
    if(attackBoost(a)){
        for(int n=countStatus(a,"honor");n>0;--n){
            int extra=n==2?3:1;
            offerCost("honor",n,"荣耀 ×"+to_string(n)+" · 攻击 +"+to_string(extra),[=]{
                p[a].lostStatus("honor",n);
                exchange.incoming[1-a].modify(extra,"荣耀");
            });
        }
    }
    const auto &hit=exchange.incoming[a];
    if(a!=active && phase==Final && bursts.empty() && countStatus(a,"riposte") &&
       hit.attack && hit.preventable() && hit.total()>0){
        offerCost("riposte",1,"反击 · 投一骰反伤一半点数",[=]{
            p[a].lostStatus("riposte",1);
            rollFor(a,1,"反击",[=](Cards v){
                auto &ret=exchange.incoming[1-a];
                ret.attack=false;
                ret.amount+=(v[0]+1)/2;
                note("反击 · 增加 "+to_string((v[0]+1)/2)+" 点");
            });
        });
    }
}
