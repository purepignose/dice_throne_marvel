#include "../../core/game.h"

namespace {
const bool initTreant = [] {
    kits[Treant] = {
        {upgrade("破碎之拳",1,0,31), upgrade("破碎之拳",2,0,22,3),
         upgrade("野蛮生长",2,1,32), upgrade("细心呵护",2,2,19),
         upgrade("复仇枝蔓",2,3,29), upgrade("野性怒吼",2,4,30),
         upgrade("自然之触",2,5,26), upgrade("扎根",3,7,20),
         actionCard("践踏",1,18,AttackBoost,"投五骰。每个树枝加 1 点伤害，增加至少 3 点则施加刺藤。"),
         actionCard("痛饮",1,21,InstantAction,"选择一名玩家获得生命源泉。"),
         actionCard("丰收",0,23,MainAction,"移除至多三个树灵，每个获得 1 CP。至少移除两个时，可让至多两名玩家获得生命源泉。"),
         actionCard("培育",3,24,MainAction,"养成三次。每次可获得幼种树灵，或升级已有树灵。"),
         actionCard("大雨倾盆",2,25,MainAction,"按任意顺序将已有树灵各升级一次，不会重复升级同一个树灵。"),
         actionCard("魂火",1,27,MainAction,"投三骰。树枝造成 1 点附属伤害，树叶获得生命源泉，树灵符号养成一次。各项只结算一次。"),
         actionCard("母树",0,28,MainAction,"投一骰。树灵符号养成四次，否则抽一张牌。")},
        {"破碎之拳","野蛮生长","细心呵护","复仇枝蔓","野性怒吼","自然之触","默默耕耘","扎根","森林觉醒"},
        3,{6,4,8,12,17,14,15,16,13,1,33,7,11,3,2,5,10,9},"dryad"};
    tokens["seed"]={"幼种树灵","同伴。每个回合可花费一次，重投一颗自己的骰子。可养成为木苗树灵。",Treant,3,79,false,false};
    tokens["sapling"]={"木苗树灵","同伴。每个回合可花费一次，治疗 1 点并获得 1 CP，或另付 1 CP 抽一张牌。可养成为神性树灵。",Treant,2,80,false,false};
    tokens["dryad"]={"神性树灵","同伴。每个回合可花费一次，令本次攻击增加 3 点伤害，或在对手进攻结束时防止一个新施加的负面状态。",Treant,1,81,false,false};
    tokens["vines"]={"刺藤","进攻投掷第一次尝试后，每多一次投掷尝试受到 1 点伤害，每回合至多 2 点。投掷阶段结束时移除并结算。单独重投骰子不计。",Treant,1,101};
    tokens["well"]={"生命源泉","自己的主要阶段花费并投一骰，治疗点数的一半，向上取整。",Treant,1,44};
    return true;
}();
} // namespace

int Game::spirits(int a) {
    return countStatus(a,"seed")+countStatus(a,"sapling")+countStatus(a,"dryad");
}

// 大雨倾盆只移动起始时就存在的同伴，升级后的木苗不再计入本次可选范围。
void Game::grow(int a,int n,Task done,int seeds,int saplings) {
    bool rain=seeds>=0;
    vector<Option> opts;
    if (n>0) {
        if (!rain && countStatus(a,"seed")<3)
            opts.push_back({"获得幼种树灵",[=]{
                add(a,"seed");grow(a,n-1,done);
            }});
        if (seeds!=0 && countStatus(a,"seed") && countStatus(a,"sapling")<2)
            opts.push_back({"幼种树灵 → 木苗树灵",[=]{
                p[a].lostStatus("seed",1);
                add(a,"sapling");
                grow(a,n-1,done,rain?seeds-1:-1,saplings);
            }});
        if (saplings!=0 && countStatus(a,"sapling") && !countStatus(a,"dryad"))
            opts.push_back({"木苗树灵 → 神性树灵",[=]{
                p[a].lostStatus("sapling",1);
                add(a,"dryad");
                if (phase==Final && a!=active) flags[a]["newDryad"]=1;
                grow(a,n-1,done,seeds,rain?saplings-1:-1);
            }});
    }
    if (opts.empty()) {
        if (done) done();
        return;
    }
    if (rain) opts.push_back({"完成",[=]{if(done) done();}});
    if (opts.size()==1) return opts.front().second();
    ask(a,rain?"大雨倾盆 · 选择要升级的树灵":"养成树灵 · 剩余 "+to_string(n)+" 次",std::move(opts));
}

// 移除同伴不会触发花费效果，也不占用本回合的花费次数。
void Game::removeSpirits(int a,int left,function<void(int)> done,int removed) {
    if (!left || !spirits(a)) return done(removed);
    vector<Option> opts;
    for (string key:{"seed","sapling","dryad"}) {
        if (!countStatus(a,key)) continue;
        opts.push_back({"移除"+tokens.at(key).name,[=]{
            p[a].lostStatus(key,1);
            removeSpirits(a,left-1,done,removed+1);
        }});
        opts.back().spend=key;
        opts.back().quantity=1;
    }
    opts.push_back({removed?"完成":"不移除",[=]{done(removed);}});
    ask(a,"可再移除 "+to_string(left)+" 个树灵",std::move(opts));
}

