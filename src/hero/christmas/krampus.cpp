#include "../../core/game.h"

namespace {
const bool initKrampus=[]{
    kits[Krampus]={
        {upgrade("邪恶拍击",1,0,19),upgrade("阴险投掷",1,1,23),upgrade("回收利用",2,2,20),
         upgrade("刁钻促狭",1,3,21),upgrade("神憎鬼厌",2,4,24),upgrade("礼物拿来",2,5,22),upgrade("恶魔之卵",3,7,25),
         actionCard("圣诞恶魔的助手",3,26,MainAction,"同时抽取 2 废弃娃娃，超过 3 个时选择弃置。"),
         actionCard("不用客气",0,27,MainAction,"弃置 1 礼物，对对手造成 3 点伤害。"),
         actionCard("咬咬之噬",2,28,RollAction,"激活咬咬时使用，治疗与增加的伤害都翻倍。"),
         actionCard("弹弹的惊喜",2,29,AttackBoost,"激活弹弹时使用。按打出时对手的煤块数增加伤害，最多 4 点。"),
         actionCard("癫癫的快乐",0,30,RollAction,"激活癫癫时使用。对手有至少 2 煤块，获得 2 CP。有 4 煤块还抽一张牌。"),
         actionCard("借花献佛",1,31,InstantAction,"激活废弃娃娃时使用。本次不弃置娃娃，但本回合不能再次激活它。"),
         actionCard("恶魔来袭",0,32,MainAction,"投一骰。犄角获得 3 礼物，否则抽一张牌。")},
        {"邪恶拍击","阴险投掷","回收利用","刁钻促狭","神憎鬼厌","礼物拿来","厄运将至","恶魔之卵","厄运降临"},
        3,{},"gift"};
    tokens["coal"]={"煤块","达到 4 枚后，下次获得 CP 时全部移除并少获得 1 CP。CP 已满时不触发。",Krampus,4,69};
    tokens["gift"]={"礼物","自己的主要阶段花费 1 枚抽取 1 废弃娃娃。可以移除，不能转移。",Krampus,3,77,false,true};
    const string detail[]={"攻击修正，伤害 +3。","攻击修正，治疗 2 点并使攻击 +2。","攻击修正，施加 2 煤块并使攻击 +1。",
        "攻击修正，令本次攻击不可防御。","受到攻击后防止 3 点伤害。","自己的进攻投掷阶段，额外获得一次投掷机会。"};
    for(int k=0;k<6;k++)tokens["doll"+to_string(k)]={dollNames[k],"废弃娃娃 · "+detail[k]+"每回合一次，激活后弃置。",Krampus,1,k,false,false,"minions"};
    return true;
}();
}
bool Game::canDoll(int a,int k){
    if(stunned(a) || (ultimate && a!=active) || rollDone || !bursts.empty() ||
       (flags[a]["usedDolls"]&(1<<k)) || !count(dolls[a].begin(),dolls[a].end(),k))return false;
    if(k==5)return active==a && phase==Roll;
    if(k==4)return a!=active && (phase==Attack || phase==Defense || phase==Final) &&
        exchange.incoming[a].attack && exchange.incoming[a].preventable() && exchange.incoming[a].total()>0;
    if(!attackBoost(a))return false;
    return k!=3 || (phase==Attack && exchange.incoming[1-a].canDefend());
}
void Game::discardDoll(int a,int k){
    auto &row=dolls[a];
    row.erase(find(row.begin(),row.end(),k));
    dollBin[a].push_back(k);
}
void Game::activateDoll(int a,int k,bool keep,int support,Task done,bool askSave){
    int d=1-a;
    auto ready=[&](int id){
        auto &hand=pile[a].hand;
        return canPlay(a) && p[a].cp>=fee(a,id) && count(hand.begin(),hand.end(),id);
    };
    // 能力附带的保留和借花献佛均不刷新每回合一次的限制。
    if(k<3 && support==0){
        int id=k==0?30:k==1?28:29;
        if(ready(id) && (k || countStatus(d,"coal")>=2)){
            Option linked{cardInfo(Krampus,id).name,[=]{
                payProtection(a,id);activateDoll(a,k,keep,id,done);
            }};
            linked.card=id;linked.cardAction="配合激活";
            ask(a,"激活"+dollNames[k],{linked,{"不打出",[=]{activateDoll(a,k,keep,-1,done);}}});
            return;
        }
    }
    if(!keep && askSave && ready(31)){
        Option save{"借花献佛",[=]{
            payProtection(a,31);activateDoll(a,k,true,support,done);
        }};
        save.card=31;save.cardAction="保留娃娃";
        ask(a,"激活"+dollNames[k],{save,{"激活并弃置",[=]{activateDoll(a,k,false,support,done,false);}}});
        return;
    }
    flags[a]["usedDolls"]|=1<<k;
    note(p[a].name+" 激活"+dollNames[k]+(keep?" · 保留":" · 弃置"));
    auto &hit=exchange.incoming[d];
    switch(k){
    case 0:
        hit.modify(3,dollNames[k]);
        if(support==30){p[a].addCP(2);if(countStatus(d,"coal")>=4)draw(a,1);}
        break;
    case 1:{
        int n=support==28?4:2;
        exchange.healing[a]+=n;hit.modify(n,dollNames[k]);break;
    }
    case 2:
        add(d,"coal",2);hit.modify(1,dollNames[k]);
        if(support==29)hit.modify(countStatus(d,"coal"),"弹弹的惊喜");
        break;
    case 3:hit.kind=Kind::Undefendable;break;
    case 4:exchange.incoming[a].block(3,dollNames[k]);break;
    case 5:++rolls;break;
    }
    if(!keep)discardDoll(a,k);
    if(done)done();
}
void Game::chooseDoll(int a,string title,bool keep,Task next,bool optional){
    vector<Option> opts;
    for(int k:dolls[a])if(canDoll(a,k)){
        opts.push_back({dollNames[k],[=]{activateDoll(a,k,keep,0,next);}});
        opts.back().showCard(-k-1,keep?"激活并保留":"激活");
    }
    if(opts.empty()){if(next)next();return;}
    if(optional)opts.push_back({"跳过",[=]{if(next)next();}});
    ask(a,title,std::move(opts));
}
void Game::trimDolls(int a,Task done){
    if(dolls[a].size()<=3){if(done)done();return;}
    vector<Option> opts;
    for(int k:dolls[a]){
        opts.push_back({dollNames[k],[=]{
            discardDoll(a,k);note("弃置废弃娃娃 · "+dollNames[k]);trimDolls(a,done);
        }});
        opts.back().showCard(-k-1,"弃置");
    }
    ask(a,"废弃娃娃 · 还需弃置 "+to_string(dolls[a].size()-3)+" 个",std::move(opts));
}
void Game::drawDolls(int a,int n,Task done){
    // 整批进场后才处理上限。跨越两摞时先用完牌库，再洗弃牌堆，不中途激活。
    auto drawAll=[=]{
        auto &deck=dollDeck[a];
        for(int i=0;i<n;i++){
            if(deck.empty()){
                deck.swap(dollBin[a]);
                shuffle(deck.begin(),deck.end(),rng);
            }
            if(deck.empty())break;
            int k=deck.back();deck.pop_back();
            dolls[a].push_back(k);
            note(p[a].name+" 抽取废弃娃娃 · "+dollNames[k]);
        }
        trimDolls(a,done);
    };
    if(dolls[a].size()==3)
        chooseDoll(a,"抽取前 · 可先激活一个废弃娃娃",false,drawAll,true);
    else drawAll();
}
void Game::krampusActions(int a){
    if(heroes[a]!=Krampus)return;
    if(mainAction(a) && countStatus(a,"gift"))
        offerCost("gift",1,"礼物 · 抽一个废弃娃娃",[=]{p[a].lostStatus("gift",1);drawDolls(a,1);});
    for(int k:dolls[a])if(canDoll(a,k))
        offer("激活"+dollNames[k],[=]{activateDoll(a,k,false,0,{});}).showCard(-k-1,"激活");
}
void Game::krampusMoves(vector<Strings>& out){
    FaceCounts f(natural());
    int twig=f(1,3);
    SkillList mv{Krampus,out};
    if(twig>=3)mv(0,twig);
    if(twig>=2 && f[4]>=2)mv(1);
    if(f[5]>=3-up(active,2))mv(2);
    if(straight()>=4)mv(3);
    if(straight()==5)mv(4);
    if(up(active,4) && twig>=3 && f[5])mv(4,1,"吃灰去吧");
    if(f[6]>=4)mv(5);
    if(up(active,5) && f[6]>=3)mv(5,1,"不洁礼物");
    if(twig && f[4] && f[5] && f[6])mv(6);
    if(f[6]==5)mv(8);
}
void Game::krampusSkill(){
    int a=active,d=1-a,k=skill[4]-'0';
    bool better=up(a,k);
    auto free=[=]{chooseDoll(a,"免费激活 · 保留废弃娃娃",true,{},true);};
    switch(k){
    case 0:
        if(better && FaceCounts(faces).same>=3)add(a,"gift");
        startAttack(2+sub);break;
    case 1:
        if(!better)add(d,"coal");
        rollFor(a,1+better,[=](Cards v){
            FaceCounts f(v);
            add(d,"coal",f(1,3));add(a,"gift",f[5]);
            if(better)exchange.healing[a]+=f[4];
            startAttack(8);
            if(f[6])drawDolls(a,f[6]);
        });break;
    case 2:
        add(a,"gift",3);p[a].addCP(2);draw(a,1);stage(After,a);break;
    case 3:add(a,"gift");startAttack(7+better);break;
    case 4:
        if(sub){add(a,"gift");add(d,"coal");startAttack(2,Kind::Undefendable);break;}
        startAttack(9);
        if(better)drawDolls(a,1,free);
        else ask(a,"神憎鬼厌",{
            {"抽一个废弃娃娃",[=]{drawDolls(a,1);}},
            {"激活并保留一个废弃娃娃",free}
        });
        break;
    case 5:
        add(a,"gift");
        if(sub){startAttack(4,Kind::Undefendable);break;}
        add(d,"coal",2);startAttack(9);drawDolls(a,1+better);break;
    case 6:
        add(d,"coal",3);
        independent(d,2*countStatus(d,"coal"),[=]{stage(After,a);});break;
    case 8:
        ultimate=true;add(a,"gift");startAttack(10,Kind::Ultimate);drawDolls(a,2,free);break;
    }
}
void Game::krampusDefense(int d){
    FaceCounts f(faces);
    if(f(1,3)>=2)add(1-d,"coal");
    if(f[5])add(d,"gift");
    if(up(d,7) && f[4])exchange.healing[d]++;
    if(f[6])counter(d,int(dolls[d].size()));
}
void Game::krampusCard(int a,int id,bool options,vector<Move>& out,Move){
    int d=1-a;
    if(options){
        bool legal=mainAction(a);
        if(id==27)legal=legal && countStatus(a,"gift");
        if(id==28)legal=canDoll(a,1);
        if(id==29)legal=canDoll(a,2);
        if(id==30)legal=canDoll(a,0) && countStatus(d,"coal")>=2;
        if(id==31)legal=any_of(dolls[a].begin(),dolls[a].end(),[=](int k){return canDoll(a,k);});
        if(legal)out.push_back({id,"打出"});
        return;
    }
    switch(id){
    case 26:drawDolls(a,2);break;
    case 27:p[a].lostStatus("gift",1);independent(d,3);break;
    case 28:activateDoll(a,1,false,id,{});break;
    case 29:activateDoll(a,2,false,id,{});break;
    case 30:activateDoll(a,0,false,id,{});break;
    case 31:chooseDoll(a,"借花献佛 · 激活并保留",true,{},false);break;
    case 32:rollFor(a,1,"恶魔来袭",[=](Cards v){if(v[0]==6)add(a,"gift",3);else draw(a,1);});break;
    }
}
