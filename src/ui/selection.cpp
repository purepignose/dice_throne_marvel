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
                                {"洛基", "LOKI", "loki", 1468, 12, 12, 115},
                                {"野蛮人", "BARBARIAN", "barbarian", 1528, 21, 9, 119},
                                {"月精灵", "MOON ELF", "moon_elf", 1526, 6, 19, 100},
                                {"火法", "PYROMANCER", "pyromancer", 1526, 37, 20, 122},
                                {"暗影贼", "SHADOW THIEF", "shadow_thief", 1526, 46, 17, 114},
                                {"圣骑士", "PALADIN", "paladin", 1526, 7, 9, 96},
                                {"武僧", "MONK", "monk", 1526, 8, 6, 82},
                                {"忍者", "NINJA", "ninja", 1526, 58, 47, 112},
                                {"树精", "TREANT", "treant", 1526, 38, 45, 114},
                                {"枪手", "GUNSLINGER", "gunslinger", 1106, 18, 9, 110},
                                {"武士", "SAMURAI", "samurai", 1100, 52, 23, 111},
                                {"战术家", "TACTICIAN", "tactician", 1100, 29, 19, 112},
                                {"女猎手", "HUNTRESS", "huntress", 1100, 60, 2, 91},
                                {"咒缚海盗", "CURSED PIRATE", "cursed_pirate", 1100, 111, 3, 112},
                                {"发明家", "ARTIFICER", "artificer", 1100, 115, 20, 113},
                                {"炽天使", "SERAPH", "seraph", 1100, 61, 50, 113},
                                {"吸血鬼领主", "VAMPIRE LORD", "vampire_lord", 1100, 50, 19, 110},
                                {"圣诞老人", "SANTA", "santa", 1477, 70, 31, 115},
                                {"圣诞恶魔", "KRAMPUS", "krampus", 1473, 75, 19, 111}};
// Hero IDs stay global. Empty series never create a network selection.
struct HeroSeries {
    const char *name;
    int first, count;
};
constexpr HeroSeries heroSeries[] = {{"漫威版", 0, Barbarian}, {"第一季", Barbarian, seasonTwoStart - Barbarian},
                                    {"第二季", seasonTwoStart, std::min<int>(HeroCount,holidayStart) - seasonTwoStart},
                                    {"圣诞特别", holidayStart, std::max(0,HeroCount - holidayStart)}};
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
    if (key == K::Tab) {
        selectedSeries = (selectedSeries + 1) % std::size(heroSeries);
        return;
    }
    if (key == K::Escape) {
        if (fixed)
            link.move(Link::Unlock);
        else if (selectedSeries != 0)
            selectedSeries = 0;
        else
            link.close();
        return;
    }
    const auto &series = heroSeries[selectedSeries];
    if (fixed || link.pending || !series.count)
        return;
    int pos = id - series.first;
    bool listed = pos >= 0 && pos < series.count;
    if (key == K::Left || key == K::A)
        link.move(Link::Browse, series.first + ((listed ? pos : 0) + series.count - 1) % series.count);
    if (key == K::Right || key == K::D)
        link.move(Link::Browse, series.first + (listed ? (pos + 1) % series.count : 0));
    if (key == K::Enter && listed && playable(id))
        link.move(Link::Lock, id);
}

