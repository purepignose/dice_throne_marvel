void UI::trackChanges() {
    auto &j = link.state;
    int me = j["me"], seat = j["by"];
    if (j["illusion"] != -1 && prior["illusion"] == -1) revealAt=now;
#ifdef __EMSCRIPTEN__
    // Growth and other compulsory choices immediately cover the player's board.
    // Defer only their local animation. Neither seat has to wait to play.
    bool choosing = j["actor"] == me && j["question"] != "" && !j["moves"].empty();
    if (castAfterChoice && !choosing) {
        castAt = reduced ? -10.f : now;
        castAfterChoice = false;
    }
#endif
    if (j.value("activated", false) || (j["burst"] && !prior["burst"].get<bool>())) {
        castAt = now;
        castHero = j["burst"] ? Panther : heroOf(j["active"]);
        finale = j.value("ultimate", false);
        castName = j["burst"] ? "动能爆发" : str(prior["announcement"]);
        if (castName.empty()) castName = str(j["announcement"]);
#ifdef __EMSCRIPTEN__
        castSlot = j["burst"] ? -2 : slotFor(prior.value("skill",string()));
        castForm = j["players"][j["active"].get<int>()].value("cursed",false)?1:0;
        castAfterChoice = !reduced && choosing;
        if (castAfterChoice || reduced) castAt = -10.f;
#endif
    }
    int sold = j.value("sold", 0), id = sold ? sold : j["played"].get<int>();
    if (id) {
        auto hand = prior["hand"].get<Cards>();
        int index = find(hand.begin(), hand.end(), id) - hand.begin();
        float x = seat == me ? handX(index, int(hand.size())) : 1160, y = seat == me ? 677 : 42;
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
    upgrades.erase(remove_if(upgrades.begin(),upgrades.end(),[&](auto &f){return now-f.at>=1.26f;}),upgrades.end());
    // Track installed upgrades, including free placements and cards retrieved from the deck.
    if (!reduced) for(int i:{0,1}){
        const auto &before=prior["players"][i]["up"];
        const auto &after=j["players"][i]["up"];
        if(before==after)continue;
        for(int cardId:after.get<Cards>()){
            if(find(before.begin(),before.end(),cardId)!=before.end()) continue;
            int slot=cardInfo(heroOf(i),cardId).slot;
            if(slot<0) continue;
            int previous=0;
            for(int old:before.get<Cards>())if(cardInfo(heroOf(i),old).slot==slot)previous=old;
            const auto &hand=prior["hand"];
            auto found=i==me?find(hand.begin(),hand.end(),cardId):hand.end();
            bool fromHand=found!=hand.end();
            float x=fromHand?handX(int(found-hand.begin()),int(hand.size()))+58:i==me?601:1309;
            upgrades.push_back({i,cardId,slot,previous,now,x,fromHand?767.f:45.f});
        }
    }
    // Only compare visible counters. Pair equal, opposite changes into one transfer.
    map<string, array<int, 2>> changes;
    auto trayX = [&](const json &s, int i, string key, int owner = -1) {
        int col = 0;
        for (auto &item : s["players"][i]["tray"]) {
            if (item["id"] == key && (owner < 0 || item.value("owner", owner) == owner)) break;
            ++col;
        }
        return float((i == me ? 318 : 1032) + 53 * min(2, col));
    };
    for (int i : {0, 1}) {
        for (auto &item : prior["players"][i]["tray"]) changes[str(item["id"])][i] -= item["count"].get<int>();
        for (auto &item : j["players"][i]["tray"]) changes[str(item["id"])][i] += item["count"].get<int>();
    }
    for(int i:{0,1}) {
        if(j.contains("detonations") && prior.contains("detonations") &&
           j["detonations"][i]>prior["detonations"][i]) bombAt[i]=now;
        if(j.contains("spellCount") && prior.contains("spellCount") &&
           j["spellCount"][i]>prior["spellCount"][i]) spellAt[i]=now;
        if(changes["prob"][i]<0 && prior["dice"].size()==j["dice"].size())
            for(int k=0;k<min(5,int(j["dice"].size()));k++)
                if(prior["dice"][k]!=j["dice"][k]) warpAt[k]=now;
    }
    // A defence can move the hammer twice before the next network snapshot.
    // Each Thor has a separate counter, including in mirror matches.
    if (j.contains("hammerMoves") && prior.contains("hammerMoves")) {
        changes.erase("hammer");
        for (int owner : {0,1}) {
            int old=prior["hammerMoves"][owner], end=j["hammerMoves"][owner];
            if (reduced || old>=end) continue;
            float start=now;
            for (const auto &path:hammers) start=max(start,path.time+.49f);
            for (int k=max(old,end-4); k<end; ++k) {
                bool recall=k%2;
                int from=recall?1-owner:owner;
                hammers.push_back({start,trayX(prior,from,"hammer",owner),trayX(j,1-from,"hammer",owner),recall});
                start+=.49f;
            }
        }
    }
#ifdef __EMSCRIPTEN__
    int lane[2]{};
#endif
    for (auto &[key, delta] : changes) {
        if (!catalog.contains(key)) continue;
        if (delta[0] && delta[0] == -delta[1]) {
            int i = delta[0] < 0 ? 0 : 1;
            flights.push_back({key, now, trayX(prior,i,key), trayX(j,1-i,key), 66, 66, abs(delta[i])});
        } else for (int i : {0,1}) if (delta[i]) {
            bool gain = delta[i] > 0;
            float target = trayX(gain ? j : prior, i, key);
            // Web and reality distortion travel from the opposing player.
            bool aimed=gain && (key=="web" || key=="twist" || key=="bands" || key=="seal");
#ifdef __EMSCRIPTEN__
            // Stagger simultaneous counters in the HUD. A curse comes from
            // the other player, a buff rises beside its own destination.
            if (castAfterChoice || now-castAt < (finale ? 2.38f : 1.08f)) {
                bool curse = gain && negative(key);
                float origin = curse ? (i==me?1032.f:318.f) : target+(i==me?132.f:-132.f);
                float start = now + .14f*lane[i]++;
                flights.push_back({key,start,gain?origin:target,gain?target:origin,
                                   curse?66.f:81.f,gain?66.f:103.f,delta[i],true});
                continue;
            }
            if (gain && tokens.count(key) && tokens.at(key).hero >= Barbarian)
                aimed = negative(key);
#endif
            float origin=aimed ? (i==me?1032.f:318.f) : 435.f;
            float start=now;
            if(key=="bolt" && gain && !hammers.empty() && hammers.back().recall)
                start=max(start,hammers.back().time+.39f);
            flights.push_back({key,start,gain?origin:target,gain?target:target+45,
                               gain && !aimed?364.f:66.f,gain?66.f:206.f,delta[i]});
        }
    }
    if (j.contains("history") && prior.contains("history") && j["history"] != prior["history"]) {
        auto &rows = j["history"];
        int added = j.value("eventNumber", 0) - prior.value("eventNumber", 0);
        if (pinned >= 0) pinned += added;
        for (int k = 0; k < min(added, int(rows.size())); ++k) {
            if (rows[k].size() < 4 || !rows[k][3].contains("absorbed")) continue;
            auto &d = rows[k][3];
            auto &f = feedback[d["seat"].get<int>()];
            if (f.hpAt==now && f.hp<0 && d.value("damage",0)>f.damage) {
                f.damage=d["damage"];
                f.kind=d.value("kind",-1);
                f.source=d.value("source",string());
            }
            if (d["absorbed"] > 0) {
                f.absorbed = d["absorbed"];
                f.guardAt = now;
            }
        }
    }
    flights.erase(remove_if(flights.begin(), flights.end(), [&](auto &f) {return now-f.start > .98f;}), flights.end());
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
        float elapsed = now-f.start;
        if (elapsed<0 || elapsed>=.98f) continue;
        const bool transfer=f.y1==66 && f.y2==66;
        C tint=f.delta<0?rose:transfer?C(255,216,97):teal;
        float p=unit(elapsed/.72f),a=sin(p*3.14159f);
        auto point=[&](float time){
            float u=unit(time), q=u*u*(3-2*u);
            float arc=f.compact?46.f:transfer?136.f:f.delta<0?29.f:54.f;
            return sf::Vector2f(f.from+(f.to-f.from)*q,f.y1+(f.y2-f.y1)*q+arc*sin(q*3.14159f));
        };
        if(f.delta>0){
            shock(f.to,f.y2,elapsed-.62f,57,tint);
            sparks(f.to,f.y2,elapsed-.63f,tint,.52f);
        }
        if(p>=1)continue;
        auto at=point(p);
        for(int i=1;i<=12;++i){
            auto b=point(p-i*.014f),c=point(p-(i-1)*.014f);
            float weight=(13-i)/12.f;
            line(b.x,b.y,c.x,c.y,weight*13,fade(tint,.31f*weight*a));
            line(b.x,b.y,c.x,c.y,weight*4,fade(ink,.88f*weight*a));
        }
        tokenFx(f,at.x,at.y,p);
        float r=21+(f.compact?6:19)*a;
        emblem(f.key,at.x,at.y,2*r,(f.to>f.from?1:-1)*14*a,1-unit((p-.87f)/.13f));
        string label=(f.delta>0?"+":"")+to_string(f.delta);
        rawText(label,at.x+r,at.y,24,fade(tint,a),true);
    }
    for (int i : {0,1}) {
        auto &f = feedback[i];
        float age = now - f.guardAt, left = i == me ? 18 : 732;
        if (age >= .92f) continue;
        float a = unit((.92f-age)/.33f);
        shock(left+138, 84, age, 107, teal);
        float x=left+(now-f.hpAt<1.05f?335.f:132.f), y=114-10*easeOut(age/.9f);
        slant(x-71,y-19,133,38,10,fade(teal,a));
        slant(x-69,y-17,129,34,9,fade(theme.bg,a));
        rawText("抵挡  " + to_string(f.absorbed), x, y, 20, fade(teal,a), true, 116, true);
    }
}

