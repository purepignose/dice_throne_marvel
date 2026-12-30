#include "../../core/game.h"

namespace {
const bool initHuntress=[] {
    kits[Huntress]={
        {upgrade("野性之力",2,0,32),upgrade("野兽本能",2,1,29),upgrade("蛮荒之力",2,2,31),
         upgrade("猛击之力",2,3,27),upgrade("追猎潜袭",2,4,28),upgrade("巨兽之力",2,5,26),
         upgrade("生命复苏",2,6,30),upgrade("情同骨肉",2,7,25),upgrade("情同骨肉",4,7,24,3),
         actionCard("原始咆哮",0,18,MainAction,"投一骰。剑齿虎治疗妮拉 4 点，否则抽一张牌。"),
         actionCard("重整旗鼓",1,19,InstantAction,"获得妮拉之系。"),
         actionCard("伺机待发",0,20,AttackBoost,"投一骰。长矛、利爪、剑齿虎分别增加 1、2、3 点伤害，魂之羁绊治疗妮拉 1 点。"),
         actionCard("飞扑",0,21,AttackBoost,"投五骰，每根长矛增加 1 点伤害。有利爪施加流血。"),
         actionCard("野蛮爪击",1,22,MainAction,"选择一名玩家，投一骰。利爪或剑齿虎施加 2 流血，否则施加 1 流血。"),
         actionCard("血脉相承",1,23,MainAction,"投三骰，治疗妮拉 1 点。每个魂之羁绊再治疗 1 点，每个剑齿虎再治疗 2 点。")},
        {"野性之力","野兽本能","蛮荒之力","猛击之力","追猎潜袭","巨兽之力","生命复苏","情同骨肉","丛林狂怒"},
        3,{6,4,8,12,17,14,15,16,13,1,33,7,11,3,2,5,10,9},"nyra"};
    tokens["bond"]={"妮拉之系","花费可治疗妮拉 2 点。妮拉激活时可在防御前花费，放弃防御投掷并自由分配本次非终极攻击的伤害。",Huntress,1,47};
    tokens["bleed"]={"流血","维持阶段每枚各投一骰。1–4 受到 1 点伤害，5–6 移除该枚流血。",Huntress,2,0};
    tokens["nyra"]={"妮拉","激活的同伴。女猎手发动的攻击增加 2 点伤害。受到非终极攻击时可放弃防御，让妮拉承受全部伤害。",Huntress,7,0,false,false,"nyra"};
    tokens["nyraDown"]={"妮拉倒下","维持阶段开始时若至少有 5 点生命，妮拉重新激活。否则只治疗妮拉 1 点。",Huntress,7,0,false,false,"nyra_down"};
    return true;
}();
}
void Game::nyraHealth(int i,int change){
    if(heroes[i]!=Huntress)return;
    int old=nyraHP[i];
    nyraHP[i]=clamp(old+change,0,7);
    if(change<0)note(p[i].name+" · 妮拉承受 "+to_string(-change)+" 点伤害");
    if(nyraHP[i]>old)note(p[i].name+" · 妮拉恢复 "+to_string(nyraHP[i]-old)+" 点生命");
    if(!nyraHP[i] && nyraActive[i]){
        nyraActive[i]=false;note(p[i].name+" · 妮拉倒下");
    }
}
void Game::nyraChoice(int d){
    auto &hit=exchange.incoming[d];
    bool defense=hit.canDefend();
    vector<Option> opts;
    if(defense)opts.push_back({"情同骨肉 · 防御投掷",[=]{beginDefense(d);},d,"slot7"});
    else opts.push_back({"女猎手承受伤害",[=]{stage(Final,active);}});
    opts.push_back({"妮拉承受全部伤害",[=]{
        flags[d]["nyraShield"]=1;stage(Final,active);
    }});
    if(countStatus(d,"bond")){
        opts.push_back({"妮拉之系 · 分配伤害",[=]{
            contestProtection(d,"bond",[=]{
                p[d].lostStatus("bond",1);
                flags[d]["nyraShield"]=2;
                stage(Final,active);
            },[=]{nyraChoice(d);});
        }});
        opts.back().spend="bond";opts.back().quantity=1;
    }
    ask(d,"妮拉 "+to_string(nyraHP[d])+" / 7 · 预计 "+to_string(hit.total()+exchange.collateral[d])+" 点伤害",std::move(opts));
}
// 所有减伤、减半和附属伤害都已确定，再交给妮拉。超出她生命值的伤害不会溢出给女猎手。
bool Game::nyraRedirect(int d){
    int mode=flags[d]["nyraShield"];
    if(!mode)return false;
    auto &hit=exchange.incoming[d];
    int amount=hit.total()+exchange.collateral[d];
    if(mode==2 && amount>0){
        vector<Option> opts;
        for(int n=0;n<=amount;n++){
            opts.push_back({"女猎手 "+to_string(amount-n)+"  ·  妮拉 "+to_string(n),[=]{
                flags[d]["nyraShield"]=3;
                flags[d]["nyraShare"]=n;
                resolve();
            }});
        }
        ask(d,"妮拉之系 · 分配 "+to_string(amount)+" 点伤害",std::move(opts));
        return true;
    }
    int shared=mode==1?amount:flags[d]["nyraShare"];
    flags[d]["nyraShield"]=flags[d]["nyraShare"]=0;
    if(shared>0){
        nyraHealth(d,-shared);
        int side=min(shared,exchange.collateral[d]);
        exchange.collateral[d]-=side;
        hit.redirected=shared-side;
    }
    return false;
}
void Game::huntressActions(int a){
    if(!stunned(a) && countStatus(a,"bond") && heroes[a]==Huntress && nyraHP[a]<7){
        offerCost("bond",1,"妮拉之系 · 治疗妮拉 2 点",[=]{
            p[a].lostStatus("bond",1);nyraHealth(a,2);
        });
    }
}
void Game::huntressMoves(vector<Strings>& out){
    FaceCounts f(natural());
    int spear=f(1,2),claw=f(3,4);
    SkillList mv{Huntress,out};
    if(spear>=3)mv(0,spear);
    if(spear>=3 && f[5])mv(1);
    if(up(active,1) && spear>=2 && f[6])mv(1,1,"挥爪");
    if(claw>=3 && f[6])mv(2);
    if(up(active,2) && claw>=2 && f[6])mv(2,1,"狩猎");
    if(straight()>=4)mv(3,0,"猛击之力 · 小顺");
    if(straight()==5)mv(3,1,"猛击之力 · 大顺");
    if(spear>=2 && claw>=2 && f[5])mv(4);
    if(up(active,4) && spear && claw && f[6])mv(4,1,"割喉");
    if(f[6]>=4)mv(5);
    if(up(active,5) && f[6]>=3)mv(5,1,"凶狠注视");
    if(f[5]>=2)mv(6);
    if(f[6]==5)mv(8);
}
void Game::huntressSkill(){
    int a=active,d=1-a,k=skill[4]-'0';
    bool better=up(a,k);
    switch(k){
    case 0:
        if(better && FaceCounts(faces).same>=4)add(d,"bleed");
        startAttack(sub+better);break;
    case 1:
        if(sub){add(d,"bleed");stage(After,a);break;}
        add(a,"bond");startAttack(2+better,Kind::Undefendable);break;
    case 2:
        if(sub){add(d,"bleed");startAttack(3);break;}
        rollFor(a,1,[=](Cards v){
            int f=v[0];
            if(f==6)add(d,"bleed");
            if(f==5)add(a,"bond");
            startAttack(4+better+(f<=2?1:f<=4?2:0));
        });break;
    case 3:
        add(d,"bleed",1+sub);startAttack(4+3*sub+better);break;
    case 4:
        if(sub){add(d,"bleed",2);stage(After,a);break;}
        nyraHealth(a,1);startAttack(5+better);break;
    case 5:
        nyraHealth(a,1);
        if(sub){add(d,"bleed",2);stage(After,a);break;}
        startAttack(5+better,Kind::Undefendable);break;
    case 6:
        add(a,"bond");
        nyraHealth(a,better?2*FaceCounts(natural())[5]:3);
        stage(After,a);break;
    case 8:
        ultimate=true;add(a,"bond");add(d,"bleed",2);startAttack(12,Kind::Ultimate);break;
    }
}
void Game::huntressDefense(int d){
    FaceCounts f(faces);
    int n=tier(d,7)==3?f(1,2)+f[6]:int(f(1,2)>0);
    nyraHealth(d,f[5]);
    if(nyraActive[d] && f(3,4))n+=2;
    counter(d,n);
}
void Game::huntressCard(int a,int id,bool options,vector<Move> &out,Move){
    int d=1-a;
    if(options){
        if(id==29 || ((id==30 || id==31)?attackBoost(a):mainAction(a)))out.push_back({id,"打出"});
        return;
    }
    string name=cardInfo(Huntress,id).name;
    if(id==28)rollFor(a,1,name,[=](Cards v){
        if(v[0]==6)nyraHealth(a,4);else draw(a,1);
    });
    if(id==29)add(a,"bond");
    if(id==30)rollFor(a,1,name,[=](Cards v){
        int f=v[0];
        if(f==5)nyraHealth(a,1);
        else exchange.incoming[d].modify(f<=2?1:f<=4?2:3,name);
    });
    if(id==31)rollFor(a,5,name,[=](Cards v){
        FaceCounts f(v);
        exchange.incoming[d].modify(f(1,2),name);
        if(f(3,4))add(d,"bleed");
    });
    if(id==32)targetHero(a,name+" · 施加流血",[=](int i){
        rollFor(a,1,name,[=](Cards v){add(i,"bleed",1+(v[0]>=3 && v[0]!=5));});
    });
    if(id==33)rollFor(a,3,name,[=](Cards v){
        FaceCounts f(v);nyraHealth(a,1+f[5]+2*f[6]);
    });
}
