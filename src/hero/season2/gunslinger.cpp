#include "../../core/game.h"

namespace {
const bool initGunslinger = [] {
    kits[Gunslinger] = {
        {upgrade("左轮手枪",2,0,28), upgrade("寻找掩护",2,1,23), upgrade("赏金猎人",1,2,27),
         upgrade("绝命对枪",2,3,26), upgrade("绝命对枪",3,3,25,3), upgrade("花式射击",2,4,24),
         upgrade("死亡之眼",2,5,22), upgrade("快速拔枪",2,6,29), upgrade("决斗",3,7,21),
         actionCard("吃枪子儿吧",1,18,AttackBoost,"投 5 骰，每颗子弹增加 1 点伤害。至少 4 颗子弹时施加倒地。"),
         actionCard("狂野西部",1,19,AttackBoost,"花费重新装弹并停骰后，重投该骰一次，额外增加 1 点伤害。"),
         actionCard("俄罗斯轮盘",1,20,MainAction,"指定一名玩家，投一骰。子弹造成 2 点独立伤害，冲刺施加倒地，靶心施加悬赏。"),
         actionCard("捉拿归案",2,30,MainAction,"对一名对手施加悬赏。"),
         actionCard("转动轮盘",1,31,MainAction,"获得一枚重新装弹。"),
         actionCard("跑轰",0,32,MainAction,"投一骰。靶心对对手施加悬赏和倒地，否则抽一张牌。")},
        {"左轮手枪","寻找掩护","赏金猎人","绝命对枪","花式射击","死亡之眼","快速拔枪","决斗","枪林弹雨"},
        1, {6,4,8,12,17,14,15,16,13,1,33,7,11,3,2,5,10,9}, "reload"};
    tokens["reload"]={"重新装弹","进攻时花费一枚，投一骰。攻击伤害增加点数的一半，向上取整。",Gunslinger,2,84};
    tokens["bounty"]={"悬赏","每当受到对手攻击，攻击者获得 1 CP，攻击伤害增加 1 点。防住伤害也会获得 CP。",Gunslinger,1,85};
    return true;
}();
}

void Game::gunslingerMoves(vector<Strings> &out) {
    FaceCounts f(natural());
    int bullet=f(1,3), dash=f(4,5);
    SkillList mv{Gunslinger,out};
    if (bullet>=3) mv(0,bullet);
    if (bullet>=2 && dash>=3) mv(1);
    if (up(active,1) && dash>=3) mv(1,1,"标记目标");
    if (bullet>=2 && f[6]>=2) mv(2);
    if (straight()>=4) mv(3);
    if (straight()==5) mv(4);
    if (up(active,4) && dash>=2 && f[6]) mv(4,1,"枪托重击");
    if (f[6]>=4) mv(5);
    if (up(active,5) && f[6]>=3) mv(5,1,"执法者");
    if (f[6]==5) mv(8);
}

void Game::gunslingerSkill() {
    int a=active,d=1-a,k=skill[4]-'0',t=tier(a,k);
    bool better=t>=2;
    switch(k) {
    case 0:
        if (better && FaceCounts(faces).same>=4) add(d,"knockdown");
        startAttack(sub+better);
        break;
    case 1:
        add(a,"evade",sub?2:1);
        if (sub) {add(d,"bounty");stage(After,a);}
        else startAttack(5+better);
        break;
    case 2:
        add(d,"bounty");
        startAttack(t,Kind::Undefendable);
        break;
    case 3:
        rollFor(a,1,"绝命对枪 · 进攻方",[=](Cards first){
            rollFor(d,1,"绝命对枪 · 对手（需超过 "+to_string(first[0])+"）",[=](Cards other){
                bool win=first[0]>=other[0];
                note("绝命对枪  "+to_string(first[0])+" 对 "+to_string(other[0]));
                startAttack(win?6+t:5+better);
            });
        });
        break;
    case 4:
        add(a,"evade",sub?1:2);
        if (sub) {add(d,"knockdown");startAttack(1,Kind::Undefendable);}
        else startAttack(7+better);
        break;
    case 5:
        add(d,"knockdown");
        if (sub) {add(a,"evade");add(d,"bounty");stage(After,a);}
        else startAttack(6+2*better,Kind::Undefendable);
        break;
    case 8:
        ultimate=true;
        add(a,"evade");add(d,"bounty");add(d,"knockdown");
        startAttack(10,Kind::Ultimate);
        break;
    }
}
void Game::gunslingerDefense(int d) {
    int defense=faces.at(0);
    rollFor(1-d,1,"决斗 · 防御方 "+to_string(defense)+" 点",[=](Cards attack){
        note("决斗 · 防御 "+to_string(defense)+" 对进攻 "+to_string(attack[0]));
        if (defense+up(d,7)<=attack[0]) return counter(d,1);
        ask(d,"决斗 · 选择防御效果",{
            {"反击 3 点",[=]{counter(d,3);}},
            {"防止一半伤害",[=]{exchange.incoming[d].halve("决斗");}}
        });
    });
}
void Game::spendReload(int a) {
    p[a].lostStatus("reload",1);
    flags[a]["wildWest"]=0;
    rollFor(a,1,"重新装弹",[=](Cards v){
        exchange.incoming[1-a].modify((v[0]+1)/2+flags[a]["wildWest"],"重新装弹");
    });
    effectReroll=heroes[a]==Gunslinger && (ultimate || up(a,6));
}
void Game::gunslingerCard(int a,int id,bool options,vector<Move> &out,Move) {
    int d=1-a;
    if (options) {
        if ((id>=30 && mainAction(a)) || (id==28 && attackBoost(a)) ||
            (id==29 && a==roller && a==active && rollDone && effectName=="重新装弹" && !flags[a]["wildWest"]))
            out.push_back({id,id==29?"重投并额外加 1 点伤害":"打出"});
        return;
    }
    string name=cardInfo(Gunslinger,id).name;
    if (id==28) rollFor(a,5,name,[=](Cards v){
        int n=FaceCounts(v)(1,3);
        exchange.incoming[d].modify(n,name);
        if (n>=4)add(d,"knockdown");
    });
    if (id==29) {flags[a]["wildWest"]=1;spinning=1;held=0;}
    if (id==30) targetHero(a,"俄罗斯轮盘 · 选择玩家",[=](int who){
        rollFor(a,1,name,[=](Cards v){
            if (v[0]<=3) independent(who,2);
            else add(who,v[0]==6?"bounty":"knockdown");
        });
    });
    if (id==31) add(d,"bounty");
    if (id==32) add(a,"reload");
    if (id==33) rollFor(a,1,name,[=](Cards v){
        if (v[0]!=6) return draw(a,1);
        add(d,"bounty");add(d,"knockdown");
    });
}