// Keep all flourishes on the board, away from the response controls.
void UI::signature() {
    float age = now - castAt, duration = finale ? 1.58f : 1.08f;
    if (age >= duration+(finale?.80f:0.f)) return;
    static const C colors[] = {{92,203,255},{255,68,65},{255,166,43},{210,237,255},
                               {190,117,255},{255,45,101},{255,215,92},{83,255,154}};
    static const string motifs[] = {"hammer","bomb1","seal","web",suit,"twist","beam","illusion"};
    C c = castHero < Barbarian ? colors[castHero] : battleTheme(castHero).glow;
    const auto &motif = castHero < Barbarian ? motifs[castHero] : kits[castHero].motif;
    if (finale) {
        if(age<.94f)ultimatePortrait(age,c);
        if(age<.80f)return;
        age-=.80f;
    }
    float p = age/duration, alpha = unit((1-p)*4)*unit(p*12), rise = easeOut(p*2);
    float cx = 435, cy = 389, r = (finale ? 210 : 157)*rise;
    box(18,128,834,509,fade(C(5,9,21),alpha*(finale ? .82f : .56f)));
#ifdef __EMSCRIPTEN__
    // The browser paints paths and gradients in one batch. Leave the original
    // board renderer as the fallback if the optional effects script is missing.
    if (castHero >= 0 && castHero < HeroCount) {
        const auto &colors = battleTheme(castHero);
        if (EM_ASM_INT({
            return Arena.seasonCast ? Arena.seasonCast(UTF8ToString($0), $1, $2, !!$3, css($4), css($5), $6) : 0;
        }, folder[castHero].c_str(), castSlot, p, int(finale), c.pack(), colors.highlight.pack(), castForm)) {
            // Caption below the impact, so the drawing and current action stay readable.
            float y=534+22*(1-easeOut(p*6));
            C dark(7,10,20);
            slant(252,y-2,366,73,21,fade(c,alpha));
            slant(255,y,360,69,20,fade(dark,.96f*alpha));
            slant(239,y,5,69,20,fade(colors.highlight,alpha));
            if (catalog.contains(motif)) emblem(motif,311,y+34,52,0,alpha);
            rawText(heroName[castHero]+(finale?"   /   终极技能":"   /   技能发动"),463,y+17,16,fade(c,alpha),true,254,true);
            rawText(castName,463,y+45,28,fade(ink,alpha),true,260,true);
            return;
        }
    }
#endif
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
    case Treant:
        for(int k=0;k<7;++k) {
            float a=k*.8976f+.3f*p, x=cx+.6f*r*cos(a), y=cy+.6f*r*sin(a);
            line(cx,cy,x,y,5,.75f);
            for (float b:{a-.38f,a+.38f})
                line(x,y,x+.53f*r*cos(b),y+.53f*r*sin(b),3,.85f);
            sparks(x,y,age-.03f*k,c,.4f);
        }
        break;
    case Ninja:
        for(int k=0;k<4;++k) {
            float a=k*1.5708f+7*p, b=a+.7854f;
            line(cx+r*cos(a),cy+r*sin(a),cx+.29f*r*cos(b),cy+.29f*r*sin(b),5,.96f);
            line(cx+r*cos(a),cy+r*sin(a),cx+.29f*r*sin(a+.7854f),cy-.29f*r*cos(a+.7854f),3,.74f);
        }
        ring(.24f*r,24,-2*p,4,.86f);
        break;
    case Monk:
        for (int k=0;k<3;++k) {
            float a=2.094f*k+4*p, d=r*(.65f+.16f*k);
            ring(d,40,a,1.8f,.68f);
            for (int j=0;j<12;++j) {
                float b=a-j*.07f;
                line(cx+d*cos(b),cy+d*sin(b),cx+d*cos(b+.08f),cy+d*sin(b+.08f),7-.5f*j,.9f);
            }
        }
        break;
    case Paladin:
        for(int k=0;k<8;++k) {
            float a=k*.785398f;
            float d=k%2 ? r*.78f : r*1.46f;
            line(cx+cos(a)*r*.28f,cy+sin(a)*r*.28f,cx+cos(a)*d,cy+sin(a)*d,k%2 ? 3 : 7,.9f);
        }
        ring(r*.93f,48,p,3,.86f);
        ring(r*.8f,8,.39f,3,.65f);
        break;
    case ShadowThief:
        for(int k=-1;k<=1;++k) {
            float x=cx-140+280*easeOut(p)+k*37, y=cy+90-180*easeOut(p);
            line(x-165,y+142,x,y,4,.65f);
            line(x-51,y+47,x,y,9,.86f);
            sparks(x,y,age-.033f*(k+1),c,.32f);
        }
        break;
    case Pyromancer:
        for (int k=0;k<16;++k) {
            float a=k*.3927f+2*p;
            float x=cx+r*cos(a), y=cy+r*.82f*sin(a);
            line(x,y,x+13*sin(19*p+k),y-34-20*cos(a),6, .69f);
            sparks(x,y,age-.028f*k,c,.33f);
        }
        break;
    case MoonElf:
        ring(.77f*r,48,0,2,.8f);
        for (int k=-1;k<=1;++k) {
            float x=cx-240+480*easeOut(p),y=cy-72+k*46;
            line(x-142,y,x,y,3,.9f);
            line(x-18,y-10,x,y,4,1);
            line(x-18,y+10,x,y,4,1);
        }
        break;
    case Barbarian:
        for(int k=0;k<12;++k) {
            float a=k*.523599f, d=r*(1.f+.24f*(k%2));
            line(cx+.35f*r*cos(a),cy+.35f*r*sin(a),cx+d*cos(a),cy+d*sin(a),6-4*p,.89f);
        }
        ring(.86f*r,12,.26f,4,.7f);
        break;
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
    if(catalog.contains(motif))
        pic(str(catalog[motif]["icon"]),iconX-44,iconY-44,88,88,{},int(255*alpha));
    sparks(cx,cy,age-.18f,c,finale ? 1.65f : 1.f);
    box(cx-199,cy+11,398,78,fade(theme.bg,.96f*alpha),fade(c,alpha),2);
    rawText(heroName[castHero] + (finale ? "   /   终极技能" : "   /   技能发动"),cx,cy+31,16,fade(c,alpha),true,360,true);
    rawText(castName,cx,cy+65,28,fade(ink,alpha),true,380,true);
}

