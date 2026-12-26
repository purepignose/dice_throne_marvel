void UI::trackChanges() {
    auto &j = link.state;
    int me = j["me"], seat = j["by"];
    if (j.value("activated", false) || (j["burst"] && !prior["burst"].get<bool>())) {
        castAt = now;
        castHero = j["burst"] ? Panther : heroOf(j["active"]);
        finale = j.value("ultimate", false);
        castName = j["burst"] ? "动能爆发" : str(prior["announcement"]);
        if (castName.empty()) castName = str(j["announcement"]);
    }
    int sold = j.value("sold", 0), id = sold ? sold : j["played"].get<int>();
    if (id) {
        auto hand = prior["hand"].get<Cards>();
        int index = find(hand.begin(), hand.end(), id) - hand.begin();
        float x = seat == me ? 178 + 124 * (index % 10) : 1160, y = seat == me ? 677 : 42;
        if (sold) {
            saleAt = now;
            saleSeat = seat;
            saleId = sold;
            saleX = x;
            saleY = y;
        } else {
            playX = x;
            playY = y;
        }
    }
    // Only compare visible counters. Pair equal, opposite changes into one transfer.
    map<string, array<int, 2>> changes;
    auto trayX = [&](const json &s, int i, string key) {
        int col = 0;
        for (auto &item : s["players"][i]["tray"]) {
            if (item["id"] == key) break;
            ++col;
        }
        return float((i == me ? 316 : 1030) + 55 * min(2, col));
    };
    for (int i : {0, 1}) {
        for (auto &item : prior["players"][i]["tray"]) changes[str(item["id"])][i] -= item["count"].get<int>();
        for (auto &item : j["players"][i]["tray"]) changes[str(item["id"])][i] += item["count"].get<int>();
    }
    for (auto &[key, delta] : changes) {
        if (!catalog.contains(key)) continue;
        if (delta[0] && delta[0] == -delta[1]) {
            int i = delta[0] < 0 ? 0 : 1;
            flights.push_back({key, now, trayX(prior,i,key), trayX(j,1-i,key), 78, 78, abs(delta[i])});
        } else for (int i : {0,1}) if (delta[i]) {
            bool gain = delta[i] > 0;
            float target = trayX(gain ? j : prior, i, key);
            flights.push_back({key, now, gain ? 435.f : target, gain ? target : target + 45,
                               gain ? 400.f : 78.f, gain ? 78.f : 206.f, delta[i]});
        }
    }
    if (j.contains("history") && prior.contains("history") && j["history"] != prior["history"]) {
        auto &rows = j["history"];
        int added = j.value("eventNumber", 0) - prior.value("eventNumber", 0);
        if (pinned >= 0) pinned += added;
        for (int k = 0; k < min(added, int(rows.size())); ++k) {
            if (rows[k].size() < 4) continue;
            auto &d = rows[k][3];
            if (d["absorbed"] > 0) {
                auto &f = feedback[d["seat"].get<int>()];
                f.absorbed = d["absorbed"];
                f.guardAt = now;
            }
        }
    }
    flights.erase(remove_if(flights.begin(), flights.end(), [&](auto &f) {return now-f.start > .72f;}), flights.end());
}

void UI::motion() {
    int me = link.state["me"];
    float t = now - saleAt;
    if (t < .5f) {
        float p = unit(t/.5f), w = 117*(1-p), dest = saleSeat == me ? 240 : 954;
        pic(card(saleId, saleSeat), saleX+(dest-saleX)*p, saleY+(44-saleY)*p-70*sin(p*3.14f), w, w*1.615f);
        sparks(dest, 44, t-.36f, theme.highlight);
    }
    for (auto &f : flights) {
        float p = unit((now-f.start)/.72f);
        if (p >= 1) continue;
        float q = p*p*(3-2*p), a = sin(3.14159f*p);
        float x = f.from + (f.to-f.from)*q, y = f.y1 + (f.y2-f.y1)*q + 118*a;
        float r = 18 + 16*a;
        pic(str(catalog[f.key]["icon"]), x-r, y-r, 2*r, 2*r, {}, int(255*(1-unit((p-.78f)/.22f))));
        rawText((f.delta > 0 ? "+" : "") + to_string(f.delta), x+r, y, 24, fade(f.delta>0 ? teal : rose, a), true);
    }
    for (int i : {0,1}) {
        auto &f = feedback[i];
        float age = now - f.guardAt, x = i == me ? 197 : 911;
        if (age >= .92f) continue;
        float a = unit((.92f-age)/.33f);
        shock(x, 84, age, 107, teal);
        box(x-77, 109, 154, 37, fade(theme.bg,a), fade(teal,a),2);
        rawText("抵挡  " + to_string(f.absorbed), x, 127, 21, fade(teal,a), true, 145, true);
    }
}

