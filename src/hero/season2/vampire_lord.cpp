#include "../../core/game.h"

namespace {
const bool initVampireLord=[]{
    kits[VampireLord]={
        {upgrade("嗜血之爪",1,0,31),upgrade("嗜血之爪",2,0,30,3),upgrade("撕裂之爪",2,1,27),
         upgrade("魅惑之力",2,2,29),upgrade("魔血附身",2,3,26),upgrade("鲜血魔法",2,4,25),
         upgrade("血之渴望",2,5,24),upgrade("鲜血盛宴",2,6,28),upgrade("不死之身",2,7,23),
         actionCard("血潮汹涌",0,18,MainAction,"投一骰。血滴获得 3 鲜血之力，否则抽一张牌。"),
         actionCard("血从天降",1,19,InstantAction,"投一骰，获得点数一半的鲜血之力，向上取整。"),
         actionCard("死无全尸",1,20,AttackBoost,"投五骰。每个利爪增加 1 点伤害，至少增加 3 点时施加流血。"),
         actionCard("沸血之力",0,21,AttackBoost,"增加 1 点伤害，对手每有一枚流血再增加 1 点。"),
         actionCard("血流如注",0,22,MainAction,"获得 1 鲜血之力和 1 CP。"),
         actionCard("饮血如酒",0,32,MainAction,"花费至多 2 鲜血之力，每枚换取 2 CP。"),
         actionCard("血石",4,33,MainAction,"获得催眠和 2 鲜血之力，施加流血。")},
        {"嗜血之爪","撕裂之爪","魅惑之力","魔血附身","鲜血魔法","血之渴望","鲜血盛宴","不死之身","血色杀戮"},
        3,{6,4,8,12,17,14,15,16,13,1,34,7,11,3,2,5,10,9},"blood"};
    tokens["blood"]={"鲜血之力","每种每回合一次。1 枚使攻击 +2，2 枚移除自身一个状态，3 枚抽二弃一，4 枚治疗等同本投掷阶段实际造成的伤害。",VampireLord,4,49};
    tokens["hypnosis"]={"催眠","对手骰子停下后花费并投一骰。5–6 可选一颗对手的骰子强制重投，包括尚未激活的终极能力。",VampireLord,1,50};
    return true;
}();
}
void Game::vampireLordMoves(vector<Strings>& out){
    FaceCounts f(natural());
    int c=f(1,3),e=f(4,5),b=f[6];
    SkillList mv{VampireLord,out};
    if(c>=3)mv(0,c);
    if(c>=3 && b>=2)mv(1);
    if(e>=3)mv(2);
    if(up(active,2) && c && e>=2)mv(2,1,"摄魂术");
    if(straight()>=4)mv(3);
    if(up(active,3) && c>=2 && b)mv(3,1,"嗜血成性");
    if(straight()==5)mv(4);
    if(up(active,4) && c>=2 && b>=2)mv(4,1,"皮开肉绽");
    if(b>=4)mv(5);
    if(up(active,5) && b>=3)mv(5,1,"血流成河");
    if(e>=3 && b)mv(6);
    if(up(active,6) && c && e && b>=2)mv(6,1,"盛装出席");
    if(b==5)mv(8);
}
void Game::vampireLordSkill(){
    int a=active,d=1-a,k=skill[4]-'0',t=tier(a,k);
    bool better=t>1;
    switch(k){
    case 0:
        if(FaceCounts(faces).same>=4-better)add(a,"blood");
        startAttack(sub*2-3+(t==3));break;
    case 1:
        rollFor(a,better?5:3,[=](Cards v){
            FaceCounts f(v);
            if(f(4,5))draw(a,1);
            if(f[6])add(a,"blood");
            startAttack(6+f(1,3));
        });break;
    case 2:
        add(a,"hypnosis");
        if(sub){add(d,"bleed",2);stage(After,a);break;}
        p[a].addCP(1);
        startAttack(4+better,Kind::Undefendable);break;
    case 3:
        if(sub){add(a,"blood",2);stage(After,a);break;}
        if(better){
            ask(a,"魔血附身 · 选择效果",{
                {"施加流血",[=]{add(d,"bleed");startAttack(8);}},
                {"获得催眠",[=]{add(a,"hypnosis");startAttack(8);}}
            });
        }else rollFor(a,1,[=](Cards v){
            if(v[0]<=3)add(d,"bleed");else add(a,"hypnosis");
            startAttack(7);
        });
        break;
    case 4:
        if(sub){startAttack(5,Kind::Undefendable);break;}
        add(a,"blood");add(d,"bleed");
        startAttack(8,better?Kind::Undefendable:Kind::Normal);break;
    case 5:
        if(sub){add(d,"bleed",2);independent(d,2,[=]{stage(After,a);});break;}
        add(a,"blood",2+better);startAttack(5+better,Kind::Undefendable);break;
    case 6:
        if(sub){add(a,"blood",2);draw(a,1);}
        else {p[a].healHP(2+better);add(a,"blood",3);}
        stage(After,a);break;
    case 8:{
        ultimate=true;
        auto strike=[=]{add(a,"blood",2);startAttack(10,Kind::Ultimate);};
        vector<Option> opts;
        for(int c:pile[a].deck){
            opts.push_back({cardInfo(VampireLord,c).name,[=]{
                auto &cards=pile[a];
                cards.deck.erase(find(cards.deck.begin(),cards.deck.end(),c));
                cards.hand.push_back(c);
                shuffle(cards.deck.begin(),cards.deck.end(),rng);
                note("血色杀戮 · 从牌库拿取一张牌并洗牌");strike();
            }});
            opts.back().showCard(c,"拿到手中");
        }
        if(opts.empty())strike();else ask(a,"血色杀戮 · 搜寻一张牌",std::move(opts));
        break;
    }
    }
}
void Game::vampireLordDefense(int d){
    FaceCounts f(faces);
    if(f(1,3)>=2)add(1-d,"bleed");
    if(f(4,5)>=2)add(d,"blood");
    if(f[6]){
        exchange.steal[d]=min(f[6],p[1-d].hp);
        note("不死之身 · 偷取 "+to_string(exchange.steal[d])+" 点生命");
    }
}
void Game::vampireLordCard(int a,int id,bool options,vector<Move>& out,Move m){
    int d=1-a;
    if(options){
        if(id==33 && mainAction(a)){
            for(int n=min(2,countStatus(a,"blood"));n>0;--n)
                out.push_back({id,"花费 "+to_string(n)+" 鲜血之力，获得 "+to_string(n*2)+" CP",n});
        }else if(id==29 || ((id==30 || id==31)?attackBoost(a):mainAction(a)))out.push_back({id,"打出"});
        return;
    }
    string name=cardInfo(VampireLord,id).name;
    switch(id){
    case 28:rollFor(a,1,name,[=](Cards v){if(v[0]==6)add(a,"blood",3);else draw(a,1);});break;
    case 29:rollFor(a,1,name,[=](Cards v){add(a,"blood",(v[0]+1)/2);});break;
    case 30:rollFor(a,5,name,[=](Cards v){
        int n=FaceCounts(v)(1,3);exchange.incoming[d].modify(n,name);
        if(n>=3)add(d,"bleed");
    });break;
    case 31:exchange.incoming[d].modify(1+countStatus(d,"bleed"),name);break;
    case 32:add(a,"blood");p[a].addCP(1);break;
    case 33:p[a].lostStatus("blood",m.x);p[a].addCP(2*m.x);break;
    case 34:add(a,"hypnosis");add(a,"blood",2);add(d,"bleed");break;
    }
}
void Game::vampireActions(int a){
    if(stunned(a) || (ultimate && a!=active))return;
    if(countStatus(a,"hypnosis") && diceOpen() && !faces.empty() && roller!=a && !ultimate){
        offerCost("hypnosis",1,"催眠 · 投出 5–6 可令对手重投一颗",[=]{
            p[a].lostStatus("hypnosis",1);
            auto target=faces;
            bool nested=bool(rollDone);
            if(nested)suspendRoll();
            rollFor(a,1,"催眠",[=](Cards v){
                if(v[0]<5)return;
                effectDice=target;effectRoller=1-a;
                vector<Option> opts;
                for(int k=0;k<int(target.size());++k){
                    opts.push_back({"重投骰 "+to_string(k+1),[=]{
                        if(nested)restoreRoll();
                        edit(0,k,0);
                    }});
                    opts.back().diceMask=1<<k;
                }
                ask(a,"催眠 · 选择对手重投的骰子",std::move(opts));
            });
        });
    }
    if(a==active && phase==Attack && skill=="slot4" && heroes[a]==VampireLord &&
       !sub && countStatus(a,"hypnosis") && exchange.incoming[1-a].canDefend())
        offerCost("hypnosis",1,"鲜血魔法 · 改为不可防御",[=]{
            p[a].lostStatus("hypnosis",1);
            exchange.incoming[1-a].kind=Kind::Undefendable;
        });
    int n=countStatus(a,"blood");
    if(!n)return;
    bool inCombat=bursts.empty() && (phase==Attack || phase==Defense || phase==Final);
    if(!flags[a]["blood1"] && inCombat && a==active && exchange.incoming[1-a].attack &&
       exchange.incoming[1-a].kind!=Kind::Pure)
        offerCost("blood",1,"鲜血之力 · 攻击 +2",[=]{
            p[a].lostStatus("blood",1);flags[a]["blood1"]=1;
            exchange.incoming[1-a].modify(2,"鲜血之力");
        });
    if(n>=2 && !flags[a]["blood2"]){
        for(auto &[id,num]:p[a].statuses){
            if(num<=(id=="blood"?2:0) || !(id==energy || id==suit || (tokens.count(id) && tokens.at(id).removable)))continue;
            offerCost("blood",2,"鲜血之力 · 移除自己的一个状态",[=]{
                if(rollDone)suspendRoll();
                chooseCleanse(a,"鲜血之力 · 移除一个状态",false,-1,true);
            });
            break;
        }
    }
    if(n>=3 && !flags[a]["blood3"] && (!pile[a].deck.empty() || !pile[a].discarded.empty()))
        offerCost("blood",3,"鲜血之力 · 抽二弃一",[=]{
            if(rollDone)suspendRoll();
            p[a].lostStatus("blood",3);flags[a]["blood3"]=1;
            draw(a,2);chooseDiscard(a,"鲜血之力",{});
        });
    if(n>=4 && !flags[a]["blood4"] && inCombat && (a==active || exchange.incoming[1-a].amount>0))
        offerCost("blood",4,"鲜血之力 · 按实际造成的伤害治疗",[=]{
            p[a].lostStatus("blood",4);flags[a]["blood4"]=flags[a]["bloodHeal"]=1;
        });
}
void Game::bloodOverflow(int a){
    int &n=flags[a]["excessBlood"];
    int take=min(n,4-countStatus(a,"blood"));
    n-=take;
    if(take)add(a,"blood",take);
    if(!n)return;
    auto saved=std::move(actions);
    actions.clear();
    vampireActions(a);
    vector<Option> opts;
    for(auto &o:actions)if(o.spend=="blood")opts.push_back(std::move(o));
    actions=std::move(saved);
    if(opts.empty()){n=0;return;}
    opts.push_back({"保留已有标记",[=]{flags[a]["excessBlood"]=0;}});
    ask(a,"鲜血之力已满 · 可先花费再补 "+to_string(n)+" 枚",std::move(opts));
}