void UI::flipIllusion(int face,float x,float y,float w,float h) {
    float t=(face==3 || reduced)?1.f:unit((now-revealAt)/.48f);
    float width=w*max(.012f,abs(cos(3.141593f*t)));
    int frame=t<.5f?3:face;
    pic("../../marvel/loki/art/illusions.png",x+(w-width)*.5f,y,width,h,
        {frame%2*707,frame/2*1110,707,1110});
    if (t<1) {
        C green(90,255,159);
        box(x+(w-width)*.5f,y,width,h,C::Transparent,fade(green,sin(3.141593f*t)),4);
        for(int side:{-1,1}) sparks(x+w*.5f+side*width*.5f,y+h*.5f,now-revealAt-.24f,green,.8f);
    }
}

void UI::emblem(string key,float x,float y,float size,float angle,float alpha) {
    sf::Sprite sprite(texture(str(catalog.at(key)["icon"])));
    auto r=sprite.getLocalBounds();
    sprite.setOrigin(r.width*.5f,r.height*.5f);
    sprite.setScale(size/r.width,size/r.height);
    sprite.setRotation(angle);
    sprite.setPosition(x,y);
    sprite.setColor(fade(ink,alpha));
    screen.draw(sprite);
}
void UI::hammerLayer(bool compact) {
    hammers.erase(remove_if(hammers.begin(),hammers.end(),[&](const auto &f){return now-f.time>.83f;}),hammers.end());
    for (auto &f:hammers) {
        float t=now-f.time;
        if(t<0) continue;
        float dir=f.to>f.from?1:-1;
        C blue=f.recall?C(98,255,235):C(105,191,255);
        auto point=[&](float u){
            u=unit(u);
            float q=u*u*(3-2*u);
            float arc=compact?-23.f:f.recall?77.f:149.f;
            return sf::Vector2f(f.from+(f.to-f.from)*q,66+arc*sin(3.141593f*q));
        };
        float p=unit(t/.49f);
        for(int k=1;k<=14;k++) {
            float u=t/.49f-k*.015f;
            if(u<0 || u>1) continue;
            auto a=point(u),b=point(u+.016f);
            float light=1-k/15.f;
            line(a.x,a.y,b.x,b.y,26*light,fade(blue,.27f*light));
            float off=sin(39*k+floor(t*35))*12;
            float next=sin(39*(k-1)+floor(t*35))*12;
            line(a.x,a.y+off,b.x,b.y+next,3,fade(blue,light));
            line(a.x,a.y,b.x,b.y,3,fade(ink,light*.86f));
        }
        if(t<.49f) {
            auto pt=point(p);
            float angle=dir*720*p, size=42+(compact?22:52)*sin(3.141593f*p);
#ifdef __EMSCRIPTEN__
            if (!EM_ASM_INT({
                return Arena.hammerTrail ? Arena.hammerTrail($0,$1,$2,$3,$4,!!$5) : 0;
            },pt.x,pt.y,size,angle,p,int(f.recall)))
#endif
                emblem("hammer",pt.x,pt.y,size,angle,1);
        }
        shock(f.to,66,t-.49f,68,blue);
        sparks(f.to,66,t-.49f,blue,.62f);
    }
}

