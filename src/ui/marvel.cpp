#include "ui.h"
using namespace std;
int UI::heroOf(int seat) const {
    auto &j = link.state;
    if (!j.contains("heroes"))
        return Panther;
    return j["heroes"][seat < 0 ? j["me"].get<int>() : seat];
}
string UI::board(int seat) {
    int h = heroOf(seat < 0 ? viewing() : seat);
    return h == Panther ? "main.png" : "../../marvel/" + folder[h] + "/art/board.png";
}
string UI::guidePath(bool back) {
    int h = link.state.is_null() ? Panther : heroOf(viewing());
    if (h == Panther)
        return back ? "skills/skills.png" : "skills/introduce.png";
    return "../../marvel/" + folder[h] + (back ? "/art/reference.png" : "/portrait.png");
}
string UI::card(int id, int seat) {
    int h = heroOf(seat);
    if (h == Panther || id <= 18)
        return bpCard(id);
    auto path = "assets/marvel/" + folder[h] + "/art/deck.png";
    auto key = path + "#" + to_string(id);
    auto &tex = textures[key];
    if (!tex.getSize().x) {
        auto &im = sheets[h];
        if (!im.getSize().x && !im.loadFromFile(path))
            throw runtime_error(path);
        int w = im.getSize().x / 5, ht = round(w * 1.613);
        int rows = round(float(im.getSize().y) / ht);
        ht = im.getSize().y / rows;
        if (!tex.loadFromImage(im, {(id - 1) % 5 * w, (id - 1) / 5 * ht, w, ht}))
            throw runtime_error(key);
        tex.setSmooth(true);
        tex.generateMipmap();
    }
    return key;
}
string UI::die(int n, int index) {
    auto &j = link.state;
    int h = heroOf(index == -2 ? j["effectRoller"] : j["roller"]);
    if (j.contains("foreign") && j["foreign"] == index)
        h = Witch;
    if (h == Panther)
        return "dice/" + to_string(n) + ".png";
    auto key = folder[h] + "#die" + to_string(n);
    auto &tex = textures[key];
    if (!tex.getSize().x) {
        sf::Image sheet, im;
        auto path = "assets/marvel/" + folder[h] + (h == Widow ? "/art/dice.jpg" : "/art/dice.png");
        if (!sheet.loadFromFile(path))
            throw runtime_error(path);
        int size = sheet.getSize().x / 3;
        int cell[] = {0, 6, 3, 7, 4, 5, 8};
        im.create(341, 341);
        for (int y = 0; y < 341; y++)
            for (int x = 0; x < 341; x++) {
                int sx = (n == 1 || n == 6 ? 340 - x : x) * size / 341,
                    sy = (n == 1 || n == 6 ? 340 - y : y) * size / 341;
                im.setPixel(x, y, sheet.getPixel(cell[n] % 3 * size + sx, cell[n] / 3 * size + sy));
            }
        tex.loadFromImage(im);
        tex.setSmooth(true);
        tex.generateMipmap();
    }
    return key;
}
void UI::decisions() {
    auto &j = link.state;
    auto &moves = j["moves"];
    vector<int> ids;
    for (int i = 0; i < int(moves.size()); ++i)
        if (moves[i][0] == -6 || moves[i][0] == -7)
            ids.push_back(i);
    box(224, 107, 992, 682, theme.panel, theme.glow, 2);
    text(j["question"] == "" ? "英雄行动" : str(j["question"]), 720, 174, 30, theme.highlight, true, 890, true);
    if (j["effectRolling"] && j["spin"] == 0) {
        auto &v = j["dice"];
        int left = 720 - 42 * int(v.size());
        for (int k = 0; k < int(v.size()); ++k)
            pic(die(v[k], k), left + 84 * k, 600, 76, 76);
    }
    if (str(j["question"]).find("幻象 · 从左") == 0) {
        for (int f = 0; f < 3; f++)
            pic("../../marvel/loki/art/illusions.png", 411 + f * 230, 211, 157, 245,
                {f % 2 * 707, f / 2 * 1110, 707, 1110});
        for (int k = 0; k < 6; k++)
            if (button(str(moves[k][1]), 268 + (k % 2) * 466, 482 + (k / 2) * 79, 442, 62, false, 19)) {
                action = k;
                info = 0;
            }
        return;
    }
    if (str(j["question"]).find("选择幻象") == 0 || j["illusion"] != -1) {
        for (int k = 0; k < 3; k++) {
            int face = j["position"] == k ? j["illusion"].get<int>() : 3;
            float x = 296 + k * 293;
            pic("../../marvel/loki/art/illusions.png", x, 227, 255, 400,
                {face % 2 * 707, face / 2 * 1110, 707, 1110});
            if (j["illusion"] == -1) {
                bool hot = over(x, 227, 255, 400);
                box(x, 227, 255, 400, C::Transparent, hot ? theme.highlight : theme.edge, 3);
                if (button(str(moves[k][1]), x, 655, 255, 56, hot) || (hot && clicked)) {
                    action = k;
                    info = 0;
                }
            }
        }
        if (j["illusion"] == -1 && moves.size() == 4 && button("随机翻一张", 577, 722, 286, 46))
            action = 3;
        if (j["illusion"] != -1 && button("继续结算", 577, 660, 286, 56, true)) {
            action = 0;
            info = 0;
        }
        return;
    }
    for (int k = page * 12; k < min(int(ids.size()), page * 12 + 12); ++k) {
        int id = ids[k];
        if (button(str(moves[id][1]), 268 + (k % 2) * 466, 232 + (k % 12) / 2 * 74, 440, 60, false, 20)) {
            action = id;
            info = page = 0;
        }
    }
    if (page && button("上一页", 270, 700, 160, 54))
        --page;
    if ((page + 1) * 12 < int(ids.size()) && button("下一页", 1010, 700, 160, 54))
        ++page;
}
