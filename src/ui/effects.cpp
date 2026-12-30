#include "ui.h"
#include <cmath>
#include <algorithm>
using namespace std;

namespace {
float unit(float x) { return clamp(x, 0.f, 1.f); }
float easeOut(float x) {
    float q = 1 - unit(x);
    return 1 - q * q * q;
}
sf::Color fade(sf::Color c, float strength) {
    c.a = sf::Uint8(unit(strength) * 255);
    return c;
}
} // namespace
void UI::gradient(float x, float y, float w, float h, C top, C bottom) {
    sf::Vertex v[] = {{{x, y}, top}, {{x + w, y}, top}, {{x + w, y + h}, bottom}, {{x, y + h}, bottom}};
    screen.draw(v, 4, sf::Quads);
}
void UI::sparks(float x, float y, float t, C tint, float power) {
    if (reduced || t < 0 || t > .55f)
        return;
    for (int n = 0; n < 26; n++) {
        float angle = n * 2.4f, speed = power * (75 + n * 43 % 255);
        sf::Vector2f velocity(cos(angle) * speed, sin(angle) * speed);
        sf::Vector2f at = sf::Vector2f(x, y + 155 * t * t) + velocity * t;
        auto c = fade(tint, 1 - t / .55f);
        sf::Vertex line[] = {{at - velocity * .044f, fade(c, 0)}, {at, c}};
        screen.draw(line, 2, sf::Lines);
        box(at.x, at.y, 2, 2, c);
    }
}
void UI::atmosphere() {
    const C dark = mixColor(theme.bg, C(3, 5, 14), .45f);
    gradient(0, 0, 1440, 900, mixColor(dark, theme.glow, .09f), dark);
    if (link.state.contains("heroes")) {
        // Cross-faded ink behind the cut-out hero board, away from the labels.
        halftone(18, 128, 347, 218, 24);
        halftone(524, 128, 328, 218, 25, false, true);
    }
    if (reduced)
        return;
    for (int i = 0; i < 54; i++) {
        float y = 900 - fmod(i * 127.f + now * (9 + i % 14), 910.f);
        float x = fmod(47.f + i * 293, 1440.f) + 10 * sin(now * .74f + i);
        box(x, y, 2 + i % 2, 2 + i % 2, fade(i % 4 ? theme.glow : theme.highlight, .36f + .26f * sin(i + now * 1.7f)));
    }
}
// 对局快照是唯一的结算依据。视觉时钟只控制表现，不消耗游戏随机数。
void UI::resetBattle() {
    audio.sync(prior, nullptr);
    warned = false;
    handPage = selected = scroll = mask = 0;
    reviewedReveal = nullptr;
    switchedAt = inspectAt = peekAt = -10;
    fill(begin(lockAt),end(lockAt),-10.f);
    pinned = -1;
    flights.clear();
    hammers.clear();
    revealAt = -10;
    fill(begin(spellAt),end(spellAt),-10.f);
    fill(begin(bombAt),end(bombAt),-10.f);
    fill(begin(warpAt),end(warpAt),-10.f);
    castAt = saleAt = -10;
#ifdef __EMSCRIPTEN__
    castAfterChoice = false;
#endif
    opponent = false;
    prior = nullptr;
    spinBits = running = 0;
    upgrades.clear();
    zoom = 0;
    info = 0;
    stopAt = turnAt = phaseAt = burstAt = skillAt = playedAt = -10;
    feedback[0] = {};
    feedback[1] = {};
}
void UI::observe() {
    auto &j = link.state;
    if (j.is_null()) {
        resetBattle();
        return;
    }
    audio.sync(prior, j);
    const int me = j["me"], hpNow = j["players"][me]["hp"];
    if (!warned && hpNow > 0 && hpNow <= 10 && j["phase"] != Over) {
        warned = true;
        audio.play(GameAudio::Pulse);
    }
    if (j["phase"] == Over) audio.sounds[GameAudio::Pulse].stop();
    if (!prior.is_null()) {
        for (int i = 0; i < 2; i++) {
            auto &player = j["players"][i];
            auto &prev = prior["players"][i];
            auto &f = feedback[i];
            int hp = player["hp"].get<int>() - prev["hp"].get<int>();
            int cp = player["cp"].get<int>() - prev["cp"].get<int>();
            if (hp) {
                f.kind = -1;
                f.source.clear();
                f.damage = 0;
                f.hp = hp;
                f.hpAt = now;
            }
            if (cp) {
                f.cp = cp;
                f.cpAt = now;
            }
            if (player["tray"] != prev["tray"])
                f.statusAt = now;
        }
        trackChanges();
        if (j["turn"] != prior["turn"])
            turnAt = now;
        if (j["phase"] != prior["phase"] || j["actor"] != prior["actor"])
            phaseAt = now;
        if (j["burst"] && !prior["burst"].get<bool>())
            burstAt = now;
        if (j["declared"] != "") {
            announced = str(j["declared"]);
            skillAt = now;
        }
        if (j["played"] != 0) {
            featured = j["played"];
            featuredBy = j["by"];
            playedAt = now;
        }
        auto old = prior["hand"].get<Cards>();
        for (int id : j["hand"].get<Cards>())
            if (find(old.begin(), old.end(), id) == old.end())
                dealt[id] = now;
    } else {
        fill(begin(dealt), end(dealt), -10.f);
        fill(begin(hover), end(hover), 0.f);
    }
    if (!prior.is_null() && !running && j["spin"] != 0)
        rollAt = now;
    spinBits = j["stopped"];
    running = j["spin"];
    for (int i = 0; i < int(j["dice"].size()); i++)
        if (spinBits & (1 << i)) {
            float phase = fmod((now - rollAt) * (12 + i * .8f) + i, 6.f);
            float delta = fmod(12.f - phase - (j["dice"][i].get<int>() - 1), 6.f);
            reelOffset[i] = delta < 1.5f ? delta + 6 : delta;
        }
    spinStart = now;
    stopAt = now;
    if (!reduced && spinBits)
        stopAt = now + .24f;
    prior = j;
}