// Keep all flourishes on the board, away from the response controls.
void UI::signature() {
    float age = now - castAt, duration = finale ? 1.58f : 1.08f;
    if (age >= duration) return;
    static const C colors[] = {{92,203,255},{255,68,65},{255,166,43},{210,237,255},
                               {190,117,255},{255,45,101},{255,215,92},{83,255,154}};
    static const string motifs[] = {"hammer","bomb1","seal","web",suit,"twist","beam","illusion"};
    float p = age/duration, alpha = unit((1-p)*4)*unit(p*12), rise = easeOut(p*2);
    float cx = 435, cy = 389, r = (finale ? 210 : 157)*rise;
    C c = colors[castHero];
    box(18,128,834,509,fade(C(5,9,21),alpha*(finale ? .82f : .56f)));
    auto line = [&](float x,float y,float u,float v,float w,float opacity) {
        float dx = u-x, dy = v-y, scale = w / max(1.f, sqrt(dx*dx+dy*dy));
        sf::Vertex q[] = {{{x-dy*scale,y+dx*scale},fade(c,opacity*alpha)},
                          {{u-dy*scale,v+dx*scale},fade(c,opacity*alpha)},
                          {{u+dy*scale,v-dx*scale},fade(c,opacity*alpha)},
                          {{x+dy*scale,y-dx*scale},fade(c,opacity*alpha)}};
        screen.draw(q,4,sf::Quads);
    };
    auto ring = [&](float radius,int count,float shift,float w,float strength) {
        float step = 6.283185f/count;
        for(int k=0;k<count;k++) {
            float a = shift+k*step, b = a+step;
            line(cx+radius*cos(a),cy+radius*sin(a),cx+radius*cos(b),cy+radius*sin(b),w,strength);
        }
    };
    if (finale) {
        ring(r+15,48,p,2,.65f);
        for(int k=0;k<36;k++) {
            float a = k*.174533f+p;
            line(cx+r*cos(a),cy+r*sin(a),cx+(r+12)*cos(a),cy+(r+12)*sin(a),2,.7f);
        }
    }
    float iconX = cx, iconY = cy-58;
    switch(castHero) {
    case Thor:
        iconX += 277*sin(6.283185f*p);
        for(int i=-2;i<=2;i++) {
            float x=iconX, y=iconY;
            for(int k=1;k<=9;k++) {
                float u=iconX+i*k*4+20*sin(k*39.f+i+floor(18*p)), v=iconY-k*20;
                line(x,y,u,v,5,.19f);
                line(x,y,u,v,1.4f,.96f);
                x=u; y=v;
            }
        }
        break;
    case Doctor:
        ring(r,54,p,2,.96f);
        ring(.88f*r,54,p,1,.85f);
        ring(.83f*r,4,p*3,2,.9f);
        ring(.83f*r,4,p*3+.7854f,2,.9f);
        for(int i=0;i<12;i++) sparks(cx+r*cos(i*.524f+p),cy+r*sin(i*.524f+p),age-.04f*i,c,.26f);
        break;
    case Miles:
        for(int k=0;k<10;k++) {
            float a=k*.628319f+.25f;
            line(cx,cy,cx+r*1.35f*cos(a),cy+r*1.35f*sin(a),1,.8f);
        }
        for(int k=1;k<=5;k++) ring(.24f*k*r,10,.25f,1,.75f);
        break;
    case Widow:
        ring(r,40,0,1,.9f);
        ring(.67f*r,40,0,1,.65f);
        for(int k=-1;k<=1;k+=2) {
            line(cx+k*r*.57f,cy,cx+k*r*1.2f,cy,2,1);
            line(cx,cy+k*r*.57f,cx,cy+k*r*1.1f,2,1);
        }
        for(int i=0;i<12;i++) box(85,177+p*400-i*4,700,4,fade(c,alpha*.45f*(1-i/12.f)));
        break;
    case Captain:
        for(int i=-12;i<=12;i++) {
            float h=i*14*rise;
            line(cx-384*rise,cy+h,cx+384*rise,cy-h,2,.25f);
        }
        box(cx-408*rise,cy-10,816*rise,20,fade(c,.9f*alpha));
        box(cx-408*rise,cy-3,816*rise,6,fade(ink,alpha));
        break;
    case Loki:
        for(int i=-1;i<=1;i++) {
            float x=cx+i*220*rise;
            box(x-53,cy-97,106,171,fade(theme.bg,.8f*alpha),fade(c,alpha),2);
            sparks(x,cy+36,age-.15f*(i+1),c,1.1f);
            for(int k=0;k<24;k++)
                box(x+45*sin(k*23.f+p*6),cy+92-fmod(45.f*k+300*p,190.f),3,7,fade(c,alpha*.65f));
        }
        break;
    case Witch:
        for(int i=0;i<68;i++) {
            float a=i*2.4f+p*4, d=r*(.48f+.54f*sin(i*3.f+p*8));
            float x=cx+1.7f*d*cos(a), y=cy+d*sin(a);
            line(x,y,x-12*sin(a),y+12*cos(a),1.8f,.9f);
            box(x-4,y-4,8,8,fade(c,alpha*.34f));
        }
        break;
    case Panther:
        for(int k=0;k<3;k++) {
            ring(r*(1-.19f*k),6,p*.62f,2,.9f);
            line(cx-98+k*68,cy+156*rise,cx+22+k*68,cy-150*rise,5,.9f);
        }
        break;
    }
    if(catalog.contains(motifs[castHero]))
        pic(str(catalog[motifs[castHero]]["icon"]),iconX-44,iconY-44,88,88,{},int(255*alpha));
    sparks(cx,cy,age-.18f,c,finale ? 1.65f : 1.f);
    box(cx-199,cy+11,398,78,fade(theme.bg,.96f*alpha),fade(c,alpha),2);
    rawText(heroName[castHero] + (finale ? "   /   终极技能" : "   /   技能发动"),cx,cy+31,16,fade(c,alpha),true,360,true);
    rawText(castName,cx,cy+65,28,fade(ink,alpha),true,380,true);
}
