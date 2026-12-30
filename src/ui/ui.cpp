#include "ui.h"
#include <algorithm>
#include <stdexcept>
#include <fstream>
#include <cmath>
using namespace std;
#include "card_help.inc"
namespace {
float easeOut(float);
}
namespace {
using C = sf::Color;
const C ink(246, 243, 252), soft(194, 186, 214), teal(91, 231, 198), rose(255, 135, 153);
C mixColor(C a, C b, float t) {
    return C(a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t);
}
C opacityOf(C color, int alpha) {
    color.a = alpha;
    return color;
}
const BattleTheme &battleTheme(int hero) {
    // FighterId order. Keep HP, damage and input cues independent of the hero.
    static const BattleTheme themes[] = {
        {{5,16,33}, {13,39,72}, {45,101,153}, {62,184,255}, {181,239,255}},   // Thor · storm blue
        {{24,8,17}, {56,17,33}, {132,41,66}, {255,74,101}, {255,193,200}},   // Widow · carmine
        {{7,20,26}, {15,45,51}, {49,96,100}, {47,214,219}, {255,171,77}},    // Doctor · cyan
        {{10,12,30}, {23,28,62}, {61,75,135}, {119,141,255}, {255,124,136}}, // Miles · indigo
        {{13,12,25}, {28,25,47}, {72,64,98}, {171,133,255}, {255,211,106}},  // Panther · violet
        {{28,7,25}, {57,17,46}, {125,48,92}, {255,83,169}, {255,178,221}},   // Witch · fuchsia
        {{27,15,10}, {53,29,24}, {133,72,42}, {255,162,86}, {255,229,131}},  // Captain · solar amber
        {{6,21,15}, {14,46,33}, {47,102,71}, {79,220,134}, {234,218,113}},    // Loki · emerald
        {{29,14,12}, {63,31,26}, {145,73,50}, {241,122,91}, {255,204,146}},  // Barbarian · fired copper
        {{12,15,36}, {29,35,68}, {78,91,159}, {172,197,255}, {224,240,255}}, // MoonElf · periwinkle
        {{32,13,3}, {68,31,7}, {160,76,16}, {255,119,24}, {255,235,104}},    // Pyromancer · molten orange
        {{20,9,29}, {43,21,56}, {110,55,134}, {222,126,255}, {188,250,101}}, // ShadowThief · orchid
        {{11,20,35}, {26,45,68}, {95,112,140}, {255,215,110}, {192,227,255}},// Paladin · gold on steel
        {{7,23,24}, {16,50,48}, {48,112,97}, {85,232,182}, {255,207,122}},   // Monk · jade
        {{9,15,26}, {18,32,49}, {52,87,115}, {109,233,255}, {195,255,111}},  // Ninja · ice on slate
        {{17,23,9}, {37,50,21}, {83,118,54}, {159,218,81}, {255,210,125}},   // Treant · spring leaf
        {{11,18,35}, {23,39,71}, {65,98,137}, {113,181,246}, {255,209,95}}, // Gunslinger
        {{27,13,27}, {63,25,41}, {135,60,62}, {255,151,60}, {255,231,169}}, // Samurai
        {{11,23,35}, {24,45,63}, {71,100,116}, {252,84,52}, {255,223,151}}, // Tactician
        {{8,23,23}, {17,51,42}, {66,105,56}, {187,241,82}, {255,204,91}}, // Huntress
        {{31,10,31}, {58,22,60}, {100,66,98}, {245,111,202}, {223,246,96}}, // CursedPirate
        {{14,20,39}, {26,47,77}, {68,107,145}, {95,222,255}, {250,178,81}}, // Artificer
        {{17,26,46}, {34,54,80}, {108,136,156}, {255,225,129}, {195,252,255}}, // Seraph
        {{33,11,25}, {69,20,38}, {148,57,78}, {252,78,108}, {255,210,171}}, // VampireLord
        {{12,31,36}, {24,63,61}, {73,137,119}, {246,84,66}, {255,222,137}}, // Santa
        {{26,15,43}, {55,32,73}, {113,64,127}, {184,230,67}, {251,164,255}}, // Krampus
    };
    static_assert(sizeof(themes) / sizeof(*themes) == Link::rosterSize);
    return themes[hero];
}
string root = "assets/charactors/black_panther/";
string bpCard(int n) { return "cards/" + string(n < 10 ? "0" : "") + to_string(n) + ".png"; }
string str(const json &j) { return j.get<string>(); }
string num(const json &j) { return to_string(j.get<int>()); }
} // namespace
UI::UI(sf::RenderTarget &target, Link &l) : theme(battleTheme(Panther)), screen(target), link(l) {
    ifstream file("assets/heroes/black_panther.json");
    json data;
    file >> data;
    for (auto &entry : data["status_effects"])
        catalog[str(entry["id"])] = entry;
    for (auto &[id, t] : tokens) {
        string icon = "../../" + heroPath(t.hero) + "art/tokens/token_" + (t.icon < 10 ? "0" : "") +
                      to_string(t.icon) + ".png";
        if(t.art=="minions")icon="@toy"+to_string(t.icon);
        else if(!t.art.empty())icon="../../"+heroPath(t.hero)+"art/"+t.art+".png";
        catalog[id] = {{"name", t.name}, {"description", t.desc}, {"icon", icon}};
    }
    for (auto &entry : catalog.items())
        statusNames.emplace_back(str(entry.value()["name"]), entry.key());
    for (auto &alias : vector<pair<string, string>>{{"战甲", suit}, {"光束", "beam"}, {"解封", "seal"},
                                                   {"炸弹", "bomb2"}, {"锤在", "hammer"}, {"光耀", "flare"},
                                                   {"飞掷", "hammer"}, {"召回", "hammer"}})
        statusNames.push_back(alias);
    stable_sort(statusNames.begin(), statusNames.end(), [](const auto &a, const auto &b) {
        return a.first.size() > b.first.size();
    });
    for (int k = 1; k <= 6; k++) {
        auto &tex = textures["dice/" + to_string(k) + ".png"];
        if (!tex.loadFromFile(root + "dice/" + to_string(k) + ".png"))
            throw runtime_error("Missing dice");
        tex.setSmooth(true);
        tex.generateMipmap();
    }
    if (!regular.loadFromFile("C:/Windows/Fonts/msyh.ttc") ||
        !bold.loadFromFile("C:/Windows/Fonts/msyhbd.ttc"))
        throw runtime_error("Microsoft YaHei font missing");
}
void UI::box(float x, float y, float w, float h, C fill, C border, float line) {
    if (checkingOutside && over(x, y, w, h))
        inside = true;
    sf::RectangleShape shape({w, h});
    shape.setPosition(x, y);
    shape.setFillColor(fill);
    shape.setOutlineThickness(-line);
    shape.setOutlineColor(border);
    screen.draw(shape);
}
void UI::rawText(const string &s, float x, float y, int size, C color, bool strong, float width, bool centered) {
    sf::Text label(sf::String::fromUtf8(s.begin(), s.end()), strong ? bold : regular, size);
    label.setFillColor(color);
    auto bounds = label.getLocalBounds();
    float scale = width > 0 && bounds.width > width ? width / bounds.width : 1;
    label.setScale(scale, scale);
    label.setPosition(round(x - (centered ? bounds.width * scale / 2 : 0)),
                      round(y - (bounds.top + bounds.height / 2) * scale));
    if (checkingOutside && label.getGlobalBounds().contains(mouse))
        inside = true;
    screen.draw(label);
}
sf::Texture &UI::texture(const string &path) {
    auto &t = textures[path];
    if (!t.getSize().x) {
        if(path.rfind("@toy",0)==0 || path.rfind("@doll",0)==0){
            auto &sheet=sheets[-1];
            if(!sheet.getSize().x && !sheet.loadFromFile("assets/"+heroPath(Krampus)+"art/minions.png"))
                throw runtime_error("Missing Krampus minions");
            int k=path.back()-'0',w=sheet.getSize().x/3,h=sheet.getSize().y/3;
            bool icon=path.rfind("@toy",0)==0;
            if(!t.loadFromImage(sheet,{k%3*w,k/3*h+(icon?h/9:0),w,icon?w:h}))
                throw runtime_error(path);
        }else if (!t.loadFromFile(root + path))
            throw runtime_error("Missing asset: " + path);
        t.setSmooth(true);
        t.generateMipmap();
    }
    return t;
}
void UI::pic(string path, float x, float y, float w, float h, sf::IntRect crop, int opacity) {
    if (checkingOutside && over(x, y, w, h))
        inside = true;
    sf::Sprite sprite(texture(path));
    if (crop.width)
        sprite.setTextureRect(crop);
    sprite.setScale(w / sprite.getLocalBounds().width, h / sprite.getLocalBounds().height);
    sprite.setPosition(x, y);
    sprite.setColor(C(255, 255, 255, opacity));
    screen.draw(sprite);
}
bool UI::over(float x, float y, float w, float h) { return sf::FloatRect(x, y, w, h).contains(mouse); }
bool UI::button(string s, float x, float y, float w, float h, bool bright, int size) {
    bool hot = over(x, y, w, h);
    if (checkingOutside && hot) inside = true;
    bool wide = w >= 116 && h >= 35;
    float cut = wide ? min(14.f, h * .22f) : 0;
    float width = w - cut;
    C base = mixColor(theme.bg, theme.panel, .70f);
    C face = hot ? mixColor(theme.highlight, ink, .50f) : theme.highlight;
    if (bright) {
        // A printed highlight on the leading edge, a deeper rim below the lettering.
        slant(x, y, width, h, cut, mixColor(face, theme.bg, .58f));
        bevel(x, y, width, h - 3, cut, mixColor(face, ink, .18f), mixColor(face, theme.glow, .12f));
        box(x + cut, y, width - cut, 2, opacityOf(ink, 144));
        if (wide && w >= 200 && h >= 48) {
            float shift = hot && !reduced ? 3 : 0;
            halftone(x + cut, y + 3, min(142.f, width * .43f), h - 7, 168, true);
            slant(x + 7 + shift, y + 1, 4, h - 5, cut, opacityOf(theme.bg, 140));
            slant(x + 14 + shift, y + 1, 2, h - 5, cut, opacityOf(theme.bg, 72));
        }
    } else {
        C edge = hot ? theme.highlight : mixColor(theme.edge, theme.glow, .12f);
        slant(x, y, width, h, cut, edge);
        bevel(x + 1, y + 1, width - 2, h - 2, cut,
              mixColor(base, theme.glow, hot ? .33f : .11f),
              mixColor(base, theme.glow, hot ? .20f : .014f));
        if (wide && h >= 40) {
            halftone(x + w - cut - min(width*.45f,154.f), y + 1, min(width*.45f,154.f), h - 2, 69, false, true);
            box(x + cut, y + 1, width - cut, 1, opacityOf(ink, 34));
        }
    }
    hotButton = hot;
    text(s, x + w / 2, y + h / 2 - (bright ? 1 : 0), size, bright ? theme.bg : ink, true, w - 16, true);
    hotButton = false;
    return hot && clicked;
}
void UI::lobby() {
#ifndef __EMSCRIPTEN__
    pic("skills/introduce.png", 650, 0, 790, 900, {35, 20, 1390, 1250});
    for (int i = 0; i < 320; i++)
        box(650 + i, 0, 1, 900, opacityOf(theme.bg, 255 - i * 255 / 320));
    box(92, 108, 56, 5, theme.highlight);
    text("D I C E   T H R O N E    /    01", 92, 152, 20, theme.highlight, true);
    text("王权骰铸", 84, 222, 88, ink, true);
    text("——漫威版", 266, 295, 34, theme.highlight, true);
    text("局域网双人对战     /     英雄专属牌组     /     50 生命", 94, 352, 21, soft);
    if (link.waiting) {
        text("等待挑战者加入", 94, 438, 30, ink, true);
        text(link.ip, 90, 516, 54, theme.highlight, true);
        text("在对方电脑上输入上方地址，点击加入对局。", 94, 592, 20, soft);
        if (button("取消开房", 94, 670, 220, 58))
            link.close();
    } else if (link.online) {
        text("正在同步对局…", 94, 456, 26, ink);
        if (button("断开", 94, 540, 220, 58))
            link.close();
    } else {
        if (button("创建房间", 94, 402, 474, 68, true, 24))
            link.open();
        text("房主 IPv4 地址", 94, 535, 18, soft);
        if (clicked) {
            bool field = over(94, 563, 278, 62);
            if (field && !focus && addr == "127.0.0.1")
                addr.clear();
            focus = field;
        }
        box(94, 563, 278, 62, theme.panel, focus ? theme.highlight : theme.edge, 2);
        text(addr + (focus ? "|" : ""), 110, 594, 24, ink, false, 250);
        if (button("加入对局", 386, 563, 182, 62))
            link.join(addr);
        text(link.error, 94, 674, 19, rose, false, 550);
        if (button("角色介绍     ›", 94, 720, 180, 48)) {
            focus = false;
            info = 2;
            zoom = 0;
        }
    }
    soundControl(399, 742);
    text("同一局域网   ·   TCP 47826       同机测试可用 127.0.0.1", 94, 834, 17, soft);
#endif
}
void UI::player(int i, float x) {
    auto &j = link.state;
    const auto &colors = battleTheme(heroOf(i));
    auto &b = j["players"][i];
    bool mine = j["me"] == i;
    bool active = j["active"] == i;
    bool hot = !info && !selected && !leaving && over(x, 18, 188, 99);
    C accent = hot ? ink : colors.highlight;
    C base = mixColor(colors.bg, colors.panel, .29f);
    C light = active ? colors.glow : mixColor(colors.glow, base, .42f);
    // The two player strips are independent colour plates, even in the opponent view.
    gradient(x, 18, 690, 99, mixColor(base, colors.glow, active ? .165f : .085f), base);
    halftone(x + 247, 19, 285, 97, active ? 40 : 24);
    slant(x + 74, 18, 182, 99, 27, base);
    slant(x + 255, 18, 3, 99, 27, opacityOf(light, 74));
    art(heroOf(i), x, 18, 105, 99, Portrait::Face, active || hot ? 255 : 217);
    gradient(x, 71, 105, 46, opacityOf(base, 0), opacityOf(base, 229));
    slant(x + 75, 18, 32, 99, 29, base);
    slant(x + 72, 18, 4, 99, 29, active ? accent : colors.glow);
    slant(x + 79, 18, 2, 99, 29, colors.edge);
    box(x, 18, 690, 2, light);
    box(x, 115, 690, 2, opacityOf(colors.edge, 142));
    slant(x, 89, 57, 28, 8, active ? accent : base);
    rawText(mine ? "你" : "对手", x + 32, 103, 16, active ? colors.bg : ink, true, 51, true);
    rawText(heroName[heroOf(i)], x + 108, 43, 23, ink, true, 90);
    slant(x + 201, 29, 60, 27, 7, opacityOf(colors.highlight, 39));
    rawText(num(b["cp"]) + " CP", x + 235, 42, 18, colors.highlight, true, 55, true);
    if (hot) {
        hint("查看" + heroName[heroOf(i)] + "面板");
        if (clicked) switchPanel(!mine);
    }
    auto f = feedback[i];
    float hp = b["hp"].get<int>();
    C life = hp <= 10 ? rose : teal;
    rawText(num(b["hp"]) + " HP", x + 101, 74, 25, life, true, 150);
    float shown = reduced ? hp : hp - f.hp * (1 - easeOut((now - f.hpAt - .16f) / .58f));
    for (int k = 0; k < 6; ++k) {
        float left = x + 97 + k * 26;
        slant(left - 1, 92, 26, 14, 4, C(3,6,13));
        slant(left, 93, 24, 12, 4, mixColor(colors.bg, colors.edge, .25f));
        float a = clamp(max(hp, shown) - k * 10, 0.f, 10.f);
        float b = clamp(min(hp, shown) - k * 10, 0.f, 10.f);
        if (a > b) slant(left, 93, a * 2.4f, 12, 4, f.hp > 0 ? ink : rose);
        if (b > 0) {
            bevel(left, 93, b * 2.4f, 12, 4, mixColor(life, ink, .23f), mixColor(life, base, .22f));
            slant(left + 3, 93, b * 2.4f, 2, 1, opacityOf(ink, 94));
        }
    }
    tray(i, x + 272);
    glyph(Hand,x+490,43,.92f,soft);
    glyph(Deck,x+590,43,.92f,soft);
    rawText(num(b["cards"]),x+514,43,19,ink,true);
    rawText(num(b["deck"]),x+614,43,19,ink,true);
    if (over(x+466,24,195,36)) hint(mouse.x<x+565?"手牌":"牌库");
    if (iconButton(Upgrade,"已升级技能",x+466,65,94,36,b["up"].size(),&colors))
        info = 3 + i;
    if (iconButton(DiscardPile,"弃牌堆",x+570,65,100,36,b["used"].size(),&colors))
        info = 5 + i;
}

