// Only the final snapshot carries the turn samples. The chart stays usable offline.
void UI::healthChart(float age) {
    const auto &j = link.state;
    const int me = j["me"];
    const auto &players = j["players"];
    constexpr float x = 827, y = 383, w = 509, h = 159;
    const C colors[] = {C(93,234,227), C(255,173,86)};
    const json *samples = j.contains("hpByTurn") ? &j["hpByTurn"] : nullptr;
    int turns = samples ? int(samples->size())-1 : 0;
    bool hoverChart = turns > 0 && over(x-10,y-12,w+20,h+48) && !info;
    int pos = hoverChart ? clamp(int(round((mouse.x-x)*turns/w)),0,turns) : turns;
    const C plate = mixColor(C(10,13,25),theme.panel,.31f);
    gradient(764,276,606,319,plate,mixColor(plate,theme.bg,.45f));
    box(764,276,606,1,theme.edge);
    for (int k : {0,1}) {
        int seat = k ? 1-me : me;
        int hp = hoverChart ? (*samples)[pos][seat].get<int>() : players[seat]["hp"].get<int>();
        float l = 784 + k*298;
        box(l,295,56,56,colors[k]);
        art(heroOf(seat),l+2,297,52,52,Portrait::Face,255);
        rawText(heroName[heroOf(seat)] + (k ? " · 对方" : " · 你"), l+68,305,17,ink,true,193);
        rawText(to_string(hp)+" HP",l+68,335,25,colors[k],true,160);
        line(l+189,334,l+235,334,3,colors[k]);
        if (k) box(l+210,329,10,10,colors[k]);
    }
    slant(1061,298,2,49,12,theme.edge);
    if (turns<1) return;
    int ceiling=50;
    for(const auto &s:*samples)
        ceiling=max(ceiling,10*((max(s[0].get<int>(),s[1].get<int>())+9)/10));
    for(int n=0;n<=ceiling;n+=10){
        float top=y+h-n*h/ceiling;
        line(x,top,x+w,top,1,opacityOf(soft,n?41:92));
        rawText(to_string(n),x-24,top,14,soft,true,36,true);
    }
    rawText("开局",x,570,15,soft,true,60,true);
    rawText("第 "+to_string(turns)+" 回合",x+w-28,570,15,soft,true,91,true);
    const float step=w/turns;
    const float progress=reduced || hoverChart ? 1.f : easeOut((age-.28f)/1.18f);
    auto point=[&](int i,int seat){return y+h-(*samples)[i][seat].get<int>()*h/ceiling;};
    for(int k : {1,0}){
        int seat=k ? 1-me : me;
        C c=colors[k];
        for(int i=1;i<=turns;++i){
            float t=clamp(progress*turns-i+1,0.f,1.f);
            if(t<=0)break;
            float a=x+step*(i-1),b=a+step*t,ya=point(i-1,seat),yb=ya+(point(i,seat)-ya)*t;
            // Distinct stroke weights keep both colours visible when HP is tied.
            line(a,ya,b,yb,9,opacityOf(c,32));
            line(a,ya,b,yb,k?5.f:3.f,c);
            if((turns<=32 && t==1) || i==turns || t<1){
                float r=(i==turns || t<1)?5.f:k?3.6f:2.4f;
                box(b-r,yb-r,2*r,2*r,c);
            }
        }
    }
    if(hoverChart){
        float px=x+pos*step;
        line(px,y-6,px,y+h+6,1.5f,ink);
        for(int k:{1,0}){
            float py=point(pos,k?1-me:me),r=k?7:4;
            box(px-r,py-r,r*2,r*2,plate,colors[k],2);
        }
        rawText(pos?"第 "+to_string(pos)+" 回合":"开局",x+w/2,570,17,ink,true,222,true);
    }
}

