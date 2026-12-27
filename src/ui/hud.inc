// Generate a fading halftone plate once, at twice the logical resolution.
// A cropped sprite keeps the dots the same size on tiny buttons and large panels.
void UI::halftone(float x, float y, float w, float h, int alpha, bool dark, bool flip) {
    auto &tex = dots[dark];
    constexpr int width = 720, height = 456;
    if (!tex.getSize().x) {
        sf::Image plate;
        plate.create(width, height);
        C inkColor = dark ? C(4, 5, 12) : C(250, 249, 255);
        for (int v = 0; v < height; v++) {
            // Large panels need a soft edge where the dots cross the illustration.
            float fade = min(1.f, min(v, height-1-v) / 76.f);
            for (int u = 0; u < width; u++) {
                float dx = (u + 7 * (v / 12 % 2)) % 14 - 6.5f;
                float dy = v % 12 - 5.5f;
                float radius = 4.7f * (1.f - float(u) / width);
                float cover = clamp(radius + .5f - sqrt(dx*dx + dy*dy), 0.f, 1.f);
                plate.setPixel(u, v, opacityOf(inkColor, int(cover * fade * 255)));
            }
        }
        tex.loadFromImage(plate);
        tex.setSmooth(true);
    }
    int right = min(width, int(2*w)), rows = min(height, int(2*h));
    if (right <= 0 || rows <= 0) return;
    sf::Sprite sprite(tex, {width - right, (height-rows)/2, right, rows});
    sprite.setPosition(flip ? x + w : x, y);
    sprite.setScale((flip ? -w : w) / right, h / rows);
    sprite.setColor(C(255, 255, 255, alpha));
    screen.draw(sprite);
}

void UI::bevel(float x, float y, float w, float h, float skew, C top, C bottom) {
    sf::Vertex q[] = {{{x + skew,y},top}, {{x + w + skew,y},top},
                      {{x + w,y + h},bottom}, {{x,y + h},bottom}};
    screen.draw(q,4,sf::Quads);
}

// Fixed-width strokes keep the same symbols in SFML and Canvas.
void UI::line(float x,float y,float u,float v,float width,C color) {
    float dx=u-x, dy=v-y, s=width*.5f/max(.01f,sqrt(dx*dx+dy*dy));
    sf::Vertex q[]={{{x-dy*s,y+dx*s},color},{{u-dy*s,v+dx*s},color},
                    {{u+dy*s,v-dx*s},color},{{x+dy*s,y-dx*s},color}};
    screen.draw(q,4,sf::Quads);
}
void UI::glyph(Glyph kind,float x,float y,float s,C c) {
    auto stroke=[&](float a,float b,float d,float e) {
        line(x+a*s,y+b*s,x+d*s,y+e*s,max(1.6f,2*s),c);
    };
    auto rect=[&](float a,float b,float w,float h){
        box(x+a*s,y+b*s,w*s,h*s,C::Transparent,c,max(1.6f,2*s));
    };
    switch(kind) {
    case Hand:
        for(int i:{-1,1}) {
            stroke(6*i,-8,13*i,-5);stroke(13*i,-6,8*i,10);
        }
        rect(-5,-10,10,19);
        break;
    case Deck:
        rect(-10,-9,17,14);
        stroke(-7,8,10,8);stroke(10,9,10,-6);
        break;
    case Upgrade:
        for(int i:{-4,3}) {stroke(-9,i+4,0,i-3);stroke(0,i-3,9,i+4);}
        break;
    case DiscardPile:
        rect(-7,-9,14,17);stroke(-11,11,11,11);
        stroke(-4,-2,0,2);stroke(0,2,4,-2);
        break;
    case Expand:
        for(int i:{-1,1}) for(int k:{-1,1}) {
            stroke(4*i,9*k,10*i,9*k);stroke(10*i,10*k,10*i,3*k);
        }
        break;
    case Book:
        for(int i:{-1,1}) {
            stroke(0,-6,11*i,-9);stroke(11*i,-10,11*i,7);stroke(11*i,6,0,9);
        }
        stroke(0,-6,0,9);
        break;
    case Journal:
        for(int b:{-7,0,7}) { stroke(-10,b,-7,b);stroke(-4,b,10,b); }
        break;
    case Exit:
        stroke(-9,-10,-9,10);stroke(-10,-9,1,-9);stroke(-10,9,1,9);
        stroke(-4,0,11,0);stroke(5,-6,11,0);stroke(5,6,11,0);
        break;
    case Lock:
        rect(-6,-10,12,13);box(x-9*s,y-3*s,18*s,12*s,c);
        box(x-s,y,2*s,5*s,theme.highlight);
        break;
    }
}
void UI::hint(string label) {
    if (!info && !selected && !leaving) tooltip=label;
}
bool UI::iconButton(Glyph kind,string label,float x,float y,float w,float h,int count,
                    const BattleTheme *colors) {
    bool hot=over(x,y,w,h);
    const auto &t = colors ? *colors : theme;
    float cut = h * .22f;
    C glyphInk = hot ? t.highlight : count == 0 ? mixColor(soft, t.glow, .16f) : ink;
    slant(x, y, w-cut, h, cut, hot ? t.highlight : mixColor(t.edge, t.glow, .06f));
    bevel(x+1, y+1, w-cut-2, h-2, cut,
          mixColor(t.panel, t.glow, hot ? .26f : .09f), mixColor(t.bg, t.panel, .51f));
    slant(x+cut, y+1, w-2*cut, 1, 0, opacityOf(ink, hot ? 109 : 38));
    glyph(kind,x+w*.5f-(count>=0?15:0),y+h*.5f,hot?1.1f:.98f,glyphInk);
    if (count>=0) rawText(to_string(count),x+w*.5f+13,y+h*.5f,18,glyphInk,true,32,true);
    if (hot) hint(label);
    return hot && clicked;
}
// A single comic panel for the phase, the current roll and its actions.
void UI::actionPanel(bool mine) {
    const C dark = mixColor(theme.bg, C(5,7,16), .58f);
    const C accent = mine ? teal : theme.glow;
    const C edge = mixColor(theme.edge, dark, .23f);
    gradient(866,132,556,510, mixColor(theme.panel, theme.glow, .085f), dark);
    gradient(866,132,556,49, mixColor(dark,theme.edge,.24f), dark);
    // Keep detail on the far edge, with a quiet reading area for the log.
    bevel(1174,181,34,460,213,opacityOf(theme.glow,13),opacityOf(theme.glow,5));
    bevel(1216,181,5,460,198,opacityOf(theme.glow,42),opacityOf(theme.glow,5));
    halftone(1114,330,308,223,45,false,true);
    gradient(866,260,556,127,opacityOf(dark,140),opacityOf(dark,0));
    gradient(866,483,556,70,opacityOf(dark,0),opacityOf(dark,136));
    gradient(866,553,556,89, mixColor(dark,theme.panel,.55f), dark);
    box(866,553,556,1,opacityOf(edge,176));
    for (int k=0;k<3;++k) slant(878+8*k,553,4,6,2,opacityOf(theme.glow,130-34*k));
    box(866,641,556,1,edge);
    box(866,132,556 * (reduced ? 1 : easeOut((now-phaseAt)/.38f)),3,accent);
}