void UI::reel(int index, int face, float x) {
    float t = now - spinStart, duration = .24f;
    bool moving = running & (1 << index);
    if (moving && reduced) {
        box(x, 269, 92, 92, theme.panel, theme.glow, 2);
        text("?", x + 46, 315, 44, theme.highlight, true, 0, true);
        return;
    }
    const string path = die(face, index);
    if (!moving && (reduced || !(spinBits & (1 << index)) || t >= duration)) {
        pic(path, x, 269, 92, 92);
        if (!reduced && (spinBits & (1 << index)) && t >= duration && t < duration + .32f) {
            float p = (t - duration) / .32f;
            box(x, 269, 92, 92, fade(theme.highlight, .4f * (1 - p) * (1 - p)), fade(theme.highlight, 1 - p), 4);
            sparks(x + 46, 359, t - duration, theme.highlight, .42f);
            shock(x + 46, 315, t - duration, 73, theme.highlight);
        }
        return;
    }
    // 连续滚动的两段纹理共用同一道切线，最后一格严格落到服务端点数。
    float q = 1 - unit(t / duration);
    float remaining =
        moving ? 6.f - fmod((now - rollAt) * (12 + index * .8f) + index, 6.f) : reelOffset[index] * q * q;
    if (moving)
        face = 1;
    int steps = int(floor(remaining));
    int shift = clamp(int(round((remaining - steps) * 92)), 0, 92);
    int a = (face - 1 + steps) % 6 + 1, b = a % 6 + 1;
    auto strip = [&](int n, int top, int bottom) {
        int y = top * 341 / 92, end = bottom * 341 / 92;
        if (end > y)
            pic(die(n, index), x, 269 + top - (n == a ? shift : shift - 92), 92, bottom - top,
                {0, y, 341, end - y});
    };
    strip(a, shift, 92);
    strip(b, 0, shift);
    gradient(x, 269, 92, 21, fade(theme.bg, .84f), fade(theme.bg, 0));
    gradient(x, 340, 92, 21, fade(theme.bg, 0), fade(theme.bg, .84f));
    box(x, 269, 92, 92, C::Transparent, theme.glow, 2);
}

#include "combat_fx.inc"

