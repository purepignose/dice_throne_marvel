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
    if(h==CursedPirate && link.state["players"][seat<0?viewing():seat].value("cursed",false))
        return "../../"+heroPath(h)+"art/board_cursed.png";
    return h == Panther ? "main.png" : "../../" + heroPath(h) + "art/board.png";
}
string UI::guidePath(bool back) {
    int h = link.state.is_null() ? Panther : heroOf(viewing());
    if (h == Panther)
        return back ? "skills/skills.png" : "skills/introduce.png";
    return "../../" + heroPath(h) + (back ? "art/reference.png" : "portrait.png");
}
string UI::card(int id, int seat) {
    int h = heroOf(seat);
    if(id<0)return "@doll"+to_string(-1-id);
    if (h == Panther || (id <= 18 && h<holidayStart && kits[h].commonCells.empty()))
        return bpCard(id);
    auto path = "assets/" + heroPath(h) + "art/deck.png";
    auto key = path + "#" + to_string(id);
    auto &tex = textures[key];
    if (!tex.getSize().x) {
        auto &im = sheets[h];
        if (!im.getSize().x && !im.loadFromFile(path))
            throw runtime_error(path);
        int w = im.getSize().x / 5, ht = round(w * 1.613);
        int rows = round(float(im.getSize().y) / ht);
        ht = im.getSize().y / rows;
        int cell = cardCell(h, id) - 1;
        if (!tex.loadFromImage(im, {cell % 5 * w, cell / 5 * ht, w, ht}))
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
        auto path = "assets/" + heroPath(h) + (h == Widow ? "art/dice.jpg" : "art/dice.png");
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
void UI::arrangeIllusions(bool recommend) {
    text(recommend ? "幻象   /   2   推荐位置" : "幻象   /   1   安排牌序",
         720, 155, 31, theme.highlight, true, 840, true);
    text(recommend ? "点选一张牌推荐给对方，再点一次取消。对方只能看到牌背和推荐位置。"
                   : "拖到另一张牌上交换位置，或依次点选两张牌。左侧为第 1 张。",
         720, 201, 19, ink, false, 860, true);

    auto left = [](int k) { return 306.f + 292 * k; };
    auto slot = [&](sf::Vector2f p) {
        for (int k = 0; k < 3; ++k)
            if (sf::FloatRect(left(k), 242, 244, 384).contains(p))
                return k;
        return -1;
    };
    int hot = slot(mouse);
    if (clicked && hot >= 0) {
        if (recommend)
            suggestion = suggestion == hot ? -1 : hot;
        else {
            drag = hot;
            grab = mouse;
        }
    }
    auto moved = [&](sf::Vector2f p) { return abs(p.x - grab.x) + abs(p.y - grab.y) > 10; };
    if (released && drag >= 0) {
        int target = slot(drop);
        if (target >= 0 && target != drag) {
            swap(illusionOrder[drag], illusionOrder[target]);
            swapFrom = -1;
        } else if (target == drag && !moved(drop)) {
            if (swapFrom >= 0) {
                swap(illusionOrder[swapFrom], illusionOrder[drag]);
                swapFrom = -1;
            } else
                swapFrom = drag;
        }
        drag = -1;
    }
    auto card = [&](int k, float x, float y, bool lit) {
        int face = illusionOrder[k];
        if (lit) {
            float pulse = reduced ? 1.f : .82f + .18f * sin(now * 5);
            for (int d = 15; d > 0; d -= 3)
                box(x - d, y - d, 244 + 2*d, 384 + 2*d, C::Transparent,
                    opacityOf(theme.highlight, int((17 - d) * 10 * pulse)), 3);
        }
        pic("../../marvel/loki/art/illusions.png", x, y, 244, 384,
            {face % 2 * 707, face / 2 * 1110, 707, 1110});
        box(x, y, 244, 384, C::Transparent, lit ? theme.highlight : k == hot ? ink : theme.edge, lit ? 4 : 2);
    };
    bool dragging = drag >= 0 && moved(mouse);
    const string names[] = {"防止一半", "不减伤 · 诡计多端", "防止全部"};
    for (int k = 0; k < 3; ++k) {
        float x = left(k);
        bool lit = recommend ? suggestion == k : dragging ? hot == k : swapFrom == k;
        if (dragging && k == drag)
            box(x, 242, 244, 384, theme.bg, theme.edge, 2);
        else
            card(k, x, 242, lit);
        string tag = lit ? (recommend ? "已推荐" : dragging ? "松开交换" : "待交换") : to_string(k + 1);
        if (lit)
            box(x, 642, 244, 38, theme.highlight);
        text(tag + "   /   " + names[illusionOrder[k]], x + 122, 661, 18,
             lit ? theme.bg : ink, true, 228, true);
    }
    if (dragging) {
        card(drag, clamp(left(drag) + mouse.x - grab.x, 248.f, 948.f),
             clamp(242.f + mouse.y - grab.y, 170.f, 380.f), true);
    } else if (button(!recommend ? "确认顺序，下一步" :
                      suggestion < 0 ? "不推荐并确认" : "确认推荐第 " + to_string(suggestion + 1) + " 张",
                      536, 702, 368, 58, true, 22)) {
        // Game::illusion enumerates the six orders lexicographically.
        int order[] = {0, 1, 2};
        int index = 0;
        while (!equal(order, order + 3, illusionOrder) && next_permutation(order, order + 3))
            ++index;
        action = recommend ? suggestion + 1 : index;
        info = 0;
    }
}

// Keep the defence/illusion artwork and card browser at full height. A short
// decision needs only its options, one description and a resource preview.
int UI::choiceShift(int count) const {
    const auto &j = link.state;
    const string q = str(j["question"]);
    if (q == "选择防御能力" || q.find("幻象 · ") == 0 || q.find("选择幻象") == 0 ||
        j["illusion"] != -1 || j["effectRolling"] || hasSealPanel() || count > 12)
        return 0;
    return 27 * (6 - (count + 1) / 2);
}

#include "dice_choices.inc"
#include "card_choices.inc"

string UI::dieEditSource(const json &move) {
    const auto &meta = move[4];
    return meta.contains("skill") ? str(meta["skill"]) : str(meta["status"]);
}

string UI::choiceLabel(int id) const {
    auto &m = link.state["moves"][id];
    if (m[0] == -6 && m.size() > 4 && m[4].contains("targetFace")) {
        string source = dieEditSource(m);
        if (source == "slot0") return "教会税 · 1 CP 重投一颗";
        if (source == "slot7") return "双重麻烦 II · 防御骰任选";
        if (source == "prob") return "操控概率 · 偶数 ±1";
        return tokens.at(source).name + " · 选择骰子";
    }
    return str(m[1]);
}

void UI::choiceSelected(int id) {
    const auto &m = link.state["moves"][id];
    if (m[0] == -6 && m.size() > 4 && m[4].contains("targetFace")) {
        diceSource = dieEditSource(m);
        chosenDie = preview = -1;
    } else {
        action = id;
        info = page = 0;
    }
}

void UI::decisions() {
    auto &j = link.state;
    auto &moves = j["moves"];
    vector<int> ids;
    map<string, vector<int>> edits;
    for (int i = 0; i < int(moves.size()); ++i) {
        auto &m = moves[i];
        if (m[0] != -6 && m[0] != -7) continue;
        if (m[0] == -6 && m.size() > 4 && m[4].contains("targetFace")) {
            auto &group = edits[dieEditSource(m)];
            group.push_back(i);
            if (group.size() > 1) continue;
        }
        ids.push_back(i);
    }
    if (ids.empty()) { info = page = 0; return; }
    if (j.contains("reveal") && j["reveal"].contains("shown")) {
        revealPanel(j["reveal"], ids.front());
        return;
    }
    if (!j["effectDice"].empty() && all_of(ids.begin(), ids.end(), [&](int i) {
            return moves[i][0] == -7 && moves[i].size() > 4 && moves[i][4].contains("diceMask");
        })) {
        pickEffectDice(ids);
        return;
    }
    if (ids.size() == 1 && !edits.empty()) diceSource = edits.begin()->first;
    if (ids.size() == 2 && edits.count("prob") && edits.count("slot7") && diceSource.empty())
        diceSource = "prob";
    if (edits.count(diceSource)) {
        pickStatusDice(edits);
        return;
    }
    auto cards = cardMenu(ids);
    if (!cards.tiles.empty()) {
        pickCard(cards);
        return;
    }
    page = min(page, (int(ids.size()) - 1) / 12);
    const int shift = choiceShift(int(ids.size()));
    const int top = 107 + shift, height = 682 - 2 * shift;
    dialogPlate(224, top, 992, height);
    const string question = str(j["question"]);
    if (hasSealPanel()) {
        sealChoices(ids);
        return;
    }
    if (question.find("幻象 · 从左") == 0 || question.find("幻象 · 是否推荐") == 0) {
        arrangeIllusions(question.find("是否推荐") != string::npos);
        return;
    }
    text(question.empty() ? "英雄行动" : question, 720, 174 + shift, 30, theme.highlight, true, 890, true);
    if (j["effectRolling"] && j["spin"] == 0) {
        auto &v = j["dice"];
        int left = 720 - 42 * int(v.size());
        for (int k = 0; k < int(v.size()); ++k)
            pic(die(v[k], k), left + 84 * k, 600, 76, 76);
    }
    if (str(j["question"]).find("选择幻象") == 0 || j["illusion"] != -1) {
        for (int k = 0; k < 3; k++) {
            int face = j["position"] == k ? j["illusion"].get<int>() : 3;
            float x = 296 + k * 293;
            flipIllusion(face,x,227,255,400);
            if (j["illusion"] == -1) {
                bool hot = over(x, 227, 255, 400);
                bool hinted = question.find("推荐第 " + to_string(k + 1) + " 张") != string::npos;
                box(x, 227, 255, 400, C::Transparent, hinted || hot ? theme.highlight : theme.edge, hinted ? 5 : 2);
                if (hinted) {
                    box(x + 58, 209, 139, 36, theme.highlight);
                    text("对方推荐", x + 127, 227, 19, theme.bg, true, 130, true);
                }
                if (button(str(moves[k][1]), x, 655, 255, 56, hot) || (hot && clicked)) {
                    action = k;
                    info = 0;
                }
            }
        }
        if (j["illusion"] == -1 && moves.size() == 4 && button("随机翻一张", 577, 722, 286, 46))
            action = 3;
        if (j["illusion"] != -1 && button("确定", 577, 660, 286, 56, true)) {
            action = 0;
            info = 0;
        }
        return;
    }
    int peek = -1;
    for (int k = page * 12; k < min(int(ids.size()), page * 12 + 12); ++k) {
        int id = ids[k];
        float x = 268 + (k % 2) * 466, y = 232 + shift + (k % 12) / 2 * 74;
        float width = (k % 2 == 0 && k + 1 == int(ids.size())) ? 906.f : 440.f;
        if (over(x, y, width, 60)) peek = id;
        string label = choiceLabel(id);
        for (int seat : {0, 1}) {
            string prefix = str(j["players"][seat]["name"]) + " · ";
            if (label.find(prefix) == 0)
                label = string(seat == j["me"] ? "我方 · " : "对方 · ") + label.substr(prefix.size());
        }
        if (button(label, x, y, width, 60, ids.size() == 1, 20)) {
            choiceSelected(id);
        }
    }
    if (question=="选择防御能力" && !ids.empty() && !clicked) {
        defensePreview(moves[peek>=0?peek:ids.front()]);
    } else if (!clicked) {
        auto &m=moves[peek >= 0 ? peek : ids[page * 12]];
        if (peek >= 0) choicePreview(m);
        int rows=(min(12,int(ids.size())-page*12)+1)/2;
        if (m.size()<5 || !m[4].contains("skill"))
            choiceHelp(m,236+shift+rows*74,j["effectRolling"]?580:666-shift);
        impactPreview(m,385,706-shift,670);
    }
    if (page && button("上一页", 270, 700, 160, 54))
        --page;
    if ((page + 1) * 12 < int(ids.size()) && button("下一页", 1010, 700, 160, 54))
        ++page;
}