// Distinct, short cues anchored to the token that actually changed.
void UI::tokenFx(const Flight &f,float x,float y,float p) {
    const auto &id=f.key;
    float a=sin(3.141593f*p), t=p*.72f;
    auto ring=[&](int n,float r,float offset,C color,float width){
        for(int k=0;k<n;k++) {
            float u=offset+6.283185f*k/n,v=u+6.283185f/n;
            line(x+r*cos(u),y+r*sin(u),x+r*cos(v),y+r*sin(v),width,fade(color,a));
        }
    };
#ifdef __EMSCRIPTEN__
    if (EM_ASM_INT({
        return Arena.marvelToken ? Arena.marvelToken(UTF8ToString($0),$1,$2,$3,$4,!!$5) : 0;
    },id.c_str(),x,y,p,f.delta,int(f.compact))) return;
    if (tokens.count(id) && tokens.at(id).hero >= Barbarian) {
        EM_ASM({ if (Arena.seasonToken) Arena.seasonToken(UTF8ToString($0),$1,$2,$3,$4,!!$5); },
               id.c_str(),x,y,p,f.delta,int(f.compact));
        return;
    }
#endif
    if (id=="bomb1" || id=="bomb2" || id=="covert") {
        C red(255,63,60);
        ring(32,56-18*p,0,red,2);
        for(int s:{-1,1}){
            line(x+s*31,y,x+s*63,y,2,fade(red,a));
            line(x,y+s*31,x,y+s*63,2,fade(red,a));
        }
        float scan=y+42*sin(12*p);
        line(x-66,scan,x+66,scan,4,fade(red,a));
    } else if (id=="foresight" || id=="again" || id=="bands") {
        C gold(255,170,65);
        ring(36,49,0,gold,2);
        for(float s:{0.f,.7854f}) ring(4,45,p*4+s,gold,2);
        sparks(x,y,t-.2f,gold,.45f);
    } else if (id=="web" || id=="combo" || id=="stealth") {
        C silk(181,230,255);
        if(id=="web" && f.delta>0) {
            line(f.from,f.y1,x,y,2,fade(silk,a));
            line(f.from+8,f.y1,x,y+9,1,fade(silk,a));
        }
        for(int k=0;k<8;k++){
            float u=k*.7854f+.23f;
            line(x,y,x+77*a*cos(u),y+77*a*sin(u),2,fade(silk,a));
        }
        for(int k=0;k<3;k++) ring(8,26+16*k*a,.23f,silk,1.6f);
    } else if (id==energy || id==suit) {
        C violet(197,126,255);
        for(int k=0;k<3;k++) ring(6,34+k*13*a,.52f,violet,2);
        if(f.delta<0) shock(x,y,t,84,violet);
    } else if (id=="prob" || id=="magic" || id=="twist" || id=="blast") {
        C red(255,44,115);
        for(int k=0;k<22;k++){
            float u=k*2.4f+7*p,r=25+42*a*(1-k/25.f);
            float px=x+cos(u)*r,py=y+sin(u)*r;
            line(px,py,px-10*sin(u),py+10*cos(u),3,fade(red,a));
            box(px-4,py-4,8,8,fade(red,.34f*a));
        }
    } else if (id=="beam" || id=="light" || id=="flare") {
        C gold(255,213,75);
        if(id=="beam" && f.delta<0) {
            float dir=x<720?1:-1;
            for(int i=0;i<3;i++)
                line(x,y,x+dir*680*easeOut(p*2),y,(3-i)*7,fade(i==2?ink:gold,a*(.2f+.28f*i)));
        }
        for(int k=0;k<12;k++){
            float u=k*.5236f+p,r=(k%3?64:102)*a;
            line(x,y,x+r*cos(u),y+r*sin(u),k%3?2:5,fade(gold,a));
        }
        line(x-116*a,y,x+116*a,y,3,fade(ink,a));
    } else if (id=="illusion" || id=="trick" || id=="seal") {
        C green(86,255,159);
        for(int s:{-1,1}) emblem(id,x+s*53*a,y-9*a,48,s*17*a,.6f*a);
        sparks(x,y,t,green,.57f);
    } else if (id=="bolt" || id=="break") {
        for(int k=-4;k<4;k++) {
            float h=floor(p*14);
            line(x+18*k,y+12*sin(k*17+h),x+18*(k+1),y+12*sin((k+1)*17+h),3,fade(C(86,202,255),a));
        }
    }
}