void Game::treantMoves(vector<Strings> &out) {
    FaceCounts f(natural());
    int branch=f(1,3),leaf=f(4,5);
    SkillList mv{Treant,out};
    if (branch>=3) mv(0,branch);
    if (branch>=2 && leaf>=3) mv(1);
    if (up(active,1) && branch && leaf>=2) mv(1,1,"种植");
    if (leaf>=2 && f[6]>=2) mv(2);
    if (up(active,2) && branch>=2 && f[6]>=2) mv(2,1,"培育");
    if (straight()>=4) mv(3);
    if (up(active,3) && leaf>=3) mv(3,1,"苦痛根系");
    if (straight()==5) mv(4);
    if (up(active,4) && branch>=2 && f[6]>=2) mv(4,1,"乱花迷眼");
    if (f[6]>=4) mv(5);
    if (up(active,5) && f[6]>=3) mv(5,1,"自然之怜");
    if (f[6]==5) mv(8);
}
void Game::treantSkill() {
    int a=active,d=1-a,k=skill[4]-'0',level=tier(a,k);
    bool better=level>=2;
    auto finish=[=]{stage(After,a);};
    switch(k) {
    case 0:
        if (better) {
            add(d,"vines");
            int damage=sub+2;
            grow(a,level==3 && FaceCounts(faces).same>=3,[=]{startAttack(damage);});
        } else {
            int damage=sub+2;
            removeSpirits(a,1,[=](int n){
                if (n) add(d,"vines");
                startAttack(damage);
            });
        }
        break;
    case 1:
        if (sub) grow(a,3,finish);
        else removeSpirits(a,2,[=](int n){
            int damage=(better?4:2)+4*n;
            if (!countStatus(a,"well")) return startAttack(damage);
            ask(a,"野蛮生长 · "+to_string(damage)+" 点伤害",
                {{"弃掉生命源泉 · 不可防御",[=]{
                    p[a].lostStatus("well",1);
                    startAttack(damage,Kind::Undefendable);
                }},{"保留生命源泉",[=]{startAttack(damage);}}});
        });
        break;
    case 2:
        if (sub) grow(a,6,finish);
        else {
            draw(a,1);
            grow(a,3+better,[=]{
                targetHero(a,"细心呵护 · 选择获得生命源泉的玩家",[=](int i){
                    add(i,"well");
                    add(d,"vines");
                    finish();
                });
            });
        }
        break;
    case 3:
        if (sub) {
            int n=spirits(a);
            if (n) startAttack(n,Kind::Pure);
            else finish();
        } else {
            add(d,"vines");
            startAttack(7+better);
        }
        break;
    case 4:
        if (sub) {
            add(d,"vines");
            startAttack(4,Kind::Undefendable);
        } else rollFor(a,4+better,[=](Cards v){
            FaceCounts f(v);
            if (f(4,5)) add(a,"well");
            int damage=8+f(1,3);
            grow(a,f[6],[=]{startAttack(damage);});
        });
        break;
    case 5:
        if (sub) {
            p[a].healHP(1);
            p[a].addCP(1);
            draw(a,1);
            grow(a,1,finish);
        } else grow(a,2,[=]{startAttack(5+better+spirits(a),Kind::Undefendable);});
        break;
    case 8:
        ultimate=true;
        add(a,"well");
        grow(a,5,[=]{
            add(d,"vines");
            startAttack(10,Kind::Ultimate);
        });
        break;
    }
}
void Game::treantDefense(int d) {
    FaceCounts f(faces);
    exchange.incoming[d].block(f(1,3)+f[6],"扎根");
    bool spring=up(d,7) && f[6]>=2;
    grow(d,f(4,5)>=2,[=]{
        if (spring) targetHero(d,"扎根 · 选择获得生命源泉的玩家",[=](int i){add(i,"well");});
    });
}

