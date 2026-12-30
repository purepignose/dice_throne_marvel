#include "../../core/game.h"

namespace {
const bool initMonk = [] {
    kits[Monk] = {
        {upgrade("冲拳",1,0,30), upgrade("冲拳",2,0,28,3),
         upgrade("风暴突袭",1,1,25), upgrade("冥想",2,2,22),
         upgrade("大乘拳法",1,3,18), upgrade("止禅拳法",2,4,20),
         upgrade("花开见佛",2,5,21), upgrade("连段冲拳",2,6,27),
         upgrade("清修",2,7,23), upgrade("清修",3,7,19,3),
         actionCard("沉思",3,24,InstantAction,"获得 5 气。本回合只可用于防护或重投。"),
         actionCard("静心",0,26,InstantAction,"获得 2 气。本回合只可用于防护或重投。"),
         actionCard("掌击",0,29,MainAction,"对对手施加倒地。"),
         actionCard("佛光普照",3,31,MainAction,"获得 1 气、闪避和净化，对对手施加倒地。"),
         actionCard("顿悟",0,32,MainAction,"投一骰。莲花获得 2 气、闪避和净化，否则抽一张牌。")},
        {"冲拳","风暴突袭","冥想","大乘拳法","止禅拳法","花开见佛","连段冲拳","清修","佛法超然"},
        4,{6,4,8,12,17,14,15,16,13,1,33,7,11,3,2,5,10,9},"chi"};
    tokens["chi"]={"气","每枚可抵挡 1 点伤害，或为攻击增加 1 点伤害。刚获得的气须等下个回合才能增加伤害。",Monk,5,38};
    tokens["purify"]={"净化","花费一枚，移除自己身上一个可移除的状态指示物，也可解除一项封印。",Monk,3,39};
    return true;
}();
} // namespace

void Game::monkMoves(vector<Strings> &out) {
    FaceCounts f(natural());
    int fist=f(1,2), zen=f(4,5);
    SkillList mv{Monk,out};
    if (fist>=3) mv(0,fist);
    if (f[3]>=3) mv(1);
    if (zen>=3) mv(2);
    if (up(active,2) && fist>=2 && zen>=2) mv(2,1,"禅武归一");
    if (straight()>=4) mv(3);
    if (straight()==5) mv(4);
    if (up(active,4) && fist && f[3] && zen && f[6]) mv(4,1,"武僧之路");
    if (f[6]>=4) mv(5);
    if (up(active,5) && f[6]>=3) mv(5,1,"莲花之道");
    if (fist>=3 && f[3]) mv(6);
    if (f[6]==5) mv(8);
}

void Game::monkChoice(int a,int n) {
    if (!n) return;
    ask(a,"选择获得的状态",{{"闪避",[=]{add(a,"evade");monkChoice(a,n-1);}},
                            {"净化",[=]{add(a,"purify");monkChoice(a,n-1);}}});
}
void Game::monkSkill() {
    int a=active,d=1-a,k=skill[4]-'0',level=tier(a,k);
    bool better=level>=2;
    switch(k) {
    case 0:
        if (level==3 && FaceCounts(faces).same>=4) add(d,"knockdown");
        startAttack(3+sub+better);
        break;
    case 1:
        rollFor(a,3,[=](Cards v){
            int sum=FaceCounts(v).sum;
            if (sum>=13-better) add(d,"knockdown");
            startAttack(sum);
        });
        singleReroll=effectReroll=rerollChi=better;
        break;
    case 2:
        if (sub) {
            startAttack(6);
            add(a,"chi",2);
        } else {
            add(a,"chi",5+better);
            stage(After,a);
            if (better) {
                add(a,"evade");
                add(a,"purify");
            } else monkChoice(a,1);
        }
        break;
    case 3:
        startAttack(6);
        add(a,"chi",2+better);
        break;
    case 4:
        if (sub) {
            add(a,"evade",2);
            startAttack(3,Kind::Undefendable);
        } else {
            add(a,"evade");
            if (better) add(d,"knockdown");
            startAttack(7);
            add(a,"chi",3);
        }
        break;
    case 5:
        if (sub) {
            add(a,"evade");
            startAttack(2,Kind::Undefendable);
            add(a,"chi",2);
        } else {
            startAttack(5+better,Kind::Undefendable);
            ++p[a].limits["chi"];
            add(a,"chi",5+better);
        }
        break;
    case 6:
        rollFor(a,1+better,[=](Cards v){
            FaceCounts f(v);
            startAttack(6-better+2*f(1,2)+3*f[3]);
            add(a,"chi",2*f(4,5));
            monkChoice(a,f[6]);
        });
        break;
    case 8:
        ultimate=true;
        add(a,"evade");
        add(a,"purify");
        add(d,"knockdown");
        startAttack(10,Kind::Ultimate);
        ++p[a].limits["chi"];
        add(a,"chi",6);
        break;
    }
}

