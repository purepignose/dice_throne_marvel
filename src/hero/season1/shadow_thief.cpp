#include "../../core/game.h"

namespace {
const bool initShadowThief = [] {
    kits[ShadowThief] = {
        {upgrade("匕首突刺",0,0,31), upgrade("破隐一击",2,1,28),
         upgrade("迅捷突袭",2,2,29), upgrade("暗影之舞",1,3,27),
         upgrade("卡牌大师",2,4,26), upgrade("暗影防御",3,5,25),
         upgrade("扒窃",1,6,30), upgrade("后发制人",4,7,24),
         actionCard("与影共生",0,18,MainAction,"投一骰，6 获得隐匿攻击和 2 CP，否则抽一张牌。"),
         actionCard("卡牌戏法",2,19,MainAction,"对手随机弃一张。自己抽一张，有暗影则改抽两张。"),
         actionCard("遁入阴影",4,20,InstantAction,"获得暗影。无法避免已经激活的终极能力。"),
         actionCard("暗影币",0,21,InstantAction,"获得 2 CP，有暗影则改为 3 CP。"),
         actionCard("暗影操控",4,22,RollAction,"改变任意一颗骰子的点数，有暗影则改两颗不同的骰子。"),
         actionCard("毒伤",2,23,RollAction,"对对手施加一枚中毒。"),
         actionCard("鬼鬼祟祟",1,32,MainAction,"获得隐匿攻击。")},
        {"匕首突刺","破隐一击","迅捷突袭","暗影之舞","卡牌大师","暗影防御","扒窃","后发制人","暗影刺杀"},
        4,{6,4,8,12,17,14,15,16,13,1,33,7,11,3,2,5,10,9},"shadow"};
    tokens["shadow"] = {"暗影","免受对手进攻投掷造成的伤害且不防御。其他效果照常生效，终极能力例外。完整度过自己的一个回合后移除。",ShadowThief,1,100};
    tokens["sneak"] = {"隐匿攻击","攻击时花费，投一骰，将点数加到本次攻击伤害。不能修正真实伤害。",ShadowThief,1,83};
    tokens["poison"] = {"中毒","维持阶段每枚造成 1 点伤害，合并结算，结算后仍保留。",ShadowThief,3,3};
    return true;
}();
} // namespace

void Game::shadowThiefMoves(vector<Strings> &out) {
    FaceCounts f(natural());
    int dagger=f(1,2), bag=f(3,4);
    SkillList mv{ShadowThief,out};
    if (dagger>=3) mv(0,dagger);
    if (straight()==5) mv(1);
    if (up(active,1) && dagger && bag && f[5] && f[6]) mv(1,1,"穿刺攻击");
    if (straight()>=4) mv(2);
    if (up(active,2) && dagger>=2 && f[6]>=2) mv(2,1,"暗影突袭");
    if (f[6]>=3) mv(3);
    if (f[5]>=2) mv(4);
    if (bag>=2) mv(6,bag);
    if (f[6]==5) mv(8);
}

void Game::discardRandom(int seat) {
    auto &deck=pile[seat];
    if (deck.hand.empty()) return;
    auto it=deck.hand.begin()+uniform_int_distribution<int>(0,int(deck.hand.size())-1)(rng);
    int id=*it;
    deck.discarded.push_back(id);
    deck.hand.erase(it);
    noteCard(p[seat].name+" 随机弃掉 "+cardInfo(heroes[seat],id).name,seat,id);
}

void Game::shadowThiefSkill() {
    int a=active,d=1-a,k=skill[4]-'0';
    bool better=up(a,k);
    FaceCounts f(natural());
    switch (k) {
    case 0:
        if (better || f(3,4)) p[a].addCP(1);
        if (f[6]) add(d,"poison");
        if (better && f[5]) draw(a,1);
        startAttack(2*sub-2);
        break;
    case 1:
        if (sub) {
            p[a].addCP(1);
            add(a,"sneak");
            draw(a,1);
            add(d,"poison");
            stage(After,a);
        } else {
            p[a].addCP(3+better);
            startAttack(p[a].cp);
        }
        break;
    case 2:
        if (sub) add(d,"poison");
        else p[a].addCP(3+better);
        startAttack((p[a].cp+1)/2);
        break;
    case 3:
        rollFor(a,1,[=](Cards v){
            add(a,"shadow");
            add(a,"sneak");
            if (better) draw(a,1);
            startAttack((v[0]+1)/2,Kind::Pure);
        });
        break;
    case 4:
        draw(a,f[5]);
        if (better && f[6]) discardRandom(d);
        if (better && f(3,4)) p[a].addCP(1);
        stage(After,a);
        break;
    case 6: {
        int gain=min(sub,better?5:4)+better;
        int steal=f[6] ? min(1+better,p[d].cp) : 0;
        auto takeCP=[=](int n){
            p[d].spendCP(n);
            p[a].addCP(gain);
            if (n) note("扒窃 · 从对手处获得 "+to_string(n)+" CP");
            stage(After,a);
        };
        if (!steal) return takeCP(0);
        vector<Option> opts;
        for (int n=steal;n>=0;--n)
            opts.push_back({n ? "从对手处拿取 "+to_string(n)+" CP" : "全部从供应区获得", [=]{takeCP(n);}});
        ask(a,"扒窃 · 共获得 "+to_string(gain)+" CP",std::move(opts));
        break;
    }
    case 8:
        ultimate=true;
        p[a].addCP(3);
        add(a,"shadow");
        startAttack(5+p[a].cp,Kind::Ultimate);
        break;
    }
}

void Game::shadowThiefDefense(int d) {
    FaceCounts f(faces);
    int dagger=f(1,2);
    if (defenseMode) {
        counter(d,dagger*(1+up(d,7)));
        if (dagger && f[6]) add(1-d,"poison");
    } else {
        if (dagger>=2) add(1-d,"poison");
        if (f[6]) add(d,"sneak");
        if (f[6]>=2) add(d,"shadow");
    }
}

void Game::shadowThiefCard(int a,int id,bool options,vector<Move> &out,Move m) {
    int d=1-a;
    bool shadow=countStatus(a,"shadow");
    if (options) {
        if (id==31) {
            if (!rollPhase()) return;
            vector<Move> edits;
            cardMoves(edits,shadow ? 11 : 13);
            for (auto &edit:edits) if (edit.x>=0) {
                edit.group=id;
                out.push_back(edit);
            }
        } else if ((id==29 && !shadow) || id==30 || (id==32 && rollPhase()) ||
                   ((id==27 || id==28 || id==33) && a==active && (phase==Main || phase==After)))
            out.push_back({id,"打出"});
        return;
    }
    switch (id) {
    case 27:
        rollFor(a,1,"与影共生",[=](Cards v){
            if (v[0]==6) {
                add(a,"sneak");
                p[a].addCP(2);
            } else draw(a,1);
        });
        break;
    case 28: discardRandom(d); draw(a,1+shadow); break;
    case 29: add(a,"shadow"); break;
    case 30: p[a].addCP(2+shadow); break;
    case 31:
        edit(shadow ? 11 : 13,m.x,m.y,"暗影操控");
        if (extraCard) {
            extraCard=id;
            actor=a;
        }
        break;
    case 32: add(d,"poison"); break;
    case 33: add(a,"sneak"); break;
    }
}