void UI::table() {
    auto &j = link.state;
    auto &moves = j["moves"];
    int me = j["me"], actor = j["actor"], phase = j["phase"];
    bool mine = actor == me;
    player(me, 18);
    player(1 - me, 732);
    if (button("我方", 22, 190, 120, 35, !opponent, 16))
        switchPanel(false);
    if (button("对方", 154, 190, 120, 35, opponent, 16))
        switchPanel(true);
    soundControl(592, 192);
    if (button(reduced ? "F8 精简" : "F8 动效", 744, 192, 88, 32, false, 15)) {
        reduced = !reduced;
        stopAt = now;
    }
    const int boardTop = heroOf(viewing()) == Krampus ? 157 : 128;
    pic(board(), 18, boardTop, 834, 637 - boardTop);
    if (!reduced) {
        // 沿人物背后的光环游走，不盖住技能面板。
        for (int k = 0; k < 34; ++k) {
            float angle = k * 2.4f + now * .32f;
            float radius = 142 + 8 * sin(k + now * 1.4f);
            float x = 431 + cos(angle) * radius, y = 337 + sin(angle) * radius;
            if (y < 198 || y > 460)
                continue;
            sf::Color tint = k % 2 ? theme.highlight : teal;
            tint.a = sf::Uint8(122 + 99 * sin(now * 2 + k));
            box(x, y, 3, 3, tint);
            tint.a /= 5;
            box(x - 3, y - 3, 9, 9, tint);
        }
    }
    tiles(18, boardTop, 834, 637 - boardTop, !info && !selected && !leaving);
    if (opponent)
        box(18, 226, 834, 411, C::Transparent, theme.highlight, 2);
    if (!reduced && now - switchedAt < .32f) {
        float progress = easeOut((now - switchedAt) / .32f);
        gradient(18, 226 + 350 * progress, 834, 60, opacityOf(theme.glow, 70 * (1 - progress)), C::Transparent);
    }
    if (iconButton(Expand,"放大面板", 22, 146, 120, 40))
        info = 1;
    if (iconButton(Book,"角色介绍", 154, 146, 120, 40)) {
        info = 2;
        zoom = 0;
    }
    if (iconButton(Journal,"对局记录", 592, 146, 120, 40))
        info = 7;
    if (iconButton(Exit,"离开对局", 724, 146, 108, 40))
        leaving = true;
    actionPanel(mine);
    phaseHeader();
    auto d = j["dice"].get<Cards>();
    int pass = -1, roll = -1, shield = -1, endEdit = -1;
    vector<int> skills;
    for (int k = 0; k < int(moves.size()); k++) {
        int g = moves[k][0];
        if (g == 0)
            pass = k;
        if (g == -1)
            roll = k;
        if (g == -2)
            skills.push_back(k);
        if (g == -3)
            shield = k;
        if (g == -4)
            endEdit = k;
    }
    int n = d.size();
    int limit = roll>=0 ? moves[roll][3].get<int>() : 0;
    bool oneDie = roll >= 0 && j.value("singleReroll", false);
    const bool effect = j["effectRolling"] || j["rolling"] != 0 || phase == Extra;
    if (n && ((phase >= Roll && phase <= Final) || effect || running)) {
        for (int k = 0; k < n; k++) {
            float x = 886 + k * 104;
            bool hot = over(x, 269, 92, 92);
            if (roll >= 0 && !oneDie && clicked && hot) {
                int next=mask^(1<<k);
                if (limit && next && none_of(moves.begin(),moves.end(),[&](const auto &m){return m[0]==-1 && m[2]==next;}))
                    next=1<<k;
                mask=next;
                lockAt[k] = now;
            }
            bool lock = mask & (1 << k);
            box(x-2,272,96,96,C(3,4,12,176));
            box(x,357,92,8,mixColor(theme.edge,theme.bg,.50f));
            reel(k, d[k], x);
            dieTrim(x, (running & (1 << k)) || (!reduced && now < stopAt && (spinBits & (1 << k))));
            shock(x + 46, 315, now - lockAt[k], 63, lock ? theme.highlight : teal);
            if (running & (1 << k))
                continue;
            if (!reduced && now < stopAt && (spinBits & (1 << k)))
                continue;
            int editCard = 0;
            for (const auto &move : moves) {
                int id = move[0];
                if (!editsDie(heroOf(), id) || move[2] != k) continue;
                if (editCard && editCard != id) {
                    editCard = -1;
                    break;
                }
                editCard = id;
            }
            if (effect && roll < 0 && hot && editCard && !selected && !info) {
                if (editCard < 0)
                    hint("请选择亮边改骰牌");
                else {
                    hint("点骰选用「" + cardInfo(heroOf(), editCard).name + "」");
                    if (clicked) {
                        selected = editCard;
                        page = 0;
                        chosenDie = k;
                        preview = -1;
                    }
                }
            }
            if (oneDie && hot && !info && !selected) {
                hint(j.value("rerollChi",false) ? "花费 1 气重投这一颗" : "点击重投这一颗");
                if (clicked) for (int i=0;i<int(moves.size());++i)
                    if (moves[i][0]==-1 && moves[i][2]==k) action=i;
            }
            if (limit) {
                dieGlow(x,269,92,lock,hot);
                if (lock) choiceTick(x+83,280);
                if (hot) hint(lock?"取消选择":"选中重投");
            } else if (lock || editCard || oneDie)
                dieGlow(x, 269, 92, lock, hot);
            else
                box(x, 269, 92, 92, C::Transparent, over(x, 269, 92, 92) ? theme.glow : theme.edge, 2);
            if (lock && !limit) {
                box(x+66,335,26,26,theme.highlight);
                glyph(Lock,x+79,348,.9f,theme.bg);
                if (hot && roll >= 0) hint("已锁定 · 点击解锁");
            }
        }
    } else {
        duelStrip();
    }
    bool spinning = running || (now < stopAt && !reduced);
    if (spinning) {
        skills.clear();
        pass = roll = shield = endEdit = -1;
        if (running)
            stopControls();
        else {

            box(886, 439, 510, 4, theme.edge);
            box(886, 439, 510 * (now - spinStart) / (stopAt - spinStart), 4, theme.highlight);
        }
    }
    int count = 0;
    if (!spinning && !effect)
        for (int i : {me, 1 - me}) {
            auto &b = j["players"][i];
            if (b["hit"] != 0) {
                text(string(i == me ? "我方" : "对方") + "将受 " + num(b["hit"]) + "  " + str(b["kind"]),
                     886 + count * 253, 390, 19, rose, true, 242);
                count++;
            }
        }
    const string reply = j.value("reply", string());
    const bool declaring = phase == Declare && j["announcement"] != "" && j["rolling"] == 0 &&
                           !j["burst"] && j["question"] == "" && !j["effectRolling"];
    const bool notice = declaring || (!reply.empty() && j["question"] == "");
    if (!count && !spinning && !notice && !effect) {
        string line;
        if (phase == Declare)
            line = "宣告技能   " + str(j["announcement"]);
        else if (n && (phase == Roll || phase == Defense)) {
            line = string(j["roller"] == me ? "我方" : "对方") + "   ·   ";
            int retry = j.value("defenseRerollLimit", 0);
            line += retry ? "可重投至多 " + to_string(retry) + " 颗防御骰" : "剩余 " + num(j["rolls"]) + " 投";
            if (phase == Defense && heroOf(j["roller"]) == Panther)
                line += "   ·   反击 " +
                        to_string(count_if(d.begin(), d.end(), [](int v) { return v <= 3; })) + " 点";
        }
        if (!line.empty()) {
            text(line,886,390,18,soft,false,510);
        }
    }
    for (int k = 0; k < int(skills.size()); k++) {
        int idx = skills[k];
        if (over(886 + k % 3 * 173, 418 + k / 3 * 45, 164, 40)) {
            hovered = slotFor(str(moves[idx][4]));
            variant = moves[idx][4] == "reflex" ? -1 : moves[idx][5].get<int>();
        }
        if (button(str(moves[idx][1]), 886 + k % 3 * 173, 418 + k / 3 * 45, 164, 40, false, 16))
            action = idx;
    }
    if (skills.empty() && !spinning && notice) {
        int seat = j["active"];
        bool changed = declaring && j["changed"];
        int slot = declaring ? slotFor(str(j["skill"])) : -1;
        bool original = slot >= 0 && !reply.empty() && over(886,503,512,41);
        bool cardHot = !reply.empty() && j.contains("replyCard") && !original && over(886,414,512,130);
        bool hot = original || (reply.empty() && slot >= 0 && over(886,414,512,130));
        C accent = changed ? rose : theme.highlight;
        gradient(886, 414, 512, 130, mixColor(theme.panel, theme.glow, hot || cardHot ? .34f : .19f), theme.panel);
        halftone(1134,414,264,130,hot || cardHot ? 82 : 50,false,true);
        slant(1367,534,25,10,6,opacityOf(accent,190));
        slant(1358,534,5,10,6,opacityOf(accent,118));
        box(886, 414, 5, 130, accent);
        string title = !reply.empty() ? (mine ? "瞬时响应   /   等你确认" : "瞬时响应   /   等待对方")
                       : changed ? "骰面已改变   /   原技能待重选"
                       : seat == me ? "我方宣告技能" : "对方宣告技能";
        text(title, 906, 438, 18, ink, true, 470);
        text(reply.empty() ? str(j["announcement"]) : reply, 906, 480, 31, accent, true, 470);
        if (!reply.empty() && declaring) {
            text("原技能   /   " + str(j["announcement"]),906,522,17,original?ink:soft,original,440);
            glyph(Expand,1369,522,.72f,original?accent:soft);
        }
        if (reply.empty() ? slot>=0 : j.contains("replyCard"))
            glyph(Expand,1369,439,.8f,accent);
        if (cardHot) publicPeek=j["replyCard"];
        if (hot) {
            hovered = slot;
            previewSeat = seat;
            variant = j["skill"] == "reflex" ? -1 : 0;
        }
    } else if (effect && !spinning && n) {
        effectPanel(d);
    } else if (skills.empty() && !spinning) {
        // Secondary effects may push the play out of the two visible rows.
        int second=1;
        if (j.contains("history") && j["history"].size()==j["log"].size() &&
            !j["history"].empty() && j["history"][0].size()<4) {
            for (int k=1;k<min(6,int(j["history"].size()));++k) {
                auto &row=j["history"][k];
                if (row[0]!=j["turn"] || row[1]!=j["phase"]) break;
                if (row.size()>3) {
                    if (row[3].contains("card") || row[3].contains("skill") || row[3].contains("shown")) second=k;
                    break;
                }
            }
        }
        for (int k = 0; k < min(2,int(j["log"].size())); k++) {
            int idx=k?second:0;
            float y=441+44*k;
            bool preview=inspectEvent(idx,886,y-21,512,42);
            slant(888, y-6, 5, 12, 4, k ? theme.edge : theme.highlight);
            text(str(j["log"][idx]),911,y,k?16:18,k?soft:ink,k==0,preview?441:482);
        }
    }
    auto command = [&](int idx, float x, bool primary) {
        if (idx < 0)
            return;
        string title = str(moves[idx][1]);
        if (declaring && reply.empty() && title == "确认技能" && !j["changed"])
            title = "确认「" + str(j["announcement"]) + "」";
        bool skip = title == "放弃进攻" && (roll >= 0 || !skills.empty());
        if (button(title, x, 565, 248, 56, primary && !skip, 20)) {
            if (skip)
                info = 13;
            else
                action = idx;
        }
    };
    if (j["extra"] != 0 && !selected && button("继续选择骰子", 1150, 565, 248, 56, true))
        selected = j["extra"].get<int>();
    if (limit && roll>=0) {
        int wanted=-1;
        for (int k=0;k<int(moves.size());++k)
            if (moves[k][0]==-1 && moves[k][2]==mask) wanted=k;
        if (wanted>=0) command(wanted,886,true);
        else text(limit==1?"点选一颗重投":"点选至多两颗重投",886,592,18,theme.highlight);
    } else if (oneDie && roll >= 0)
        text("点骰重投一颗", 886, 592, 18, theme.highlight);
    else if (roll >= 0 && (!n || mask != (1 << n) - 1))
        command(roll, 886, true);
    else if (roll >= 0)
        text("先解锁要重投的骰子", 886, 592, 17, theme.highlight);
    else if (shield >= 0)
    {
        command(shield, 886, true);
        if (!info && !selected && over(886, 565, 248, 56))
            impactPreview(moves[shield], 880, 489, 525);
    }
    else if (endEdit >= 0)
        command(endEdit, 886, true);
    bool pendingChoice = mine && j["question"] != "" && !spinning &&
                         any_of(moves.begin(), moves.end(), [](const json &m) { return m[0] == -7; });
    if (pendingChoice && pass < 0) {
        if (button(j.contains("reveal") ? "查看展示" : "继续选择", 1150, 565, 248, 56, true)) {
            info = 11;
            page = 0;
        }
    } else
        command(pass, 1150, roll < 0 && shield < 0);
    if (!mine && !running)
        for (int k=0;k<3;k++)
            box(1115+k*22,592-(reduced?0:4*sin(now*5-k)),8,8,k==1?theme.highlight:theme.glow);
    auto hand = j["hand"].get<Cards>();
    handPage = min(handPage, max(0, (int(hand.size()) - 1) / 10));
    const auto &handColors = battleTheme(heroOf());
    handMat(int(hand.size()));
    if (heroOf(viewing()) == Doctor && button("维山帝之书", 341, 429, 172, 43))
        info = 12;
    bool abilities = any_of(moves.begin(), moves.end(), [](const json &m) { return m[0] == -6; });
    if (abilities && !spinning && button("英雄行动", 315, 491, 226, 51, true, 21)) {
        info = 11;
        page = 0;
    }
    if (hand.size() > 10) {
        text(to_string(handPage + 1) + " / " + to_string((hand.size() + 9) / 10), 94, 842, 15, ink, true, 47, true);
        if (handPage && button("<", 28, 820, 40, 42))
            handPage--;
        if ((handPage + 1) * 10 < int(hand.size()) && button(">", 120, 820, 40, 42))
            handPage++;
    }
    for (int k = handPage * 10; k < min(int(hand.size()), handPage * 10 + 10); k++) {
        int id = hand[k], x = int(handX(k, int(hand.size())));
        bool playable = false;
        for (auto &m : moves)
            if (m[0] == id && m[2] != -1)
                playable = true;
        bool hot = over(x, 673 - 21 * hover[id], 117, 197 + 21 * hover[id]) && !selected && !info && !leaving;
        if (hot)
            hoverCard = id;
        hover[id] += ((hot ? 1.f : 0.f) - hover[id]) * (reduced ? 1.f : 1.f - exp(-dt * 19));
        float arrival = reduced ? 1.f : easeOut((now - dealt[id]) / .53f);
        if (arrival < 1) {
            float w = 42 + 75 * arrival;
            pic(card(id), 578 + (x - 578)*arrival, 42 + 635*arrival - 84*sin(3.14159f*arrival),
                w, w*1.615f);
        }
        int y = int(675 + 8 * pow((x - 662) / 600.f, 2) - 23 * hover[id]);
        if (arrival >= 1) {
            box(x - 3, y + 4, 125, 193, C(3, 4, 12, 92));
            box(x + 2, y + 5, 119, 189, C(3, 4, 12, 158));
            pic(card(id), x, y, 117, 189);
        }
        box(x, y, 117, 189, C::Transparent, hot ? ink : playable ? handColors.highlight : handColors.edge,
            playable || hot ? 3 : 1);
        if (playable) {
            int h = heroOf();
            auto def = cardInfo(h, id);
            def.cp = cardCost(h, id, j["players"][j["me"].get<int>()]["up"]);
            string tag = def.slot >= 0 ? "升级" : h == Doctor && id >= 19 && id <= 27 ? "准备"
                         : id == 12 || id == 16 || (id==24 && h==CursedPirate) ? "重投" : editsDie(h, id) ? "改骰"
                         : id == 10 ? "减伤" : id == 15 || id == 17 ? "加投"
                         : Game::isInstant(h, id) ? "瞬时" : "打出";
            string cost = h == Captain && id == 27 ? "1–3" : h == Loki && id == 28 ? "1/3" : to_string(def.cp);
            gradient(x, y+162, 117, 27, mixColor(handColors.highlight, ink, .17f), handColors.highlight);
            box(x, y+162, 117, 1, opacityOf(ink, 154));
            text(tag + " · " + cost + " CP", x + 58, y + 175, 16, handColors.bg, true, 112, true);
        }
        if (hot && clicked) {
            selected = id;
            page = 0;
            chosenDie = preview = -1;
        }
    }
}