void UI::feedbackLayer() {
    if (reduced)
        return;
    for (int i = 0; i < 2; i++) {
        auto &f = feedback[i];
        float x = link.state["me"] == i ? 18 : 732;
        float t = now - f.hpAt;
        hitFx(i,x,t);
        float cp = now - f.cpAt;
        if (cp < .9f)
            text((f.cp > 0 ? "+" : "") + to_string(f.cp) + " CP", x + (now-f.guardAt<.92f ? 424 : 275), 118 - 17 * cp, 21,
                 fade(theme.highlight, 1 - cp / .9f), true);
        sparks(x + 384, 78, now - f.statusAt, theme.glow, .6f);
    }
    dangerEdges();
    signature();
    motion();
    float time = now - playedAt;
    if (time < .85f && cardInfo(heroOf(featuredBy),featured).slot < 0) {
        float p = easeOut(time / .34f), end = unit((time - .55f) / .3f);
        float x=playX+(365-playX)*p, y=playY+(283-playY)*p-130*end;
        pic(card(featured, featuredBy),x,y,117+20*p,189+32*p,{},int(255*(1-end)));
        if (featuredBy!=link.state["me"] && over(x,y,117+20*p,189+32*p))
            publicPeek={{"seat",featuredBy},{"card",featured}};
    }
    bool burst = now - burstAt < 1.1f;
    float t = now - max({turnAt, skillAt, burstAt});
    if (t < 1.1f && now - castAt >= 1.1f) {
        string title = burst                                      ? "动能爆发"
                       : skillAt > turnAt                         ? announced
                       : link.state["active"] == link.state["me"] ? "你的回合"
                                                                  : "对手回合";
        float a = unit((1.1f - t) / .33f), s = easeOut(t / .18f);
        float x = 435 - 175 * (1 - s);
        if (burst || skillAt > turnAt) {
            for (int i = 0; i < 3; i++) {
                sf::ConvexShape slash(4);
                float y = 368 + i * 22;
                slash.setPoint(0, {190, y + 87});
                slash.setPoint(1, {200 + 500 * s, y - 70 * s});
                slash.setPoint(2, {200 + 495 * s, y - 70 * s + 5});
                slash.setPoint(3, {320, y + 59});
                slash.setFillColor(fade(burst ? teal : theme.glow, 1 - t / .62f));
                screen.draw(slash);
            }
        }
        box(x - 172, 387, 344, 68, fade(theme.bg, .94f * a));
        box(x - 172, 387, 344, 2, fade(theme.highlight, a));
        box(x - 172, 453, 344, 2, fade(theme.highlight, a));
        text(title, x, 420, 29, fade(theme.highlight, a), true, 320, true);
        sparks(435, 420, t, burst ? teal : theme.highlight, 1.7f);
    }
}

