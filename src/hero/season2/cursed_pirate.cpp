#include "../../core/game.h"

namespace {
const bool initCursedPirate=[]{
    kits[CursedPirate]={
        {actionCard("起锚",0,18,MainAction,"投一骰。骷髅施加休战，否则抽一张牌。"),
         actionCard("诅咒卡牌",0,19,InstantAction,"抽一张牌，或承受 2 点伤害抽两张，或承受 4 点伤害抽三张。"),
         actionCard("封舱",4,20,InstantAction,"弃掉手中其余所有牌，然后抽四张。"),
         actionCard("鲨鱼饵",1,21,AttackBoost,"增加 2 点攻击伤害。"),
         actionCard("抽筋剥皮",2,22,AttackBoost,"投五骰，每把弯刀增加 1 点伤害。至少增加 3 点则施加炸药桶。"),
         actionCard("赎金",1,23,RollAction,"选对手的一颗骰子，对手须支付你 2 CP，否则重投该骰。"),
         actionCard("虚张声势",2,24,MainAction,"投一骰。弯刀造成 2 点伤害，战利品抽两张，骷髅施加炸药桶。"),
         actionCard("坏血病",2,25,MainAction,"受到 1 点伤害，然后对对手施加凋零。"),
         actionCard("强取豪夺",0,26,MainAction,"从对手处偷取 1 CP。"),
         actionCard("停战协议",3,27,MainAction,"对对手施加休战。"),
         actionCard("瞭望台",1,28,MainAction,"投一骰。弯刀查看对手手牌，战利品由对手弃一张，骷髅令对手随机弃一张。"),
         actionCard("干票大的",2,29,MainAction,"投两骰。有战利品则抽两张牌并获得 2 CP。"),
         actionCard("海盗的一生",1,30,MainAction,"获得一枚诅咒金币。已翻至咒缚面则改为治疗 3 点。"),
         actionCard("送你们去喂鱼",3,31,MainAction,"对至多三名不同的对手各施加一枚炸药桶，双人局至多一枚。"),
         actionCard("给我点上",2,32,MainAction,"对对手施加炸药桶。"),
         actionCard("唷呼",2,33,MainAction,"对手选择接受炸药桶或投一骰。1–2 无事发生，3–6 施加炸药桶和凋零。")},
        {"弯刀突刺","走跳板","做好标记","点燃炸药","惊魂动魄","判决指令","咒缚","嘿，老兄","无情劫掠"},
        4,{6,4,8,12,17,14,15,16,13,1,34,7,11,3,2,5,10,9},"coin"};
    tokens["coin"]={"诅咒金币","独有标记，不能转移或由普通效果移除。海盗至多 5 枚且可拒绝获得。其他英雄至多 3 枚，维持时每枚受到 1 点伤害。",CursedPirate,3,72,false,false};
    tokens["keg"]={"炸药桶","维持时投一骰。1–2 爆炸移除，独立造成 3 点伤害。6 可传给对手。再次获得时原桶立即爆炸。",CursedPirate,1,63};
    tokens["wither"]={"凋零","持续生效，每枚使自己的攻击伤害减少 1 点。真实伤害与终极伤害除外。",CursedPirate,2,86};
    tokens["truce"]={"休战","下次进攻投掷不能造成伤害，技能的其他效果照常结算，投掷阶段结束时移除。",CursedPirate,1,64};
    return true;
}();
}
void Game::takeCoin(int i,int n,Task done){
    int maxGain=min(n,p[i].limits["coin"]-countStatus(i,"coin"));
    if(heroes[i]!=CursedPirate || maxGain<=0){
        add(i,"coin",n);if(done)done();return;
    }
    vector<Option> opts;
    for(int k=maxGain;k>=0;--k)
        opts.push_back({k?"获得 "+to_string(k)+" 枚诅咒金币":"不获得",[=]{
            add(i,"coin",k);if(done)done();
        }});
    ask(i,"诅咒金币 · 现有 "+to_string(countStatus(i,"coin"))+" / 5",std::move(opts));
}
void Game::pirateUpkeep(int i){
    rollFor(i,1,"炸药桶",[=](Cards v){
        auto next=[=]{continueMaintenance(i);};
        if(!countStatus(i,"keg"))return next();
        if(v[0]<=2){
            removeOne(i,"keg");return independent(i,3,next);
        }
        if(v[0]!=6)return next();
        ask(i,"炸药桶 · 传给对手？",{
            {"传给对手",[=]{removeOne(i,"keg");add(1-i,"keg");afterDamage(next);}},
            {"留在我方",next}});
    });
}
void Game::closePirateRoll(){
    if(!flags[active]["offenseOpen"])return;
    int a=active,d=1-a;
    flags[a]["offenseOpen"]=0;
    if(countStatus(a,"truce"))removeOne(a,"truce");
    if(cursed[d] && !flags[a]["madeAttack"]){
        note("咒缚 · 对手没有发动攻击");
        add(a,"keg");
    }
}
void Game::chooseDiscard(int a,string name,Task done){
    if(pile[a].hand.empty()){if(done)done();return;}
    vector<Option> opts;
    for(int id:pile[a].hand){
        opts.push_back({cardInfo(heroes[a],id).name,[=]{
            auto &q=pile[a];
            q.hand.erase(find(q.hand.begin(),q.hand.end(),id));
            q.discarded.push_back(id);
            noteCard(p[a].name+" "+name+" · 弃掉 "+cardInfo(heroes[a],id).name,a,id);
            if(done)done();
        }});
        opts.back().showCard(id,"弃掉");
    }
    ask(a,name+" · 选择弃掉的手牌",std::move(opts));
}
void Game::stealPoint(int a){
    if(p[1-a].cp<1)return;
    p[1-a].spendCP(1);p[a].addCP(1);
    note(p[a].name+" 偷取 1 CP");
}
void Game::cursedPirateMoves(vector<Strings>& out){
    FaceCounts f(natural());
    int blade=f(1,3),chest=f(4,5);
    const auto &names=cursed[active]?pirateBack:kits[CursedPirate].names;
    auto mv=[&](int k,int variant=0,string suffix=""){
        out.push_back({"slot"+to_string(k),to_string(variant),names[k]+suffix});
    };
    if(blade>=3)mv(0,blade);
    if(blade && chest>=2 && f[6])mv(1);
    if(chest>=3)mv(2);
    if(straight()>=4)mv(3,0," · 小顺");
    if(straight()==5)mv(3,1," · 大顺");
    if(blade && f[6]>=3)mv(4);
    if(f[6]>=4)mv(5);
    if(f[6]==5)mv(8);
}
void Game::cursedPirateSkill(){
    int a=active,d=1-a,k=skill[4]-'0';
    bool back=cursed[a];
    string name=back?pirateBack[k]:kits[CursedPirate].names[k];
    switch(k){
    case 0:{
        if(FaceCounts(faces).same>=4-back)add(d,"keg");
        int n=back?sub*2-1:sub+2;
        afterDamage([=]{startAttack(n);});break;
    }
    case 1:{
        auto go=[=]{if(back)add(d,"wither");startAttack(7+back);};
        if(back){stealPoint(a);chooseDiscard(d,name,go);}
        else ask(a,name,{{"偷取 1 CP",[=]{stealPoint(a);go();}},
                         {"对手选择弃一张牌",[=]{chooseDiscard(d,name,go);}}});
        break;
    }
    case 2:
        p[a].addCP(1+back);
        rollFor(a,3+back,name,[=](Cards v){
            FaceCounts f(v);
            draw(a,f(4,5));
            int n=2*f(1,3);
            takeCoin(back?d:a,f[6],[=]{
                if(n)startAttack(n,Kind::Undefendable);
                else stage(After,a);
            });
        });break;
    case 3:{
        if(back)add(d,"wither");
        add(d,"keg");
        int n=7+sub*(2+back);
        afterDamage([=]{startAttack(n);});break;
    }
    case 4:{
        if(back){startAttack(8+countStatus(d,"coin"),Kind::Undefendable);break;}
        vector<Option> opts;
        for(int n=0;n<=countStatus(a,"coin");++n)
            opts.push_back({n?"移除 "+to_string(n)+" 枚诅咒金币":"保留全部金币",[=]{
                if(n)p[a].lostStatus("coin",n);
                startAttack(7,Kind::Undefendable);
            }});
        if(opts.size()==1)opts[0].second();else ask(a,name+" · 移除任意数量的金币",std::move(opts));
        break;
    }
    case 5:
        if(back){
            add(d,"truce");add(d,"wither");add(d,"keg");
            afterDamage([=]{startAttack(8,Kind::Undefendable);});
        }else takeCoin(a,1,[=]{add(d,"truce");startAttack(7,Kind::Undefendable);});
        break;
    case 8:
        ultimate=true;
        if(back)add(d,"wither");
        takeCoin(back?d:a,back?1:2,[=]{
            add(d,"truce");add(d,"keg");
            afterDamage([=]{startAttack(12+back,Kind::Ultimate);});
        });break;
    }
}
void Game::cursedPirateDefense(int d){
    FaceCounts f(faces);
    counter(d,f(1,3));p[d].addCP(f(4,5));
    exchange.incoming[d].block(f[6]*2,cursed[d]?pirateBack[7]:kits[CursedPirate].names[7]);
    if(f(1,3)>=2 && f[6])takeCoin(cursed[d]?1-d:d,1,{});
}
void Game::cursedPirateCard(int a,int id,bool options,vector<Move> &out,Move m){
    int d=1-a;
    if(options){
        if(id==24){
            if(roller==d && rollPhase() && diceOpen())
                for(int k=0;k<int(faces.size());++k)out.push_back({id,"赎金 · 重投骰 "+to_string(k+1),k,0});
        }else if(id==20){
            for(int n=1;n<=3;++n)out.push_back({id,n==1?"抽一张牌":"受到 "+to_string(n*2-2)+" 点伤害，抽 "+to_string(n)+" 张牌",n});
        }else if(id==21 || ((id==22 || id==23)?attackBoost(a):mainAction(a)))out.push_back({id,"打出"});
        return;
    }
    string name=cardInfo(CursedPirate,id).name;
    switch(id){
    case 19:rollFor(a,1,name,[=](Cards v){if(v[0]==6)add(d,"truce");else draw(a,1);});break;
    case 20:independent(a,2*(m.x-1),[=]{draw(a,m.x);});break;
    case 21:{
        auto &q=pile[a];q.discarded.insert(q.discarded.end(),q.hand.begin(),q.hand.end());
        q.hand.clear();draw(a,4);break;
    }
    case 22:exchange.incoming[d].modify(2,name);break;
    case 23:rollFor(a,5,name,[=](Cards v){
        int n=FaceCounts(v)(1,3);exchange.incoming[d].modify(n,name);
        if(n>=3)add(d,"keg");
    });break;
    case 24:{
        bool waiting=bool(rollDone);
        if(p[d].cp<2 || stunned(d)){edit(id,m.x,0,name);break;}
        if(waiting)suspendRoll();
        ask(d,"赎金 · 骰 "+to_string(m.x+1),{
            {"支付对手 2 CP",[=]{p[d].spendCP(2);p[a].addCP(2);}},
            {"重投这一颗",[=]{
                if(waiting)restoreRoll();
                edit(id,m.x,0,"赎金");
            }}
        });
        break;
    }
    case 25:rollFor(a,1,name,[=](Cards v){
        if(v[0]<=3)independent(d,2);
        else if(v[0]<=5)draw(a,2);
        else add(d,"keg");
    });break;
    case 26:independent(a,1,[=]{add(d,"wither");});break;
    case 27:stealPoint(a);break;
    case 28:add(d,"truce");break;
    case 29:rollFor(a,1,name,[=](Cards v){
        if(v[0]<=3)showToOpponent(d,pile[d].hand,"瞭望台 · 查看手牌",{},true);
        else if(v[0]<=5)chooseDiscard(d,name,{});
        else discardRandom(d);
    });break;
    case 30:rollFor(a,2,name,[=](Cards v){if(FaceCounts(v)(4,5)){p[a].addCP(2);draw(a,2);}});break;
    case 31:if(cursed[a])p[a].healHP(3);else takeCoin(a,1,{});break;
    case 32:case 33:add(d,"keg");break;
    case 34:ask(d,"唷呼 · 接受或冒险",{
        {"接受炸药桶",[=]{add(d,"keg");}},
        {"投一骰 · 1–2 躲开",[=]{rollFor(d,1,name,[=](Cards v){
            if(v[0]>2){add(d,"wither");add(d,"keg");}
        });}}
    });break;
    }
}