void UI::abilityFx(bool compact) {
    for(int i:{0,1}) {
        float x=link.state["me"]==i?355:1069;
        float t=now-bombAt[i];
        if(t>=0 && t<.68f) {
            C red(255,69,46), gold(255,203,75);
            shock(x,68,t,105,red);
            shock(x,68,t-.09f,73,gold);
            sparks(x,68,t,red,.95f);
            sparks(x,68,t-.06f,gold,.58f);
        }
        t=now-spellAt[i];
        if (t<0 || t>=.86f || !link.state.contains("lastSpell")) continue;
        int id=link.state["lastSpell"][i];
        if (id<19 || id>27) continue;
        float p=t/.86f, a=sin(3.141593f*p);
        float y=compact?55.f:171.f, w=(compact?50.f:95.f)*easeOut(p*4);
        C gold(255,172,44);
        for(int k=0;k<30;k++) {
            float u=k*.20944f+p*3;
            float r=w*(.88f+.18f*sin(4*u));
            line(x+r*cos(u),y+r*sin(u),x+(r+15)*cos(u+.09f),y+(r+15)*sin(u+.09f),3,fade(gold,a));
        }
        pic(card(id,i),x-w*.5f,y-w*.81f,w,w*1.62f,{},int(a*255));
    }
    if(compact) return;
    for(int k=0;k<5;k++) {
        float t=now-warpAt[k];
        if(t<0 || t>=.56f || k>=int(link.state["dice"].size())) continue;
        float p=t/.56f,x=932+104*k;
        for(int n=0;n<18;n++) {
            float u=n*.349f+5*p,r=68-21*p;
            line(x+r*cos(u),315+r*sin(u),x+r*cos(u+.24f),315+r*sin(u+.24f),4,fade(C(255,48,109),1-p));
        }
    }
}
