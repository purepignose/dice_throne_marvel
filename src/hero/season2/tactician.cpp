#include "../../core/game.h"

namespace {
const bool initTactician=[] {
    kits[Tactician]={
        {upgrade("军刀突刺",1,0,32),upgrade("接敌运动",2,1,29),upgrade("地毯式轰炸",2,2,30),
         upgrade("包夹侧翼",2,3,28),upgrade("开拓战场",2,4,27),upgrade("战略转移",2,5,26),
         upgrade("战争贩子",2,6,31),upgrade("反制措施",3,7,25),upgrade("反制措施",5,7,24,3),
         actionCard("占得上风",0,18,MainAction,"投一骰。勋章获得 4 战术优势，否则抽一张牌。"),
         actionCard("埋伏",1,19,InstantAction,"获得 2 战术优势。"),
         actionCard("脱战",0,20,ReceiveHit,"被攻击后投一骰。军刀反伤 2 点，旗帜防止 3 点，勋章获得守护。"),
         actionCard("佯装撤退",2,21,ReceiveHit,"防止 3 点伤害，并对攻击者施加紧缚。"),
         actionCard("作战室",1,22,MainAction,"投一骰，获得点数一半的战术优势，向上取整。"),
         actionCard("战略防御",2,23,MainAction,"选择一名玩家获得守护。")},
        {"军刀突刺","接敌运动","地毯式轰炸","包夹侧翼","开拓战场","战略转移","战争贩子","反制措施","制胜高地"},
        4,{6,4,8,12,17,14,15,16,13,1,33,7,11,3,2,5,10,9},"advantage"};
    tokens["advantage"]={"战术优势","花 1 枚获得 1 CP 或重投自己的一骰，3 枚抽牌或施加锁定，4 枚获得守护。自己的主要阶段也可花 4 枚转移一个状态。",Tactician,5,46};
    tokens["constrict"]={"紧缚","下次进攻投掷少一次机会，阶段结束移除。可在此之前随时支付 1 CP 移除并恢复这次机会。",Tactician,1,62};
    return true;
}();
}
void Game::tacticianMoves(vector<Strings>& out){
    FaceCounts f(natural());
    int blade=f(1,3),banner=f(4,5);
    SkillList mv{Tactician,out};
    if(blade>=3)mv(0,blade);
    if(blade>=3 && f[6]>=2)mv(1);
    if(up(active,1) && blade>=3 && banner)mv(1,1,"间接接敌");
    if(blade>=2 && f[6]>=2)mv(2);
    if(up(active,2) && banner>=4)mv(2,1,"制定战略");
    if(straight()>=4)mv(3);
    if(straight()==5)mv(4);
    if(up(active,4) && blade && banner>=2 && f[6])mv(4,1,"全面封锁");
    if(f[6]>=4)mv(5);
    if(up(active,5) && f[6]>=3)mv(5,1,"前期侦察");
    if(blade && banner>=3)mv(6);
    if(f[6]==5)mv(8);
}
void Game::tacticianSkill(){
    int a=active,d=1-a,k=skill[4]-'0';
    bool better=up(a,k);
    switch(k){
    case 0:
        if(better && FaceCounts(faces).same>=3)add(d,"constrict");
        startAttack(sub+1+better);break;
    case 1:
        if(sub){add(a,"advantage",2);startAttack(2,Kind::Undefendable);break;}
        if(better)add(a,"advantage");
        add(d,"constrict");startAttack(7);break;
    case 2:
        if(sub){add(a,"advantage",3);draw(a,2);stage(After,a);break;}
        add(a,"advantage",1+better);
        independent(d,2,[=]{stage(After,a);});break;
    case 3:
        add(a,"advantage",1+better);startAttack(6);break;
    case 4:
        add(d,"constrict");
        if(sub){draw(a,2);stage(After,a);break;}
        add(a,"advantage",2+better);startAttack(9);break;
    case 5:
        add(a,"advantage",5);
        if(sub){stage(After,a);break;}
        if(better)add(d,"constrict");
        startAttack(5,Kind::Undefendable);break;
    case 6:
        add(a,"advantage",1+better);
        rollFor(a,1,"战争贩子",[=](Cards v){
            flags[a]["comboNow"]=1;
            if(v[0]<=3){startAttack(5+better);return;}
            if(v[0]<=5)add(a,"advantage",4-better);
            else draw(a,1);
            clearSeal(a);
            independent(a,clearVines(),[=]{finishAttack();});
        });break;
    case 8:
        ultimate=true;
        add(d,"target");add(d,"constrict");
        ++p[a].limits["advantage"];
        add(a,"advantage",p[a].limits["advantage"]-countStatus(a,"advantage"));
        startAttack(12,Kind::Ultimate);break;
    }
}
void Game::tacticianDefense(int d){
    FaceCounts f(faces);
    counter(d,(f(1,3)/2)*(1+(tier(d,7)==3)));
    exchange.incoming[d].block(f(4,5),"反制措施");
    add(d,"advantage",f[6]);
}
void Game::tacticianCard(int a,int id,bool options,vector<Move> &out,Move){
    int d=1-a;
    if(options){
        if(id==29 || ((id==30 || id==31) ? (a!=active && phase==Final &&
           exchange.incoming[a].attack && exchange.incoming[a].preventable()):mainAction(a)))
            out.push_back({id,"打出"});
        return;
    }
    string name=cardInfo(Tactician,id).name;
    if(id==28)rollFor(a,1,name,[=](Cards v){
        if(v[0]==6)add(a,"advantage",4);else draw(a,1);
    });
    if(id==29)add(a,"advantage",2);
    if(id==30)rollFor(a,1,name,[=](Cards v){
        if(v[0]<=3){
            exchange.incoming[d].attack=false;
            exchange.incoming[d].amount+=2;
        }else if(v[0]<=5)exchange.incoming[a].block(3,name);
        else add(a,"guard");
    });
    if(id==31){exchange.incoming[a].block(3,name);add(d,"constrict");}
    if(id==32)rollFor(a,1,name,[=](Cards v){add(a,"advantage",(v[0]+1)/2);});
    if(id==33)targetHero(a,"战略防御 · 获得守护",[=](int i){add(i,"guard");});
}
// 转移的是原有的一枚。诡计多端的来源、光束的获取时间和气的防护限制由原状态逻辑维护。
vector<Game::Option> Game::transferChoices(int a){
    vector<Option> choices;
    for(int i:{a,1-a}){
        auto entry=[&](string key,string label,int owner=-1){
            if(countStatus(i,key)<=(i==a && key=="advantage"?4:0))return;
            if((key=="bomb1" || key=="bomb2") && countStatus(1-i,"bomb1")+countStatus(1-i,"bomb2")>=2)return;
            choices.push_back({p[i].name+" · "+label,[=]{
                p[a].lostStatus("advantage",4);
                if(owner>=0){
                    auto &src=trickOwners[i];
                    src.erase(find(src.begin(),src.end(),owner));
                    p[i].lostStatus(key,1);
                    trick(1-i,1,owner);
                }else{
                    removeOne(i,key);
                    add(1-i,key);
                }
            }});
        };
        for(auto &[key,t]:tokens){
            if(!t.movable || !t.removable)continue;
            if(key=="trick"){
                for(int owner:set<int>(trickOwners[i].begin(),trickOwners[i].end()))
                    entry(key,t.name+" · 来源"+p[owner].name,owner);
            }else entry(key,t.name);
        }
        entry(energy,"动能");
    }
    return choices;
}
void Game::tacticianActions(int a){
    if(stunned(a))return;
    if(countStatus(a,"constrict") && p[a].cp>0)
        offerCost("cp",1,"紧缚 · 支付 1 CP 解除",[=]{
            p[a].spendCP(1);removeOne(a,"constrict");
            if(a==active && flags[a]["tightRoll"] && (phase==Roll || phase==Declare)){
                ++rolls;flags[a]["tightRoll"]=0;
            }
        });
    int n=countStatus(a,"advantage");
    if(!n)return;
    if(p[a].cp<p[a].cp_max)
        offerCost("advantage",1,"战术优势 · 获得 1 CP",[=]{
            p[a].lostStatus("advantage",1);p[a].addCP(1);
        });
    if(diceOpen() && a==roller){
        for(int k=0;k<int(faces.size());++k){
            auto &o=offerCost("advantage",1,"战术优势 · 重投骰 "+to_string(k+1),[=]{
                p[a].lostStatus("advantage",1);edit(0,k,0);
            });
            o.diceMask=1<<k;
        }
    }
    if(n>=3){
        offerCost("advantage",3,"战术优势 · 抽一张牌",[=]{
            p[a].lostStatus("advantage",3);draw(a,1);
        });
        if(!countStatus(1-a,"target"))
            offerCost("advantage",3,"战术优势 · 施加锁定",[=]{
                p[a].lostStatus("advantage",3);add(1-a,"target");
            });
    }
    if(n>=4){
        if(!countStatus(a,"guard"))
            offerCost("advantage",4,"战术优势 · 获得守护",[=]{
                p[a].lostStatus("advantage",4);add(a,"guard");
            });
        if(mainAction(a) && !transferChoices(a).empty())
            offerCost("advantage",4,"战术优势 · 转移一个状态",[=]{
                ask(a,"转移一个状态",transferChoices(a));
            });
    }
}
void Game::advantageOverflow(int a){
    int &n=flags[a]["excessAdvantage"];
    if(!n || stunned(a))return;
    int room=p[a].limits["advantage"]-countStatus(a,"advantage");
    int take=min(room,n);
    n-=take;
    if(take)add(a,"advantage",take);
    if(!n)return;
    auto saved=std::move(actions);
    actions.clear();
    tacticianActions(a);
    vector<Option> spend;
    for(auto &o:actions)if(o.spend=="advantage" && !o.diceMask)spend.push_back(std::move(o));
    actions=std::move(saved);
    if(spend.empty()){n=0;return;}
    spend.push_back({"保留已有标记",[=]{flags[a]["excessAdvantage"]=0;}});
    ask(a,"战术优势已满 · 可先花费再补 "+to_string(n)+" 枚",std::move(spend));
}