void UI::dieTrim(float x, bool moving) {
    // The same bevel remains in place as two moving die faces cross the reel.
    const C shade(3, 4, 12);
    gradient(x,269,92,23,opacityOf(ink,moving?22:49),opacityOf(ink,0));
    gradient(x,337,92,24,opacityOf(shade,0),opacityOf(shade,95));
    box(x,269,92,2,opacityOf(ink,96));
    box(x,271,2,87,opacityOf(ink,43));
    box(x+89,271,3,88,opacityOf(shade,87));
    box(x+1,358,90,3,opacityOf(shade,136));
    if (!moving) {
        slant(x+52,271,14,12,12,opacityOf(ink,28));
        slant(x+70,271,4,12,12,opacityOf(ink,22));
    }
}

void UI::duelStrip() {
    const auto &j = link.state;
    int me = j["me"], a = j["active"];
    // Two facing panels, like the split on the roster. The chevrons point from the turn owner.
    constexpr float x = 886, y = 270, w = 256, h = 92;
    C accent = battleTheme(heroOf(a)).highlight;
    const C paper(9, 12, 21);
    for (int i : {me, 1 - me}) {
        bool left = i == me;
        float px = left ? x : x + w;
        bool hot = !selected && !info && !leaving && over(px + (left ? 0 : 48), y, w - 48, h);
        art(heroOf(i), left ? x : x + 2*w, y, left ? w : -w, h, Portrait::Face, 255);
        if (a != i && !hot) box(px, y, w, h, opacityOf(paper, 86));
        gradient(px, y, w, 22, opacityOf(paper,104), opacityOf(paper,0));
        gradient(px, y+h-21, w, 21, opacityOf(paper,0), opacityOf(paper,123));
        C edge = hot ? ink : i == a ? accent : battleTheme(heroOf(i)).edge;
        box(px, y, w, 2, edge);
        box(px, y+h-2, w, 2, edge);
        if (hot) {
            hint("查看" + heroName[heroOf(i)] + "面板");
            if (clicked) switchPanel(!left);
        }
    }
    slant(1071, y, 108, h, 34, opacityOf(paper,155));
    bevel(1080, y, 90, h, 34, mixColor(paper,accent,.12f), paper);
    slant(1078, y, 4, h, 34, a == me ? accent : theme.edge);
    slant(1168, y, 4, h, 34, a != me ? accent : theme.edge);
    float dir = a == me ? 1 : -1;
    for (int k = -1; k <= 1; k++) {
        float cx = 1142 + dir*(k*15 + (reduced ? 0 : 3*sin(now*4)));
        C c = mixColor(paper, accent, .68f + .31f*k);
        line(cx-5*dir, 303, cx+5*dir, 316, 4, c);
        line(cx+5*dir, 316, cx-5*dir, 329, 4, c);
    }
}

