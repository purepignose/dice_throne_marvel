// From the project root: g++ -std=c++17 tests/season1.cpp -o season1-check
#include "../src/rules.inc"
#include "../src/ui/ability_help.inc"
#include "../src/ui/card_help.inc"
static string str(const json &value) { return value.get<string>(); }
#include "strategy.inc"
#include <iostream>
#define CHECK(...) do { if(!(__VA_ARGS__)) { std::cerr << __FILE__ << ':' << __LINE__ << " " #__VA_ARGS__ << std::endl; std::exit(1); } } while(false)

static int moveAt(Game &g, int group, int x=-99, int y=-99) {
    auto moves = g.moves();
    for (int k=0;k<int(moves.size());++k) {
        auto &m=moves[k];
        if (m.group == group && (x == -99 ? m.x != -1 : m.x == x) && (y == -99 || m.y == y))
            return k;
    }
    return -1;
}
static void take(Game &g, int group, int x=-99, int y=-99) {
    int k=moveAt(g,group,x,y);
    if (k<0) cerr << "phase " << g.phase << " seat " << g.actor << " wanted " << group << " " << x << " " << y
                  << " moves " << g.view(g.actor)["moves"] << endl;
    CHECK(k>=0 && g.act(g.actor,k));
}
static void setup(Game &g) {
    g.active = g.actor = g.roller = 0;
    for(int i:{0,1}) {
        g.pile[i].hand.clear();
        g.p[i].cp=9;
    }
}
static void declare(Game &g, Cards dice, int slot, int variant=-1) {
    g.enterRoll();
    g.faces=dice;
    int k=0;
    for(auto &v:g.matches()) {
        if(v[0]=="slot"+to_string(slot) && (variant==-1 || stoi(v[1])==variant)) {
            take(g,-2,k);
            CHECK(g.phase==Declare && g.actor==1-g.active);
            take(g,0); take(g,0);
            return;
        }
        k++;
    }
    cerr << "No match for " << slot << " with " << json(dice) << endl;
    CHECK(false);
}
static void stop(Game &g, Cards dice) {
    CHECK(g.spinning && g.faces.size()==dice.size());
    take(g,-5);
    g.faces=dice;
}
static void confirm(Game &g) {
    take(g,0); take(g,0);
}
static void verifyKit(int h) {
    CHECK(playable(h) && kits[h].names.size()==9);
    Game g(h,Panther,629);
    setup(g);
    auto &kit=kits[h];
    for(int k=0;k<9;++k) {
        auto help=abilityHelp(h,k,1);
        CHECK(!help.need.empty() && !help.effects.empty());
    }
    set<int> cells;
    for(int id=1;id<=18+int(kit.cards.size());++id) {
        auto c=cardInfo(h,id);
        int cell=cardCell(h,id);
        CHECK(cell>0 && cell<=35 && cells.insert(cell).second);
        auto info=cardGuide(h,id);
        CHECK(!info.timing.empty() && !info.detail.empty());
        if(c.slot>=0) {
            CHECK(c.name.find(kit.names[c.slot])!=string::npos);
            auto help=abilityHelp(h,c.slot,upgradeTier(h,id));
            CHECK(!help.need.empty() && !help.effects.empty());
        }
        g.pile[0].hand.push_back(id);
    }
    for (auto ph:{Main,Roll,Declare,Attack,Defense,Final,After,Discard}) {
        g.stage(ph,0);
        g.faces={1,2,3,4,5};
        auto j=g.view(0);
        CHECK(!g.view(1).contains("cardBlocks"));
        for (int id:g.pile[0].hand) {
            bool usable=false;
            for(auto &m:j["moves"]) if(m[0]==id && m[2]!=-1) usable=true;
            CHECK(usable!=j["cardBlocks"].contains(to_string(id)));
        }
    }
}
static void playMatch(int left,int right,int seed) {
    Game g(left,right,seed);
    int n=0;
    while(g.phase!=Over && ++n<3000) {
        int a=g.actor;
        auto j=g.view(a);
        int k=choosePlay(j,g.heroes[a]);
        if(k<0 || !g.act(a,k)) {
            cerr<<g.turn<<" "<<g.phase<<" "<<j["question"]<<" "<<j["moves"]<<endl;
            CHECK(false);
        }
    }
    if(g.phase!=Over) cerr << "stalled "<<g.turn<<" "<<g.phase<<" "<<g.view(g.actor)["moves"]<<endl;
    CHECK(g.phase==Over);
    cout << "  " << heroName[left] << " / " << heroName[right] << "  " << g.turn << " turns  " << n << " inputs\n";
}
static void testBarbarian() {
    {
        Game g(Barbarian,Loki,24);setup(g);
        g.pile[0].hand={19,20,22,23};
        g.p[0].cp=5;
        take(g,19);CHECK(g.p[0].cp==3 && g.fee(0,20)==1);
        take(g,20);take(g,22);take(g,23);
        CHECK(g.p[0].cp==0 && g.visibleUpgrades(0)==Cards({20,23}));
        declare(g,{2,2,2,2,1},0);
        CHECK(g.exchange.incoming[1].kind==Kind::Undefendable && g.exchange.incoming[1].amount==10);
    }
    {
        Game g(Barbarian,Witch,5);setup(g);
        g.pile[0].hand={8};g.pile[1].hand={13};
        declare(g,{1,2,3,6,6},1);
        stop(g,{4,4,4});
        take(g,8,0,5);take(g,0);CHECK(g.actor==1);
        take(g,13,2,6);confirm(g);
        CHECK(g.phase==Attack && g.exchange.incoming[1].amount==15 && g.countStatus(1,"concussion"));
        auto hand=g.pile[1].hand;g.p[1].cp=3;
        g.nextTurn();CHECK(g.p[1].cp==3 && g.pile[1].hand==hand && !g.countStatus(1,"concussion"));
    }
    {
        Game g(Barbarian,Panther,17);setup(g);g.pile[1].hand={10,8};
        declare(g,{6,6,6,6,6},8);
        CHECK(g.stunned(1) && g.ultimate);
        take(g,0);CHECK(g.phase==Final && g.actor==0);take(g,0);
        CHECK(g.phase==Roll && g.active==0 && !g.stunned(1) && g.rolls==3 && !g.ultimate);
        CHECK(g.p[1].hp==35 && !g.countStatus(1,energy));
        declare(g,{6,6,6,6,2},5);
        take(g,0);take(g,0);CHECK(g.phase==Roll && g.p[1].hp==30);
        g.faces={6,6,6,6,6};g.foreignDie=4;
        for(auto &v:g.matches())CHECK(v[0]!="slot8");
    }
    for (bool block:{false,true}) {
        Game g(Barbarian,Barbarian,38);setup(g);
        g.pile[0].hand={32};g.p[1].hp=12;
        declare(g,{1,2,3,4,5},4);
        confirm(g);take(g,-1);stop(g,{4,5,1});confirm(g);
        CHECK(g.phase==Final && g.exchange.healing[1]==4);
        if(block) g.exchange.incoming[1].cancel("test");
        confirm(g);
        CHECK(g.p[0].hp==(block?50:46) && g.p[1].hp==(block?16:1));
        if(!block) {
            CHECK(!g.pending.empty());take(g,-7,0);CHECK(g.countStatus(1,"concussion")==1);
        }
        CHECK(g.phase==After);
    }
    {
        Game g(Barbarian,Barbarian,31);setup(g);g.pile[1].upgrades={28};
        g.add(1,"concussion");
        declare(g,{1,2,3,6,6},1);stop(g,{6,6,6});confirm(g);
        confirm(g);take(g,-1);stop(g,{4,5,1,1});confirm(g);confirm(g);
        CHECK(g.pending.empty() && g.countStatus(1,"concussion")==1);
    }
    {
        Game g(Barbarian,Barbarian,31);setup(g);g.pile[1].upgrades={28};
        declare(g,{1,2,3,6,6},1);stop(g,{6,6,6});confirm(g);
        confirm(g);take(g,-1);stop(g,{4,5,1,1});confirm(g);confirm(g);
        CHECK(!g.pending.empty() && g.actor==1);take(g,-7,0);
        CHECK(!g.countStatus(1,"concussion") && g.phase==After && g.p[1].hp==36);
    }
}
static void testMoonElf() {
    {
        Game g(MoonElf,Barbarian,64);setup(g);
        declare(g,{1,2,3,6,6},2);
        CHECK(g.exchange.incoming[1].amount==6);
        CHECK(g.exchange.incoming[1].breakdown(50).find("动能")==string::npos);
        g.pile[1].hand={7};
        take(g,0);
        auto option=g.view(1)["moves"].at(moveAt(g,7,1));
        CHECK(option[4]["targetStatus"]=="target");
        CHECK(option[4]["forecast"].back()==json::array({1,"hit",6,4}));
        take(g,7,1);
        CHECK(g.exchange.incoming[1].amount==4);
    }
    {
        Game g(Barbarian,MoonElf,8);setup(g);g.add(0,"entangle");g.add(0,"blind");
        g.enterRoll();CHECK(g.rolls==2);g.faces={4,4,5,6,1};take(g,-2);
        g.p[0].hp=33;confirm(g);CHECK(g.effectName=="致盲");
        stop(g,{2});confirm(g);CHECK(g.phase==After && g.p[0].hp==33 && !g.countStatus(0,"blind"));
        g.add(0,"blind");declare(g,{6,6,6,6,6},8);CHECK(g.ultimate && !g.countStatus(0,"blind"));
    }
    {
        Game g(MoonElf,Barbarian,18);setup(g);g.pile[0].upgrades={22};
        declare(g,{1,2,6,6,6},1);stop(g,{1,4,5,6,6});confirm(g);
        CHECK(g.p[1].cp==7 && g.exchange.incoming[1].amount==8);
        CHECK(g.countStatus(1,"blind") && g.countStatus(1,"entangle"));
    }
    {
        Game g(Barbarian,MoonElf,34);setup(g);
        g.pile[1].upgrades={28};g.add(1,"evade",2);
        declare(g,{1,2,3,1,2},0);confirm(g);
        CHECK(g.defenseCount(1)==5);
        take(g,-1);stop(g,{4,5,1,1,1});confirm(g);
        CHECK(g.exchange.incoming[1].total()==4 && g.exchange.incoming[0].total()==3);
        for(int v:{6,1}) {
            take(g,0);take(g,-6);stop(g,{v});confirm(g);
        }
        confirm(g);CHECK(g.p[1].hp==50 && g.p[0].hp==47);
    }
    {
        Game g(Barbarian,MoonElf,64);setup(g);
        g.add(1,"evade");g.independent(1,3);g.resume();
        CHECK(g.actor==1 && !g.pending.empty());take(g,-7,1);stop(g,{1});confirm(g);
        CHECK(g.p[1].hp==50 && g.pending.empty() && !g.protecting);
    }
    {
        Game g(MoonElf,Barbarian,58);setup(g);g.pile[0].hand={29};take(g,29);
        CHECK(g.countStatus(1,"target") && g.countStatus(0,"evade"));
        declare(g,{6,6,6,6,6},8);CHECK(g.exchange.incoming[1].amount==14);
    }
}
static void testPyromancer() {
    {
        // 星火流没有直接攻击伤害，刺藤仍属于这一轮，不能拖入眩晕追加的投掷。
        Game g(Pyromancer,Treant,7);setup(g);g.pile[0].upgrades={24};
        g.add(0,"vines");g.enterRoll();
        take(g,-1);stop(g,{1,2,3,4,5});take(g,-1);stop(g,{6,6,6,2,3});
        take(g,-2);confirm(g);
        CHECK(g.countStatus(1,"burn") && g.countStatus(1,"knockdown"));
        CHECK(g.phase==Roll && g.rolls==3 && !g.countStatus(0,"vines") && g.p[0].hp==49);
    }
    {
        Game g(Pyromancer,Barbarian,8);setup(g);g.pile[0].upgrades={21};
        declare(g,{5,5,5,5,2},2);
        CHECK(g.countStatus(0,"fire")==6 && g.p[0].limits["fire"]==6);
        CHECK(g.phase==After && g.p[1].hp==46 && g.countStatus(1,"burn"));
        g.nextTurn();CHECK(g.p[1].hp==44 && g.countStatus(1,"burn"));
        g.nextTurn();CHECK(g.countStatus(0,"fire")==5);
    }
    {
        Game g(Pyromancer,Barbarian,19);setup(g);g.pile[0].upgrades={26};
        declare(g,{1,1,3,4,6},6);stop(g,{4,1});
        CHECK(g.singleReroll && moveAt(g,-1,1)>=0);take(g,-1,1);
        CHECK(g.spinning==2 && g.faces[0]==4);stop(g,{4,2});
        CHECK(moveAt(g,-1)<0);confirm(g);
        CHECK(g.exchange.incoming[1].amount==9 && g.countStatus(1,"burn"));
    }
    {
        Game g(Pyromancer,MoonElf,2);setup(g);
        g.add(1,"target");declare(g,{6,6,6,6,6},8);
        CHECK(g.view(1)["players"][1]["hit"]==16);
        take(g,0);take(g,0);CHECK(g.p[1].hp==34 && g.countStatus(1,"knockdown"));
        g.p[1].cp=3;g.nextTurn();CHECK(g.p[1].hp==32);
        confirm(g);CHECK(g.actor==1 && !g.pending.empty());take(g,-7,0);
        CHECK(g.p[1].cp==2 && !g.countStatus(1,"knockdown") && g.phase==Roll);
    }
    {
        Game g(Pyromancer,Barbarian,33);setup(g);
        g.pile[0].hand={30};take(g,30,3);CHECK(g.p[0].cp==6 && g.countStatus(0,"fire")==4);
        declare(g,{1,2,3,4,5},4);CHECK(g.exchange.incoming[1].amount==14 && g.countStatus(0,"fire")==5);
    }
    {
        Game g(Pyromancer,Barbarian,9);setup(g);
        declare(g,{1,4,5,6,3},1);take(g,-7,0);
        CHECK(g.exchange.incoming[1].amount==3 && !g.countStatus(0,"fire"));
    }
    {
        Game g(Pyromancer,Panther,18);setup(g);
        declare(g,{6,6,6,6,1},5);take(g,0);take(g,0);
        CHECK(g.phase==Roll && g.p[1].hp==46 && !g.countStatus(1,energy));
    }
}
static void testShadowThief() {
    // 《毒伤》左侧是瞬时感叹号，可在主要阶段、对手的行动响应和效果骰窗口打出。
    CHECK(Game::isInstant(ShadowThief,32) && cardGuide(ShadowThief,32).timing.find("瞬时")!=string::npos);
    for(auto phase:{Main,After}){
        Game a(ShadowThief,Thor,12);setup(a);a.stage(phase,0);a.pile[0].hand={32};
        a.p[0].cp=1;CHECK(moveAt(a,32)<0 && a.cardBlock(32).find("费用不足")!=string::npos);
        a.p[0].cp=2;take(a,32);CHECK(a.countStatus(1,"poison")==1 && !a.p[0].cp);
    }
    Game reply(Barbarian,ShadowThief,24);setup(reply);
    reply.pile[0].hand={3};reply.pile[1].hand={32};
    take(reply,3);CHECK(reply.inReply() && reply.actor==1);take(reply,32);
    CHECK(reply.countStatus(0,"poison")==1);take(reply,0);stop(reply,{4});confirm(reply);
    Game nested(ShadowThief,Barbarian,22);setup(nested);nested.p[0].cp=2;
    nested.pile[0].hand={3};take(nested,3);stop(nested,{5});
    nested.pile[1].hand={29};take(nested,0);take(nested,29);stop(nested,{1,2,3});
    nested.pile[0].hand={32};take(nested,0);take(nested,32);confirm(nested);
    CHECK(nested.faces==Cards({5}) && nested.rollingCard==3 && nested.actor==0 && nested.rollDone);
    confirm(nested);CHECK(nested.p[0].cp==3 && nested.countStatus(1,"poison")==1 && !nested.rollDone);
    Game target(Barbarian,Doctor,12);setup(target);target.pile[0].hand={3};take(target,3);stop(target,{2});
    target.pile[1].hand={32};take(target,0);take(target,32);CHECK(!target.rollDone && target.actor==1);
    take(target,-7,0);CHECK(target.rollDone && target.roller==0 && target.faces==Cards({2}));confirm(target);
    {
        // A removal in the final window should only lift the status, not erase prior shields.
        Game g(Barbarian,ShadowThief,19);setup(g);g.add(1,"shadow");
        declare(g,{1,1,2,3,1},0);confirm(g);
        CHECK(g.phase==Final && g.exchange.incoming[1].total()==0);
        g.exchange.incoming[1].block(2,"抵挡");
        g.pile[0].hand={7};
        auto option=g.view(0)["moves"].at(moveAt(g,7,1));
        CHECK(option[4]["targetStatus"]=="shadow");
        CHECK(option[4]["forecast"].back()==json::array({1,"hit",0,6}));
        take(g,7,1);CHECK(g.exchange.incoming[1].total()==6);
        confirm(g);CHECK(g.p[1].hp==44);
    }
    {
        Game g(Barbarian,ShadowThief,14);setup(g);
        declare(g,{1,1,2,3,1},0);confirm(g);
        CHECK(g.pending.front().options.size()==2);take(g,-7,0);
        take(g,-1);stop(g,{6,6,1,2});confirm(g);
        CHECK(g.phase==Final && !g.exchange.incoming[1].total() && g.countStatus(1,"sneak"));
        confirm(g);CHECK(g.p[1].hp==50 && g.countStatus(0,"poison")==1);
        g.nextTurn();g.add(1,"shadow");g.nextTurn();
        CHECK(!g.countStatus(1,"shadow") && g.p[0].hp==49 && g.countStatus(0,"poison")==1);
    }
    {
        Game g(Barbarian,ShadowThief,22);setup(g);
        g.add(1,"shadow");declare(g,{6,6,6,6,3},5);
        confirm(g);CHECK(g.phase==Roll && g.p[1].hp==50);
        declare(g,{6,6,6,6,6},8);confirm(g);
        CHECK(g.p[1].hp==35);
    }
    {
        Game g(ShadowThief,Panther,21);setup(g);g.p[0].cp=6;
        declare(g,{1,2,3,4,5},1);g.pile[0].hand={6};take(g,6);
        CHECK(g.p[0].cp==8 && g.exchange.incoming[1].total()==9);
    }
    {
        Game g(ShadowThief,Barbarian,26);setup(g);
        g.pile[0].upgrades={25};declare(g,{3,4,4,4,6},6);
        take(g,-7,0);CHECK(g.p[0].cp==14 && g.p[1].cp==7);
        g.add(1,"poison",3);g.nextTurn();
        CHECK(g.p[1].hp==47 && g.countStatus(1,"poison")==3);
    }
    {
        Game g(Barbarian,ShadowThief,27);setup(g);g.add(1,"shadow");
        g.pile[1].hand={31};g.enterRoll();g.faces={1,2,2,3,4};take(g,0);
        take(g,31,0,6);CHECK(g.actor==1 && g.extraCard==31 && moveAt(g,31,0)<0);
        take(g,31,3,6);CHECK(g.faces==Cards({6,2,2,6,4}) && g.p[1].cp==5 && !g.extraCard);
    }
    {
        Game g(ShadowThief,Barbarian,29);setup(g);
        declare(g,{1,2,6,6,6},3);stop(g,{5});confirm(g);
        CHECK(g.countStatus(0,"shadow") && g.exchange.incoming[1].total()==3 && moveAt(g,-6)<0);
        confirm(g);confirm(g);g.nextTurn();CHECK(g.countStatus(0,"shadow"));
    }
    {
        Game g(Barbarian,ShadowThief,31);setup(g);
        g.pile[1].upgrades={26};declare(g,{1,1,2,3,1},0);confirm(g);
        take(g,-7,1);take(g,-1);stop(g,{1,2,2,3,6});confirm(g);
        CHECK(g.exchange.incoming[0].total()==6 && g.countStatus(0,"poison"));
    }
}
static void testPaladin() {
    {
        // 规则书第 14 页，弹反和两次守护均按 17 点的小计独立计算。
        Game g(Barbarian,Paladin,7);setup(g);g.pile[1].upgrades={28};
        g.add(1,"guard");g.add(1,"parry");g.startAttack(18);g.resume();
        take(g,0);take(g,-6);take(g,0);take(g,-6);confirm(g);
        take(g,-1);stop(g,{3,4,3,6});confirm(g);
        CHECK(g.countStatus(1,"guard")==1);
        g.exchange.incoming[1].modify(5);g.pile[1].hand={29};
        take(g,0);take(g,29);stop(g,{3});confirm(g);
        take(g,0);take(g,-6);confirm(g);
        CHECK(g.p[0].hp==41 && g.p[1].hp==50);
    }
    {
        Game g(Paladin,ShadowThief,8);setup(g);g.pile[0].hand={30};g.p[0].hp=30;
        take(g,30);stop(g,{1});take(g,-6,0);
        CHECK(g.p[0].cp==7 && g.spinning==1);stop(g,{5});confirm(g);
        CHECK(g.p[0].hp==34 && g.phase==Main);
    }
    // 正义祷告的“然后”在伤害之后。已有的暴击可以先用，新暴击不能倒回这次攻击。
    for(bool upgraded:{false,true})for(bool old:{false,true}){
        Game g(Paladin,Barbarian,10);setup(g);
        if(upgraded)g.pile[0].upgrades={19,24};
        if(old)g.add(0,"critical");
        auto crit=[&]{
            for(auto &m:g.moves())if(m.group==-6 && m.text.find("暴击")==0)return m.x;
            return -1;
        };
        declare(g,{6,6,6,6,3},5,0);
        CHECK(g.p[0].cp==9+upgraded && (crit()>=0)==old);
        CHECK(g.exchange.incoming[1].canDefend()!=upgraded);
        if(old)take(g,-6,crit());
        CHECK(g.exchange.incoming[1].total()==8+4*old && !g.countStatus(0,"critical"));
        confirm(g);
        if(!upgraded){take(g,-1);stop(g,{1,1,1});confirm(g);}
        CHECK(g.phase==Final && crit()<0 && g.p[0].cp==9+upgraded);
        confirm(g);
        CHECK(g.phase==After && g.countStatus(0,"critical")==1 && g.p[0].cp==11+upgraded);
    }
    {
        Game g(Paladin,Barbarian,83);setup(g);g.pile[0].upgrades={20};
        declare(g,{1,2,4,5,6},1,1);CHECK(g.pending.empty());
        confirm(g);confirm(g);CHECK(g.phase==After && !g.pending.empty());
        take(g,-7,0);CHECK(g.countStatus(0,"critical")==1);
    }
    {
        Game g(Barbarian,Paladin,15);setup(g);g.add(1,"blessing");g.p[1].hp=2;
        declare(g,{6,6,6,6,6},8);confirm(g);
        CHECK(g.p[1].hp==1 && !g.countStatus(1,"blessing") && g.phase==Roll);
        g.independent(1,1);CHECK(g.phase==Over);
    }
    {
        Game g(Paladin,Barbarian,57);setup(g);
        g.add(0,"accuracy");declare(g,{1,2,3,4,5},3);
        take(g,-6,0);CHECK(g.exchange.incoming[1].kind==Kind::Undefendable);
        confirm(g);confirm(g);CHECK(g.p[0].hp==52 && g.p[1].hp==42);
    }
}
static void testMonk() {
    {
        Game g(Monk,Barbarian,1);setup(g);
        g.pile[0].hand={30};take(g,30);
        declare(g,{1,2,3,4,4},3);
        CHECK(g.countStatus(0,"chi")==4 && !g.attackChi(0) && moveAt(g,-6)<0);
        CHECK(g.view(0)["players"][0]["tray"][0]["ready"]==0);
        g.nextTurn();CHECK(g.attackChi(0)==4);
    }
    {
        Game g(Monk,Barbarian,4);setup(g);g.p[0].setStatus("chi",5);
        declare(g,{6,6,6,6,1},5);
        CHECK(g.p[0].limits["chi"]==6 && !g.pending.empty());
        take(g,-7,0);
        CHECK(g.exchange.incoming[1].amount==9 && g.countStatus(0,"chi")==6 && g.attackChi(0)==1);
        take(g,-6);CHECK(!g.attackChi(0) && g.exchange.incoming[1].amount==10);
    }
    {
        Game g(Monk,Barbarian,8);setup(g);g.pile[0].upgrades={21};
        g.add(0,"chi");declare(g,{3,3,3,1,6},1);stop(g,{1,3,6});
        take(g,-1,0);CHECK(g.spinning==1 && !g.countStatus(0,"chi"));
        stop(g,{3,3,6});CHECK(moveAt(g,-1)<0);confirm(g);
        CHECK(g.countStatus(1,"knockdown")==1 && g.exchange.incoming[1].amount==12);
    }
    {
        Game g(Barbarian,Monk,13);setup(g);
        g.pile[1].upgrades={28};declare(g,{1,1,1,4,5},0);
        confirm(g);take(g,-1);stop(g,{4,4,5,5,6});confirm(g);
        CHECK(!g.pending.empty());take(g,-7,0);take(g,0);take(g,-6);
        confirm(g);CHECK(g.p[1].hp==50 && g.countStatus(1,"evade")==1);
    }
    {
        Game g(Monk,Loki,67);setup(g);g.add(0,"purify");
        g.seals[0]["slot1"]="风暴突袭";g.add(0,"seal");
        take(g,-6);take(g,-7,0);
        CHECK(g.seals[0].empty() && !g.countStatus(0,"purify") && !g.countStatus(0,"seal"));
    }
    {
        Game g(ShadowThief,Monk,69);setup(g);g.add(1,"poison",3);g.add(1,"chi",2);
        g.nextTurn();CHECK(!g.pending.empty());take(g,-7,1);
        CHECK(g.p[1].hp==49 && !g.countStatus(1,"chi"));
    }
}
static void testNinja() {
    {
        // 影牙一次获得两枚忍术。满层时每枚都可以先花再补，投出 6 的选择要先做完。
        Game g(Ninja,Barbarian,13);setup(g);g.add(0,"ninjutsu",3);
        declare(g,{1,2,3,4,5},4);
        take(g,-7,0);stop(g,{6});confirm(g);take(g,-7,1);
        CHECK(g.countStatus(1,"delayedPoison")==1 && !g.pending.empty());
        take(g,-7,0);stop(g,{4});confirm(g);
        CHECK(g.pending.empty() && g.countStatus(0,"ninjutsu")==3 && g.exchange.incoming[1].total()==10);
    }
    {
        Game g(Ninja,Barbarian,2);setup(g);
        declare(g,{1,2,3,4,5},4);take(g,-6);stop(g,{6});confirm(g);
        CHECK(g.pending.front().options.size()==3);take(g,-7,2);confirm(g);
        CHECK(g.phase==Final && g.exchange.incoming[1].kind==Kind::Undefendable);
        take(g,-6);stop(g,{6});confirm(g);CHECK(g.pending.front().options.size()==2);
        take(g,-7,1);CHECK(g.countStatus(1,"delayedPoison")==1);
    }
    {
        Game g(Ninja,Barbarian,8);setup(g);
        g.add(0,"ninjutsu");declare(g,{1,1,2,3,4},0);confirm(g);
        take(g,-1);stop(g,{2,2,2});confirm(g);
        take(g,-6);stop(g,{6});confirm(g);
        CHECK(g.pending.front().options.size()==2 && g.exchange.incoming[1].canDefend());
    }
    {
        Game g(Ninja,Barbarian,10);setup(g);g.pile[0].upgrades={25};
        declare(g,{1,2,3,4,5},6);stop(g,{2,2,4,6,2});
        CHECK(moveAt(g,-1,7)<0 && moveAt(g,-1,17)>=0);
        take(g,-1,17);CHECK(g.spinning==17);
        stop(g,{4,2,4,6,6});CHECK(moveAt(g,-1)<0);confirm(g);
        CHECK(g.countStatus(1,"delayedPoison")==1 && g.exchange.incoming[1].amount==5);
    }
    {
        Game g(Barbarian,Ninja,5);setup(g);g.pile[1].upgrades={26};
        declare(g,{1,1,2,3,3},0);confirm(g);take(g,-1);stop(g,{1,2,3});
        CHECK(moveAt(g,-1,7)<0 && g.view(0)["defenseRerollLimit"]==2);
        take(g,-1,3);stop(g,{6,6,3});CHECK(g.view(1)["defenseRerollLimit"]==0);confirm(g);
        CHECK(g.countStatus(1,"smoke") && g.exchange.incoming[0].total()==1);
        take(g,0);take(g,-6);stop(g,{3});confirm(g);confirm(g);
        CHECK(g.p[1].hp==50 && g.p[0].hp==49);
    }
    {
        Game g(Ninja,Monk,37);setup(g);g.add(0,"delayedPoison",2);g.add(0,"smoke");
        g.stage(After,0);confirm(g);
        CHECK(g.active==0 && !g.pending.empty() && !g.countStatus(0,"delayedPoison"));
        take(g,-7,1);stop(g,{4});confirm(g);
        CHECK(g.active==1 && g.p[0].hp==44 && g.turn==2);
    }
    {
        Game g(Ninja,Loki,47);setup(g);g.pile[0].hand={32,10,5};
        take(g,32);CHECK(g.pending.front().options[1].cardFace==5);
        take(g,-7,1);take(g,-7,0);
        CHECK(g.countStatus(0,"smoke") && g.pile[0].hand==Cards({10}));
    }
}
static void testTreant() {
    {
        Game g(Treant,Barbarian,16);setup(g);
        g.nextTurn();g.nextTurn();CHECK(g.countStatus(0,"seed")==1);
        g.pile[0].hand={1,2,4,7,31};
        for(int id:{1,2,4,7}) CHECK(moveAt(g,id)<0);
        take(g,31);take(g,-7,0);
        CHECK(!g.countStatus(0,"seed") && g.countStatus(0,"sapling")==1 && !g.countStatus(0,"dryad"));
        CHECK(g.pending.empty() && moveAt(g,-6)>=0);
        take(g,-6,0);CHECK(g.p[0].hp==51 && !g.countStatus(0,"sapling"));
    }
    {
        Game g(Treant,Barbarian,2);setup(g);
        g.add(0,"seed",2);g.add(0,"well");
        declare(g,{1,2,4,4,5},1);take(g,-7,0);take(g,-7,0);take(g,-7,0);
        CHECK(g.spirits(0)==0 && !g.countStatus(0,"well") && !g.flags[0]["usedSeed"]);
        CHECK(g.exchange.incoming[1].kind==Kind::Undefendable && g.exchange.incoming[1].total()==10);
    }
    {
        Game g(Treant,Panther,7);setup(g);g.add(0,"seed",2);
        g.pile[0].hand={3};take(g,3);stop(g,{1});take(g,-6,0);
        stop(g,{5});CHECK(moveAt(g,-6)<0 && g.countStatus(0,"seed")==1);
        confirm(g);CHECK(g.p[0].cp==12);
    }
    {
        Game g(Barbarian,Treant,9);setup(g);
        g.p[0].hp=1;g.p[1].hp=3;g.add(0,"vines");
        g.enterRoll();take(g,-1);stop(g,{1,2,3,4,5});take(g,-1);stop(g,{6,6,6,6,1});
        take(g,-2,0);confirm(g);confirm(g);
        CHECK(g.phase==Over && !g.p[0].hp && !g.p[1].hp);
    }
    {
        Game g(Treant,Panther,14);setup(g);g.add(0,"vines");g.add(0,"seed");
        g.enterRoll();take(g,-1);stop(g,{1,2,3,4,6});take(g,-6);
        stop(g,{5,2,3,4,6});CHECK(!g.vineDamage());take(g,-1);stop(g,{1,2,3,4,5});
        CHECK(g.vineDamage()==1);g.removeOne(0,"vines");confirm(g);
        CHECK(g.p[0].hp==50 && g.phase==After);
    }
    {
        Game g(Treant,Treant,13);setup(g);g.add(1,"dryad");declare(g,{1,2,3,4,6},3);
        take(g,0);take(g,-6);CHECK(!g.countStatus(1,"vines") && !g.countStatus(1,"dryad"));
    }
    {
        Game g(Treant,Barbarian,5);setup(g);g.add(0,"dryad");
        declare(g,{6,6,6,6,1},5);take(g,-7,0);
        CHECK(g.exchange.incoming[1].amount==8);take(g,-6);
        CHECK(g.exchange.incoming[1].amount==11 && g.spirits(0)==2);
    }
}
int main(int argc,char **argv) {
    int h=argc>1?stoi(argv[1]):Barbarian;
    verifyKit(h);
    switch(h) {
    case Barbarian: testBarbarian(); break;
    case MoonElf: testMoonElf(); break;
    case Pyromancer: testPyromancer(); break;
    case ShadowThief: testShadowThief(); break;
    case Paladin: testPaladin(); break;
    case Monk: testMonk(); break;
    case Ninja: testNinja(); break;
    case Treant: testTreant(); break;
    default: CHECK(false);
    }
    playMatch(h,h,341+h);
    playMatch(Loki,h,586+h);
    playMatch(h,Witch,213+h);
    cout << "PASS " << heroName[h] << endl;
    return 0;
}
