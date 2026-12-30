'use strict';
// First-season effects. The board supplies a normalized clock and a public skill
// slot. Every frame is a pure drawing, including on a replay or a slow client.
(()=>{
    const g=ctx, {sin,cos,PI}=Math, TAU=2*PI;
    const paper='#fff9df', dark='#0b0c1a', gold='#ffd269', ice='#aff6ff', mint='#69ffd0';
    const clamp=x=>Math.max(0,Math.min(1,x));
    const out=t=>1-(1-clamp(t))**3;
    const cubic=t=>clamp(t)**3;
    const pulse=(p,start,span)=>sin(PI*clamp((p-start)/span));
    const shapes=new Map();
    function path(d){
        if(!shapes.has(d))shapes.set(d,new Path2D(d));
        return shapes.get(d);
    }
    function at(x,y,angle,sx,sy,draw){
        g.save();g.translate(x,y);g.rotate(angle);g.scale(sx,sy);
        draw();g.restore();
    }
    function paint(shape,fill,edge,width=1,a=1){
        const old=g.globalAlpha;
        g.globalAlpha*=clamp(a);
        if(fill){g.fillStyle=fill;g.fill(shape);}
        if(edge){g.lineWidth=width;g.strokeStyle=edge;g.stroke(shape);}
        g.globalAlpha=old;
    }
    function stroke(x,y,u,v,w,c,a=1){
        const line=new Path2D();
        line.moveTo(x,y);line.lineTo(u,v);
        paint(line,null,c,w,a);
    }
    function arc(x,y,r,c,w=1,a=1,start=0,span=TAU,ratio=1,tilt=0){
        const ring=new Path2D();
        ring.ellipse(x,y,r,r*ratio,tilt,start,start+span);
        paint(ring,null,c,w,a);
    }
    function disc(x,y,r,c,a=1){
        const dot=new Path2D();
        dot.arc(x,y,r,0,TAU);
        paint(dot,c,null,0,a);
    }
    function glow(x,y,r,c,a){
        if(a<=0 || r<1)return;
        const halo=g.createRadialGradient(x,y,0,x,y,r);
        halo.addColorStop(0,c);halo.addColorStop(1,'transparent');
        g.save();g.globalCompositeOperation='lighter';g.globalAlpha*=clamp(a);
        g.fillStyle=halo;g.fillRect(x-r,y-r,2*r,2*r);g.restore();
    }
    const flare=path('M-5 -5 L0 -38 5 -5 29 0 5 5 0 38 -5 5 -29 0Z');
    function star(x,y,r,c,angle=0){
        at(x,y,angle,r/32,r/32,()=>paint(flare,c));
    }
    // A tapered brush stroke, a broad leading edge with a fine disappearing tail.
    function brush(x,y,r,end,sweep,width,c,a=1,ratio=1){
        const curve=new Path2D();
        for(let i=0;i<=18;i++){
            const f=i/18, b=end-(1-f)*sweep;
            curve.lineTo(x+(r+width*f)*cos(b),y+ratio*(r+width*f)*sin(b));
        }
        curve.ellipse(x,y,r,r*ratio,0,end,end-sweep,sweep>0);
        paint(curve,c,null,0,a);
    }
    function spray(x,y,t,c,count=20,reach=190,gravity=58){
        if(t<=0 || t>=1)return;
        for(let k=0;k<count;k++){
            const b=k*2.4, d=reach*(.3+(k*53%71)/100), q=out(t);
            const u=x+cos(b)*d*q,v=y+sin(b)*d*q+gravity*t*t;
            stroke(u,v,u-(1-t)*cos(b)*23,v-(1-t)*sin(b)*23,1+k%3,k%4?c:paper,1-t);
        }
    }
    function impact(x,y,t,c,r){
        if(t<=0 || t>=1)return;
        glow(x,y,r*(.5+out(t)),c,.84*(1-t)**2);
        arc(x,y,4+r*out(t),c,1+14*(1-t)**3,1-t,0,TAU,.31);
        arc(x,y,6+.68*r*out(t),paper,2,1-t,0,TAU,.31);
        spray(x,y,t,c,21,.78*r);
    }
    const leaf=path('M0 0 Q-5 -32 51 -19 Q37 13 0 0Z');
    function sprig(x,y,b,s,c){
        at(x,y,b,s,s,()=>{
            paint(leaf,c);
            paint(path('M0 0 Q15 -12 42 -16 Q17 -5 0 0Z'),dark,null,0,.55);
        });
    }

    function axe(){
        stroke(0,-29,0,156,20,dark);
        stroke(0,-29,0,156,12,'#bb5535');
        for(let k=0;k<6;k++)stroke(-6,90+k*10,6,82+k*10,4,gold);
        for(const d of [-1,1])at(0,0,0,d,1,()=>{
            paint(path('M6 -29 Q53 -20 78 -70 Q116 -6 77 70 Q62 25 6 25Z'),'#7e2833',gold,3);
            paint(path('M71 -58 Q82 1 70 50 L77 70 Q116 -6 78 -70Z'),paper);
            paint(path('M15 -5 L57 -26 43 0 61 19Z'),'#e86034');
            paint(path('M13 0 L39 -7 32 0 42 9Z'),gold);
        });
        paint(path('M0 -52 16 0 0 39 -16 0Z'),dark,gold,4);
        disc(0,0,6,paper);
    }
    function barbarian(p,ult,slot,c){
        if(!ult && slot===6){
            const beat=out(p*5)+.14*pulse(p,.26,.22)+.1*pulse(p,.49,.22);
            at(0,0,0,beat,beat,()=>{
                paint(path('M0 88 C-170 -24 -64 -130 0 -63 C64 -130 170 -24 0 88Z'),'#9b2836',c,5);
                paint(path('M-15 -49 H15 V-19 H45 V11 H15 V41 H-15 V11 H-45 V-19 H-15Z'),paper);
                glow(0,0,115,c,.51);
            });
            for(let i=0;i<14;i++){
                const t=(p+.34*i)%1;
                star((i%2?1:-1)*(96+112*sin(i*37)**2),117-243*t,12*sin(t*PI),gold);
            }
            return;
        }
        const fall=cubic(p/.38), t=(p-.38)/.62, q=out(t);
        const y=-189+244*fall-23*q;
        for(const side of ult?[-1,1]:[1]){
            const x=side*((ult?102:0)+(1-fall)*150);
            brush(x,y,128,2.1*side+fall*2.5,2.4*side,20,c,.63);
            at(x,y,side*(2.35+1.7*(1-fall)),1.08,1.08,axe);
        }
        if(t<=0)return;
        const span=ult?341:222;
        for(let k=0;k<11;k++){
            const b=k*TAU/11, crack=new Path2D();
            crack.moveTo(0,96);
            for(let j=1;j<=6;j++){
                const r=q*j*span/6, a=b+.17*sin(31*k+5*j);
                crack.lineTo(r*cos(a),96+.29*r*sin(a));
            }
            paint(crack,null,dark,12,1-t);
            paint(crack,null,k%3?c:gold,3,1-t*t);
        }
        for(let k=0;k<(ult?30:13);k++){
            const u=(k%2?1:-1)*q*(72+k*83%295);
            const v=96-(53+k*41%246)*4*t*(1-t)+80*t;
            const size=.42+(k%7)*.13;
            at(u,v,k+7*t,size,size,()=>paint(path('M-11 -6 -3 -14 14 -3 7 10 -9 6Z'),'#49232a',c,2,1-t));
        }
        impact(0,96,t,c,span);
        if(ult || slot===5)star(0,80,98*pulse(t,0,.66),paper,.2);
    }

    function arrow(x,y,angle,s,c){
        at(x,y,angle,s,s,()=>{
            paint(path('M-230 0 -15 -5 -15 5Z'),c,null,0,.47);
            stroke(-134,0,-18,0,3,paper);
            paint(path('M-140 0 -153 -10 -115 -9 -102 0 -115 9 -153 10Z'),c,paper,1);
            paint(path('M0 0 -36 -13 -24 0 -36 13Z'),paper,c,2);
        });
    }
    function moon_elf(p,ult,slot,c){
        const r=(ult?129:77)*out(p*4), eclipse=ult||slot===5;
        const x=eclipse?0:125;
        glow(x,0,r*1.85,c,.66);
        if(r>0){
            g.save();g.beginPath();g.arc(x,0,r,0,TAU);g.clip();
            disc(x,0,r,'#eefbff');
            for(let k=0;k<16;k++)disc(x+sin(k*13)*r*.78,cos(k*7)*r*.82,4+k%4*6,c,.29);
            disc(x+r*(eclipse?1.85-1.76*out(p*1.75):.37),-r*.13,r*.99,'#171b3e');
            g.restore();
            arc(x,0,r,ice,3);
            brush(x,0,r+12,5*p,2.3,6,c,.88);
        }
        if(eclipse){
            for(let k=0;k<22;k++){
                const a=k*2.4+p*.5, d=146+k*43%164;
                star(cos(a)*d,sin(a)*d*.62,3+6*sin(p*7+k)**2,ice);
            }
        }else{
            const pull=pulse(p,0,.51);
            at(-175,0,0,1,1,()=>{
                paint(path('M-13 -133 Q-10 -77 33 -44 Q67 0 33 44 Q-10 77 -13 133 Q-27 67 20 37 Q45 0 20 -37 Q-27 -67 -13 -133Z'),c,paper,2);
                for(let d of [-1,1])stroke(-12,d*121,-25-79*pull,0,2,paper);
            });
        }
        const n=ult?9:slot===1?3:1;
        for(let k=0;k<n;k++){
            const a=ult?k*TAU/n-.45:(k-(n-1)/2)*.23;
            const t=clamp((p-.13-k*.025)/.43);
            const d=(1-t)*(ult?438:352);
            if(t<1)arrow(x-cos(a)*d,-sin(a)*d,a,ult ? .81 : 1.16,ice);
        }
        const flash=pulse(p,.48,.47);
        if(flash>0){
            star(x,0,flash*(ult?137:68),paper,.22);
            stroke(x-300*flash,0,x+300*flash,0,3,ice,flash);
            spray(x,0,(p-.5)*2,c,27,243);
        }
    }

    const flame=path('M0 0 C-46 -3 -20 -39 -27 -62 Q-16 -56 -14 -35 C2 -52 -13 -78 7 -105 C0 -70 43 -49 23 -28 Q33 -31 35 -45 Q38 -11 0 0Z');
    function fire(x,y,w,h,angle,c){
        at(x,y,angle,w/62,h/105,()=>{
            paint(flame,'#ff4215',null,0,.87);
            g.scale(.69,.73);paint(flame,c);
            g.scale(.61,.7);paint(flame,'#fff6a1');
        });
    }
    function pyromancer(p,ult,slot,c){
        const rain=ult||slot===5, strike=.45;
        const n=ult?7:rain?3:1;
        for(let i=n-1;i>=0;i--){
            const dt=p-.044*i;
            if(dt<0)continue;
            const t=clamp(dt/strike), dx=(i%2?1:-1)*Math.ceil(i/2)*99;
            const x=dx+(rain?220:-385)*(1-t*t),y=87-(rain?391:124)*(1-t*t);
            const size=i ? .56 : ult ? 1.37 : .92;
            if(t<1){
                const angle=rain ? .51 : -1.26;
                glow(x,y,116*size,c,.8);
                fire(x,y,100*size,232*size,angle,gold);
                disc(x,y,37*size,c);disc(x,y,29*size,gold);disc(x,y,19*size,paper);
                for(let j=0;j<6;j++){
                    const a=j*1.05+p*9;
                    disc(x+cos(a)*43*size,y+sin(a)*43*size,3+j%4,paper,.76);
                }
            }else impact(dx,88,(dt-strike)*2,c,i?105:238);
        }
        if(p>.4){
            const q=out((p-.4)*3.1), span=ult?363:194;
            for(let k=-10;k<=10;k++){
                const u=k/10;
                const h=q*(1-.52*Math.abs(u))*(ult?273:172)*(.74+.28*sin(k*71-p*29));
                fire(u*span*q,116+13*cos(k),30+42*q,h,.21*sin(p*20+k),gold);
            }
            glow(0,73,236,gold,.49);
            for(let k=0;k<43;k++){
                const t=(k*.371+2*p)%1, u=span*q*sin(k*32)+12*sin(p*26+k);
                stroke(u,100-290*t,u+4*sin(k),92-295*t,2+k%3,k%2?paper:gold,1-t*t);
            }
        }
    }

    function dagger(x,y,b,s,c){
        at(x,y,b,s,s,()=>{
            stroke(-77,0,-12,0,13,dark);stroke(-77,0,-12,0,6,gold);
            paint(path('M-12 -12 55 -14 114 0 55 14 -12 12Z'),'#752097',c,3);
            paint(path('M-7 -10 55 -12 114 0 -7 2Z'),paper);
            paint(path('M-27 -34 -8 -19 0 0 -8 19 -27 34 -18 0Z'),dark,gold,3);
            disc(-14,0,7,c);
        });
    }
    function shadow_thief(p,ult,slot,c,lime){
        const steal=!ult&&(slot===4||slot===6);
        const q=out(p*3.4);
        if(ult || slot===3){
            at(0,-14,0,q,q,()=>{
                paint(path('M0 -157 Q85 -138 117 -54 L161 82 78 43 0 131 -78 43 -161 82 -117 -54 Q-85 -138 0 -157Z'),'#34144d',c,3);
                paint(path('M0 -85 Q95 -66 108 14 L0 124 -108 14 Q-95 -66 0 -85Z'),'#090816');
                for(const d of [-1,1])at(0,0,0,d,1,()=>{
                    paint(path('M13 -9 79 -38 Q48 7 13 -9Z'),lime);
                    glow(45,-18,44,lime,.51);
                });
            });
        }
        if(slot===4 && !ult){
            for(let i=-2;i<=2;i++)at(0,107,0,1,1,()=>at(0,0,i*q*.34,q,q,()=>{
                const back=path('M-49 -229 H49 V-66 H-49Z');
                paint(back,'#281239',c,4);
                paint(path('M0 -208 35 -148 0 -88 -35 -148Z'),'#502084',gold,2);
                star(0,-148,28,lime,p*PI);
            }));
        }
        if(!steal)for(let k=0;k<(ult?4:2);k++){
            const s=k%2?1:-1, t=clamp((p-.06-.085*k)/.47);
            if(!t)continue;
            const x=344*s*(1-2*t), y=-156+317*t;
            const power=pulse(p,.06+.085*k,.77);
            brush(0,-20,96+20*k,4*t+k*PI,2.7,11,c,.7*power);
            stroke(312*s,-145,x,y,23,c,.29*power);
            stroke(312*s,-145,x,y,3,paper,power);
            if(t<1)dagger(x,y,s>0?PI-.44:.44,k>1 ? .61 : .98,c);
        }
        if((steal && slot===6) || ult){
            for(let k=0;k<10;k++){
                const t=clamp((p-k*.037)*1.67),x=(k%2?1:-1)*(292-206*t),y=121-208*sin(t*PI)+20*cos(k);
                if(t>0 && t<1)at(x,y,k*.31,Math.abs(cos(t*10))+.08,1,()=>{
                    disc(0,0,17,'#8d4419');arc(0,0,15,gold,4);
                    paint(path('M0 -10 6 0 0 10 -6 0Z'),paper);
                });
            }
        }
        spray(0,6,(p-.33)*1.65,steal?gold:lime,26,227,97);
    }

    function shield(c){
        const crest=path('M0 -92 Q34 -61 90 -60 Q85 64 0 117 Q-85 64 -90 -60 Q-34 -61 0 -92Z');
        paint(crest,'#152849',c,6);
        at(0,0,0,.87,.87,()=>paint(crest,'#253f67',paper,2));
        paint(path('M0 -76 Q-29 -53 -73 -51 Q-68 52 0 100Z'),'#4775a2');
        paint(path('M0 -60 22 -6 0 65 -22 -6Z'),gold,paper,3);
        paint(path('M-60 -15 0 -5 60 -15 0 8Z'),paper);
    }
    function paladin(p,ult,slot,c,blue){
        const open=out(p*2.68), t=clamp((p-.19)*2.9);
        const holy=ult || slot===4 || slot===5;
        glow(0,-18,280,c,.68*open);
        for(let i=0;i<18;i++){
            const a=TAU*i/18+p*.48;
            const r=126*open, d=r+open*(i%2?42:87);
            stroke(r*cos(a),r*sin(a)-13,d*cos(a),d*sin(a)-13,i%2?2:5,c,.58);
        }
        arc(0,-16,131*open,c,3,.8);
        arc(0,-16,142*open,paper,1,.8);
        if(holy)for(const d of [-1,1]){
            for(let j=6;j>=0;j--){
                const a=(.132*j-.535)*open-1.13*(1-open);
                at(d*40,10,0,d*open,open,()=>at(0,0,a,1-j*.05,1,()=>{
                    paint(path('M0 -6 Q115 -14 304 -52 Q247 11 179 12 L202 -1 Q126 45 0 33Z'),paper,c,3);
                    paint(path('M24 20 Q173 -2 259 -29 Q134 22 24 20Z'),blue);
                }));
            }
        }
        at(0,22,0,open,open,()=>shield(c));
        if(ult || !holy){
            at(0,-280+260*cubic(t),0,1,1,()=>{
                paint(path('M-13 -51 -13 -124 0 -151 13 -124 13 -51Z'),dark,c,4);
                paint(path('M-20 -53 20 -53 17 93 0 153 -17 93Z'),paper,gold,3);
                paint(path('M0 -48 16 -48 13 93 0 141Z'),blue);
                paint(path('M-76 -80 0 -64 76 -80 57 -55 0 -40 -57 -55Z'),gold,paper,2);
                disc(0,-56,11,blue);arc(0,-56,12,paper,2);
            });
        }
        star(0,-71,80*pulse(p,.4,.51),paper);
        impact(0,133,(p-.53)*2.25,c,ult?295:185);
    }

    const petal=path('M0 0 Q-66 -57 0 -151 Q66 -57 0 0Z');
    function lotus(x,y,s,open,color){
        at(x,y,0,s,s,()=>{
            for(let k=-4;k<=4;k++){
                const a=Math.abs(k)/4;
                at(0,0,k*.37*open,1,1-.19*a,()=>{
                    paint(petal,k%2?'#13746b':'#124950',color,2.5);
                    paint(path('M0 -10 Q-33 -59 0 -130 Q-10 -66 0 -10Z'),mint);
                    paint(path('M0 0 Q-18 -32 0 -79 Q18 -32 0 0Z'),gold,null,0,.74);
                });
            }
            glow(0,-10,83,color,.8);star(0,-25,25,paper);
        });
    }
    function monk(p,ult,slot,c,warm){
        const q=out(p*3), bloom=ult || slot===2 || slot===5;
        const radius=(ult?158:112)*q;
        if(bloom){
            for(let k=0;k<24;k++){
                const a=TAU*k/24+1.52*p;
                disc(radius*cos(a),radius*sin(a)-9,k%3?3:6,k%3?c:warm);
            }
            lotus(0,82,q*(ult?1.33:.87),out((p-.05)*2.23),c);
            arc(0,84,232*q,warm,2,.75,0,TAU,.17);
        }else{
            const hits=slot===0||slot===6?3:2;
            for(let k=0;k<hits;k++){
                const t=(p-.135*k)*1.8;
                if(t<=0 || t>1)continue;
                const d=k%2?1:-1, x=315*d*(1-out(2*t)),y=65-k*54;
                stroke(x+220*d,y,x,y,34*(1-t),mint,.48);
                star(x,y,49*(1-t),paper,.4);
                arc(x,y,109*out(t),warm,10*(1-t),1-t,0,TAU,1.3);
                spray(x,y,t,c,12,128);
            }
        }
        for(const d of [-1,1]){
            const a=7*p+(d===1?0:PI),r=radius+42;
            const x=r*cos(a),y=.67*r*sin(a);
            const color=d<0?c:warm;
            brush(0,0,r,a,2.7,15,color,.92,.67);
            brush(0,0,r+19,a-.15,1.9,4,paper,.7,.67);
            disc(x,y,12,color);disc(x,y,6,paper);glow(x,y,52,color,.74);
        }
        if(ult)spray(0,42,(p-.34)*1.52,warm,36,258,-77);
    }

    const blade=path('M0 -10 Q17 -12 53 0 Q25 6 9 19 L0 12Z');
    function shuriken(x,y,r,b,c){
        at(x,y,b,r/53,r/53,()=>{
            for(let k=0;k<4;k++){
                g.rotate(PI/2);
                paint(blade,'#536988',c,1.6);
                paint(path('M11 1 53 0 Q25 6 9 19Z'),paper);
            }
            disc(0,0,12,dark);arc(0,0,8,c,2);
        });
    }
    function smoke(x,y,r,t,c){
        for(let i=0;i<9;i++){
            const b=i*2.4+1.6*t,d=r*(.23+i*.09)*out(t);
            const u=x+d*cos(b),v=y+.6*d*sin(b)-r*.47*t, size=r*(.35+.2*t);
            disc(u,v,size,'#273853',.88*(1-t));
            arc(u,v,size,c,1.6,.56*(1-t),b-1.36,1.9);
        }
    }
    function ninja(p,ult,slot,c,lime){
        const mist=slot===1 || slot===5;
        for(const d of [-1,1])smoke(147*d,28,ult?167:126,p,c);
        const count=ult?7:slot===6?5:mist?1:3;
        for(let k=0;k<count;k++){
            const t=clamp((p-k*.038)*1.35),d=k%2?1:-1;
            const x=d*(-440+880*t),y=86*sin(k*5)+72*cos(t*PI+k);
            const r=(k===0?81:41)*sin(t*PI);
            if(r<=1)continue;
            stroke(x-185*d,y-8,x,y,5,c,.52);
            stroke(x-129*d,y+6,x,y+6,2,paper,.89);
            shuriken(x,y,r,t*17*d,c);
        }
        if(ult || !mist)for(let i=0;i<(ult?3:1);i++){
            const t=clamp((p-.27-.127*i)/.42);
            if(!t || t===1)continue;
            const b=[-.49,.49,-.09][i],cut=i===2?'#ff425a':i===0?lime:c;
            at(0,0,b,i%2?-1:1,1,()=>{
                const x=-413+826*out(t*1.74);
                const slash=new Path2D();
                slash.moveTo(-402,0);slash.quadraticCurveTo(-32,45*(1-t),x,0);
                slash.quadraticCurveTo(-66,-24*(1-t),-402,0);
                paint(slash,cut,dark,9,1-t);
                stroke(-371,0,x,0,3,paper,1-t);
                star(x,0,39*(1-t),paper);
            });
        }
        if(ult)spray(0,0,clamp((p-.55)*2.4),lime,25,269);
    }

    function treant(p,ult,slot,c,warm){
        const grow=out(p*1.91), crown=out((p-.21)*2.74);
        const branch=path('M0 0 C26 -64 -45 -68 -20 -129 Q-3 -174 56 -176');
        const tree=ult || slot===1 || slot===2;
        glow(0,-35,184,c,.58*crown);
        for(const d of [-1,1])at(0,122,0,d,1,()=>{
            for(let k=0;k<4;k++){
                const v=new Path2D();
                v.moveTo(0,-48);v.quadraticCurveTo(32,22,123*grow,14*k-10);
                v.quadraticCurveTo(170*grow,31-25*k,(195+43*k)*grow,12-7*k);
                paint(v,null,'#473422',12-k*2);paint(v,null,warm,1.5,.82);
            }
            if(tree){
                const boughs=ult?5:3;
                for(let i=0;i<boughs;i++){
                    const a=.21+i*.266+.036*sin(p*9+i);
                    const s=(ult?1.44:1.04)*out(p*2.7-i*.095);
                    if(s<.01)continue;
                    at(0,0,a,s,s,()=>{
                        paint(branch,null,'#563923',25-i*3);
                        paint(branch,null,c,4-i*.53,.83);
                        for(let k=0;k<3;k++){
                            const u=k===0?-18:k===1?6:56,v=k===0?-127:k===1?-162:-176;
                            const leafSize=crown*(.79+.24*sin(i+k+p*4));
                            sprig(u,v,-1.2,leafSize,k%2?warm:c);
                            sprig(u,v,.16,leafSize,k%2?c:'#6fa343');
                        }
                    });
                }
            }else{
                const vine=new Path2D();
                vine.moveTo(0,0);vine.bezierCurveTo(367*grow,-84,-55,-110,214*grow,-261*grow);
                paint(vine,null,'#294723',23);paint(vine,null,c,7);
                for(let k=0;k<6;k++)sprig(115+48*cos(k+1),-k*39*grow,-k*1.6,grow,c);
            }
        });
        if(tree){
            const trunk=path('M-72 133 Q-5 71 -49 -24 L-34 -68 Q-6 -34 -3 -99 Q15 -7 69 -58 Q9 41 72 133 Q0 112 -72 133Z');
            at(0,123*(1-grow),0,grow,grow,()=>{
                paint(trunk,'#433626',c,3);
                paint(path('M-42 117 Q-5 82 -24 9 Q2 64 -12 104 Q1 67 22 36 Q13 90 33 116 Q-1 106 -42 117Z'),'#927337');
                for(const d of [-1,1])stroke(5*d,16,22*d,7,6,ice);
            });
        }
        for(let i=0;i<(ult?42:17);i++){
            const t=(p+i*.618)%1;
            const x=(105+i*47%226)*sin(i*6.9+p), y=151-314*t;
            if(i%3===0)sprig(x,y,4*t+i,.26*sin(PI*t),c);
            else star(x,y,6*sin(PI*t),i%2?paper:warm);
        }
        arc(0,128,276*grow,c,3,.87,0,TAU,.14);
    }

    const scenes={barbarian,moon_elf,pyromancer,shadow_thief,paladin,monk,ninja,treant};
    Arena.seasonCast=(hero,slot,p,ultimate,color,accent)=>{
        const draw=scenes[hero];
        if(!draw)return 0;
        g.save();
        try{
            g.beginPath();g.rect(18,128,834,509);g.clip();
            g.translate(435,341);
            g.lineJoin='round';g.lineCap='round';
            g.globalAlpha=clamp(p*12)*clamp((1-p)*4);
            g.fillStyle=ultimate?'rgba(5,7,20,.33)':'rgba(5,7,20,.43)';
            g.fillRect(-417,-213,834,509);
            const zoom=ultimate?1:.89;
            g.scale(zoom,zoom);
            glow(0,0,310,color,ultimate ? .26 : .18);
            draw(p,ultimate,slot,color,accent);
        }finally{g.restore();}
        return 1;
    };

    // Status art sits behind the real token. Keep its count and direction legible.
    Arena.seasonToken=(id,x,y,p,delta,compact)=>{
        const strength=sin(PI*p), size=(delta<0 ? .84 : 1)*strength;
        if(strength<.01)return;
        g.save();
        try{
            g.translate(x,y);g.globalAlpha=strength;
            if(compact)g.scale(.68,.68);
            const spin=delta>0?5*p:-5*p, r=34+25*size;
            switch(id){
            case 'stun': case 'concussion':
                arc(0,-5,r+7,gold,2,.86,0,TAU,.57,-.22);
                for(let i=0;i<4;i++){
                    const a=spin+PI*i/2;
                    star((r+8)*cos(a),-11+r*.62*sin(a-.25),15,gold,a);
                }
                break;
            case 'blind': case 'evade':
                for(let i=0;i<3;i++)brush(0,0,r+i*5,spin+i*2.09,1.5,9,ice);
                break;
            case 'entangle': case 'vines': case 'seed': case 'sapling': case 'dryad': case 'well':{
                const count=id==='seed'?2:id==='sapling'?4:6;
                const c=id==='well'?ice:'#b1ee65';
                arc(0,0,r,c,2,.84,spin,5.8);
                for(let i=0;i<count;i++){
                    const a=TAU*i/count+spin*.41;
                    sprig(r*cos(a),r*sin(a),a+1.59,.49,c);
                }
                break;
            }
            case 'accuracy': case 'target':
                for(let i=0;i<4;i++){
                    const a=i*PI/2;
                    arc(0,0,r,paper,3,.8,a+.17,1.19);
                    stroke(35*cos(a),35*sin(a),71*cos(a),71*sin(a),4,gold);
                }
                break;
            case 'burn': case 'fire': case 'knockdown':
                for(let i=-2;i<=2;i++)fire(i*19,20+9*Math.abs(i),27,(93-17*Math.abs(i)+15*sin(i+18*p))*size,.16*i,gold);
                break;
            case 'shadow': case 'sneak':
                for(const d of [-1,1])brush(d*15,0,r,spin+d*PI/2,2.6,10,'#d079ff');
                break;
            case 'poison': case 'delayedPoison':
                for(let k=0;k<10;k++){
                    const t=(p+k*.33)%1,v=68-126*t,u=sin(k*8+p)*50;
                    disc(u,v,8*(1-t),k%2?'#beff60':'#94ce36');
                    disc(u-2,v-2,3*(1-t),paper);
                }
                break;
            case 'guard': case 'blessing': case 'parry': case 'critical':
                at(0,0,0,.62*size,.62*size,()=>shield(gold));
                for(let i=0;i<6;i++)star(r*cos(i*PI/3),r*sin(i*PI/3),10,gold,spin);
                break;
            case 'chi': case 'purify':
                for(let i=0;i<2;i++){
                    const a=spin+i*PI;
                    brush(0,0,r,a,2.81,8,i?mint:gold);
                    disc(r*cos(a),r*sin(a),7,paper);
                }
                break;
            case 'smoke':smoke(0,0,72,p,ice);break;
            case 'ninjutsu':shuriken(0,0,84*size,spin,ice);break;
            }
        }finally{g.restore();}
    };
})();
