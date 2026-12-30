'use strict';
// Shared battle effects. The board supplies a normalized clock and a public skill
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

    function chamber(x,y,s,angle,spent){
        at(x,y,angle,s,s,()=>{
            disc(0,0,99,'#0f162d');
            arc(0,0,96,ice,4);
            arc(0,0,87,'#546888',9);
            for(let i=0;i<6;i++){
                const a=i*PI/3-PI/2,X=57*cos(a),Y=57*sin(a);
                disc(X,Y,27,dark);
                arc(X,Y,27,'#7997cb',2);
                if(i>=spent){
                    disc(X,Y,22,'#c27832');arc(X,Y,20,gold,4);
                    disc(X,Y,9,paper);disc(X,Y,6,'#bd7845');
                }
            }
            paint(path('M0 -27 7 -9 26 -8 11 4 17 23 0 13 -17 23 -11 4 -26 -8 -7 -9Z'),gold);
        });
    }
    function gunslinger(p,ult,slot,c){
        const hits=ult?6:slot===3?2:slot===5?1:3;
        const aim=out(p*4),q=out((p-.57)*3.5),x=ult?0:68;
        for(let i=0;i<3;i++)arc(x,0,30+i*51+66*(1-aim),i===1?gold:c,2+i,.8);
        for(let i=0;i<4;i++)at(x,0,i*PI/2+.55*(1-aim),1,1,()=>{
            stroke(101,0,170,0,5,paper);stroke(123,-12,123,12,2,c);
            stroke(28,0,64,0,2,gold);
        });
        const n=Math.max(0,Math.floor((p-.16)*hits/.49)+1);
        chamber(ult?0:-195,0,(ult?1.18:.74)*aim,4*aim+n*PI/3-1.9*q,n);
        for(let i=0;i<hits;i++){
            const t=(p-.16-i*.49/hits)*3.8;
            if(t<0 || t>=1)continue;
            const a=i*2.4+1.7,u=x+cos(a)*46,v=sin(a)*46;
            const side=ult && i%2?1:-1,dx=side*530,dy=side*(i*51-100),b=1-clamp(t*4);
            stroke(u+dx*b,v+dy*b,u+dx*(b+.69),v+dy*(b+.69),16,gold,.44*(1-t));
            stroke(u+dx*b,v+dy*b,u+dx*(b+.48),v+dy*(b+.48),4,paper,1-t);
            star(u+dx*b,v+dy*b,64*(1-t),paper,i);
            spray(u,v,t,gold,15,111);
        }
        if(ult){
            impact(0,35,q,gold,332);
            for(const side of [-1,1])at(side*187,34,side*(-.6+q*.38),-side*1.18*aim,1.18*aim,()=>{
                paint(path('M-94 82 -66 6 -89 -19 -57 -25 -49 -37 4 -37 14 -28 111 -28 111 -5 19 -5 14 7 -6 7 Q-10 42 -46 27 L-61 91 Z'),'#1f3455',ice,3);
                paint(path('M-89 75 -63 12 -47 17 -65 82Z M-48 -29 2 -29 6 0 -48 0Z M15 -24 106 -24 106 -18 15 -18Z'),gold);
                for(let i=0;i<3;i++)stroke(i*14-40,-21,i*14-40,-7,5,'#70340c');
                star(116,-19,61*pulse(p,.61,.33),gold,.3);
            });
        }
    }

    function katana(x,y,angle,s){
        at(x,y,angle,s,s,()=>{
            paint(path('M-83 -9 Q91 -9 223 -41 Q210 -19 178 -13 Q46 8 -83 10Z'),'#6074a1',paper,2);
            paint(path('M-79 1 Q54 2 217 -35 Q194 -9 -79 8Z'),paper);
            stroke(-84,-24,-84,26,10,gold);
            stroke(-183,4,-94,1,21,'#1e1540');
            for(let i=0;i<8;i++)stroke(-180+i*11,-4,-174+i*11,10,6,emberGold);
        });
    }
    const emberGold='#ff953d';
    function samurai(p,ult,slot,c){
        const sun=out(p*3),rush=out((p-.14)*3.6),q=clamp((p-.43)*2.08);
        const r=(ult?124:86)*sun;
        for(let i=0;i<19;i++){
            const a=i*TAU/19+.5*p;
            at(0,0,a,1,1,()=>paint(path('M0 0 L286 -15 286 15Z'),c,null,0,.25*sun));
        }
        disc(0,-12,r,'#bd202b');arc(0,-12,r+5,gold,4);
        for(let i=0;i<4;i++)stroke(-r,12+i*23,r,12+i*23,4+3*i,dark);
        if(ult || slot===5){
            for(const d of [-1,1])at(0,-26,0,d*sun,sun,()=>{
                paint(path('M0 -43 Q73 -68 147 -116 Q120 -39 67 -17 L101 10 61 82 0 116Z'),'#171830',gold,4);
                paint(path('M9 -34 Q78 -60 136 -103 Q70 -33 24 -16Z M5 75L65 43 53 77 8 98Z'),emberGold);
                paint(path('M12 1L68 10 51 28 14 17Z'),paper);
            });
        }
        for(const d of ult||slot===2?[-1,1]:[1]){
            const tilt=d*(1.2-.85*rush);
            brush(0,0,277,d*(3.14*rush+1.94),d*1.75,11,c,.8,.54);
            katana(d*(648*(rush-1)),(ult?82:9)+22*q,tilt,d*(ult?1.29:1.34));
        }
        spray(0,76,q,gold,37,301);
        if(ult)impact(0,84,q,c,325);
    }

    function tactician(p,ult,slot,c){
        const t=out(2.4*p),b=out((p-.36)*4),x=ult?0:96;
        // Perspective map with an advancing line of units and timed artillery.
        at(0,65,-.12,1,.54,()=>{
            for(let i=-6;i<=6;i++){
                stroke(i*65,-270,i*65,270,1,ice,.22*t);
                stroke(-395,i*58,395,i*58,1,ice,.22*t);
            }
            for(let d of [-1,1]){
                const dist=369-280*t;
                for(let i=0;i<12*t;i++){
                    const xx=-313+i*27,yy=sin(i*.27)*d*157;
                    stroke(xx,yy,xx+14,yy+d*20*cos(i*.27),5,gold,.91);
                }
                at(x-dist,d*164*sin(PI*t*.96),-d*.58,1,1,()=>{
                    paint(path('M-25 -23L25 0 -25 23 -9 0Z'),gold,paper,3);
                });
            }
            for(let k=1;k<=3;k++)arc(x,0,30*k+65*(1-t),k===2?paper:c,4,.84);
            for(let d=0;d<4;d++)at(x,0,d*PI/2+p*.4,1,1,()=>stroke(55,0,112,0,5,paper));
        });
        for(let i=0;i<(ult?7:slot===2?5:3);i++){
            const u=(p-.024*i-.08)*3.1,h=x+((i+1)>>1)*(i%2?1:-1)*86,v=60+29*sin(i*2.54);
            if(u>0 && u<1){
                const y=v-380*(1-u*u),z=h-196*(1-u);
                stroke(z,y,z-90,y-178,8,c,.9);stroke(z,y,z-45,y-95,4,paper);
                star(z,y,29,gold);glow(z,y,59,c,.9);
            }
            impact(h,v,(u-1)*.84,gold,147);
        }
        if(!ult)return;
        at(-24,87-(1-b)*354,-.14,1,1,()=>{
            stroke(0,0,0,-235,10,dark);stroke(0,0,0,-238,5,gold);
            star(0,-237,18,paper);
            const flag=new Path2D(),w=170*b;
            for(let i=0;i<=32;i++)flag.lineTo(w*i/32,-218+15*sin(i*.24-14*p)*i/32);
            for(let i=32;i>=0;i--)flag.lineTo(w*i/32,-117+15*sin(i*.24-14*p)*i/32);
            paint(flag,'#ab2830',gold,4);
            if(b>.25)at(w*.41,-168+7*sin(3.2-14*p),0,b,b,()=>{
                paint(path('M0 -30L8 -9 32 -8 14 7 20 30 0 17 -20 30 -14 7 -32 -8 -8 -9Z'),paper,gold,3);
            });
        });
        impact(-24,88,(p-.56)*2.54,c,311);
    }
    function tigerMask(x,y,s,roar){
        at(x,y,0,s,s,()=>{
            const fur='#fc9c2d',night='#19132a';
            glow(0,0,173,'#9ee44d',.51);
            for(const d of [-1,1])at(0,0,0,d,1,()=>{
                paint(path('M0 -97Q29 -101 59 -80Q117 -126 95 -42L119 2 96 -4 114 43 92 33 80 69 44 81 0 68Z'),fur,night,5);
                paint(path('M68 -73Q97 -101 88 -55Z M0 -95L39 -90 10 -77 0 -50Z M28 -60L65 -78 54 -52 17 -34Z M100 -29L67 -25 92 -7 62 2 97 9 78 24 65 14 51 -9Z'),night);
                paint(path('M9 -5Q41 -36 73 -42L53 -11 29 -2Z'),night);
                paint(path('M17 -9Q29 -23 56 -24Q44 -5 17 -9Z'),'#dcff76',paper,2);
                paint(path('M35 -19L41 -22 37 -10Z'),dark);
                stroke(37,-15,115,-35,3,mint,.68);
                glow(35,-16,43,'#a1ff29',.67);
                paint(path('M12 16L57 2 84 39 67 73 0 50Z'),paper,night,3);
                for(let k=0;k<3;k++)stroke(43,30+k*8,112,19+k*16,1.8,paper);
            });
            at(0,67+roar*17,0,1,.65+roar*.55,()=>{
                paint(path('M-55 -11Q0 -68 55 -11L29 44Q0 66 -29 44Z'),night,paper,5);
                paint(path('M-20 28Q0 -1 20 28L7 39H-7Z'),'#db4957');
            });
            for(const d of [-1,1])at(0,0,0,d,1,()=>{
                paint(path('M26 49L52 47Q56 84 21 106Q32 73 26 49Z'),paper,night,3);
                stroke(42,51,34,80,3,gold);
            });
            paint(path('M-24 22Q0 9 24 22L0 43Z'),night);
        });
    }
    function huntress(p,ult,slot,c){
        const t=out(p*3.3),r=pulse(p,.23,.6),q=(p-.26)*1.8;
        const recover=slot===6;
        if(ult||recover||slot===5){
            for(let i=0;i<4;i++){
                const k=clamp((p-.16-.055*i)*1.9);
                arc(0,43,49+299*out(k),i%2?mint:gold,4,1-k,0,TAU,.56);
            }
            tigerMask(0,-42+52*t,(ult?1.29:.94)*t+.1*r,r);
            if(recover){
                for(let i=0;i<10;i++)star(cos(i*2.4+p)*180,143-261*((p+i*.37)%1),14,mint);
                return;
            }
        }else{
            for(let i=0;i<3;i++)at(-710+794*out((p-i*.045)*2.9),81-i*64,-.35+i*.13,1,1,()=>{
                stroke(-310,0,140,0,8,'#6e492b');stroke(-316,-3,140,-3,2,gold);
                paint(path('M110 -4L143 -23 224 0 143 23 110 5 145 0Z'),paper,c,4);
                paint(path('M123 4L201 0 143 20Z'),c);glow(211,0,34,gold,.82);
            });
        }
        for(let d of ult?[-1,1]:[1]){
            for(let i=-1;i<=1;i++){
                const k=out((p-(ult?.38:.24)-i*.026)*4.7);
                if(k<=0)continue;
                at((ult?186:93)*d+i*43,-12,-.42*d,d,k,()=>{
                    paint(path('M116 -206 Q-50 -69 -111 224 Q-21 27 67 -55 L6 -13Z'),c,paper,3,.93);
                    stroke(73,-125,-55,121,4,paper);
                });
            }
        }
        spray(0,24,q,gold,38,319);
        if(ult)impact(0,93,(p-.51)*2.7,mint,389);
    }
    function doubloon(x,y,r,spin,c){
        const w=.16+.84*Math.abs(cos(spin));
        at(x,y,-.26,w*r/59,r/59,()=>{
            disc(4,3,59,'#714123');disc(0,0,59,c);arc(0,0,54,paper,3);arc(0,0,47,'#6b452b',2);
            for(let i=0;i<10;i++)disc(49*cos(i*TAU/10),49*sin(i*TAU/10),2,dark);
            paint(path('M-25 11C-56 -48 55 -48 25 11L17 15 14 29 -14 29 -17 15Z'),dark);
            for(let d of [-1,1]){
                at(d*13,-3,.27*d,1,1,()=>paint(path('M-10 -6L10 -6 9 4Q0 14 -9 4Z'),c));
                stroke(6*d,21,6*d,31,3,c);
            }
            paint(path('M0 5L5 14H-5Z'),c);
        });
    }
    function cursed_pirate(p,ult,slot,c,accent,form){
        const t=out(3.2*p),smash=(p-.38)*2.25,a=form?'#8bf8bf':gold;
        const ghost=form?'#4defbd':c;
        if(ult){
            for(let i=0;i<7;i++){
                const b=i*TAU/7-2.6*p;
                brush(0,8,145+18*(i%3),b,1.29,25,ghost,.57,.79);
                const x=279*cos(b),y=19+134*sin(b);
                doubloon(x,y,25+5*sin(b),p*12+i,a);
            }
        }
        for(let d of [-1,1]){
            const u=out((p-.11)*3.6);
            at(d*(467-467*u),-7+63*u,.82*d,d*u,u,()=>{
                stroke(0,-98,0,153,14,'#794425');
                paint(path('M-10 75Q-46 -79 48 -221Q-15 -75 17 69Z'),paper,ghost,4);
                paint(path('M-19 73Q-34 -30 7 -123L-4 68Z'),ice);
                paint(path('M-47 58Q24 36 49 67Q61 159 0 159Q50 145 30 80Z'),a,'#784136',4);
            });
        }
        glow(0,0,165,ghost,t*.9);
        const r=t*(ult?111:76)+21*pulse(p,.33,.36);
        doubloon(0,(t-1)*241-21,r,(1-t)*9+.18*sin(p*5),a);
        star(-.62*r,-.68*r-21,28,paper,p*.6);
        impact(0,72,smash,ghost,ult?315:193);
        if(ult||form)for(let i=0;i<4;i++)smoke(-139+i*91,51,54,clamp(smash+i*.07),ghost);
    }
    function cog(x,y,r,spin,c){
        at(x,y,spin,r/74,r/74,()=>{
            for(let i=0;i<12;i++)at(0,0,i*PI/6,1,1,()=>{
                paint(path('M51 -13L73 -8 73 8 51 13Z'),c);
                stroke(22,0,57,0,8,c);
            });
            arc(0,0,51,c,13);arc(0,0,58,paper,2,.77);arc(0,0,23,c,8);
        });
    }
    function automaton(x,y,scale,k,p){
        const c=['#ff616d','#6bafff','#c5ff42'][k];
        at(x,y,.1*sin(p*18),scale,scale,()=>{
            glow(0,0,104,c,.55);
            for(let d of [-1,1]){
                at(0,0,0,d,1,()=>{
                    paint(path('M27 -29Q77 -43 63 17L43 33 19 22Z'),c,ice,3);
                    paint(path('M35 -12L55 -6 50 24 28 16Z'),dark,ice,3);
                    stroke(19,31,27,55+4*sin(p*33),5,c);
                    stroke(18,33,23,47,3,paper);
                });
            }
            disc(0,0,45,'#122348');arc(0,0,43,ice,4);
            arc(0,0,34,c,8,1,p*10,4.48);
            disc(0,0,24,paper);
            if(!k)paint(path('M-5 -18H5V-5H18V5H5V18H-5V5H-18V-5H-5Z'),c);
            if(k===1)paint(path('M0 -19 L13 -19 4 -3 14 -3 -9 23 -4 4 -13 4Z'),'#2557dd');
            if(k===2)for(let i=0;i<3;i++)at((i-1)*30,-52+Math.abs(i-1)*10,.8,1,1,()=>{
                paint(path('M-13 -13H13V13H-13Z'),c,dark,3);
            });
        });
    }
    function artificer(p,ult,slot,c,accent){
        const t=out(p*3.4),pulseAt=pulse(p,.26,.63),power=out((p-.32)*4);
        for(let d of [-1,1]){
            cog(d*(246+160*(1-t)),48,89,d*p*2.1,c);
            cog(d*(177+140*(1-t)),-102,52,-d*p*3.6,accent);
        }
        if(!ult && (slot===2||slot===6)){
            cog(0,0,141*t,p*4,gold);automaton(0,0,t*1.54,0,p);
            return;
        }
        for(let i=0;i<(ult?3:1);i++){
            const k=ult?i:slot===3?2:1;
            const x=ult?(k-1)*243*t:-170*t;
            const y=ult?-129+Math.abs(k-1)*82+9*sin(p*14+i):18*sin(p*17);
            const aim=ult?0:213;
            if(power>0){
                for(let d of [-1,1]){
                    let lx=x,ly=y;
                    for(let j=1;j<=13;j++){
                        const k=power*j/13,n=p*42+j*13+i;
                        const px=x+(aim-x)*k+sin(n)*sin(PI*k)*19*d;
                        const py=y+(48-y)*k+cos(2.7*n)*d*sin(PI*k)*44;
                        stroke(lx,ly,px,py,13,c,.35);stroke(lx,ly,px,py,3,paper);
                        lx=px;ly=py;
                    }
                }
            }
            automaton(x,220*(1-t)+y,t*(ult?1:1.56),k,p);
        }
        const x=ult?0:213;
        if(power>0){
            glow(x,48,211*pulseAt,c,.89);
            disc(x,48,47*pulseAt,paper);star(x,48,96*pulseAt,ice,p*.83);
            impact(x,48,(p-.49)*2.4,c,ult?355:180);
        }
    }
    function pinion(x,y,angle,s,c,shine){
        at(x,y,angle,s,s,()=>{
            paint(path('M0 0Q-4 -49 91 -29Q138 -20 187 -50Q154 -4 112 9L126 -5Q65 37 5 12Z'),c,gold,1.45);
            paint(path('M2 6Q98 1 163 -30Q99 15 15 20Z'),shine);
            paint(path('M43 -3L100 -3 70 -1 55 -13Z M94 -8L148 -26 112 -10 82 14Z'),gold);
        });
    }
    function seraph(p,ult,slot,c,accent){
        const t=out(p*3.3),beat=sin(PI*p*2),s=ult?1.16:.93;
        const ivory='#fff5c9',blue='#9ee9ff';
        glow(0,-26,277,c,t*.47);
        for(let d of [-1,1])at(d*22,-12,-d*(.76-.73*t+.12*beat),d*s*t,s*t,()=>{
            for(let i=0;i<(ult?3:2);i++)for(let k=7;k>=0;k--){
                const w=i*.24;
                pinion(24+5*k,12-k*6,.73-k*.17+w,1.04+.072*k-w,i===1?ivory:paper,i===1?gold:blue);
            }
        });
        const descent=out((p-.19)*3.4);
        if(ult)for(let i=0;i<9;i++){
            const u=clamp((p-.16-.022*Math.abs(i-4))*3.25);
            const x=(i-4)*74,z=-212+371*u;
            stroke(x,-220,x,z,24,c,.31*(1-u*.4));stroke(x,-220,x,z,2,paper,.7);star(x,z,25*sin(PI*u),paper);
        }
        const b=ult?0:-.81+.59*t;
        at(0,92-380*(1-descent),b,1,1,()=>{
            arc(0,-229,89,gold,9,.91,0,TAU,.18);arc(0,-229,83,paper,2,1,0,TAU,.18);
            paint(path('M0 49L-19 -85 -14 -132 -74 -161 -11 -151 -7 -206 0 -218 7 -206 11 -151 74 -161 14 -132 19 -85Z'),paper,gold,4);
            paint(path('M0 47L-12 -117 0 -141 12 -117Z'),blue);
            star(0,-148,48,c);disc(0,-148,11,paper);
        });
        impact(0,112,(p-.45)*2.25,gold,ult?367:228);
        for(let i=0;i<19;i++){
            const u=(.21*i+p)%1,x=354*sin(41*i)+26*cos(8*u+i),y=-201+394*u;
            if(i%3===0)pinion(x,y,u*5+i,.14,paper,blue);
            else star(x,y,15*sin(u*PI),ivory,u*PI);
        }
    }
    const batSail=path('M2 -2Q17 -29 43 -21 Q32 -16 39 -3 Q24 -10 23 5 Q12 0 9 13 L1 7Z');
    function duskBat(x,y,t,s,tilt,c){
        at(x,y,tilt,s,s,()=>{
            for(const d of [-1,1])at(0,0,d*.22*sin(t),d,.52+.61*cos(t),()=>{
                paint(batSail,dark,c,1.2);
                paint(path('M1 5Q19 -27 43 -21 Q21 -27 23 5 Q16 -12 1 5Z'),'#a11542');
            });
            paint(path('M-6 -11L0 -6 6 -11 4 6 0 13 -4 6Z'),dark);
            disc(0,-3,1.9,c);
        });
    }
    function vampire_lord(p,ult,slot,c,accent){
        const red='#fa1649',wine='#730027',bloom=out(p*3.5),fall=out((p-.36)*4.4);
        const eye=slot===2 || slot===4 || slot===7;
        const r=(ult?135:109)*bloom*(1+.037*sin(p*14));
        glow(0,-8,r*2.45,red,.67);
        disc(0,-8,r,red);disc(0,-8,r*.95,wine);
        arc(0,-8,r*1.09,accent,1.2,.7);
        for(let j=0;j<3;j++)brush(0,-8,r*(1+.18*j),-p*5+j*TAU/3,1.72,10-j*3,red,.8,.98);
        if(eye || ult){
            for(const d of [-1,1])at(0,-6,0,d*bloom,bloom,()=>{
                paint(path('M-3 -21Q57 -5 108 -59 Q77 42 0 26Z'),paper,c,3);
            });
            disc(0,-7,r*.24,red);
            for(let j=0;j<3;j++)arc(0,-7,6+8*j,dark,3,1,p*12+j*1.7,PI*1.8);
            disc(0,-7,6,dark);star(-8,-19,12,paper);
        }
        if(ult){
            for(let d of [-1,1])at(d*19,-9,-d*(.64*(1-bloom)-.17*cos(p*9)),d*7*bloom,bloom*5.2,()=>{
                paint(batSail,dark,red,.7);paint(path('M2 -1Q24 -22 40 -21 Q18 -19 23 5 Q16 -7 8 11Z'),wine);
                paint(path('M2 -2Q22 -28 42 -21 L29 -18 Q20 -9 23 5 Q19 -5 19 -10Z'),red);
            });
            for(let d of [-1,1])at(67*d,-223+177*fall,0,d,1,()=>{
                paint(path('M-27 0L23 -9Q31 45 -23 122Q-5 45 -27 0Z'),paper,c,4);
                paint(path('M7 9L22 -6Q29 41 -22 119Q9 55 7 9Z'),'#ffabb7');
            });
            impact(0,62,(p-.46)*2.35,red,315);
        }else if(!eye && slot<4){
            for(let i=0;i<3;i++){
                const t=clamp((p-.18-.055*i)*4.5),x=66*(i-1);
                const u=out(t);
                stroke(x+136,-176,x+136-u*307,-176+319*u,16,red,.92);
                stroke(x+136,-176,x+136-u*307,-176+319*u,4,paper);
                star(x+136-u*307,-176+319*u,32*sin(PI*t),paper);
            }
        }else if(!eye){
            at(0,10,0,bloom,bloom,()=>{
                paint(path('M0 -110C-24 -39 -104 33 -41 74Q0 109 41 74C104 33 24 -39 0 -110Z'),red,paper,3);
                paint(path('M-11 -42Q-88 53 -13 61Q-54 47 -11 -42Z'),paper);
            });
        }
        for(let i=0;i<(ult?17:8);i++){
            const u=(p+.618*i)%1,d=i%2?1:-1;
            const x=d*(430-u*524),y=151*cos(i*31+u*4)-5;
            duskBat(x,y,u*26+i,(.33+.54*u)*(ult?1.34:1),.4*sin(u*6+i),c);
        }
        for(let j=0;j<32;j++){
            const u=(p+.297*j)%1;
            star(344*sin(j*8+u*.23),162-369*u,(j%6+4)*sin(PI*u),j%2?red:accent,j);
        }
    }
    function frost(x,y,s,t,c){
        at(x,y,t,s,s,()=>{
            for(let i=0;i<6;i++){
                g.rotate(PI/3);
                stroke(0,0,0,-30,2.9,c,.93);
                stroke(0,-16,8,-24,2.5,c);stroke(0,-16,-8,-24,2.5,c);
            }
        });
    }
    function chime(x,y,s,t){
        at(x,y,t,s,s,()=>{
            arc(0,-46,12,gold,6);disc(2,38,14,'#bc4628');
            paint(path('M-54 31 Q-33 16 -34 -18 Q-30 -45 0 -45 Q31 -45 34 -19 Q34 11 54 31 L54 38 Q0 49 -54 38Z'),'#f89c26',gold,3);
            paint(path('M-40 17Q-28 1 -29 -17 Q-21 -43 -5 -38 L-18 17Z'),paper);
            paint(path('M27 -24Q26 10 44 28 L20 30 Q28 14 20 -35Z'),'#c54922');
            paint(path('M-51 29 Q0 35 51 29 L51 36 Q0 42 -51 36Z'),gold);
            paint(path('M-4 -40 Q-50 -77 -64 -39 Q-55 -13 -4 -37 Q42 -55 45 -24 Q37 -5 -3 -33Z'),'#006542',mint,2);
            for(let i=0;i<3;i++)disc(-17+i*10,-41+6*(i%2),8,'#e91d35');
            star(29,19,16,paper);
        });
    }
    function flyingDeer(x,y,t,s){
        at(x,y,-.18,s,s,()=>{
            const p=.69*cos(t),fur='#b75426';
            for(const d of [-1,1])for(let side of [-1,1]){
                const u=side*p+d*.66;
                stroke(17*d,0,17*d+24*sin(u),24*cos(u),6,side===1?fur:'#542336');
                stroke(17*d+24*sin(u),24*cos(u),15*d+29*sin(u)-10,39*cos(u),4,gold);
            }
            paint(path('M-28 -5L-38 -20 -20 -11Q-6 -17 11 -11L25 -36 38 -39 51 -25 43 -17 31 -21Q27 17 10 11Q-30 20 -28 -5Z'),fur,gold,2.5);
            paint(path('M11 -10L24 -28 28 -18 16 6Z'),paper);
            paint(path('M30 -37L13 -48 8 -66 M21 -43L20 -60 M30 -38L30 -61 37 -69 M30 -48L43 -58'),null,gold,3.7);
            disc(35,-31,2.6,dark);disc(51,-25,6,'#ff172e');glow(51,-25,24,'#ff1542',.9);
        });
    }
    function santa(p,ult,slot,c,accent){
        const u=out(3.4*p),teal='#69ffe2',red='#ed263f';
        for(let k=0;k<34;k++){
            const t=(p+k*.329)%1;
            frost(394*cos(23*k)+35*sin(t*6+k),-204+t*397,(.12+.34*(k%7===1))*sin(PI*t),3*t,ice);
        }
        if(ult || slot===4){
            const x=-651+1345*p,y=-11+74*cos(p*5.9);
            for(let i=0;i<18;i++){
                const t=p-i*.017;
                star(-640+1345*t,-5+72*cos(t*5.9)+15*sin(i),15-i*.69,i%2?gold:teal,t);
            }
            at(x,y,-.14*sin(5.9*p),1.26,1.26,()=>{
                stroke(-3,10,164,-7,3,gold);
                for(let i=0;i<2;i++)flyingDeer(58+96*i,-6-i*7+7*sin(p*35+i),p*35+i,1.02);
                paint(path('M-140 28L-7 28Q24 28 24 9Q20 0 13 8 M-98 28L-104 10 M-41 28L-45 14'),null,gold,5);
                paint(path('M-126 -1 Q-156 -75 -89 -69 Q-26 -63 -23 -3Z'),'#056844',mint,3);
                paint(path('M-69 -54L-68 -91 -20 -91 -20 -42Z'),red,gold,3);
                stroke(-46,-90,-46,-55,9,gold);
                paint(path('M-156 -31 L-128 -32Q-57 -11 -15 -26L0 -32Q7 15 -29 15L-112 15Q-134 13 -156 -31Z'),red,gold,5);
                chime(-86,-7,.31,p*5);
            });
            const b=out((p-.37)*4.2);
            if(b>0){
                for(const d of [-1,1])chime(d*128*b,-46+26*cos(p*16),.84*b,d*.37*sin(p*17));
                chime(0,3,1.81*b,-.27*sin(p*16));
                impact(0,39,(p-.52)*2.25,gold,321);
            }
        }else if(slot===0 || slot===1){
            brush(0,16,142,p*8,3.75,29,teal,.88);
            at(0,3,.9-6.28*(1-u),u,u,axe);
            impact(0,28,2.4*(p-.28),red,243);
        }else{
            for(const d of [-1,1])chime(d*62*u,0,1.49*u,d*(.57+.31*sin(p*13)));
            star(0,38,65*pulse(p,.18,.58),paper);
        }
        for(let k=0;k<15;k++){
            const t=(p+.377*k)%1;
            star(366*sin(45*k+t*.31),159-320*t,16*sin(PI*t),k%2?teal:gold,t);
        }
    }
    function stitchedHead(x,y,s,angle,t,cloth,eye){
        at(x,y,angle,s,s,()=>{
            const trim='#441539';
            for(let d of [-1,1])at(0,0,0,d,1,()=>{
                paint(path('M31 -31 Q82 -43 70 -98 Q92 -80 92 -53 Q94 -25 47 -9Z'),dark,eye,2);
                stroke(74,-46,90,-62,5,trim);stroke(71,-32,84,-39,5,trim);
            });
            paint(path('M-62 -21 Q-56 -63 -4 -65 Q53 -67 62 -25 L55 25 Q40 59 -14 54 Q-67 54 -62 -21Z'),cloth,dark,6);
            paint(path('M-56 -35 Q-19 -10 -15 52 M13 -60 L-1 -27'),null,trim,2.8);
            for(let i=0;i<8;i++)stroke(-62+i*15,6-i%2*7,-53+i*15,17-i%2*7,3.6,trim);
            for(const d of [-1,1]){
                const x=27*d,y=-22+d*4;
                disc(x,y,22,dark);
                disc(x,y,16,trim);
                arc(x,y,18,paper,2,.8,0,PI*1.5);
                stroke(x-6,y-6,x+6,y+6,3,paper);stroke(x+6,y-6,x-6,y+6,3,paper);
                glow(x,y,31,eye,.78);
                star(x,y,10+4*sin(t),eye,t);
            }
            at(0,15,0,1,.56+.5*Math.abs(sin(t)),()=>{
                paint(path('M-41 -7 Q0 6 41 -9 Q-6 56 -41 -7Z'),dark,trim,2);
                paint(path('M-33 -4 L-24 9 -18 -2 -10 9 -2 -1 9 9 18 -2 26 6 36 -6 Q0 3 -33 -4Z'),paper);
            });
        });
    }
    function krampus(p,ult,slot,c,accent){
        const lime='#cfff4b',violet='#ff61ed',a=out(3.6*p);
        const spring=clamp((p-.21)*3.55);
        const snap=out(spring)+.36*sin(13*spring)*(1-spring);
        const top=41-124*snap;
        glow(0,top,249,violet,.42);
        for(let i=0;i<4;i++)brush(0,67,138+i*33,p*6+i*PI/2,2.5,6+i*2,i%2?violet:lime,.72,.4);
        const pack=path('M-90 -11H90L76 84 -77 84Z');
        at(0,54,.045*sin(p*34)*(1-spring),a,a,()=>{
            paint(pack,'#512863',violet,4);
            paint(path('M-15 -11H15V84H-15Z'),lime);
            for(const d of [-1,1])star(d*47,39,15,gold);
            at(-95,-12,-2.69*snap,1,1,()=>{
                paint(path('M-6 -26H195V3H-6Z'),'#941b84',accent,3);
                paint(path('M71 -26L28 -55Q45 -89 94 -32 Q135 -79 157 -50L113 -25Z'),lime,paper,3);
            });
        });
        if(spring>0){
            for(let i=0;i<7;i++){
                const y=43-i*16*snap;
                arc(2*sin(i+p*9),y,22,dark,11,1,.12,TAU*.91,.31,-.25);
                arc(2*sin(i+p*9),y,22,ice,4,1,.12,TAU*.91,.31,-.25);
            }
            stitchedHead(0,top,1.02*snap,.13*cos(18*p),p*19,slot%2?lime:'#af69db',gold);
        }
        if(ult)for(let d of [-1,1])for(let i=0;i<2;i++){
            const u=out((p-.22-i*.11)*3.5),x=d*(196+i*97+15*cos(8*p)),y=-328+(301+i*106)*u+14*sin(14*p+i);
            stroke(x-32,-234,x-14,y,2,accent,.84);
            stroke(x+14,-234,x+20,y,2,accent,.84);
            stitchedHead(x,y,.73-i*.2,d*.24*cos(i+14*p),i+17*p,i?'#f69645':'#6fe1bb',violet);
        }
        impact(0,44,(p-.29)*2.3,lime,ult?353:228);
        for(let i=0;i<(ult?22:10);i++){
            const u=clamp((p-.24-.04*(i%4))*1.7),x=sin(92*i)*391*u,y=69-(584+373*cos(i*17))*u+804*u*u;
            at(x,y,p*11+i,u,u,()=>{
                paint(path('M-24 -11L2 -23 22 -7 19 17 -9 23 -22 10Z'),dark,i%2?lime:violet,2);
                paint(path('M-22 -11L2 -23 16 -10 -3 -4Z'),'#604a76');
            });
        }
    }
    const scenes={barbarian,moon_elf,pyromancer,shadow_thief,paladin,monk,ninja,treant,gunslinger,samurai,tactician,huntress,cursed_pirate,artificer,seraph,vampire_lord,santa,krampus};
    if(Arena.installMarvelFx)Object.assign(scenes,Arena.installMarvelFx({
        g,PI,TAU,paper,dark,gold,ice,mint,clamp,out,cubic,pulse,path,at,paint,stroke,arc,disc,glow,star,brush,spray,impact,smoke
    }));
    Arena.seasonCast=(hero,slot,p,ultimate,color,accent,form=0)=>{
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
            draw(p,ultimate,slot,color,accent,form);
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
            case 'bounty': case 'reload':
                if(id==='reload')chamber(0,0,.57*size,spin,delta<0?3:0);
                else {
                    for(let i=0;i<2;i++)arc(0,0,r-i*12,gold,3);
                    for(let i=0;i<4;i++)at(0,0,i*PI/2+spin*.23,1,1,()=>stroke(r-13,0,r+16,0,3,paper));
                }
                break;
            case 'honor':case 'riposte':case 'dishonor':
                arc(0,0,r,delta>0?gold:'#fa6457',4);
                for(const d of [-1,1])katana(0,0,d*.86+.3*spin,.33*size);
                break;
            case 'advantage':case 'constrict':
                arc(0,0,r,'#ff6f4a',4);
                for(let d=0;d<4;d++)at(0,0,d*PI/2+spin*.15,1,1,()=>{
                    stroke(r-15,0,r+11,0,4,paper);
                    star(r-1,21,size*9,gold);
                });
                break;
            case 'nyra':case 'nyraDown':case 'bond':case 'bleed':
                for(let i=-1;i<=1;i++)at(i*19,0,.58,size,size,()=>{
                    paint(path('M0 -60Q-18 0 -4 58Q-1 -4 8 -40Z'),id==='bleed'?'#ff4b62':mint,paper,1);
                });
                break;
            case 'coin':case 'truce':case 'keg':case 'wither':
                if(id==='coin')doubloon(0,0,42*size,spin,gold);
                else{
                    brush(0,0,r,spin,4.84,9,id==='truce'?paper:'#f36542');
                    spray(0,0,p,id==='wither'?'#d593ff':gold,15,114);
                }
                break;
            case 'synth':case 'nano':
            case 'healBot':case 'shockBot':case 'nanoBot':
            case 'healBot2':case 'shockBot2':case 'nanoBot2':
                cog(0,0,r,spin,id==='nano'||id.startsWith('nano')?'#cbff58':ice);
                if(id.includes('Bot'))star(0,0,27*size,paper,spin);
                break;
            case 'flight':case 'glare':case 'presence':
                for(const d of [-1,1])at(0,0,0,d,1,()=>{
                    for(let i=0;i<3;i++)pinion(0,11,-.33*i+.28*cos(spin),size*.39,paper,ice);
                });
                star(0,0,24*size,gold);
                break;
            case 'blood': case 'hypnosis':
                for(let i=0;i<3;i++)arc(0,0,r*(.53+.24*i),'#ff5372',3,.89,spin+i*1.4,4.7);
                for(const d of [-1,1])duskBat(d*r,d*22*cos(spin),spin*4,size*.66,.35*d,'#ff98a6');
                break;
            case 'bell': case 'nog':
                if(id==='bell')chime(0,0,size*.73,.45*cos(spin*2));
                else{
                    arc(16,1,17,gold,4);paint(path('M-23 -19L21 -19 16 21 -18 21Z'),'#87322b',gold,3);
                    arc(-1,-18,20,paper,6,1,0,TAU,.21);
                    for(let i=0;i<3;i++)stroke(-11+i*11,-28,-11+i*11+5*cos(spin),-41,3,paper,.67);
                }
                frost(r,0,.47*size,spin,ice);frost(-r,0,.5*size,spin,ice);break;
            case 'coal':case 'gift':
            case 'doll0':case 'doll1':case 'doll2':case 'doll3':case 'doll4':case 'doll5':
                for(let i=0;i<6;i++){
                    const a=spin+i*PI/3;
                    star(r*cos(a),r*sin(a),13*size,i%2?'#bdff49':'#fa83ff',a);
                }
                if(id==='gift')arc(0,0,r,'#bdff49',3);
                break;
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