void UI::resultScreen() {
    const auto &j=link.state;
    int me=j["me"];
    const auto &p=j["players"];
    bool draw=p[0]["hp"]==p[1]["hp"];
    int winner=draw ? me : p[0]["hp"]>p[1]["hp"] ? 0 : 1;
    int hero=heroOf(winner);
    theme=battleTheme(hero);
    const C dark(7,9,18), accent=draw?ink:theme.highlight;
    const float age=reduced?10.f:max(0.f,now-phaseAt);
    float zoom=1-easeOut(age/.85f), slide=1-easeOut(age/.46f);
    float beat=age>.18f && age<.56f?sin((age-.18f)*8.26f):0;
    box(0,0,1440,900,dark);
    art(hero,-85*zoom,58-110*zoom,941+272*zoom,784+230*zoom,Portrait::Result,255);
    if(draw){
        art(heroOf(1-me),0,454,729,388,Portrait::Face,255);
        box(0,452,720,4,accent);
    }
    gradient(0,draw?630:432,810,draw?212:410,opacityOf(dark,0),dark);
    for(int i=0;i<3;++i)
        slant(30+i*14,653,7,87,24,i?theme.glow:accent);
    rawText(draw?"势均力敌":heroName[hero],93-56*slide,693,70,ink,true,422);
    rawText(draw?"双方平局":winner==me?"我方获胜":"对方获胜",95,774,23,accent,true);
    // Pull the portrait into its diagonal frame. Keep controls stationary.
    float edge=520+slide*102;
    slant(edge,58,1000,784,245,dark);
    slant(edge-19,58,6,784,245,accent);
    slant(edge+4,58,15,784,245,theme.glow);
    slant(edge+28,58,3,784,245,theme.edge);
    skyline(hero,737,617,703,225,105);
    gradient(737,617,703,150,dark,opacityOf(dark,0));
    sf::Vertex shadow[]={{{737,617},dark},{{737,842},dark},{{948,842},opacityOf(dark,0)},{{948,617},opacityOf(dark,0)}};
    screen.draw(shadow,4,sf::Quads);
    halftone(1100,58,340,218,49,false,true);
    if(!reduced){
        for(int i=0;i<30;++i){
            float u=fmod(now*(.14f+.023f*(i%4))+i*.137f,1.f);
            float x=18+(i*89)%513+u*65,y=809-u*649;
            line(x,y,x+3,y-8-i%11,2,opacityOf(accent,int(142*sin(3.14159f*u))));
        }
        sparks(875,168,age-.17f,accent,1.23f);
        sparks(1259,168,age-.17f,theme.glow,1.45f);
        if(age<.52f)slant(-369+age*3600,58,110,784,236,opacityOf(accent,int(105*slide)));
    }
    box(0,0,1440,58,dark);
    box(0,842,1440,58,dark);
    box(0,55,1440,3,accent);
    box(0,842,1440,3,theme.glow);
    const char *outcome=draw?"平局":winner==me?"胜利":"落败";
    float cx=1067+126*slide;
    for(int k:{-1,1}){
        slant(cx+k*158-32,159,63,6,2,theme.glow);
        slant(cx+k*158-24,171,47,3,1,accent);
    }
    rawText(outcome,cx+5,169,97+int(7*beat),mixColor(dark,theme.glow,.39f),true,330,true);
    rawText(outcome,cx,162,97+int(7*beat),accent,true,330,true);
    rawText("第 "+num(j["turn"])+" 回合",1067,239,20,soft,true,320,true);
    healthChart(age);

    int cmd=-1;
    const json *invite=j.contains("rematch")?&j["rematch"]:nullptr;
    bool available=invite && link.online && !j.value("peerLeft",false);
    int from=invite?invite->value("from",-1):-1;
    string status;
    if(!available) status=invite?"对方已离开":"";
    else if(link.pending) status="等待确认…";
    else if(from==me){
        status="已邀请对方再战";
        if(button("撤回邀请",791,655,552,61,false,22))cmd=Rematch::Cancel;
    }else if(from==1-me){
        status="对方向你发起再战邀请";
        if(button("接受再战",791,655,306,61,true,23))cmd=Rematch::Accept;
        if(button("婉拒",1108,655,235,61,false,21))cmd=Rematch::Decline;
    }else{
        int no=invite->value("declined",-1);
        if(no!=-1)status=no==me?"已婉拒邀请":"对方婉拒了邀请";
        if(button(invite->value("solo",false)?"再练一局":"邀请再战",791,655,552,61,true,23))
            cmd=Rematch::Invite;
    }
    if(!status.empty())rawText(status,1067,available && !link.pending ? 624:678,20,
                               from==1-me?accent:soft,true,510,true);
    if(button("对局记录",791,733,270,55,false,20)){
        info=7;
        scroll=0;
        pinned=-1;
    }
    if(button("返回大厅",1073,733,270,55,!available,20)){
        link.close();
        return;
    }
    if(cmd!=-1)link.move(cmd);
}
