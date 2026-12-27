#include "ui.h"

namespace {
struct Fighter {
    const char *name, *title, *folder;
    int width, x, y, side; // 以 240 像素宽的原卡标注脸部取景框
};
constexpr Fighter fighters[] = {{"雷神", "THOR", "thor", 1468, 55, 36, 120},
                                {"黑寡妇", "BLACK WIDOW", "black_widow", 1481, 55, 47, 115},
                                {"奇异博士", "DOCTOR STRANGE", "doctor_strange", 1481, 10, 16, 110},
                                {"蜘蛛侠", "MILES MORALES", "miles_morales", 1476, 74, 13, 116},
                                {"黑豹", "BLACK PANTHER", "black_panther", 1481, 84, 9, 104},
                                {"绯红女巫", "SCARLET WITCH", "scarlet_witch", 1476, 17, 16, 114},
                                {"惊奇队长", "CAPTAIN MARVEL", "captain_marvel", 1481, 47, 14, 120},
                                {"洛基", "LOKI", "loki", 1468, 12, 12, 115}};
static_assert(std::size(fighters) == Link::rosterSize);
static_assert(std::string_view(fighters[Link::panther].folder) == "black_panther");
} // namespace

void UI::selectionKey(sf::Keyboard::Key key) {
    using K = sf::Keyboard;
    int me = link.state["me"], id = link.state["cursor"][me];
    bool fixed = link.state["locked"][me];
    if (key == K::M)
        audio.change(0);
    if (key == K::F8)
        reduced = !reduced;
    if (key == K::Escape) {
        if (fixed)
            link.move(Link::Unlock);
        else
            link.close();
    }
    if (fixed || link.pending)
        return;
    if (key == K::Left || key == K::A)
        link.move(Link::Browse, (id + Link::rosterSize - 1) % Link::rosterSize);
    if (key == K::Right || key == K::D)
        link.move(Link::Browse, (id + 1) % Link::rosterSize);
    if (key == K::Enter && playable(id))
        link.move(Link::Lock, id);
}

void UI::art(int id, float x, float y, float w, float h, Portrait framing, int opacity) {
    auto f = fighters[id];
    auto &tex = portraits[id];
    float s = f.width / 240.f;
    if (!tex.getSize().x) {
        string path = id == Panther ? root + "skills/introduce.png"
                                    : "assets/marvel/" + string(f.folder) + "/portrait.png";
        if (!tex.loadFromFile(path, {0, 0, f.width, int(207 * s)}))
            throw runtime_error("Missing portrait: " + path);
        tex.setSmooth(true);
        tex.generateMipmap();
    }
    sf::IntRect crop(9 * s, 12 * s, 222 * s, 181 * s);
    if (framing == Portrait::Face) {
        crop = sf::IntRect(f.x * s, f.y * s, f.side * s, f.side * s);
        int height = int(crop.width * h / std::abs(w));
        crop.top += (crop.height - height) / 2;
        crop.height = height;
    } else if (framing == Portrait::Result) {
        // Keep the face in the open part of the panel, clear of the score and the name.
        float width = 185, height = width * h / w;
        float left = std::clamp(f.x + .5f * f.side - .37f * width, 9.f, 231.f - width);
        float top = std::clamp(f.y + .5f * f.side - .37f * height, 12.f, 193.f - height);
        crop = sf::IntRect(left * s, top * s, width * s, height * s);
    }
    sf::Sprite sprite(tex, crop);
    sprite.setScale(w / crop.width, h / crop.height);
    sprite.setPosition(x, y);
    sprite.setColor(C(255, 255, 255, opacity));
    screen.draw(sprite);
}

