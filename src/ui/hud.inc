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
bool UI::iconButton(Glyph kind,string label,float x,float y,float w,float h,int count) {
    bool hot=over(x,y,w,h);
    box(x,y,w,h,mixColor(theme.panel,theme.glow,hot?.3f:.06f),hot?theme.highlight:theme.edge);
    glyph(kind,x+w*.5f-(count>=0?15:0),y+h*.5f,hot?1.08f:.97f,hot?theme.highlight:ink);
    if (count>=0) rawText(to_string(count),x+w*.5f+13,y+h*.5f,18,ink,true,32,true);
    if (hot) hint(label);
    return hot && clicked;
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
        C edge = hot ? ink : i == a ? accent : theme.edge;
        box(px, y, w, 2, edge);
        box(px, y+h-2, w, 2, edge);
        if (hot) {
            hint("查看" + heroName[heroOf(i)] + "面板");
            if (clicked) switchPanel(!left);
        }
    }
    slant(1080, y, 90, h, 34, paper);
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
    box(0, 80, 1440, 4, accent);
    box(0, 826, 1440, 3, t.glow);
    rawText(heroName[hero], 78, 707, 66, ink, true, 445);
    rawText(draw ? "双方平局" : string(winner == me ? "我方" : "对方") + "获胜", 82, 775, 24, accent, true);
    rawText(draw ? "平局" : winner == me ? "胜利" : "落败", 1080 + offset, 251, 98, accent, true, 480, true);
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

void UI::handMat(int count) {
    C dark = mixColor(theme.bg, theme.panel, .30f);
    gradient(18, 660, 1404, 225, mixColor(theme.panel, theme.glow, .07f), dark);
    box(18, 660, 1404, 2, theme.edge);
    // Keep the hand count separate from the cards.
    slant(18, 661, 113, 224, 58, opacityOf(theme.glow, 25));
    slant(135, 661, 3, 224, 58, opacityOf(theme.glow, 100));
    slant(18, 661, 28, 224, 58, opacityOf(theme.glow, 17));
    box(18, 661, 39, 224, mixColor(theme.panel, theme.glow, .09f));
    C accent = count > 6 ? rose : theme.highlight;
    glyph(Hand,94,735,1.85f,accent);
    rawText(to_string(count) + " / 6", 94,788,23,count>6 ? rose : ink,true,118,true);
    if (over(30,675,128,140)) hint(count > 6 ? "手牌超出上限" : "亮边可打出 · 上限 6 张");
}