void UI::art(int id, float x, float y, float w, float h, Portrait framing, int opacity) {
    auto f = fighters[id];
    auto &tex = portraits[id];
    float s = f.width / 240.f;
    if (!tex.getSize().x) {
        string path = id == Panther ? root + "skills/introduce.png"
                                    : "assets/" + heroPath(id) + "portrait.png";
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
#ifdef __EMSCRIPTEN__
        if (id >= 0 && id < HeroCount && std::abs(w) > 2*h) {
            // A wide cut-in must centre on the eyes, not the square avatar.
            static constexpr int eyeOffset[][2] = {
                {3,-4},{0,-2},{-4,0},{5,0},{12,-9},{4,1},{6,-4},{5,-4},
                {26,6}, {-1,10}, {15,8}, {-8,0}, {-2,-2}, {0,-8}, {6,6}, {2,2},{2,-9},{3,-3},{-2,-4},{2,-8},{-1,-2},{0,5},{2,-7},{3,-1},{3,-6},{-4,-9}
            };
            const auto &offset=eyeOffset[id];
            crop.left += int(offset[0]*s);
            crop.top += int(offset[1]*s);
        }
#endif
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
    if (shown[me] == -1) {
        const int id=j["cursor"][me];
        for (int k=0;k<int(std::size(heroSeries));++k)
            if (id>=heroSeries[k].first && id<heroSeries[k].first+heroSeries[k].count)
                selectedSeries=k;
    }
    const C red(229, 29, 51), paper(255, 249, 228), black(10, 11, 19), yellow(255, 209, 55);
    const C team[] = {C(55, 222, 255), C(255, 154, 55)};
    box(0, 0, 1440, 900, black);
    halftone(0,0,341,78,49);
    halftone(1099,0,341,78,49,false,true);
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
        // Ink fades into the portrait from the outside edge, leaving the eyes clear.
        halftone(i ? 1112 : 0, 344, 328, 217, 41, false, i != 0);
        float label = i ? 1236 : 35;
        slant(label, 106, 158, 41, 13, black);
        bevel(label + 4, 102, 158, 41, 13, mixColor(accent,paper,.22f), accent);
        slant(label + (i ? -5 : 166),102,4,41,13,accent);
        text(string(i ? "2P" : "1P") + (i == me ? "    我方" : "    对方"), label + 87, 122, 22, black, true,
             0, true);
        float center = i ? 1225 : 215;
        text(fighters[id].title, center + 2, 401, 21, black, true, 355, true);
        text(fighters[id].title, center, 399, 21, accent, true, 355, true);
        text(fighters[id].name, center + 4, 460, 60, black, true, 370, true);
        text(fighters[id].name, center, 455, 60, paper, true, 370, true);
        slant(center - 95, 500, 181, 34, 10, fixed ? accent : paper);
        for (int k : {-1,1}) slant(center - 10 + k*101,500,5,34,10,accent);
        text(fixed ? "已锁定" : playable(id) ? "可出战" : "仅供预览", center, 517, 18, black, true, 0, true);
        if (fixed)
            sparks(center, 496, age, accent, 2);
    }
    slant(576, 82, 146, 479, 142, black);
    slant(571, 82, 5, 479, 142, paper);
    slant(722, 82, 5, 479, 142, paper);
    bevel(616, 82, 66, 479, 142, C(255,48,56), C(158,9,39));
    slant(606,82,4,479,142,red);
    slant(689,82,4,479,142,red);
    // 中央撞击爆花
    sf::VertexArray burst(sf::TriangleFan, 34);
    float cy = 312 + (reduced ? 0 : 4 * sin(now * 3));
    // Tapered rays behind the burst follow its centre without moving the controls.
    for (int k = 0; k < 24; ++k) {
        float a = (k + .26f) * 3.14159265f / 12;
        float dx = cos(a), dy = sin(a);
        float r = 155 + k * 37 % 70;
        C c = k%3 ? opacityOf(paper,196) : yellow;
        sf::Vertex ray[] = {{{720+dx*60-dy*6,cy+dy*60+dx*6},c},
                            {{720+dx*r,cy+dy*r},c}, {{720+dx*r,cy+dy*r},c},
                            {{720+dx*60+dy*6,cy+dy*60-dx*6},c}};
        screen.draw(ray,4,sf::Quads);
    }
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
    for (int k = 0; k < 3; ++k)
        slant(269 + k * 11, 22, 6, 34, 11, k ? red : yellow);
    text("选择英雄", 384, 38, 32, paper, true, 0, true);
    // Undo the tab skew for hit testing, including the slanted ends.
    float localX = mouse.x - 496 - (66 - mouse.y) * 15 / 54;
    int hotTab = mouse.y >= 12 && mouse.y < 66 && localX >= 0 && fmod(localX, 157.f) < 150
                     ? int(localX / 157) : -1;
    if (clicked && hotTab >= 0 && hotTab < int(std::size(heroSeries))) selectedSeries = hotTab;
    for (int i = 0; i < int(std::size(heroSeries)); ++i) {
        const float x = 496 + i * 157;
        bool hot = hotTab == i, active = selectedSeries == i;
        bevel(x, 12, 150, 54, 15, active ? C(255, 49, 59) : hot ? C(66, 63, 82) : C(39, 40, 58),
              active ? red : C(21, 23, 37));
        if (active) halftone(x + 14, 12, 98, 54, 105, true);
        if (active || hot) slant(x, 63, 150, 3, 1, hot ? yellow : paper);
        text(heroSeries[i].name, x + 82, 38, 24, active ? paper : hot ? yellow : C(205,207,225), true, 132, true);
    }
    soundControl(1252, 23);
    if (button("返回大厅", 40, 21, 135, 38)) {
        link.close();
        return;
    }
    box(0, 561, 1440, 339, black);
    box(0, 561, 1440, 4, paper);
    gradient(0, 565, 1440, 218, C(34, 37, 56), black);
    halftone(0,565,348,223,52);
    halftone(1092,565,348,223,52,false,true);
    const auto &series = heroSeries[selectedSeries];
    if (!series.count) {
        for (int side : {-1, 1}) {
            float x = 720 + side * 181;
            slant(x - 42, 723, 76, 4, 2, red);
            slant(x - 24, 734, 40, 3, 1, yellow);
        }
        text("敬请期待", 720, 729, 44, paper, true, 0, true);
        return;
    }
    int id = shown[me], request = -1;
    for (int n = 0; n < series.count; ++n) {
        int k = series.first + n;
        float x = 720 - series.count * 80 + 7 + n * 160, y = 590;
        bool hot = over(x, y, 146, 159) && !ready[me];
        bool active = k == shown[0] || k == shown[1];
        if (hot)
            y -= reduced ? 0 : 5;
        box(x + 4, y + 6, 146, 159, black);
        art(k, x, y, 146, 146, Portrait::Face, active || hot ? 255 : 209);
        C band = hot ? yellow : active ? team[shown[me] == k ? me : 1 - me] : black;
        gradient(x,y+96,146,29,opacityOf(black,0),opacityOf(black,164));
        if (active || hot)
            gradient(x, y+125, 146, 34, mixColor(band, paper, .28f), band);
        else {
            gradient(x, y+125, 146, 34, C(37,39,57), black);
            box(x, y+125, 146, 1, C(89,90,105));
        }
        text(fighters[k].name, x + 73, y + 141, 18, active || hot ? black : paper, true, 135, true);
        box(x, y, 146, 159, C::Transparent, hot ? yellow : C(92,95,113), hot ? 4 : 2);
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
                slant(tag-3, y-7,54,28,8,black);
                slant(tag-3, y-10,54,28,8,team[i]);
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
    if (!fixed && (id < series.first || id >= series.first + series.count)) {
        text("点击头像或按左右键选择英雄", 720, 815, 21, paper, true, 0, true);
        return;
    }
    string hint = fixed          ? "等待对方锁定，双方就绪后自动开局"
                  : playable(id) ? "点击头像或按左右键切换，按 Enter 锁定"
                                 : "请选择可用英雄";
    text(hint, 720, 781, 18, soft, true, 0, true);
    bool hot = over(553, 810, 334, 61);
    slant(545, 815, 334, 61, 20, paper);
    C actionInk = hot ? yellow : fixed ? team[me] : red;
    bevel(541, 810,334,61,20, mixColor(actionInk,paper,.12f),actionInk);
    halftone(562,810,166,61,103,true);
    slant(529,810,6,61,20,actionInk);
    slant(518,810,3,61,20,actionInk);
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