void UI::dismiss() {
    drag = -1;
    // 每次只收起最上层，保留下层列表的位置和已经提交的对局操作。
    if (leaving)
        leaving = false;
    else if (info == 7 && !reviewedReveal.empty()) {
        reviewedReveal = nullptr;
        page = cardWheel = 0;
    } else if (selected) {
        selected = page = 0;
        chosenDie = preview = -1;
    } else {
        if (info == 11) {
            pickedCard = -1;
            otherPage = cardWheel = 0;
            diceSource.clear();
            chosenDie = preview = -1;
        }
        info = info == 10 ? originInfo : 0;
        pinned = -1;
        zoom = cardScroll = scroll = 0;
    }
    clicked = released = space = false;
}

void UI::modal() {
    box(0, 0, 1440, 900, C(5, 4, 15, 230));
    if (clicked && over(1260, 28, 150, 46)) {
        dismiss();
        return;
    }
    // 只计入本层实际绘制的内容，排除底层牌桌和全屏遮罩。
    checkingOutside = clicked;
    inside = false;
    hotStatus.clear();
    modalContent();
    checkingOutside = false;
    if (clicked && !inside && action < 0) {
        dismiss();
        return;
    }
    button("返回  Esc", 1260, 28, 150, 46);
}
void UI::modalContent() {
    auto &j = link.state;
    if (leaving) {
        gradient(407,305,626,279,mixColor(theme.panel,theme.glow,.105f),theme.bg);
        halftone(777,306,255,120,43,false,true);
        slant(407,305,626,3,0,rose);
        slant(407,581,626,3,0,theme.edge);
        text("离开将结束双方的对局", 720, 380, 32, ink, true, 0, true);
        if (button("继续游戏", 495, 464, 210, 60, true))
            leaving = false;
        if (button("确认离开", 732, 464, 210, 60)) {
            link.close();
            leaving = false;
        }
        return;
    }
    if (info == 7 && !reviewedReveal.empty()) {
        revealPanel(reviewedReveal, -1);
        return;
    }
    if (!selected && info >= 3 && info <= 7) {
        bool history = info == 7;
        int count = history ? j["log"].size() : j["players"][(info - 3) % 2][info <= 4 ? "up" : "used"].size();
        int rows = history ? 12 : 2, cols = history ? 1 : 5;
        int limit = max(0, (count + cols - 1) / cols - rows);
        scroll = clamp(scroll, 0, limit);
        if (!count)
            text(history ? "暂无对局记录" : info <= 4 ? "尚未升级技能" : "弃牌堆为空",
                 720, 434, 29, soft, true, 600, true);
        if (limit) {
            if (scroll && button("上一页", 721, 30, 122, 44, false, 18))
                scroll = max(0, scroll - rows);
            if (scroll < limit && button("下一页", 1084, 30, 122, 44, false, 18))
                scroll = min(limit, scroll + rows);
            text(to_string(scroll * cols + 1) + " – " + to_string(min(count, (scroll + rows) * cols)) +
                     "  /  " + to_string(count), 963, 52, 18, ink, true, 216, true);
        }
    }
    if (info == 13) {
        dialogPlate(358, 287, 724, 313);
        text("放弃本次进攻？", 720, 354, 32, theme.highlight, true, 620, true);
        bool ready = any_of(j["moves"].begin(), j["moves"].end(), [](const json &m) { return m[0] == -2; });
        text(ready ? "还有技能可以宣告。放弃后，本次进攻不会发动技能。"
                   : "你还可以重投。放弃后，本次进攻不会发动技能。",
             720, 421, 21, ink, false, 640, true);
        if (button("继续进攻", 455, 493, 245, 60, true))
            info = 0;
        if (button("确认放弃", 740, 493, 245, 60))
            for (int i = 0; i < int(j["moves"].size()); ++i)
                if (j["moves"][i][0] == 0 && j["moves"][i][1] == "放弃进攻") {
                    action = i;
                    info = 0;
                    break;
                }
        return;
    }
    if (info == 11) {
        decisions();
        return;
    }
    if (info == 12 && !selected) {
        auto &book = j["players"][viewing()]["book"];
        text("维山帝之书 · 已准备 " + to_string(book.size()), 720, 82, 29, theme.highlight, true, 0, true);
        if (book.empty())
            text("尚未准备法术", 720, 404, 27, ink, true, 0, true);
        for (int k = 0; k < int(book.size()); k++) {
            float x = 55 + (k % 5) * 265, y = 138 + (k / 5) * 355;
            pic(card(book[k], viewing()), x, y, 206, 331);
            if (over(x, y, 206, 331)) {
                hoverCard = book[k];
                if (clicked)
                    selected = book[k];
            }
        }
        if (hoverCard)
            pic(card(hoverCard, viewing()), 503, 95, 434, 700);
        return;
    }
    if (selected) {
        bool inPile = info >= 3 && info <= 6;
        bool inBook = info == 12;
        int seat = inBook ? viewing() : inPile ? (info - 3) % 2 : j["me"].get<int>();
        int h = heroOf(seat);
        auto def = cardInfo(h, selected);
        if (!inPile && !inBook) def.cp = cardCost(h, selected, j["players"][seat]["up"]);
        auto guide = cardGuide(h, selected);
        int cp = j["players"][seat]["cp"];
        bool variable = h == Captain && selected == 27;
        bool continuing = j["extra"] == selected;
        string cost = variable ? "1–3" : h == Loki && selected == 28 ? "1 或 3" : to_string(def.cp);
        cardStage(h);
        pic(card(selected, seat), 148, 65, 476, 768);
        text(def.name, 680, 78, 30, ink, true, 274);
        text(continuing ? "费用已付" : "费用  " + cost + " CP", 967, 78, 19, theme.highlight, true, 142);
        if (!inPile && !inBook && !continuing)
            text("现有  " + to_string(cp) + " CP", 1125, 78, 19, cp < (variable ? 1 : def.cp) ? rose : teal, true, 123);
        box(680, 112, 654, 83, theme.panel, theme.edge, 1);
        gradient(682,113,651,81,mixColor(theme.panel,theme.glow,.09f),theme.panel);
        box(680, 112, 4, 83, theme.highlight);
        text(guide.timing, 699, 136, 21, theme.highlight, true, 621);
        text(guide.detail, 699, 173, 18, ink, false, 621);
        if (inPile || inBook) {
            string location = inBook ? "法术已准备，等待允许施法的技能或卡牌。"
                              : info <= 4 ? "升级已经安装，效果持续生效。"
                                          : "此牌已弃置，不能从这里直接打出。";
            text(location, 680, 260, 21, teal, true, 642);
            return;
        }
        auto &moves = j["moves"];
        vector<int> opts;
        int sale = -1;
        for (int i = 0; i < int(moves.size()); i++) {
            if (moves[i][0] == selected && moves[i][2] == -1)
                sale = i;
            else if (moves[i][0] == selected || (moves[i][0] == -4 && continuing))
                opts.push_back(i);
        }
        if (sale >= 0) {
            bool discard = j["phase"] == Discard && opts.empty();
            if (!discard) {
                box(680, 746, 504, 1, theme.edge);
                impactPreview(moves[sale], 680, 763, 242);
            }
            if (button(discard ? "出售  CP " + to_string(cp) + " → " + (moves[sale].size() > 4 ? num(moves[sale][4]["forecast"][0][3]) : to_string(cp+1)) : str(moves[sale][1]), discard ? 680 : 940, discard ? 240 : 764, 244, 56, discard)) {
                action = sale;
                selected = page = 0;
                return;
            }
        }
        if (opts.empty()) {
            string why;
            if (j["actor"] != seat)
                why = "现在轮到对方操作，轮到你时才能出牌。";
            else if (j.contains("cardBlocks") && j["cardBlocks"].contains(to_string(selected)))
                why = str(j["cardBlocks"][to_string(selected)]);
            else if (j["question"] != "")
                why = "请先完成当前选择。";
            else if (cp < (variable ? 1 : def.cp))
                why = "费用不足，还差 " + to_string((variable ? 1 : def.cp) - cp) + " CP。";
            else
                why = "当前不能出牌，请按上方时机使用。";
            bool discard = j["phase"] == Discard && sale >= 0;
            float y = discard ? 373 : 282;
            text(sale >= 0 ? "当前只能出售" : "当前不能打出", 680, y, 24, rose, true);
            text(why, 680, y + 48, 21, ink, true, 646);
            if (selected == 10)
                text("可保护任一玩家，最多防止 6 点。终极伤害不能防止。", 680, y + 96, 18, soft, false, 646);
            if (j["question"] != "" && j["actor"] == seat && !j["moves"].empty() && j["moves"][0][0] == -7 &&
                button(j.contains("reveal") ? "查看展示" : "继续选择", 680, y + 132, 244, 56, true)) {
                info = 11;
                selected = page = 0;
            }
            return;
        }
        string next = continuing ? "继续本次操作" : "现在可用";
        if (h == Loki && selected == 28 && cp < 3)
            next += "   ·   再有 " + to_string(3 - cp) + " CP 可改选两枚幻象";
        if (h == Captain && selected == 27)
            next += "   ·   本次最多可花 " + to_string(min(3, cp)) + " CP";
        if (selected == 15 || selected == 17)
            next += string("   ·   增加的是") + (j["roller"] == seat ? "我方" : "对方") + "的投掷次数";
        text(next, 680, 217, 18, teal, true, 640);
        bool picking = editsDie(heroOf(), selected);
        if (picking && !opts.empty() && moves[opts[0]][2] != -1) {
            dicePicker(opts);
            if (!continuing) impactPreview(moves[opts[0]], 1010, 198, 316);
            if (j["extra"] != 0)
                return;
        } else {
            int peek = opts.size() == 1 ? opts[0] : -1;
            bool targeting = selected == 1 || selected == 2 || selected == 4 || selected == 7;
            for (int k = page * 12; k < min(int(opts.size()), page * 12 + 12); k++) {
                int i = opts[k];
                if (over(680 + k % 2 * (targeting ? 330 : 260), 240 + (k % 12) / 2 * 70,
                         targeting ? 316 : 244, 59)) peek = i;
                if (targeting) {
                    if (targetButton(moves[i], 680 + k % 2 * 330, 240 + (k % 12) / 2 * 70)) {
                        action = i;
                        selected = page = 0;
                        return;
                    }
                    continue;
                }
                string label = str(moves[i][1]);
                if (selected == 10 && moves[i][2] != -1) {
                    int target = moves[i][2];
                    label = string(target == seat ? "保护自己" : "保护对方") + " · 将受 " +
                            num(j["players"][target]["hit"]) + " 点";
                }
                if (h == Loki && selected == 28)
                    label = moves[i][2] == 2 ? "3 CP · 获得两枚幻象" : "1 CP · 获得一枚幻象";
                if (button(label, 680 + k % 2 * 260, 240 + (k % 12) / 2 * 70, 244, 56,
                           opts.size() == 1)) {
                    action = i;
                    selected = page = 0;
                }
            }
            if (peek >= 0 && !clicked) {
                int rows = (min(12, int(opts.size()) - page * 12) + 1) / 2;
                if (targeting) {
                    if (hotStatus.empty() && rows <= 4) impactPreview(moves[peek], 680, 255 + rows * 70, 650);
                } else impactPreview(moves[peek], 680, 256 + rows * 70, 650);
            }
            if (opts.size() > 12)
                text(to_string(page + 1) + " / " + to_string((opts.size() + 11) / 12), 900, 704, 16, ink, true, 72, true);
            if (page && button("上一页", 680, 680, 180, 48))
                page--;
            if ((page + 1) * 12 < int(opts.size()) && button("下一页", 940, 680, 180, 48))
                page++;
        }
    } else if (info == 10) {
        skillDetail(inspect, 0, true);
    } else if (info == 1) {
        pic(board(), 20, 22, 1400, 854);
        text(opponent ? "对方面板" : "我的面板", 64, 92, 30, opponent ? theme.highlight : teal, true);
        tiles(20, 22, 1400, 854, true);
    } else if (info == 2)
        guide();
    else if (info == 8 || info == 9)
        trayFull(info - 8);
    else if (info == 7) {
        journal();
    } else if (info >= 3 && info <= 6) {
        auto &b = j["players"][(info - 3) % 2];
        auto ids = b[info <= 4 ? "up" : "used"].get<Cards>();
        text(str(b["name"]) + (info <= 4 ? "的升级" : "的弃牌") + "   /   滚轮翻阅", 60, 65, 26, theme.highlight, true);
        for (int k = scroll * 5; k < min(int(ids.size()), scroll * 5 + 10); k++) {
            int x = 62 + k % 5 * 258, y = 124 + (k - scroll * 5) / 5 * 380;
            pic(card(ids[k], (info - 3) % 2), x, y, 226, 364);
            if (over(x, y, 226, 364))
                hoverCard = ids[k];
            if (clicked && over(x, y, 226, 364)) {
                chosenDie = preview = -1;
                selected = ids[k];
            }
        }
    }
    if (!selected && info >= 3 && info <= 6 && hoverCard) {
        float x = mouse.x < 720 ? 864 : 142;
        box(x - 6, 89, 446, 712, theme.bg, theme.highlight, 2);
        pic(card(hoverCard, (info - 3) % 2), x, 95, 434, 700);
    }
}
#include "context_help.inc"

