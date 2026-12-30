#include "ui.h"
#include <cmath>
#include <algorithm>
using namespace std;

namespace {
#include "ability_help.inc"
// 以 1100 × 671 的标定图确定边界，按各自面板的原始分辨率采样。
// 顺序与升级卡 19–26 一致，最后一格为横向终极技。
struct Tile {
    const char *id, *name, *need;
    sf::IntRect bounds;
    Strings base, upgraded;
};
const Tile tilesBP[] = {
    {"claw_strike",
     "振金爪击",
     "3 / 4 / 5 个爪击",
     {1, 135, 174, 262},
     {"3 爪  ·  4 点伤害", "4 爪  ·  5 点伤害", "5 爪  ·  6 点伤害"},
     {"3 爪  ·  5 点伤害", "4 爪  ·  6 点伤害", "5 爪  ·  7 点伤害", "若有 3 颗点数相同，获得 1 动能。"}},
    {"heart_shaped_herb",
     "心形草",
     "3 个振金",
     {185, 407, 173, 260},
     {"获得振金战甲和 3 动能。"},
     {"每个振金获得 1 动能。", "获得振金战甲。"}},
    {"stealth_strike",
     "隐形突袭",
     "2 个爪击 + 2 个黑豹",
     {182, 134, 173, 261},
     {"造成 3 点不可防御伤害。"},
     {"造成 4 点不可防御伤害。"}},
    {"meteor_strike",
     "流星一击",
     "4 / 5 个连续点数",
     {744, 131, 174, 265},
     {"小顺  ·  先获得 1 动能，再造成 6 点伤害。", "大顺  ·  先获得 2 动能，再造成 8 点伤害。"},
     {"小顺  ·  先获得 1 动能，再造成 7 点伤害。", "大顺  ·  先获得 2 动能，再造成 9 点伤害。"}},
    {"jack_of_all_trades",
     "多面手",
     "2 个爪击 + 2 个振金 + 1 个黑豹",
     {744, 405, 174, 260},
     {"造成 6 点伤害，额外投掷 2 颗骰子。", "每个爪击增加 1 点伤害。", "投出振金获得 2 动能。",
      "投出黑豹抽 1 张牌。"},
     {"造成 6 点伤害，额外投掷 3 颗骰子。", "每个爪击增加 1 点伤害。", "投出振金获得 2 动能。",
      "投出黑豹抽 1 张牌。"}},
    {"ancestral_power",
     "先祖之力",
     "4 个黑豹",
     {927, 129, 172, 265},
     {"获得振金战甲和 2 动能。", "然后造成 4 点不可防御伤害。"},
     {"获得振金战甲和 2 动能。", "然后造成 6 点不可防御伤害。", "豹之反应  ·  3 个黑豹获得 4 动能。"}},
    {"energy_absorption",
     "能量吸收",
     "被动能力",
     {3, 406, 173, 263},
     {"受到伤害后，获得 1 动能。", "终极能力造成的伤害除外。", "动能上限为 8 层。"},
     {"受到伤害后，获得 1 动能。", "终极能力造成的伤害除外。", "动能上限降至 7 层。"}},
    {"bashengas_glory",
     "巴申卡的荣耀",
     "防御能力",
     {926, 404, 173, 261},
     {"防御投掷 3 颗骰子。", "每个爪击对攻击者造成 1 点伤害。"},
     {"防御投掷 4 颗骰子。", "每个爪击对攻击者造成 1 点伤害。"}},
    {"wakanda_forever",
     "瓦坎达万岁！",
     "终极能力   /   5 个黑豹",
     {377, 561, 352, 104},
     {"获得振金战甲和 3 动能，然后造成 11 点终极伤害。", "激活后对手无法响应，伤害不可防御或避免。"},
     {}}};
sf::FloatRect areaFor(int i, float x, float y, float w, float h,int hero) {
    if(hero==Krampus || hero==Santa){
        // 圣诞面板的纵横比不同，图鉴、悬停、升级与点击共用相同边界。
        static const int left[]={13,239,239,915,915,1130,13,1130};
        bool demon=hero==Krampus;
        float height=demon?756.f:841.f;
        if(i==8)return {x+w*.349f,y+h*(demon?638:722)/height,w*.308f,h*110/height};
        bool bottom=i==1 || i==4 || i==6 || i==7;
        return {x+left[i]*w/1350,y+((demon?111:196)+(bottom?325:0))*h/height,w*210/1350,h*317/height};
    }
    auto r = tilesBP[i].bounds;
    return {x + r.left * w / 1100, y + r.top * h / 671, r.width * w / 1100, r.height * h / 671};
}
} // namespace
int UI::slotFor(const string &id) {
    if (id.rfind("slot", 0) == 0)
        return stoi(id.substr(4));
    if (id == "reflex")
        return 5;
    for (int k = 0; k < 9; k++)
        if (id == tilesBP[k].id)
            return k;
    return -1;
}
bool UI::upgraded(int k, bool ownOnly) {
    return upgradedFor(k, ownOnly ? link.state["me"].get<int>() : viewing());
}
bool UI::upgradedFor(int k, int seat) {
    if (k < 0 || k >= 8)
        return false;
    auto &up = link.state["players"][seat]["up"];
    for (auto &id : up)
        if (cardInfo(heroOf(seat), id).slot == k)
            return true;
    return false;
}
void UI::skillImage(int k, float x, float y, float w, float h, bool advanced, int seat) {
    if (seat < 0)
        seat = viewing();
    if (advanced) {
        for (auto &id : link.state["players"][seat]["up"])
            if (cardInfo(heroOf(seat), id).slot == k) {
                pic(card(id, seat), x, y, w, h);
                break;
            }
        return;
    }
    auto size = texture(board(seat)).getSize();
    auto r = areaFor(k, 0, 0, size.x, size.y,heroOf(seat));
    pic(board(seat), x, y, w, h,
        {int(round(r.left)), int(round(r.top)), int(round(r.width)), int(round(r.height))});
}
void UI::shock(float x, float y, float age, float radius, C tint) {
    if (reduced || age < 0 || age >= .36f)
        return;
    float p = age / .36f;
    float r = radius * easeOut(p);
    sf::CircleShape circle(r, 48);
    circle.setPosition(x - r, y - r);
    circle.setFillColor(C::Transparent);
    circle.setOutlineThickness(3 * (1 - p));
    circle.setOutlineColor(fade(tint, 1 - p));
    screen.draw(circle);
}
void UI::stopControls() {
    bool mine = link.state["actor"] == link.state["me"];

    float t = now - rollAt;
    for (int i = 0; i < 39; i++) {
        float height =
            reduced ? 9 : 7 + 16 * (1 + sin(12 * t - i * .43f)) * (.65f + .35f * cos(i * .37f + t * 7));
        box(892 + i * 13, 492 - height / 2, 6, height, i % 5 ? theme.glow : theme.highlight);
    }
    if (mine) {
        if (button("停骰     SPACE", 886, 551, 512, 68, true, 24) ||
            (space && !info && !selected && !leaving))
            action = 0;
    }
}
void UI::tiles(float x, float y, float w, float h, bool interactive) {
    for (int i = 0; i < 9; i++) {
        auto r = areaFor(i, x, y, w, h,heroOf(viewing()));
        bool advanced = upgraded(i);
        bool hot = interactive && r.contains(mouse);
        bool available = false;
        for (const auto &m : link.state["moves"])
            if (!opponent && m[0] == -2 && slotFor(str(m[4])) == i)
                available = true;
        if (advanced) {
            auto flight = find_if(upgrades.rbegin(), upgrades.rend(), [&](const auto &f) {
                return f.slot==i && f.seat==viewing() && now-f.at<.69f;
            });
            if (reduced || w>900 || flight==upgrades.rend())
                skillImage(i, r.left, r.top, r.width, r.height, true);
            else if (flight->previous)
                pic(card(flight->previous,flight->seat),r.left,r.top,r.width,r.height);
        }
        if (advanced || hot || available) {
            C tint = hot ? theme.highlight : available ? teal : theme.glow;
            float pulse = reduced ? 0 : (1 + sin(now * 4 + i)) * .5f;
            box(r.left, r.top, r.width, r.height, fade(tint, hot ? .12f : .015f), tint, hot ? 3 : 2);
            if (available) {
                box(r.left - 3, r.top - 3, r.width + 6, r.height + 6, C::Transparent,
                    fade(tint, .15f + .3f * pulse), 2);
                box(r.left + r.width * .32f, r.top - 1, r.width * .36f, 4, fade(ink, .5f + .5f * pulse));
            }
        }
        for (auto &[key, label] : link.state["players"][viewing()]["seals"].items()) {
            if (slotFor(key) == i) {
                box(r.left, r.top + 44, r.width, 29, C(84, 12, 51, 242), rose);
                text("封印 · " + str(label), r.left + r.width / 2, r.top + 58, 15, ink, true, r.width - 5,
                     true);
            }
        }
        if (hot && clicked) {
            inspect = i;
            inspectAt = now;
            originInfo = info;
            info = 10;
            variant = 0;
        }
    }
    if (reduced || w>900) return;
    for (const auto &f:upgrades) {
        float t=now-f.at;
        if(t<0 || t>=1.26f) continue;
        bool onBoard=f.seat==viewing();
        auto r=areaFor(f.slot,x,y,w,h,heroOf(f.seat));
        const auto &colors=battleTheme(heroOf(f.seat));
        // The remote player's upgrade lands in their badge, never on our board.
        float tx=onBoard?r.left+r.width/2:f.seat==link.state["me"]?531:1245;
        float ty=onBoard?r.top+r.height/2:83;
        float land=t-.69f;
        if(land>=0){
            float p=unit(land/.57f), a=1-p;
            float left=onBoard?r.left:tx-47, top=onBoard?r.top:ty-18;
            float width=onBoard?r.width:94, height=onBoard?r.height:36;
            box(left,top,width,height,fade(colors.highlight,.42f*a*a),fade(colors.highlight,a),3);
            float shine=top+height*a;
            gradient(left,shine,width,min(32.f,top+height-shine),fade(ink,a),fade(colors.highlight,0));
            for(int i:{0,1}) {
                float y0=ty+24-i*13-p*61;
                line(tx-23,y0+13,tx,y0,5,fade(colors.highlight,a));
                line(tx,y0,tx+23,y0+13,5,fade(colors.highlight,a));
            }
            sparks(tx,ty,land,colors.highlight,.87f);
            continue;
        }
        float lift=easeOut(t/.28f), drop=unit((t-.32f)/.37f);
        drop=drop*drop*(3-2*drop);
        float px=(f.x+(435-f.x)*lift)*(1-drop)+tx*drop;
        float py=(f.y+(355-f.y)*lift)*(1-drop)+ty*drop-38*sin(drop*3.14159f);
        float sw=(111+99*lift)*(1-drop)+(onBoard?r.width:36)*drop;
        float sh=(179+160*lift)*(1-drop)+(onBoard?r.height:42)*drop;
        float lean=(1-drop)*(1-lift)*(f.x<435?-10:10);
        box(px-sw/2-6,py-sh/2-6,sw+12,sh+12,fade(colors.glow,.35f));
        pic(card(f.id,f.seat),px-sw/2+lean,py-sh/2,sw,sh);
        box(px-sw/2+lean,py-sh/2,sw,sh,C::Transparent,colors.highlight,3);
        if(over(px-sw/2,py-sh/2,sw,sh))publicPeek={{"seat",f.seat},{"card",f.id}};
    }
}
void UI::skillDetail(int slot, int which, bool full) {
    const auto &def = tilesBP[slot];
    int seat = full ? viewing() : previewSeat >= 0 ? previewSeat : link.state["me"].get<int>();
    bool adv = upgradedFor(slot, seat), wide = slot == 8;
    auto lines = adv ? def.upgraded : def.base;
    string name = def.name, req = def.need;
    int h = heroOf(seat);
    int tier = adv ? 2 : 1;
    if (h != Panther) {
        if (adv)
            for (auto &id : link.state["players"][seat]["up"])
                if (cardInfo(h, id).slot == slot)
                    tier = upgradeTier(h, id);
        bool flipped=h==CursedPirate && link.state["players"][seat].value("cursed",false);
        name = flipped ? pirateBack.at(slot) : kits[h].names.at(slot);
        auto help = abilityHelp(h, slot, flipped?2:tier);
        req = help.need;
        lines = help.effects;
    }
    if (adv)
        name += tier == 3 ? " III" : " II";
    if (seat != link.state["me"])
        name = "对方 · " + name;
    if (h == Panther && which == -1) {
        name = "豹之反应";
        req = "3 个黑豹   /   先祖之力 II";
    }
    float progress = reduced ? 1 : easeOut((now - (full ? inspectAt : peekAt)) / .18f);
    float x = full ? 143 : 30, y = (full ? 102 : 144) + 22 * (1 - progress);
    float width = full ? 1154 : 813, height = full ? 696 : 485;
    box(x + 9, y + 13, width, height, C(2, 1, 12, 184));
    const auto &owner = battleTheme(h);
    C accent = adv ? owner.highlight : owner.glow;
    gradient(x, y, width, height, mixColor(owner.panel, owner.glow, .14f), owner.bg);
    halftone(x+width-302,y,302,165,42,false,true);
    for (int k=0;k<3;k++)
        slant(x+width-64+13*k,y,6,20,7,opacityOf(accent,115+65*k));
    box(x, y, width, height, C::Transparent, accent, 2);
    float artH = wide ? (full ? 250 : 183) : height - 60;
    float artW = wide ? artH * 3.38f : artH * (adv ? .62f : .66f);
    float artX = wide ? x + (width - artW) / 2 : x + 30;
    skillImage(slot, artX, y + 30, artW, artH, adv, seat);
    float left = wide ? x + 60 : artX + artW + (full ? 66 : 31);
    float top = y + (wide ? artH + 64 : full ? 106 : 71);
    float room = x + width - left - 33;
    int font = full ? 27 : 20;
    text(name, left, top, full ? 46 : 31, ink, true, room);
    text(req, left, top + (full ? 65 : 44), font, owner.highlight, true, room);
    float baseline = top + (full ? 137 : 92);
    box(left, baseline - 26, room, 1, owner.edge);
    slant(left, baseline-27, 58,3,1,accent);
    for (int k = 0; k < int(lines.size()); k++) {
        bool focus = h == Panther && which != 0 &&
                     ((slot == 0 || slot == 3) ? k == which - 1
                      : slot == 5              ? (which < 0 ? k == 2 : k < 2)
                                               : true);
        float row = baseline + k * (wide ? (full ? 42 : 32) : (full ? 57 : 41));
        if (focus)
            box(left - 13, row - 15, 4, 30, teal);
        text(lines[k], left, row, font, focus ? teal : ink, focus, room);
    }
    if (full) {
        text(to_string(slot + 1) + "  /  9", left, y + height - 62, 19, soft, true);
        if (button("上一个", x + width - 336, y + height - 88, 143, 53)) {
            inspect = (slot + 8) % 9;
            inspectAt = now;
        }
        if (button("下一个", x + width - 178, y + height - 88, 143, 53)) {
            inspect = (slot + 1) % 9;
            inspectAt = now;
        }
    } else if (!wide)
        text(previewSeat >= 0 ? "当前宣告   /   " + str(link.state["announcement"])
                              : "点击技能按钮宣告   ·   点击面板查看大图", left, y + height - 43, 16, soft, false, room);
}
void UI::previews() {
    if (!publicPeek.empty()) {
        eventPreview(false);
        return;
    }
    if (previewSeat>=0 && hovered>=0) hotStatus.clear();
    int key = hoverCard ? hoverCard : hovered >= 0 ? 100 + 10 * hovered + variant : 0;
    if (key != previousPeek) {
        previousPeek = key;
        peekAt = now;
    }
    if (hoverCard) {
        float t = reduced ? 1 : easeOut((now - peekAt) / .14f);
        float x = clamp(mouse.x - 169, 24.f, 1070.f), y = 81 + (1 - t) * 22;
        if (cardInfo(heroOf(), hoverCard).slot >= 0) {
            x = clamp(mouse.x - 169, 440.f, 1070.f);
            box(x - 395, y - 8, 387, 561, theme.bg, teal, 2);
            skillImage(cardInfo(heroOf(), hoverCard).slot, x - 376, y + 12, 348, 522, false,
                       link.state["me"]);
            box(x - 395, y - 50, 387, 42, theme.panel);
            box(x - 8, y - 50, 354, 42, theme.panel);
            text("基础技能  /  " + cardGuide(heroOf(), hoverCard).timing, x - 203, y - 28, 19, teal, true, 368, true);
            text("升级后   ·   " + to_string(cardInfo(heroOf(), hoverCard).cp) + " CP", x + 169, y - 28, 20,
                 theme.highlight, true, 0, true);
        }
        slant(x, y+3, 354, 560, 0, C(0,1,8,179));
        box(x - 8, y - 8, 354, 561, theme.bg, theme.highlight, 2);
        pic(card(hoverCard), x, y, 338, 545);
        if (cardInfo(heroOf(), hoverCard).slot < 0) {
            box(x - 8, y - 58, 354, 50, theme.panel, theme.highlight, 1);
            gradient(x-7,y-57,352,48,mixColor(theme.panel,theme.glow,.16f),theme.panel);
            halftone(x+153,y-57,192,48,45,false,true);
            text(cardGuide(heroOf(), hoverCard).timing, x + 169, y - 33, 18,
                 theme.highlight, true, 338, true);
        }
    } else if (hovered >= 0) {
        skillDetail(hovered, variant, false);
    }
}

