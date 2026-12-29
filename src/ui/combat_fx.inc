// Only local time drives these flourishes. Damage and mitigation come from
// the resolved hit, not from the attack preview or the English/Chinese log.
void UI::dangerEdges() {
    int me=link.state["me"], hp=link.state["players"][me]["hp"];
    if(hp<=0 || hp>10)return;
    float danger=(11-hp)/10.f;
    float t=fmod(now,1.6f);
    float pulse=exp(-6*t)+(t>.25f?.52f*exp(-6*(t-.25f)):0);
    C c=fade(C(239,25,60),(.16f+danger*.22f)+.24f*pulse);
    C clear=fade(c,0);
    float width=30+danger*21+12*pulse;
    gradient(0,0,1440,width,c,clear);
    gradient(0,900-width,1440,width,clear,c);
    for(float edge:{0.f,1440.f}){
        float inner=edge==0?width:edge-width;
        sf::Vertex side[]={{{edge,0},c},{{edge,900},c},{{inner,900},clear},{{inner,0},clear}};
        screen.draw(side,4,sf::Quads);
    }
    // A small pulse on the local health gauge, never on the opponent's.
    box(18,115,246,2,fade(rose,.38f+pulse*.55f));
}

void UI::hitFx(int seat,float x,float t) {
    const auto &f=feedback[seat];
    if(t<0 || t>=1.05f)return;
    bool heal=f.hp>0;
    bool heavy=!heal && max(-f.hp,f.damage)>=10;
    const C palette[]={C(255,100,111),C(255,149,52),C(149,215,255),C(204,132,255),C(255,221,86)};
    C c=heal?teal:f.kind>=0 && f.kind<5?palette[f.kind]:rose;
    float a=1-unit((t-.65f)/.40f),power=heavy?1.42f:1.f;
    float u=unit(t/.54f), r=easeOut(u), strength=(1-u)*(1-u);
    float cx=x+138, cy=83;
    box(x,18,690,99,fade(c,(heavy?.54f:.32f)*strength));
    sparks(cx,cy,t,c,power*.85f);
    if(heal){
        for(int i=0;i<5;++i){
            float px=cx-96+42*i,py=115+12*sin(83.f*i)-76*r;
            box(px-8,py-2,16,4,fade(c,1-u));
            box(px-2,py-8,4,16,fade(c,1-u));
        }
    }else if(u<1){
        if(f.kind==int(Kind::Pure)){
            for(int i=0;i<3;++i){
                float d=17+62*r+i*16;
                for(float side:{-1.f,1.f}){
                    line(cx,cy-d,cx+side*d,cy,3,fade(c,1-u));
                    line(cx,cy+d,cx+side*d,cy,3,fade(c,1-u));
                }
            }
            line(cx,0,cx,202,19*strength,fade(ink,1-u));
        }else if(f.kind==int(Kind::Undefendable)){
            for(int i=-1;i<=1;++i){
                float px=cx+i*36;
                line(px+52,8,px+52-r*131,8+r*163,16*strength,fade(c,1-u));
                line(px+52,8,px+52-r*131,8+r*163,5*strength,fade(ink,1-u));
            }
        }else if(f.kind==int(Kind::Collateral)){
            for(int k=-1;k<=1;++k)
                shock(cx+64*k,cy,t-.08f*(k+1),63,c);
        }else if(f.kind==int(Kind::Ultimate)){
            shock(cx,cy,t,185,c);
            shock(cx,cy,t-.1f,130,ink);
            for(int i=0;i<14;i++){
                float b=i*.4488f;
                line(cx+36*cos(b),cy+36*sin(b),cx+184*r*cos(b),cy+184*r*sin(b),5*strength,fade(c,1-u));
            }
        }else{
            shock(cx,cy,t,80*power,c);
            for(int i=0;i<9;++i){
                float b=i*.698f,d=power*(75+i%3*21);
                line(cx+34*r*cos(b),cy+34*r*sin(b),cx+d*r*cos(b),cy+d*r*sin(b),
                     7*strength,fade(c,1-u));
            }
        }
        if(heavy){
            // Large hits get a short comic burst, without shaking the controls.
            for(int i=0;i<17;++i){
                float b=i*.3696f,reach=122+((i*43)%79);
                float tx=cx+reach*r*cos(b),ty=cy+reach*.65f*r*sin(b);
                line(tx,ty,tx+52*strength*cos(b),ty+32*strength*sin(b),4,fade(c,1-u));
            }
            sparks(cx+64,cy,t-.085f,ink,1.25f);
        }
    }
    // Keep damage, mitigation and CP in separate lanes along the HUD seam.
    float pop=sin(3.14159f*unit(t/.28f)), y=114-10*easeOut(t/.9f);
    float width=heavy?228.f:193.f;
    float left=x+12+(heavy?6*sin(t*85)*strength:0);
    const string label=heal?"治疗":f.source.empty()?"生命减少":f.source;
    slant(left,y-22,width,44,11,fade(C(8,8,19),a*.94f));
    slant(left,y-22,6,44,11,fade(c,a));
    rawText(label,left+23,y,18,fade(ink,a),true,92);
    string amount=(heal?"+":"")+to_string(f.hp);
    int size=(heavy?43:31)+int(12*pop);
    rawText(amount,left+width-35,y+2,size,fade(C(8,8,19),a),true,96,true);
    rawText(amount,left+width-38,y-1,size,fade(c,a),true,96,true);
}

// A short eye-level cut-in opens the existing hero-specific finishers.
// The right side remains clear for network responses and dice controls.
void UI::ultimatePortrait(float age,C tint){
    float in=easeOut(age/.21f), out=unit((age-.71f)/.23f);
    float opacity=in*(1-out), kick=1-in;
    float x=48-35*kick+24*out,y=208-15*kick;
    float w=766+32*kick-44*out,h=282+22*kick;
    C dark(5,7,15);
    box(18,128,834,509,fade(dark,.94f*opacity));
    art(castHero,x,y,w,h,Portrait::Face,int(255*opacity));
    gradient(x,y+h-86,w,86,fade(dark,0),fade(dark,opacity));
    for(int side:{-1,1}){
        float edge=side<0?y:y+h;
        slant(x-5,edge-3,w,5,6,fade(tint,opacity));
        slant(x+22,edge+side*10,w-50,2,3,fade(ink,.9f*opacity));
        // Perspective lines stop short of the eyes.
        for(int i=0;i<14;++i){
            float px=435+side*397,py=197+i*23;
            float reach=38+fmod(109.f*i+225*age,139.f);
            line(px,py,px-side*reach,py+(349-py)*reach/430,1+i%3,
                 fade(i%4?tint:ink,opacity*(.28f+.045f*(i%8))));
        }
    }
    slant(65-30*kick,164,159,43,13,fade(tint,opacity));
    rawText("终极技能",150-30*kick,185,22,fade(dark,opacity),true,144,true);
    float title=432+124*kick-48*out;
    rawText(castName,title+3,536,47,fade(tint,opacity*.81f),true,704,true);
    rawText(castName,title,532,47,fade(ink,opacity),true,704,true);
    sparks(156,506,age-.12f,tint);
    sparks(693,506,age-.12f,tint);
}