void UI::frame() { tick(timeline.getElapsedTime().asSeconds()); }
void UI::tick(float time) {
    dt = clamp(time - now, 0.f, .08f);
    now = time;
    theme = battleTheme(link.state.contains("heroes") ? heroOf(viewing()) : Panther);
    screen.clear(theme.bg);
    atmosphere();
    action = -1;
    hotStatus.clear();
    hotOwner = -1;
    tooltip.clear();
    publicPeek = nullptr;
    hovered = previewSeat = -1;
    hoverCard = variant = 0;
    if (link.selecting()) {
        if (!prior.is_null()) resetBattle();
        focus = leaving = opponent = false;
        info = selected = zoom = 0;
        selection();
        clicked = released = space = false;
        return;
    }
    selectedSeries = 0;
    if (shown[0] != -1) {
        portraits.clear();
        shown[0] = shown[1] = -1;
    }
    // Changes to an invitation must not replay a lethal hit, restart the chart
    // or close a journal entry. The final gameplay snapshot itself is frozen.
    if (last != link.rev && link.state.is_object() && link.state["phase"] == Over &&
        prior.is_object() && prior["phase"] == Over)
        last = link.rev;
    if (last != link.rev || prior.is_null() != link.state.is_null()) {
        if (link.state.is_object() && link.state["phase"] == Over &&
            (prior.is_null() || prior["phase"] != Over)) {
            info = scroll = originInfo = 0;
            pinned = -1;
            phaseAt = now;
            clicked = released = space = false;
            leaving = opponent = false;
            theme = battleTheme(heroOf());
        }
        observe();
        last = link.rev;
        drag = swapFrom = suggestion = -1;
        pickedDice.clear();
        reviewedReveal = nullptr;
        pickedCard = -1;
        otherPage = cardWheel = 0;
        diceSource.clear();
        if (!link.state.is_null() && link.state.value("question", string()).find("幻象 · 从左") == 0)
            for (int i = 0; i < 3; ++i)
                illusionOrder[i] = i;
        mask = page = 0;
        selected = 0;
        chosenDie = preview = -1;
        if (!link.state.is_null()) {
            selected = link.state["extra"].get<int>();
            if (info == 11 || info == 13)
                info = 0;
            if (link.state["question"] != "" && link.state["actor"] == link.state["me"] &&
                link.state["spin"] == 0)
                info = 11;
            if (running || (spinBits && !link.state["effectRolling"]))
                mask = link.state["held"].get<int>();
            for (auto &m:link.state["moves"]) if (m[0]==-1 && m[3]!=0) mask=0;
        }
    }
    if (link.state.is_null()) {
        if (!sheets.empty()) {
            sheets.clear();
            for (auto it = textures.begin(); it != textures.end();) {
                if (it->first.find("marvel/") != string::npos || it->first.find("season1/") != string::npos ||
                    it->first.find("season2/") != string::npos || it->first.find("christmas/") != string::npos ||
                    it->first.find("#die") != string::npos)
                    it = textures.erase(it);
                else
                    ++it;
            }
        }
        selected = scroll = page = handPage = mask = 0;
        leaving = false;
        if (info == 2) {
            bool tap = clicked;
            clicked = false;
            lobby();
            clicked = tap;
            modal();
        } else {
            info = 0;
            lobby();
        }
    } else {
        if (link.state["phase"] == Over) {
            // A result is a separate screen. Never pass a click or a key to the table beneath it.
            bool journalOpen = info == 7;
            bool tap = clicked;
            if (journalOpen) clicked = false;
            resultScreen();
            if (journalOpen) {
                clicked = tap;
                modal();
                if (!clicked && !hotStatus.empty()) statusHint();
                const auto &end = link.state;
                if (info==7 && link.online && !end.value("peerLeft",false) && end.contains("rematch") &&
                    end["rematch"]["from"]==1-end["me"].get<int>() &&
                    button("收到再战邀请 · 返回查看",524,850,392,44,true,19)) {
                    reviewedReveal=nullptr;
                    info=0;
                }
            }
            clicked = released = space = false;
            return;
        }
        if (info == 11 && (link.state["moves"].empty() || link.state["spin"] != 0))
            info = 0;
        bool pop = selected || info || leaving;
        bool tap = clicked;
        bool busy = !running && !reduced && now < stopAt;
        if (pop || busy)
            clicked = false;
        table();
        feedbackLayer();
        if (!pop && link.state["illusion"] != -1 && link.state["actor"] != link.state["me"]) {
            int f = link.state["illusion"];
            flipIllusion(f,594,203,252,396);
        }
        if (!pop && !selected && !info && !leaving)
            previews();
        clicked = tap && !busy;
        if (!pop && !info && !selected && !leaving)
            phaseTip();
        if (pop)
            modal();
        if (!leaving && action < 0 && !clicked && !hotStatus.empty())
            statusHint();
        if (!pop && !tooltip.empty() && hotStatus.empty()) {
            float x=clamp(mouse.x-97,14.f,1232.f), y=mouse.y>690?mouse.y-55:mouse.y+24;
            box(x,y,194,38,theme.bg,theme.highlight,1);
            rawText(tooltip,x+97,y+19,17,ink,true,182,true);
        }
        if (!reduced && (!pop || (info==11 && !selected))) {
            abilityFx(pop);
            hammerLayer(pop);
        }
        if (action >= 0)
            link.move(action, mask);
    }
    clicked = released = space = false;
}
void UI::key(sf::Event e) {
    if (link.selecting()) {
        if (e.type == sf::Event::KeyPressed)
            selectionKey(e.key.code);
        return;
    }
    if (e.type == sf::Event::KeyPressed && !link.state.is_null() && link.state["phase"] == Over) {
        if (e.key.code == sf::Keyboard::F8) reduced = !reduced;
        if (e.key.code == sf::Keyboard::M) audio.change(0);
        if (e.key.code == sf::Keyboard::Escape) {
            if (info) dismiss();
            else link.close();
        }
        return;
    }
    if (e.type == sf::Event::TextEntered && focus && !link.online && !link.waiting) {
        auto c = e.text.unicode;
        if (c == 8 && !addr.empty())
            addr.pop_back();
        if ((c == '.' || (c >= '0' && c <= '9')) && addr.size() < 15)
            addr += char(c);
        if (c == 13)
            link.join(addr);
    }
    if (e.type == sf::Event::KeyPressed) {
        if (!focus || link.online) {
            if (e.key.code == sf::Keyboard::M)
                audio.change(0);
            if (e.key.code == sf::Keyboard::Tab && !info && !selected && !leaving && !link.state.is_null())
                switchPanel(!opponent);
        }
        if (e.key.code == sf::Keyboard::Space && running)
            space = true;
        if (info == 10 && (e.key.code == sf::Keyboard::Left || e.key.code == sf::Keyboard::Right)) {
            inspect = (inspect + (e.key.code == sf::Keyboard::Right ? 1 : 8)) % 9;
            inspectAt = now;
        }
        if (e.key.code == sf::Keyboard::F8) {
            reduced = !reduced;
            stopAt = now;
        }
        if (e.key.code == sf::Keyboard::Escape) {
            if (info || selected || leaving)
                dismiss();
            else if (link.state.is_null())
                link.close();
            else
                leaving = true;
        }
        if (e.key.control && focus && e.key.code == sf::Keyboard::A)
            addr.clear();
        if (e.key.control && focus && e.key.code == sf::Keyboard::V) {
            auto s = sf::Clipboard::getString().toAnsiString();
            if (s.size() <= 15 && s.find_first_not_of("0123456789.") == string::npos)
                addr = s;
        }
    }
    if (e.type == sf::Event::MouseWheelScrolled && !selected && !leaving &&
        (info == 11 || (info == 7 && !reviewedReveal.empty()))) {
        cardWheel = e.mouseWheelScroll.delta < 0 ? 1 : -1;
        return;
    }
    if (e.type == sf::Event::MouseWheelScrolled && info == 2 && zoom)
        cardScroll = clamp(cardScroll - int(e.mouseWheelScroll.delta * 177), 0, 1278);
    if (e.type == sf::Event::MouseWheelScrolled && (info == 8 || info == 9)) {
        scroll = max(0, scroll + (e.mouseWheelScroll.delta < 0 ? 1 : -1));
        return;
    }
    if (e.type == sf::Event::MouseWheelScrolled && !link.state.is_null() && info >= 3 && info <= 7 && !selected) {
        int limit =
            info == 7
                ? max(0, int(link.state["log"].size()) - 12)
                : max(0,
                      (int(link.state["players"][(info - 3) % 2][info <= 4 ? "up" : "used"].size()) + 4) / 5 -
                          2);
        scroll = clamp(scroll + (e.mouseWheelScroll.delta < 0 ? 1 : -1), 0, limit);
    }
}