// A decision only exposes the two legal slots. The defence is not chosen until click.
void UI::defensePreview(const json &m) {
    if (m.size()<5 || !m[4].contains("skill")) return;
    int seat=m[4]["seat"], slot=slotFor(str(m[4]["skill"]));
    if (heroOf(seat)==ShadowThief && (slot==5 || slot==7)) {
        bool adv=upgradedFor(slot,seat);
        auto details=abilityHelp(ShadowThief,slot,adv?2:1);
        gradient(268,319,906,445,mixColor(theme.panel,theme.glow,.09f),theme.bg);
        box(268,319,906,445,C::Transparent,theme.edge,1);
        box(268,319,906,3,theme.glow);
        skillImage(slot,290,340,265,402,adv,seat);
        rawText(kits[ShadowThief].names[slot],595,381,32,ink,true);
        rawText(details.need,595,426,21,theme.glow,true);
        pic(die(1,0),595,460,64,64);
        pic(die(6,0),670,460,64,64);
        for(int i=0;i<int(details.effects.size());++i)
            text(details.effects[i],595,563+42*i,21,i?soft:ink,!i,540);
        return;
    }
    if (heroOf(seat)!=Miles || (slot!=4 && slot!=7)) return;
    bool counter=slot==4, adv=upgradedFor(slot,seat);
    auto details=abilityHelp(Miles,slot,adv?2:1);
    C tint=counter?rose:teal;
    gradient(268,319,906,445,mixColor(theme.panel,tint,.09f),theme.bg);
    box(268,319,906,445,C::Transparent,theme.edge,1);
    box(268,319,906,3,tint);
    skillImage(slot,290,340,265,402,adv,seat);
    rawText(kits[Miles].names[slot],595,381,32,ink,true);
    rawText(details.need,595,426,21,tint,true);
    for (int k=0;k<(counter?3:1);++k)
        pic(die(counter?k+1:6,0),595+k*75,460,64,64);
    for(int i=0;i<int(details.effects.size());++i)
        text(details.effects[i],595,563+42*i,21,i?soft:ink,!i,540);
}