void Game::treantCard(int a,int id,bool options,vector<Move> &out,Move m) {
    int d=1-a;
    if (options) {
        if (id==28) {
            for (int i:{a,d}) if (!countStatus(i,"well"))
                out.push_back({id,i==a?"我方":"对方",i});
        } else if (a==active) {
            if (id==27 && (phase==Attack || phase==Final) && exchange.incoming[d].kind!=Kind::Pure)
                out.push_back({id,"打出"});
            if ((phase==Main || phase==After) && (id==30 || id==32 || id==33 ||
                (id==29 && spirits(a)) || (id==31 && ((countStatus(a,"seed") && countStatus(a,"sapling")<2) ||
                                                       (countStatus(a,"sapling") && !countStatus(a,"dryad"))))))
                out.push_back({id,"打出"});
        }
        return;
    }
    switch(id) {
    case 27:
        rollFor(a,5,"践踏",[=](Cards v){
            int n=FaceCounts(v)(1,3);
            exchange.incoming[d].modify(n,"践踏");
            if (n>=3) add(d,"vines");
        });
        break;
    case 28: add(m.x,"well"); break;
    case 29:
        removeSpirits(a,3,[=](int n){
            p[a].addCP(n);
            if (n>=2) ask(a,"丰收 · 选择获得生命源泉的玩家",
                          {{"我方",[=]{add(a,"well");}},{"双方",[=]{add(a,"well");add(d,"well");}},
                           {"对方",[=]{add(d,"well");}},{"不分配",[]{}}});
        });
        break;
    case 30: grow(a,3);break;
    case 31: grow(a,spirits(a),{},countStatus(a,"seed"),countStatus(a,"sapling"));break;
    case 32:
        rollFor(a,3,"魂火",[=](Cards v){
            FaceCounts f(v);
            if (f(4,5)) add(a,"well");
            bool cultivate=f[6];
            independent(d,f(1,3)>0,[=]{if (cultivate) grow(a,1);});
        });
        break;
    case 33:
        rollFor(a,1,"母树",[=](Cards v){
            if (v[0]==6) grow(a,4);
            else draw(a,1);
        });
        break;
    }
}

void Game::treantActions(int a) {
    if (stunned(a)) return;
    if (countStatus(a,"seed") && !flags[a]["usedSeed"] && diceOpen() && a==roller) {
        for (int k=0;k<int(faces.size());++k) {
            auto &o=offerCost("seed",1,"幼种树灵 · 重投骰 "+to_string(k+1),[=]{
                p[a].lostStatus("seed",1);
                flags[a]["usedSeed"]=1;
                edit(0,k,0);
            });
            o.diceMask=1<<k;
        }
    }
    if (countStatus(a,"sapling") && !flags[a]["usedSapling"]) {
        auto spend=[=]{
            flags[a]["usedSapling"]=1;
            p[a].lostStatus("sapling",1);
        };
        offerCost("sapling",1,"木苗树灵 · 治疗 1 点并获得 1 CP",[=]{
            spend();
            p[a].addCP(1);
            if (phase==Attack || phase==Defense || phase==Final) ++exchange.healing[a];
            else p[a].healHP(1);
        });
        if (p[a].cp>0)
            offerCost("sapling",1,"木苗树灵 · 支付 1 CP 抽一张",[=]{
                spend();
                p[a].spendCP(1);
                draw(a,1);
            });
    }
    if (rollDone || !bursts.empty()) return;
    if (a==active && (phase==Main || phase==After) && !maintaining && countStatus(a,"well"))
        offerCost("well",1,"生命源泉 · 投一骰治疗",[=]{
            p[a].lostStatus("well",1);
            rollFor(a,1,"生命源泉",[=](Cards v){p[a].healHP((v[0]+1)/2);});
        });
    if (!countStatus(a,"dryad") || flags[a]["usedDryad"]) return;
    auto dryad=[=]{
        flags[a]["usedDryad"]=1;
        p[a].lostStatus("dryad",1);
    };
    if (a==active && (phase==Attack || phase==Defense || phase==Final) &&
        exchange.incoming[1-a].attack && exchange.incoming[1-a].kind!=Kind::Pure)
        offerCost("dryad",1,"神性树灵 · 攻击 +3",[=]{
            dryad();
            exchange.incoming[1-a].modify(3,"神性树灵");
        });
    if (a!=active && !flags[a]["newDryad"] && (phase==Attack || phase==Final) && !ultimate)
        for (auto &[key,n]:inflicted[a])
            if (n>0 && negative(key) && countStatus(a,key))
                offerCost("dryad",1,"神性树灵 · 防止"+tokens.at(key).name,[=,id=key]{
                    dryad();
                    removeOne(a,id);
                });
}

// 只统计正常进攻投掷尝试。卡牌、同伴的单颗重投及技能判定不增加次数。
int Game::vineDamage() {
    if (!countStatus(active,"vines")) return 0;
    auto &s=flags[active];
    return clamp(s["attempts"]-1,0,max(0,2-s["vinesPaid"]));
}
void Game::syncVines() {
    if (phase!=Final) return;
    int n=vineDamage();
    auto &old=flags[active]["vinesAdded"];
    if (n==old) return;
    auto &hit=exchange.incoming[active];
    hit.attack=false;
    hit.amount=max(0,hit.amount+n-old);
    old=n;
}
int Game::clearVines() {
    int n=vineDamage();
    if (countStatus(active,"vines")) {
        removeOne(active,"vines");
        flags[active]["vinesPaid"]+=n;
        if (n) note("刺藤 · 额外投掷造成 "+to_string(n)+" 点伤害");
    }
    return n;
}