void UI::selection() {
    const auto &j = link.state;
    int me = j["me"];
    const C red(229, 29, 51), paper(255, 249, 228), black(10, 11, 19), yellow(255, 209, 55);
    const C team[] = {C(55, 222, 255), C(255, 154, 55)};
    box(0, 0, 1440, 900, black);
    auto stripe = [&](float x, float y, float w, float h, float skew, C color) {
        sf::Vertex v[] = {
            {{x + skew, y}, color}, {{x + w + skew, y}, color}, {{x + w, y + h}, color}, {{x, y + h}, color}};
        screen.draw(v, 4, sf::Quads);
    };
    // 漫画分镜，上方对峙，下方保留完整的头像与姓名。
    for (int i = 0; i < 2; i++) {
        int id = j["cursor"][i];
        bool fixed = j["locked"][i];
        if (shown[i] != id || ready[i] != fixed) {
            if (shown[i] != -1)
                audio.play(fixed ? GameAudio::Stop : GameAudio::Card);
            pickedAt[i] = shown[i] == -1 ? now - 1 : now;
            shown[i] = id;
            ready[i] = fixed;
        }
        float age = now - pickedAt[i], shift = reduced ? 0 : 48 * (1 - easeOut(age / .27f));
        float x = i * 720;
        C accent = team[i];
        art(id, i ? 1440 + shift : -shift, 82, i ? -720 - shift : 720 + shift, 587 + shift * .81f, Portrait::Full,
            255);
        gradient(x, 285, 720, 157, C(9, 9, 16, 0), C(9, 9, 16, 210));
        gradient(x, 442, 720, 119, C(9, 9, 16, 210), black);
        float label = i ? 1236 : 35;
        stripe(label, 106, 158, 41, 13, black);
        stripe(label + 4, 102, 158, 41, 13, accent);
        text(string(i ? "2P" : "1P") + (i == me ? "    我方" : "    对方"), label + 87, 122, 22, black, true,
             0, true);
        float center = i ? 1225 : 215;
        text(fighters[id].title, center, 399, 21, accent, true, 355, true);
        text(fighters[id].name, center, 455, 60, paper, true, 370, true);
        stripe(center - 95, 500, 181, 34, 10, fixed ? accent : paper);
        text(fixed ? "已锁定" : playable(id) ? "可出战" : "仅供预览", center, 517, 18, black, true, 0, true);
        if (fixed)
            sparks(center, 496, age, accent, 2);
    }
    stripe(576, 82, 146, 479, 142, black);
    stripe(571, 82, 5, 479, 142, paper);
    stripe(722, 82, 5, 479, 142, paper);
    stripe(616, 82, 66, 479, 142, red);
    // 中央撞击爆花
    sf::VertexArray burst(sf::TriangleFan, 34);
    float cy = 312 + (reduced ? 0 : 4 * sin(now * 3));
    burst[0] = {{720, cy}, yellow};
    for (int k = 0; k <= 32; k++) {
        float angle = k * 3.14159265f / 16, radius = k % 2 ? 83.f : k % 4 ? 114.f : 146.f;
        burst[k + 1] = {{720 + radius * cos(angle), cy + radius * sin(angle)},
                        k % 2 ? yellow : C(255, 122, 26)};
    }
    screen.draw(burst);
    sf::Text vs("VS", bold, 110);
    vs.setStyle(sf::Text::Italic);
    auto b = vs.getLocalBounds();
    vs.setOrigin(b.left + b.width / 2, b.top + b.height / 2);
    vs.setPosition(720, cy);
    vs.setRotation(-10);
    vs.setOutlineThickness(9);
    vs.setOutlineColor(black);
    vs.setFillColor(paper);
    screen.draw(vs);
    box(0, 78, 1440, 4, paper);
    stripe(504, 0, 167, 78, 24, red);
    for (int k = 0; k < 3; k++)
        stripe(463 + 14 * k, 0, 7, 78, 24, red);
    text("漫威", 600, 38, 38, paper, true, 0, true);
    text("选择英雄", 791, 38, 35, paper, true, 0, true);
    soundControl(1252, 23);
    if (button("返回大厅", 40, 21, 135, 38)) {
        link.close();
        return;
    }
    box(0, 561, 1440, 339, black);
    box(0, 561, 1440, 4, paper);
    gradient(0, 565, 1440, 218, C(48, 50, 68), black);
    int id = shown[me], request = -1;
    for (int k = 0; k < Link::rosterSize; k++) {
        float x = 87 + k * 160, y = 590;
        bool hot = over(x, y, 146, 159) && !ready[me];
        bool active = k == shown[0] || k == shown[1];
        if (hot)
            y -= reduced ? 0 : 5;
        box(x + 4, y + 6, 146, 159, black);
        art(k, x, y, 146, 146, Portrait::Face, active || hot ? 255 : 209);
        box(x, y + 125, 146, 34, playable(k) ? yellow : black);
        text(fighters[k].name, x + 73, y + 141, 18, playable(k) ? black : paper, true, 135, true);
        box(x, y, 146, 159, C::Transparent, hot ? yellow : C(148, 144, 153), hot ? 4 : 2);
        for (int i = 0; i < 2; i++)
            if (k == shown[i]) {
                bool both = shown[0] == shown[1];
                float left = x + (i && both ? 73 : 0), width = both ? 73 : 146;
                box(left, y, width, 5, team[i]);
                box(left, y + 154, width, 5, team[i]);
                box(i ? x + 141 : x, y, 5, 159, team[i]);
                if (!both)
                    box(i ? x : x + 141, y, 5, 159, team[i]);
                float tag = x + (i ? 92 : 0);
                box(tag, y - 10, 54, 28, team[i]);
                text(i ? "2P" : "1P", tag + 27, y + 4, 18, black, true, 0, true);
            }
        if (hot && clicked && id != k)
            request = k;
    }
    if (request >= 0) {
        link.move(Link::Browse, request);
        return;
    }
    bool fixed = ready[me];
    string hint = fixed          ? "等待对方锁定，双方就绪后自动开局"
                  : playable(id) ? "点击头像或按左右键切换，按 Enter 锁定"
                                 : "请选择可用英雄";
    text(hint, 720, 781, 18, soft, true, 0, true);
    bool hot = over(553, 810, 334, 61);
    stripe(545, 815, 334, 61, 20, paper);
    stripe(541, 810, 334, 61, 20, hot ? yellow : fixed ? team[me] : red);
    text(fixed          ? "取消锁定   Esc"
         : playable(id) ? string("锁定") + fighters[id].name
                        : "返回黑豹",
         720, 839, 25, hot || fixed ? black : paper, true, 0, true);
    if (hot && clicked) {
        if (fixed)
            link.move(Link::Unlock);
        else if (playable(id))
            link.move(Link::Lock, id);
        else
            link.move(Link::Browse, Link::panther);
    }
}