void UI::slant(float x, float y, float w, float h, float skew, C c) {
    sf::Vertex q[] = {{{x + skew, y}, c}, {{x + w + skew, y}, c},
                      {{x + w, y + h}, c}, {{x, y + h}, c}};
    screen.draw(q, 4, sf::Quads);
}

// The last snapshot is sufficient to render this view, even if the peer has left.
void UI::resultScreen() {
    const auto &j = link.state;
    int me = j["me"];
    const auto &p = j["players"];
    bool draw = p[0]["hp"] == p[1]["hp"];
    int winner = p[0]["hp"] > p[1]["hp"] ? 0 : 1;
    int hero = heroOf(draw ? me : winner);
    theme = battleTheme(hero);
    const auto &t = theme;
    C accent = draw ? ink : t.highlight;
    const C dark(8, 10, 18);
    float age = now - phaseAt;
    float offset = reduced ? 0 : 56 * (1 - easeOut(age / .45f));
    box(0, 0, 1440, 900, dark);
    gradient(0, 0, 1440, 900, mixColor(dark, t.glow, .16f), dark);
    art(hero, 0, 84, 910, 742, Portrait::Result, 255);
    gradient(0, 419, 830, 407, opacityOf(dark,0), dark);
    slant(572 + offset, 84, 1000, 742, 264, dark);
    slant(557 + offset, 84, 6, 742, 264, accent);
    slant(586 + offset, 84, 16, 742, 264, t.glow);
    slant(619 + offset, 84, 4, 742, 264, mixColor(t.glow,dark,.38f));
    halftone(0, 0, 340, 80, 43);
    halftone(1100, 84, 340, 228, 39, false, true);
    // Carry the winner's setting into the final panel below the two scores.
    skyline(hero,735,595,705,231,142);
    gradient(735,595,705,152,dark,opacityOf(dark,0));
    C clear = opacityOf(dark,0);
    sf::Vertex fadeEdge[] = {{{735,595},dark}, {{735,826},dark}, {{940,826},clear}, {{940,595},clear}};
    screen.draw(fadeEdge,4,sf::Quads);
    for (int k : {-1,1}) {
        float x = 1080 + offset + k*166;
        slant(x-47,245,82,5,2,t.glow);
        slant(x-31,255,50,3,1,accent);
    }
    box(0, 80, 1440, 4, accent);
    box(0, 826, 1440, 3, t.glow);
    rawText(heroName[hero], 78, 707, 66, ink, true, 445);
    rawText(draw ? "双方平局" : string(winner == me ? "我方" : "对方") + "获胜", 82, 775, 24, accent, true);
    const char *outcome = draw ? "平局" : winner == me ? "胜利" : "落败";
    rawText(outcome, 1085 + offset, 258, 98, mixColor(dark,t.glow,.35f), true, 480, true);
    rawText(outcome, 1080 + offset, 251, 98, accent, true, 480, true);
    rawText("第 " + num(j["turn"]) + " 回合", 1080, 348, 23, soft, true, 372, true);
    for (int i : {me, 1 - me}) {
        float x = i == me ? 975 : 1185;
        rawText(heroName[heroOf(i)] + (i == me ? " · 你" : " · 对方"), x, 419, 19, ink, true, 185, true);
        rawText(num(p[i]["hp"]) + " HP", x, 468, 32, p[i]["hp"] == 0 ? rose : teal, true, 188, true);
    }
    line(1090, 409, 1070, 483, 2, t.edge);
    if (!reduced && !draw) {
        sparks(950, 255, age, accent, 2);
        sparks(1210, 255, age, t.glow, 2);
    }
    if (button("查看对局记录", 888, 626, 384, 59)) {
        info = 7;
        scroll = 0;
        pinned = -1;
    }
    if (button("返回大厅", 888, 541, 384, 65, true, 23))
        link.close();
}

float UI::handX(int index, int count) {
    int col = index % 10;
    int n = min(10, count - index + col);
    if (n >= 9) return 178 + col * 124;
    return 662.f + (col - (n - 1) * .5f) * (n == 8 ? 138 : 152);
}