void UI::token(const json &s, float x, float y, float size) {
    string id = str(s["id"]);
    if (over(x, y, size, size) && catalog.contains(id)) {
        hotStatus = id;
        hotOwner = s.value("owner", -1);
    }
    if (catalog.contains(id) && catalog[id].contains("icon"))
        pic(str(catalog[id]["icon"]), x, y, size, size, {}, s.value("used",false)?112:255);
    else {
        sf::CircleShape gem(size * .46f, 6);
        gem.setPosition(x, y);
        gem.setFillColor(theme.glow);
        screen.draw(gem);
        text("◆", x + size * .46f, y + size * .46f, int(size * .44f), theme.bg, true, 0, true);
    }
    if (id == "hammer" && s.contains("owner")) {
        bool mine = s["owner"] == link.state["me"];
        float w = size > 55 ? 30 : 22, right = x + size, bottom = y + size;
        C tint = mine ? teal : rose;
        box(right - w + 4, bottom - w + 5, w, w, theme.bg, tint, 1);
        rawText(mine ? "我" : "敌", right - w / 2 + 4, bottom - w / 2 + 5, int(w * .72f), tint, true, w, true);
        if (over(right - w + 4, bottom - w + 5, w, w)) {
            hotStatus = id;
            hotOwner = s["owner"];
        }
    }
}
void UI::tray(int i, float x) {
    auto &list = link.state["players"][i]["tray"];
    int count = list.size();
    if (!count) return;
    bool hot = over(x, 27, 184, 80);
    auto &colors = battleTheme(heroOf(i));
    if (hot) slant(x, 30, 175, 73, 9, opacityOf(colors.glow, 39));
    slant(x+7, 102, 165, 2, 1, hot ? colors.highlight : colors.edge);
    if (hot) hint("查看状态");
    C arrow=hot?theme.highlight:soft;
    line(x+168,60,x+175,67,2,arrow);
    line(x+175,67,x+168,74,2,arrow);
    int visible = count > 3 ? 2 : count;
    for (int k = 0; k < visible; k++) {
        float left=x+6+53*k;
        bool focus=over(left,35,50,62);
        float grow=focus && !reduced?3:0;
        token(list[k],left-grow,43-grow,45+2*grow);
        if (list[k]["count"]>1 || list[k].value("hp",false)) {
            box(left+29,74,22,21,theme.bg,theme.edge,1);
            rawText(num(list[k]["count"]),left+40,84,15,ink,true,20,true);
        }
    }
    if (count > 3)
        text("+" + to_string(count - visible), x + 119, 67, 20, theme.highlight, true, 52);
    if (hot && clicked) {
        info = 8 + i;
        scroll = 0;
    }
}
void UI::trayFull(int i) {
    auto &b = link.state["players"][i];
    auto &list = b["tray"];
    gradient(242, 70, 956, 760, mixColor(theme.panel, theme.glow, 0.13f), theme.bg);
    box(242, 70, 956, 760, C::Transparent, theme.edge, 2);
    text(heroName[heroOf(i)] + "  /  状态", 292, 133, 32, theme.highlight, true);
    text(to_string(list.size()) + " 项", 1060, 133, 21, soft);
    if (list.empty())
        text("当前没有生效的状态", 720, 420, 24, soft, false, 0, true);
    int size = list.size();
    scroll = min(scroll, max(0, size - 4));
    for (int k = scroll; k < min(size, scroll + 4); k++) {
        auto &s = list[k];
        string id = str(s["id"]);
        json def = catalog.contains(id) ? catalog[id] : json::object();
        int y = 190 + (k - scroll) * 142;
        box(283, y, 874, 124, theme.panel);
        token(s, 303, y + 21, 79);
        string title = def.value("name", id);
        if (s.contains("ready")) title += "    本回合可用于加伤 "+num(s["ready"])+" 枚";
        int owner = s.value("owner", -1);
        if (owner >= 0)
            title = string(owner == link.state["me"] ? "我方" : "对方") + "的" + title;
        rawText(title, 408, y + 28, 23, ink, true, 500);
        if (over(303, y + 12, 360, 36)) {
            hotStatus = id;
            hotOwner = owner;
        }
        if(s.contains("used"))
            rawText(s["used"]?"本回合已用":"本回合未用",1005,y+28,20,s["used"]?soft:teal,true,138);
        else if (owner >= 0)
            rawText(owner == i ? "在手" : "已飞掷", 1005, y + 28, 20, owner == i ? teal : rose, true, 138);
        else
            text(num(s["count"]) + (s["max"] > 0 ? " / " + num(s["max"]) : "") + (s.value("hp",false)?" HP":" 层"), 1005, y + 28, 20, teal,
                 true, 138);
        auto desc = def.value("description", string());
        auto u = sf::String::fromUtf8(desc.begin(), desc.end());
        for (int row = 0; row < 2 && row * 36 < int(u.getSize()); row++) {
            auto bytes = u.substring(row * 36, 36).toUtf8();
            text(string(bytes.begin(), bytes.end()), 408, y + 66 + row * 29, 18, soft, false, 712);
        }
    }
    if (size > 4) {
        if (scroll && button("上一页", 292, 765, 136, 43))
            scroll = max(0, scroll - 4);
        if (scroll + 4 < size && button("下一页", 1012, 765, 136, 43))
            scroll = min(size - 4, scroll + 4);
        text("滚轮翻阅", 720, 785, 16, soft, false, 0, true);
    }
}
void UI::guide() {
    if (!zoom) {
        text((link.state.is_null() ? "角色介绍    /    "
              : opponent           ? "对方面板    /    "
                                   : "我的面板    /    ") +
                 heroName[heroOf(link.state.is_null() ? 0 : viewing())],
             148, 62, 28, theme.highlight, true);
        for (int i = 0; i < 2; i++) {
            int x = i ? 771 : 243;
            bool hot = over(x, 104, 386, 745);
            pic(guidePath(i), x, 104, 386, 745);
            box(x, 104, 386, 745, C::Transparent, hot ? theme.highlight : theme.edge, hot ? 3 : 1);
            text(i ? "状态与骰面   ·   点击放大" : "人物与常见问题   ·   点击放大", x + 193, 872, 17,
                 hot ? theme.highlight : soft, true, 0, true);
            if (hot && clicked) {
                zoom = i + 1;
                cardScroll = 0;
            }
        }
    } else {
        auto path = guidePath(zoom != 1);
        auto size = texture(path).getSize();
        int height = min(int(size.y), int(round(size.x * 900.f / 846)));
        int top = int(round((size.y - height) * (cardScroll / 1278.f)));
        pic(path, 297, 0, 846, 900, {0, top, int(size.x), height});
        text("角色介绍", 55, 96, 26, theme.highlight, true);
        if (button("人物与常见问题", 46, 166, 209, 52, zoom == 1)) {
            zoom = 1;
            cardScroll = 0;
        }
        if (button("状态与骰面", 46, 234, 209, 52, zoom == 2)) {
            zoom = 2;
            cardScroll = 0;
        }
        if (button("两张并排", 46, 310, 209, 52))
            zoom = 0;
        text("滚轮上下阅读", 1206, 426, 18, soft);
        if (button("向上", 1206, 465, 172, 48))
            cardScroll = max(0, cardScroll - 600);
        if (button("向下", 1206, 530, 172, 48))
            cardScroll = min(1278, cardScroll + 600);
        box(1154, 0, 4, 900, theme.edge);
        box(1154, cardScroll * 900.f / 2853, 4, 496, theme.highlight);
    }
}

#include "motion.inc"