void UI::dicePicker(const vector<int> &opts) {
    auto &j = link.state;
    auto &moves = j["moves"];
    const auto faces = j["dice"].get<Cards>();
    bool repeat = j["extra"] != 0;
    bool reroll = selected == 12 || selected == 16 || (heroOf()==CursedPirate && selected==24);
    text(repeat ? "02    选择第二次操作的骰子" : "01    选择要" + string(reroll ? "重投" : "修改") + "的骰子",
         680, 270, 23, ink, true);
    text(j["roller"] == j["me"] ? "我方骰子" : "对方骰子", 1192, 270, 18, soft);
    for (int d = 0; d < int(faces.size()); ++d) {
        int x = 680 + d * 126;
        bool valid = any_of(opts.begin(), opts.end(),
                            [&](int i) { return moves[i][0] == selected && moves[i][2] == d; });
        bool hot = valid && over(x, 310, 108, 108);
        if (hot && clicked) {
            chosenDie = d;
            preview = -1;
        }
        pic(die(faces[d], d), x, 310, 108, 108, {}, valid ? 255 : 70);
        if (valid)
            dieGlow(x, 310, 108, chosenDie == d, hot);
        text("骰 " + to_string(d + 1), x + 54, 444, 17, chosenDie == d ? theme.highlight : soft, true, 0, true);
    }
    if (chosenDie >= 0 && chosenDie < int(faces.size())) {
        if (!reroll)
            text("骰 " + to_string(chosenDie + 1) + "    从 " + to_string(faces[chosenDie]) + " 改为", 680,
                 522, 23, theme.highlight, true);
        int pos = 0;
        for (int i : opts) {
            if (moves[i][0] != selected || moves[i][2] != chosenDie)
                continue;
            if (reroll) {
                if (button("重投第 " + to_string(chosenDie + 1) + " 颗骰子", 680, 556, 310, 66, true))
                    action = i;
            } else {
                int x = 680 + pos++ * 126;
                bool hot = over(x, 564, 108, 108);
                pic(die(moves[i][3], chosenDie), x, 564, 108, 108);
                if (hot && clicked)
                    preview = i;
                dieGlow(x, 564, 108, preview == i, hot);
            }
        }
        if (!reroll && preview >= 0) {
            text("骰 " + to_string(chosenDie + 1) + "    " + to_string(faces[chosenDie]) + "  →  " +
                     num(moves[preview][3]),
                 680, 761, 24, theme.highlight, true);
            if (button("确认修改", 1004, 730, 282, 62, true, 22))
                action = preview;
        } else if (!reroll)
            text("点击下方骰面预览修改", 680, 757, 19, soft);
    } else
        text("请选择青色发光的骰子", 680, 522, 18, soft);
    for (int i : opts)
        if (moves[i][0] == -4 && button("结束重投", 680, 732, 240, 56))
            action = i;
    if (action >= 0) {
        selected = 0;
        chosenDie = preview = -1;
    }
}

void UI::dieGlow(float x, float y, int size, bool chosen, bool hover) {
    const auto color = chosen ? C(255, 182, 43) : C(41, 244, 234);
    const int radius = size > 100 ? 12 : 8;
    // 发光只沿边缘衰减，保留原图中央的点数和符号。
    for (int i = radius; i > 0; --i) {
        float t = 1.f - float(i - 1) / radius;
        auto glow = color;
        glow.a = sf::Uint8(t * t * (hover || chosen ? 190 : 126));
        box(x - i, y - i, size + 2 * i, size + 2 * i, C::Transparent, glow, 1);
    }
    box(x, y, size, size, C::Transparent,
        chosen  ? C(255, 231, 132)
        : hover ? ink
                : C(104, 255, 246),
        chosen ? 4 : 2);
}

#include "journal.inc"
#include "hud.inc"