void Game::monkDefense(int d) {
    FaceCounts f(faces);
    add(d,"chi",f(4,5));
    counter(d,f(1,2));
    if (tier(d,7)==3 && f(4,5) && f[6]) monkChoice(d,1);
}
void Game::monkCard(int a,int id,bool options,vector<Move> &out,Move) {
    if (options) {
        if (id==29 || id==30 || (a==active && (phase==Main || phase==After))) out.push_back({id,"打出"});
        return;
    }
    if (id==29 || id==30) add(a,"chi",id==29?5:2);
    if (id==31 || id==32) add(1-a,"knockdown");
    if (id==32) {
        add(a,"chi");
        add(a,"evade");
        add(a,"purify");
    }
    if (id==33) rollFor(a,1,"顿悟",[=](Cards v){
        if (v[0]==6) {
            add(a,"chi",2);
            add(a,"evade");
            add(a,"purify");
        } else draw(a,1);
    });
}

int Game::attackChi(int a) {
    auto it=flags[a].find("freshChi");
    return max(0,countStatus(a,"chi")-(it==flags[a].end()?0:it->second));
}
void Game::spendChi(int a,int n,bool boost) {
    if (!boost) flags[a]["freshChi"]=max(0,flags[a]["freshChi"]-n);
    p[a].lostStatus("chi",n);
}

// FAQ 允许先消耗旧气给即将获得的气腾位置。只询问因上限溢出的部分。
void Game::chiOverflow(int a,int excess) {
    bool attacking=a==active && (phase==Attack || phase==Final) &&
                   exchange.incoming[1-a].attack && exchange.incoming[1-a].kind!=Kind::Pure;
    int room=attacking ? attackChi(a) : phase==Final && exchange.incoming[a].preventable()
             ? min(countStatus(a,"chi"),exchange.incoming[a].total()) : 0;
    vector<Option> opts;
    for (int n=min(room,excess);n>=1;--n) {
        opts.push_back({string(attacking?"增加伤害 ":"抵挡伤害 ")+to_string(n)+" · 补回 "+to_string(n)+" 气",[=]{
            spendChi(a,n,attacking);
            if (attacking) exchange.incoming[1-a].modify(n,"气");
            else exchange.incoming[a].block(n,"气");
            add(a,"chi",n);
        }});
    }
    if (opts.empty()) return;
    opts.push_back({"保留已有的气",[]{}});
    ask(a,"气已满 · 先花费再补充",std::move(opts));
}
void Game::monkActions(int a) {
    bool burst=!bursts.empty();
    if (!burst && (phase==Attack || phase==Defense || phase==Final) && a==active &&
        exchange.incoming[1-a].attack && exchange.incoming[1-a].kind!=Kind::Pure) {
        for (int n=attackChi(a);n>0;--n)
            offerCost("chi",n,"气 · 攻击 +"+to_string(n),[=]{
                spendChi(a,n,true);
                exchange.incoming[1-a].modify(n,"气");
            });
    }
    auto &hit=exchange.incoming[a];
    int incoming=burst ? (a==bursts.front()?0:burstDamage) :
                 phase==Final && hit.preventable() && hit.total() ? hit.amount-hit.blocked : 0;
    for (int n=min(incoming,countStatus(a,"chi"));n>0;--n)
        offerCost("chi",n,"气 · 抵挡 "+to_string(n)+" 点",[=]{
            spendChi(a,n,false);
            if (burst) burstDamage-=n;
            else exchange.incoming[a].block(n,"气");
        });
    purifyAction(a);
}
void Game::purifyAction(int a){
    if (!countStatus(a,"purify") || ultimate) return;
    for (auto &[id,n]:p[a].statuses) {
        if (n<=(id=="purify") || !(id==energy || id==suit || (tokens.count(id) && tokens.at(id).removable))) continue;
        offerCost("purify",1,"净化 · 移除自身一个状态",[=]{
            if(rollDone)suspendRoll();
            chooseCleanse(a,"净化 · 选择移除的状态",true);
        });
        break;
    }
}
