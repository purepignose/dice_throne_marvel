// Emscripten rule checks. Reuse the same dealing, dice and priority helpers as Season One.
#define main seasonOneChecks
#include "season1.cpp"
#undef main

static int effect(Game &g,const string &name) {
    for(auto &m:g.moves()) if(m.group==-6 && m.text.find(name)!=string::npos)return m.x;
    return -1;
}
static void use(Game &g,const string &name){
    int x=effect(g,name);
    if(x<0)cerr<<name<<" unavailable: "<<g.view(g.actor)["moves"]<<endl;
    CHECK(x>=0);
    take(g,-6,x);
}

static void testGunslinger() {
    for (int level:{1,2,3}) {
        Game g(Gunslinger,Thor,15);setup(g);
        if(level>1)g.pile[0].upgrades={level==2?22:23};
        declare(g,{1,2,3,4,4},3);stop(g,{4});confirm(g);
        CHECK(g.roller==1 && g.rollDone);
        stop(g,{5});take(g,0);g.pile[0].hand={8};take(g,8,0,4);confirm(g);
        CHECK(g.exchange.incoming[1].total()==6+level);
    }
    for (bool trained:{false,true}) {
        Game g(Barbarian,Gunslinger,21);setup(g);
        if(trained)g.pile[1].upgrades={27};
        declare(g,{1,1,1,4,5},0);confirm(g);
        CHECK(g.defenseCount(1)==1);
        take(g,-1);stop(g,{3});confirm(g);
        CHECK(g.roller==0);
        stop(g,{3});confirm(g);
        if(trained)take(g,-7,1);
        CHECK(g.exchange.incoming[0].amount==(trained?0:1) && g.exchange.incoming[1].halves==trained);
    }
    Game g(Gunslinger,Barbarian,73);setup(g);
    g.p[0].cp=4;g.add(0,"reload");
    declare(g,{6,6,6,6,6},8);
    CHECK(g.p[0].cp==5 && g.exchange.incoming[1].amount==11 && g.countStatus(1,"knockdown"));
    use(g,"重新装弹");stop(g,{1});take(g,-1);stop(g,{5});take(g,0);
    CHECK(g.exchange.incoming[1].total()==14);
    Game w(Gunslinger,Loki,11);setup(w);w.add(0,"reload");w.pile[0].hand={29};
    declare(w,{1,1,1,2,2},0);use(w,"重新装弹");stop(w,{2});take(w,29);stop(w,{5});confirm(w);
    CHECK(w.exchange.incoming[1].amount==9);
}
static void testSamurai() {
    Game g(Samurai,Samurai,497);setup(g);
    CHECK(g.countStatus(0,"honor")+g.countStatus(1,"honor")==1);
    g.p[0].setStatus("honor",0);g.add(0,"dishonor",2);
    declare(g,{1,2,3,4,5},4);
    stop(g,{1,2,4,6});confirm(g);
    CHECK(g.exchange.incoming[1].amount==7 && !g.countStatus(0,"dishonor") && g.countStatus(1,"dishonor")==1);
    g.add(0,"honor",2);use(g,"荣耀 ×2");CHECK(g.exchange.incoming[1].amount==10);
    confirm(g);take(g,-1);stop(g,{1,2,6});confirm(g);
    CHECK(g.exchange.incoming[1].total()==8 && g.exchange.incoming[0].total()==2);
    take(g,0);use(g,"反击");stop(g,{5});confirm(g);
    CHECK(g.exchange.incoming[0].total()==5);
    confirm(g);g.nextTurn();CHECK(g.countStatus(0,"honor")==1);
    Game u(Samurai,Samurai,443);setup(u);u.add(0,"dishonor",2);
    declare(u,{6,6,6,6,6},8);
    CHECK(u.exchange.incoming[1].amount==13 && !u.countStatus(0,"dishonor") && u.countStatus(1,"dishonor")==2);
    Game v(Samurai,Loki,34);setup(v);v.pile[0].upgrades={21};v.add(0,"dishonor");
    declare(v,{5,5,4,1,1},1,1);
    CHECK(v.phase==After && v.countStatus(0,"dishonor")==1 && v.countStatus(1,"dishonor")==2);
}
static void testTactician(){
    Game g(Tactician,Samurai,70);setup(g);
    g.add(0,"advantage",2);
    declare(g,{1,2,3,4,4},3);
    use(g,"施加锁定");CHECK(g.exchange.incoming[1].total()==8 && g.countStatus(1,"target"));
    Game w(Tactician,Loki,32);setup(w);w.pile[0].hand={28,29};
    take(w,28);stop(w,{2});take(w,29);use(w,"重投骰 1");stop(w,{6});confirm(w);
    CHECK(w.countStatus(0,"advantage")==5);
    w.add(0,"advantage",2);w.resume();CHECK(!w.pending.empty());take(w,-7,0);
    CHECK(w.countStatus(0,"advantage")==5 && w.p[0].cp==9);take(w,-7,0);
    CHECK(w.pending.empty() && w.p[0].cp==10);
    Game q(Tactician,Barbarian,13);setup(q);
    declare(q,{1,4,5,5,6},6);stop(q,{5});confirm(q);
    CHECK(q.phase==Roll && q.rolls==3 && q.countStatus(0,"advantage")==5);
    q.add(0,"constrict");q.add(0,"entangle");q.enterRoll();
    CHECK(q.rolls==1);use(q,"解除");CHECK(q.rolls==2 && q.p[0].cp==8);
    Game u(Tactician,Barbarian,13);setup(u);u.add(0,"advantage",2);
    declare(u,{6,6,6,6,6},8);
    CHECK(u.countStatus(0,"advantage")==6 && u.pending.empty() && u.countStatus(1,"constrict"));
    CHECK(u.exchange.incoming[1].total()==14);
}
static void testHuntress(){
    Game g(Huntress,Huntress,53);setup(g);g.add(1,"bond");
    declare(g,{1,2,1,3,5},1);
    CHECK(g.exchange.incoming[1].amount==4);
    confirm(g);CHECK(!g.pending.empty());take(g,-7,2);confirm(g);
    CHECK(g.pending.front().options.size()==5);take(g,-7,3);
    CHECK(g.p[1].hp==49 && g.nyraHP[1]==2 && !g.countStatus(1,"bond"));
    Game d(Barbarian,Huntress,75);setup(d);
    declare(d,{1,1,1,1,1},0);confirm(d);take(d,-7,1);confirm(d);
    CHECK(!d.nyraActive[1] && d.nyraHP[1]==0 && d.p[1].hp==50);
    d.nyraHealth(1,4);d.nextTurn();CHECK(!d.nyraActive[1] && d.nyraHP[1]==5);
    d.maintain(1);CHECK(d.nyraActive[1]);
    Game m(Huntress,Huntress,11);setup(m);
    declare(m,{6,6,6,6,6},8);
    CHECK(m.exchange.incoming[1].total()==14);
    take(m,0);CHECK(m.phase==Final && m.pending.empty());take(m,0);
    CHECK(m.p[1].hp==36 && m.nyraHP[1]==5);
    m.nextTurn();stop(m,{1});confirm(m);stop(m,{6});confirm(m);
    CHECK(m.p[1].hp==35 && m.countStatus(1,"bleed")==1);
    Game t(Huntress,Samurai,66);setup(t);t.nyraHealth(0,-5);
    declare(t,{1,2,1,2,1},0);CHECK(t.exchange.incoming[1].amount==5);
}
static void testCursedPirate(){
    Game g(CursedPirate,Barbarian,111);setup(g);
    CHECK(g.countStatus(0,"coin")==3 && g.p[0].limits["coin"]==5 && g.p[1].limits["coin"]==3);
    g.p[0].setStatus("coin",1);g.nextTurn();CHECK(!g.cursed[0] && !g.countStatus(0,"coin"));
    g.nextTurn();g.nextTurn();CHECK(g.cursed[0] && g.defenseCount(0)==5);
    g.add(0,"guard");g.nextTurn();CHECK(g.p[0].hp==46 && g.countStatus(0,"guard"));
    setup(g);
    g.add(1,"keg");declare(g,{1,1,1,2,3},0);
    Game shield(CursedPirate,Barbarian,52);setup(shield);shield.cursed[0]=true;
    shield.pile[1].hand={10};shield.add(1,"keg");
    declare(shield,{1,1,1,2,3},0);
    CHECK(shield.protecting && shield.pending.front().options[1].card==10 && !shield.exchange.incoming[1].amount);
    take(shield,-7,1);
    CHECK(!shield.protecting && shield.p[1].hp==50 && shield.exchange.incoming[1].total()==9);
    CHECK(g.p[1].hp==47 && g.countStatus(1,"keg")==1 && g.exchange.incoming[1].total()==9);
    Game h(CursedPirate,Barbarian,25);setup(h);declare(h,{6,6,6,6,6},8);
    CHECK(h.pending.front().options.size()==3);take(h,-7,2);
    CHECK(h.countStatus(0,"coin")==3 && h.countStatus(1,"truce") && h.exchange.incoming[1].total()==12);
    Game t(Barbarian,CursedPirate,7);setup(t);t.cursed[1]=true;t.add(0,"truce");
    declare(t,{1,2,3,1,1},0);CHECK(!t.countStatus(0,"keg") && t.phase==After && !t.countStatus(0,"truce"));
    t.enterRoll();t.faces={2,2,3,4,5};confirm(t);CHECK(t.countStatus(0,"keg"));
    Game r(Barbarian,CursedPirate,52);setup(r);
    r.enterRoll();r.rollFor(0,2,"判定",[](Cards){});r.resume();stop(r,{2,3});
    r.pile[1].hand={24};take(r,0);take(r,24,1);take(r,-7,1);
    CHECK(r.rollDone && r.spinning==2);stop(r,{2,6});confirm(r);CHECK(r.phase==Roll);
}
static void testArtificer(){
    Game g(Artificer,Loki,18);setup(g);
    CHECK(g.countStatus(0,"synth")==3);
    use(g,"制造电能");CHECK(g.robot(0,1)==1 && g.countStatus(0,"synth")==1);
    g.add(0,"synth",3);use(g,"升级电能");CHECK(g.robot(0,1)==2 && g.countStatus(0,"synth")==1);
    g.makeRobot(0,2,false);g.add(1,"nano",2);
    declare(g,{6,6,6,6,6},8);take(g,-7,0);take(g,-7,0);
    CHECK(g.exchange.incoming[1].total()==18 && !g.countStatus(1,"nano") && effect(g,"电能机器人")==-1);
    CHECK(g.countStatus(0,"synth")==3);
    Game w(Artificer,Artificer,86);setup(w);
    declare(w,{1,1,1,4,4},0);take(w,-7,1);stop(w,{2,2,5});confirm(w);
    CHECK(w.exchange.incoming[1].total()==6 && w.countStatus(0,"synth")==2);
    Game h(Artificer,Loki,19);setup(h);h.makeRobot(0,2,true);h.add(0,"synth",1);h.add(1,"nano",1);
    h.maintain(0);take(h,-7,0);take(h,-7,0);take(h,-7,0);
    CHECK(!h.maintaining && h.p[1].hp==47 && !h.countStatus(1,"nano") && !h.countStatus(0,"synth"));
    Game t(Artificer,Artificer,42);setup(t);t.makeRobot(1,0,true);
    declare(t,{6,6,6,6,2},5);confirm(t);take(t,0);use(t,"治疗机器人");
    stop(t,{4});confirm(t);take(t,0);use(t,"治疗机器人");stop(t,{2});confirm(t);
    CHECK(t.exchange.healing[1]==3 && t.flags[1]["healBot"]==2);
    confirm(t);CHECK(t.p[1].hp==47);
}
static void testSeraph(){
    Game g(Seraph,Barbarian,25);setup(g);g.add(0,"flight");
    declare(g,{1,1,1,4,5},2);use(g,"飞行");stop(g,{2,3});confirm(g);
    CHECK(g.exchange.incoming[1].canDefend());
    use(g,"飞行");stop(g,{2,6});confirm(g);
    CHECK(!g.exchange.incoming[1].canDefend() && !g.countStatus(0,"flight"));
    Game d(Barbarian,Seraph,96);setup(d);d.pile[1].upgrades={28};
    declare(d,{1,1,1,4,4},0);confirm(d);CHECK(d.defenseCount(1)==1 && d.defRolls==2);
    take(d,-1);stop(d,{3});take(d,-1);stop(d,{4});confirm(d);
    take(d,0);use(d,"飞行");stop(d,{6,2});confirm(d);confirm(d);CHECK(d.p[1].hp==50);
    Game m(Seraph,Barbarian,91);setup(m);m.add(0,"glare");
    declare(m,{1,1,2,5,6},0);stop(m,{3});confirm(m);CHECK(m.exchange.incoming[1].total()==2);
    Game h(Seraph,Loki,11);setup(h);h.add(0,"glare");
    declare(h,{6,6,6,6,6},8);
    CHECK(h.ultimate && !h.rollDone && !h.countStatus(0,"glare") && h.countStatus(0,"blessing"));
    Game s(Seraph,Barbarian,52);setup(s);s.add(1,"guard");
    declare(s,{1,3,5,5,6},6);take(s,-7,1);take(s,-7,0);
    CHECK(s.countStatus(1,"guard")==1 && s.removeAfterReply=="guard");
    take(s,0);use(s,"守护");confirm(s);CHECK(s.exchange.incoming[1].total()==2 && s.removeAfterReply.empty());
}
static void testVampireLord(){
    Game g(VampireLord,Barbarian,45);setup(g);
    g.p[0].hp=27;g.add(0,"blood",4);
    declare(g,{1,2,3,4,5},4);CHECK(!g.pending.empty());
    take(g,-7,0);CHECK(g.countStatus(0,"blood")==4 && g.exchange.incoming[1].total()==10);
    use(g,"实际造成");g.exchange.incoming[1].block(3,"守护");
    g.exchange.incoming[0]={3,Kind::Normal,false};
    g.phase=Final;confirm(g);CHECK(g.p[1].hp==43 && g.p[0].hp==31);
    Game b(Barbarian,VampireLord,19);setup(b);b.add(1,"hypnosis");
    b.enterRoll();b.faces={6,6,6,6,6};
    int k=0;for(auto v:b.matches()){if(v[0]=="slot8")break;++k;}
    take(b,-2,k);use(b,"催眠");stop(b,{5});confirm(b);
    CHECK(b.effectDice.size()==5 && b.actor==1 && b.effectRoller==0);
    take(b,-7,3);CHECK(b.spinning==8 && b.roller==0);
    stop(b,{6,6,6,1,6});confirm(b);CHECK(b.phase==Roll && !b.ultimate);
    Game v(Seraph,VampireLord,31);setup(v);v.add(1,"hypnosis");
    declare(v,{1,3,4,5,6},1);stop(v,{1,2,3,6});take(v,0);use(v,"催眠");
    stop(v,{6});confirm(v);take(v,-7,1);
    CHECK(v.rollDone && v.spinning==2 && v.roller==0 && v.faces.size()==4);
    stop(v,{1,5,3,6});confirm(v);CHECK(v.exchange.incoming[1].total()==4 && v.countStatus(0,"purify")==1);
    Game a(VampireLord,Loki,12);setup(a);a.add(0,"blood",2);a.add(0,"bleed");
    use(a,"移除自己");take(a,-7,0);CHECK(!a.countStatus(0,"bleed") && !a.countStatus(0,"blood"));
    a.add(0,"blood",2);a.add(0,"bleed");CHECK(effect(a,"移除自己")==-1);
    a.add(0,"blood");use(a,"抽二弃一");CHECK(a.pending.front().options[0].cardFace);
    take(a,-7,0);CHECK(a.pile[0].hand.size()==1);
    Game z(VampireLord,Loki,31);setup(z);declare(z,{6,6,6,6,6},8);int card=z.pile[0].deck.front();
    CHECK(z.pending.front().options[0].cardFace==card && !z.view(1).dump().empty());
    take(z,-7,0);CHECK(z.pile[0].hand.front()==card && z.ultimate && z.exchange.incoming[1].total()==10);
    Game e(Barbarian,VampireLord,251);setup(e);e.p[1].hp=40;
    declare(e,{1,1,1,3,5},0);confirm(e);take(e,-1);stop(e,{6,6,6});confirm(e);
    int n=e.exchange.incoming[1].total();confirm(e);
    CHECK(e.p[0].hp==47 && e.p[1].hp==43-n);
}
static void testSanta(){
    Game g(Santa,Barbarian,87);setup(g);g.add(0,"nog",2);g.pile[0].hand={31};
    take(g,31);CHECK(g.countStatus(0,"nog")==5 && g.pending.empty());
    g.pile[0].hand={31};take(g,31);take(g,-7,0);stop(g,{3});confirm(g);
    CHECK(g.p[1].hp==48 && g.countStatus(0,"nog")==5 && g.phase==Main);
    Game m(Santa,Barbarian,45);setup(m);m.pile[0].hand={27};take(m,27);
    auto j=m.view(1);CHECK(j["moves"].empty());take(m,-7,1);take(m,-7,0);
    CHECK(m.countStatus(0,"nog")==3 && m.countStatus(0,"bell")==1);
    Game e(Barbarian,Santa,56);setup(e);e.pile[0].hand={3};take(e,3);
    stop(e,{2});e.pile[1].hand={32};take(e,0);take(e,32);stop(e,{5});confirm(e);
    CHECK(e.rollDone && e.faces==Cards({2}) && e.countStatus(1,"bell")==3);
    confirm(e);CHECK(e.p[0].cp==10);
    e.pile[1].hand={32};e.actor=1;take(e,32);stop(e,{1});use(e,"改为 6");
    CHECK(!e.countStatus(1,"bell") && e.faces[0]==6);confirm(e);CHECK(e.countStatus(1,"bell")==3);
    Game h(Santa,Barbarian,1);setup(h);h.pile[0].hand={28};
    declare(h,{1,3,4,5,6},1);stop(h,{6});confirm(h);take(h,28);
    CHECK(h.countStatus(1,"bell")==1 && h.actor==1);take(h,-7,1);
    CHECK(h.exchange.incoming[1].total()==14 && !h.exchange.incoming[1].canDefend());
    Game x(Santa,Loki,41);setup(x);declare(x,{1,1,3,6,6},2);
    CHECK(x.p[0].cp==10 && x.p[1].cp==10 && x.exchange.incoming[1].total()==9);
    for(int hp:{10,50}){
        Game z(Santa,Barbarian,33);setup(z);z.p[1].hp=hp;
        declare(z,{6,6,6,6,6},8);take(z,0);take(z,0);
        CHECK(hp==10 ? z.phase==Over : (z.phase==Roll && z.active==0 && z.rolls==3 && z.p[1].hp==40));
    }
}
static void testKrampus(){
    Game g(Krampus,Santa,61);setup(g);
    CHECK(g.dolls[0].size()==1 && g.dollDeck[0].size()==5 && g.pile[0].deck.size()==28);
    CHECK(g.view(0)["players"]==g.view(1)["players"]);
    g.add(1,"coal",4);g.p[1].cp=15;g.p[1].addCP(1);
    CHECK(g.countStatus(1,"coal")==4);g.p[1].spendCP(2);g.p[1].addCP(2);
    CHECK(g.p[1].cp==14 && !g.countStatus(1,"coal"));
    g.dolls[0]={0,1,3};g.dollDeck[0]={2};g.dollBin[0]={4,5};
    g.pile[0].hand={26};take(g,26);
    CHECK(g.dolls[0].size()==5 && g.dollBin[0].empty() && g.dollDeck[0].size()==1);
    CHECK(g.view(0)["moves"][0][4]["doll"]==0);
    take(g,-7,0);take(g,-7,1);CHECK(g.dolls[0].size()==3 && g.dollBin[0].size()==2);
    Game x(Krampus,Barbarian,35);setup(x);x.dolls[0]={1,2};x.p[0].hp=31;
    x.pile[0].hand={28,31};declare(x,{1,2,3,6,6},0);
    take(x,28);take(x,-7,0);
    CHECK(x.exchange.healing[0]==4 && x.exchange.incoming[1].total()==9 && x.dolls[0].size()==2);
    CHECK(effect(x,"咬咬")==-1 && !x.pile[0].hand.size());
    x.pile[0].hand={29};take(x,29);CHECK(x.countStatus(1,"coal")==2 && x.exchange.incoming[1].total()==12);
    x.p[1].setStatus("coal",0);CHECK(x.exchange.incoming[1].total()==12);
    Game b(Barbarian,Krampus,28);setup(b);b.dolls[1]={4,5};
    declare(b,{1,2,2,4,6},0);confirm(b);take(b,-1);stop(b,{6,4,5});confirm(b);
    CHECK(b.exchange.incoming[0].total()==2);
    take(b,0);use(b,"糊糊");
    CHECK(b.exchange.incoming[0].total()==2 && b.exchange.incoming[1].blocked==3 && b.dolls[1].size()==1);
    Game s(Krampus,Barbarian,61);setup(s);s.dolls[0]={0};s.dollDeck[0]={2,3,4,1,5};
    declare(s,{6,6,6,6,6},8);take(s,-7,0);
    CHECK(s.dolls[0].size()==3 && s.ultimate && s.exchange.incoming[1].total()==13);
    Game m(Krampus,Barbarian,3);setup(m);m.dolls[0]={5};m.pile[0].hand={31};
    m.enterRoll();take(m,31);take(m,-7,0);CHECK(m.rolls==4 && m.dolls[0].size()==1 && effect(m,"虫虫")==-1);
}
int main(int argc,char **argv) {
    for (int h=seasonTwoStart;h<HeroCount;h++) {
        if(argc>1 && stoi(argv[1])!=h)continue;
        cout << heroName[h] << endl;
        verifyKit(h);
        switch(h) {
        case Gunslinger: testGunslinger(); break;
        case Samurai: testSamurai(); break;
        case Tactician: testTactician(); break;
        case Huntress: testHuntress(); break;
        case CursedPirate: testCursedPirate(); break;
        case Artificer: testArtificer(); break;
        case Seraph: testSeraph(); break;
        case VampireLord: testVampireLord(); break;
        case Santa: testSanta(); break;
        case Krampus: testKrampus(); break;
        default: CHECK(false);
        }
        playMatch(h,h,341+h);
        playMatch(Loki,h,586+h);
        playMatch(h,Witch,213+h);
        cout << "PASS " << heroName[h] << endl;
    }
    return 0;
}