// Resolve public plays from the seat and id attached to the event, never by
// scanning a hand or guessing a hero from translated log text.
bool UI::inspectEvent(int k,float x,float y,float w,float h) {
    auto &j=link.state;
    if (!j.contains("history") || j["history"].size()!=j["log"].size()) return false;
    auto &row=j["history"][k];
    if (row.size()<4) return false;
    const auto &entry = row[3];
    bool scout = entry.contains("scouted") && j.contains("intel") &&
                 row[0] == j["turn"] && entry["seat"] != j["me"];
    if (!entry.contains("card") && !entry.contains("skill") && !entry.contains("shown") && !scout) return false;
    bool hot=over(x,y,w,h);
    if(hot) {
        publicPeek=entry;
        if (scout) publicPeek["shown"] = j["intel"];
        if (clicked && info == 7 && publicPeek.contains("shown")) {
            reviewedReveal = publicPeek;
            page = cardWheel = 0;
        }
        box(x,y,w,h,opacityOf(theme.glow,36),theme.glow,1);
    }
    glyph(Expand,x+w-22,y+h/2,.72f,hot?theme.highlight:soft);
    return true;
}

void UI::eventPreview(bool journal) {
    if (!publicPeek.contains("seat")) return;
    int seat=publicPeek["seat"];
    if(seat<0 || seat>1) return;
    int h=heroOf(seat), slot=-1, id=publicPeek.value("card",0);
    if (publicPeek.contains("shown")) {
        const auto &shown = publicPeek["shown"];
        if (shown.size() == 1) id = shown[0];
        else {
            hotStatus.clear();
            int n = min(5, int(shown.size()));
            float w = max(440, 152*n+20), x = (journal ? 720 : 435) - w/2;
            float y = journal ? (mouse.y < 452 ? mouse.y+36 : mouse.y-345) : 232;
            box(x+6,y+8,w,302,C(0,0,0,169));
            box(x,y,w,302,theme.bg,theme.highlight,2);
            rawText(str(publicPeek["title"]), x+18, y+28, 21, ink, true, w-168);
            rawText(journal ? "点击查看" : to_string(shown.size())+" 张", x+w-82,y+28,17,teal,true,122,true);
            if (!n) rawText("没有手牌",x+w/2,y+157,24,soft,true,300,true);
            for (int i=0; i<n; ++i)
                pic(card(shown[i], seat), x+w/2+(i-(n-1)*.5f)*152-70, y+57, 140, 226);
            return;
        }
    }
    string title;
    if (publicPeek.contains("skill")) {
        slot=slotFor(str(publicPeek["skill"]));
        if(slot<0 || slot>8) return;
        title=str(publicPeek["title"]);
        for (int upgrade:publicPeek["up"].get<Cards>())
            if(cardInfo(h,upgrade).slot==slot) id=upgrade;
    }
    if (id) {
        if(id<1 || id>(h==Panther?33:18+int(kits[h].cards.size()))) return;
        title=cardInfo(h,id).name;
    } else if(slot<0) return;
    hotStatus.clear();
    bool wide=slot==8;
    float w=wide?640:366, height=wide?190:590;
    float x=journal?(mouse.x<720?1404-w:36):435-w/2;
    float y=journal?134:wide?263:99;
    C accent=battleTheme(h).highlight;
    box(x-7,y-67,w+24,height+85,C(0,0,0,173));
    box(x-12,y-72,w+24,height+84,theme.bg,accent,2);
    rawText(string(seat==link.state["me"]?"我方 · ":"对方 · ")+heroName[h],x+8,y-36,18,soft,true,131);
    rawText(title,x+148,y-36,23,accent,true,w-151);
    if (id) pic(card(id,seat),x,y,w,height);
    else skillImage(slot,x,y,w,height,false,seat);
}
