#include "../../core/game.h"

namespace {
const string robotKey[]={"healBot","shockBot","nanoBot"};
const string robotName[]={"治疗机器人","电能机器人","纳米机器人"};
const bool initArtificer=[]{
    kits[Artificer]={
        {upgrade("扳手攻击",1,0,27),upgrade("灵感突现",2,1,25),upgrade("电路图",1,2,26),
         upgrade("唤醒机械",2,3,24),upgrade("电能脉冲",2,4,23),upgrade("超频运行",2,5,22),
         upgrade("收集配件",2,6,28),upgrade("稍作调整",3,7,21),
         actionCard("合成大师",0,18,MainAction,"投一骰。电能获得 5 合成器，否则抽一张牌。"),
         actionCard("机械的反击",1,19,ReceiveHit,"防止 2 点此次攻击伤害，对攻击者施加纳米爆弹。"),
         actionCard("电弧盾",0,20,ReceiveHit,"防止 2 点此次攻击伤害。也可花 1 合成器改为防止 3 点。"),
         actionCard("超高电压",1,29,InstantAction,"获得 2 合成器。"),
         actionCard("纳米袭击",1,30,InstantAction,"施加一枚纳米爆弹。"),
         actionCard("万能电流",0,31,InstantAction,"投一骰。扳手获得 2 CP，齿轮获得 1 合成器，电能施加纳米爆弹。"),
         actionCard("这玩意儿真棒",0,32,InstantAction,"投一骰，获得点数一半的合成器，向上取整。")},
        {"扳手攻击","灵感突现","电路图","唤醒机械","电能脉冲","超频运行","收集配件","稍作调整","最大能量"},
        4,{6,4,8,12,17,14,15,16,13,1,33,7,11,3,2,5,10,9},"synth"};
    tokens["synth"]={"合成器","主要阶段花 2 枚制造机器人，花 3 枚升级。基础机器人激活花 2 枚，高级花 1 枚。收集配件可随时花 4 枚施加纳米爆弹。",Artificer,7,48};
    tokens["nano"]={"纳米爆弹","维持时每枚各投一骰，6 移除该枚。纳米机器人引爆双方全部爆弹，1 / 2 / 3 枚分别造成 1 / 3 / 5 点伤害。",Artificer,3,65};
    const string effects[]={"即将承受至少 6 点攻击伤害时投一骰。扳手治疗 1 点，否则治疗 2 点。每回合至多激活两次。",
        "使本次攻击增加 3 点伤害。每回合至多激活一次。",
        "自己维持时可引爆双方全部纳米爆弹。每回合至多激活一次。"};
    for(int k=0;k<3;k++)for(int t=0;t<2;t++){
        tokens[robotKey[k]+(t?"2":"")]={(t?"高级":"基础")+robotName[k],
            "同伴。激活花费 "+to_string(2-t)+" 合成器。"+effects[k],Artificer,1,31+2*k+t,false,false};
    }
    return true;
}();
}
int Game::robot(int a,int k){
    return countStatus(a,robotKey[k]+"2")?2:countStatus(a,robotKey[k]);
}
void Game::makeRobot(int a,int k,bool advanced){
    if(advanced)p[a].setStatus(robotKey[k],0);
    add(a,robotKey[k]+(advanced?"2":""));
}
void Game::fireRobot(int a,int k,Task done){
    ++flags[a][robotKey[k]];
    note(p[a].name+" 激活"+robotName[k]);
    if(k==0){
        rollFor(a,1,robotName[k],[=](Cards v){
            int n=1+(v[0]>=4);
            if(phase>=Attack && phase<=Final)exchange.healing[a]+=n;
            else p[a].healHP(n);
            note("治疗机器人 · 治疗 "+to_string(n)+" 点");
            if(done)done();
        });return;
    }
    if(k==1)exchange.incoming[1-a].modify(3,robotName[k]);
    else{
        for(int i:{a,1-a}){
            int n=countStatus(i,"nano");
            if(!n)continue;
            p[i].setStatus("nano",0);
            int damage=2*n-1;
            note(p[i].name+" 引爆 "+to_string(n)+" 枚纳米爆弹");
            if(maintaining)upkeepDelta[i]-=damage;
            else if(i!=a)exchange.incoming[i].modify(damage,"纳米爆弹");
            else {auto &hit=exchange.incoming[a];hit.attack=false;hit.amount+=damage;}
        }
    }
    if(done)done();
}
// 免费激活仍须拥有该机器人，受每回合激活次数和本次不能重复选择的限制。
void Game::freeRobots(int a,int remaining,int used){
    if(!remaining || phase!=Attack)return;
    vector<Option> opts;
    for(int k=0;k<3;k++){
        if(!robot(a,k) || (used&(1<<k)) || flags[a][robotKey[k]]>=1+(k==0))continue;
        if(k==2 && !countStatus(a,"nano") && !countStatus(1-a,"nano"))continue;
        opts.push_back({tokens.at(robotKey[k]+(robot(a,k)==2?"2":"")).name,[=]{
            fireRobot(a,k,[=]{freeRobots(a,remaining-1,used|(1<<k));});
        }});
    }
    if(opts.empty())return;
    opts.push_back({"完成",[]{}});
    ask(a,"免费激活 · 还可选 "+to_string(remaining)+" 个不同机器人",std::move(opts));
}
void Game::robotUpkeep(int i,int k){
    auto next=[=]{continueMaintenance(i);};
    if(k==11){
        if(up(i,6))rollFor(i,1,"收集配件",[=](Cards v){add(i,"synth",1+(v[0]>=4));next();});
        else {add(i,"synth");next();}
        return;
    }
    if(k==12){
        if(!countStatus(i,"nano"))return next();
        rollFor(i,1,"纳米爆弹",[=](Cards v){
            if(v[0]==6)removeOne(i,"nano");
            next();
        });return;
    }
    int n=countStatus(i,"synth"),cost=3-robot(i,2);
    vector<Option> opts;
    if(n>=4 && countStatus(1-i,"nano")<3)
        opts.push_back({"花 4 合成器 · 施加纳米爆弹",[=]{
            p[i].lostStatus("synth",4);add(1-i,"nano");robotUpkeep(i,k);
        }});
    if(robot(i,2) && !flags[i]["nanoBot"] && n>=cost && (countStatus(i,"nano") || countStatus(1-i,"nano")))
        opts.push_back({"花 "+to_string(cost)+" 合成器 · 引爆全部纳米爆弹",[=]{
            p[i].lostStatus("synth",cost);fireRobot(i,2,next);
        }});
    if(opts.empty())return next();
    opts.push_back({"跳过",next});
    ask(i,"收集配件 · "+to_string(n)+" 合成器",std::move(opts));
}
void Game::artificerActions(int a){
    if(heroes[a]!=Artificer || stunned(a))return;
    int n=countStatus(a,"synth");
    if(!n)return;
    if(n>=4 && countStatus(1-a,"nano")<3)
        offerCost("synth",4,"收集配件 · 施加纳米爆弹",[=]{
            p[a].lostStatus("synth",4);add(1-a,"nano");
        });
    if(mainAction(a)){
        for(int k=0;k<3;k++){
            int level=robot(a,k),cost=2+level;
            if(level>=2 || n<cost)continue;
            offerCost("synth",cost,(level?"升级":"制造")+robotName[k]+" · "+to_string(cost)+" 合成器",[=]{
                p[a].lostStatus("synth",cost);makeRobot(a,k,level>0);
            });
        }
    }
    if(rollDone || !bursts.empty())return;
    auto &hit=exchange.incoming[a];
    if(attackBoost(a) && robot(a,1) && !flags[a]["shockBot"]){
        int cost=3-robot(a,1);
        if(n>=cost)offerCost("synth",cost,"电能机器人 · 攻击 +3",[=]{p[a].lostStatus("synth",cost);fireRobot(a,1,{});});
    }
    if(phase==Final && a!=active && hit.attack && hit.total()>=6 && robot(a,0) && flags[a]["healBot"]<2){
        int cost=3-robot(a,0);
        if(n>=cost)offerCost("synth",cost,"治疗机器人 · 投一骰治疗",[=]{p[a].lostStatus("synth",cost);fireRobot(a,0,{});});
    }
}
void Game::artificerMoves(vector<Strings>& out){
    FaceCounts f(natural());
    int w=f(1,3),gear=f(4,5);
    SkillList mv{Artificer,out};
    if(w>=3)mv(0,w);
    if(w>=2 && gear>=3)mv(1);
    if(up(active,1) && w>=2 && gear>=2 && (robot(active,0)+robot(active,1)+robot(active,2)<6))mv(1,1,"从头构建");
    if(gear>=3 && f[6])mv(2);
    if(straight()>=4)mv(3);
    if(up(active,3) && w>=3 && f[6])mv(3,1,"精密制造");
    if(straight()==5)mv(4);
    if(up(active,4) && w && gear>=2 && f[6])mv(4,1,"机械大军");
    if(f[6]>=4)mv(5);
    if(up(active,5) && f[6]>=3)mv(5,1,"能量提升");
    if(f[6]==5)mv(8);
}
void Game::artificerSkill(){
    int a=active,d=1-a,k=skill[4]-'0';
    bool better=up(a,k);
    switch(k){
    case 0:{
        int base=sub+better;
        auto play=[=](int n){
            if(n==3)p[a].lostStatus("synth",1);
            rollFor(a,n,"扳手攻击",[=](Cards v){
                FaceCounts f(v);
                add(a,"synth",f[6]);startAttack(base+(f(1,3)>0)+2*(f(4,5)>0));
            });
        };
        if(countStatus(a,"synth"))ask(a,"扳手攻击",{{"投一骰",[=]{play(1);}},{"花 1 合成器 · 投三骰",[=]{play(3);}}});
        else play(1);
        break;
    }
    case 1:
        if(sub){
            vector<Option> opts;
            for(int i=0;i<3;i++)if(robot(a,i)<2)
                opts.push_back({"高级"+robotName[i],[=]{makeRobot(a,i,true);stage(After,a);}});
            ask(a,"从头构建 · 免费制造或升级",std::move(opts));break;
        }
        add(a,"synth",3);startAttack(7+better);break;
    case 2:
        if(better)p[a].addCP(2);
        draw(a,2);p[a].healHP(2);add(a,"synth",4);stage(After,a);break;
    case 3:
        if(sub){add(a,"synth",5);stage(After,a);break;}
        add(a,"synth");add(d,"nano",1+better);startAttack(7);break;
    case 4:
        if(sub){
            int n=5;for(int i=0;i<3;i++)n+=robot(a,i)>0;
            startAttack(n);break;
        }
        if(better)add(a,"synth",2);
        add(d,"nano");startAttack(9);freeRobots(a,1);break;
    case 5:
        if(sub){add(d,"nano",3);stage(After,a);break;}
        if(better)add(d,"nano");
        startAttack(6,Kind::Undefendable);freeRobots(a,2);break;
    case 8:
        ultimate=true;add(a,"synth",2);add(d,"nano");
        startAttack(10,Kind::Ultimate);freeRobots(a,2);break;
    }
}
void Game::artificerDefense(int d){
    FaceCounts f(faces);
    bool better=up(d,7);
    if(better && f(1,3)>=2)counter(d,1);
    add(d,"synth",f(4,5));add(1-d,"nano",better?f[6]:int(f[6]>0));
}
void Game::artificerCard(int a,int id,bool options,vector<Move> &out,Move m){
    int d=1-a;
    if(options){
        if(id>=30 || (id==27 && mainAction(a)))out.push_back({id,"打出"});
        if((id==28 || id==29) && phase==Final && a!=active && exchange.incoming[a].attack && exchange.incoming[a].preventable()){
            out.push_back({id,"防止 2 点"});
            if(id==29 && countStatus(a,"synth"))out.push_back({id,"花 1 合成器 · 防止 3 点",1});
        }
        return;
    }
    string name=cardInfo(Artificer,id).name;
    if(id==27)rollFor(a,1,name,[=](Cards v){if(v[0]==6)add(a,"synth",5);else draw(a,1);});
    if(id==28){exchange.incoming[a].block(2,name);add(d,"nano");}
    if(id==29){if(m.x)p[a].lostStatus("synth",1);exchange.incoming[a].block(2+m.x,name);}
    if(id==30)add(a,"synth",2);
    if(id==31)add(d,"nano");
    if(id==32)rollFor(a,1,name,[=](Cards v){
        if(v[0]<=3)p[a].addCP(2);else if(v[0]<=5)add(a,"synth");else add(d,"nano");
    });
    if(id==33)rollFor(a,1,name,[=](Cards v){add(a,"synth",(v[0]+1)/2);});
}
