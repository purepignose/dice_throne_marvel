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
    auto &j=link.state;
    int me=j["me"], a=j["active"];
    for(int i:{me,1-me}) {
        float x=i==me?887:1203;
        C tint=battleTheme(heroOf(i)).glow;
        float pulse=reduced?0:.5f+.5f*sin(now*4);
        box(x-3,270,200,92,theme.bg,i==a?mixColor(tint,ink,.32f*pulse):theme.edge,2);
        art(heroOf(i),x,273,194,86,true,i==a?255:181);
        if (over(x,273,194,86)) hint(heroName[heroOf(i)]);
    }
    float dir=a==me?1:-1;
    for(int k=-1;k<=1;k++) {
        float x=1142+dir*(k*15+(reduced?0:3*sin(now*4)));
        C color=mixColor(theme.edge,theme.highlight,.5f+.24f*k);
        line(x-5*dir,303,x+5*dir,316,4,color);
        line(x+5*dir,316,x-5*dir,329,4,color);
    }
}