// Each atlas holds four full-bleed panoramas in FighterId order. Inset the
// sample by a few pixels to prevent colour bleeding across rows when scaled.
void UI::skyline(int hero, float x, float y, float w, float h, int opacity) {
    const char *sheet = hero < 4 ? "../../ui/skylines-1.png" : "../../ui/skylines-2.png";
    // Background art is decorative and must not consume an outside click.
    int width = min(1536, int(round(w * 246 / h)));
    sf::Sprite city(texture(sheet), {1536 - width, (hero % 4) * 256 + 5, width, 246});
    city.setPosition(x,y);
    city.setScale(w / width, h / 246);
    city.setColor(C(255,255,255,opacity));
    screen.draw(city);
}

void UI::dialogPlate(float x, float y, float w, float h) {
    // All ornament stays inside the original click target.
    slant(x+8,y+10,w,h,0,C(0,1,8,138));
    box(x,y,w,h,theme.panel,theme.edge,1);
    gradient(x+1,y+1,w-2,111,mixColor(theme.panel,theme.glow,.15f),theme.panel);
    gradient(x+1,y+h-120,w-2,119,theme.panel,mixColor(theme.panel,theme.bg,.61f));
    halftone(x+w-294,y+2,292,119,48,false,true);
    slant(x,y,w,3,0,theme.glow);
    for (int k=0;k<3;++k)
        slant(x+20+12*k,y,5,26,9,k ? theme.glow : theme.highlight);
    slant(x+w-92,y+h-3,90,3,2,theme.glow);
}

// The card and its printed instructions occupy two facing pages. Only the
// original art, text and controls participate in outside-click detection.
void UI::cardStage(int hero) {
    const auto &t = battleTheme(hero);
    const C dark = mixColor(t.bg,C(5,6,13),.57f);
    slant(139,56,506,802,0,C(0,1,7,209));
    gradient(132,49,508,800,mixColor(t.edge,dark,.27f),dark);
    gradient(143,60,486,778,t.edge,mixColor(t.edge,dark,.62f));
    slant(132,49,166,4,2,t.glow);
    slant(480,845,158,4,2,t.glow);
    gradient(652,49,706,800,mixColor(t.panel,t.bg,.32f),dark);
    halftone(1054,50,304,138,34,false,true);
    slant(652,49,599,3,1,t.glow);
    slant(652,49,78,3,1,t.highlight);
    slant(956,64,146,29,7,opacityOf(t.highlight,31));
    // Fade the scene into the paper. Long option lists and forecasts can
    // extend over this area, so keep it much quieter than the hand mat.
    const C paper = mixColor(dark,t.panel,.33f);
    gradient(652,370,706,152,opacityOf(paper,0),paper);
    skyline(hero,652,522,706,220,106);
    gradient(652,522,706,125,paper,opacityOf(paper,0));
    gradient(652,647,706,95,opacityOf(dark,0),dark);
    gradient(652,742,706,107,dark,mixColor(dark,t.panel,.50f));
    slant(652,846,706,3,0,t.edge);
    for (int k=0;k<3;++k)
        slant(1300+14*k,822,7,27,9,k==2 ? t.highlight : t.glow);
}

void UI::handMat(int count) {
    // The panorama belongs to the hand owner, even while inspecting an opponent.
    const auto &own = battleTheme(heroOf());
    C dark = mixColor(own.bg, C(3,4,12), .5f);
    gradient(18, 660, 1404, 225, own.panel, dark);
    skyline(heroOf(), 18,660,1404,225, count > 6 ? 133 : 194);
    gradient(18,660,1404,225,opacityOf(dark,6),opacityOf(dark,94));
    box(18,660,1404,2,opacityOf(own.glow,182));
    box(18,883,1404,2,opacityOf(own.edge,174));
    // The count sits on a separate piece of ink, well clear of a ten-card hand.
    const C matte = opacityOf(dark,209);
    sf::Vertex plaque[] = {{{18,660},matte}, {{180,660},matte}, {{132,885},matte}, {{18,885},matte}};
    screen.draw(plaque,4,sf::Quads);
    slant(130,660,3,225,48,opacityOf(own.highlight,178));
    slant(123,660,2,225,48,opacityOf(own.glow,100));
    halftone(18,661,118,222,134);
    C accent = count > 6 ? rose : own.highlight;
    glyph(Hand,94,735,1.85f,accent);
    rawText(to_string(count) + " / 6", 94,788,24,count>6 ? rose : ink,true,118,true);
    if (over(30,675,128,140)) hint(count > 6 ? "手牌超出上限" : "亮边可打出 · 上限 6 张");
}
