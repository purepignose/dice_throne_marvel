'use strict';
// Per-hero silhouettes, timed to a normalized cast. All paths live in board space.
// Never advance the match, sample its RNG or use hidden cards for the illusion.
Arena.installMarvelFx=kit=>{
    const {g,PI,TAU,paper,dark,gold,ice,mint,clamp,out,cubic,pulse,path,at,paint,
           stroke,arc,disc,glow,star,brush,spray,impact,smoke}=kit;
    const {sin,cos}=Math, silver='#dce9ff',red='#ff314e',ember='#ff9226',
          teal='#40f5c2',lilac='#bc89ff',indigo='#5233d2',cyan='#4edfff';
    const ring=(r,c,w,a=1)=>arc(0,0,r,c,w,a);
    function bolt(x,y,u,v,phase,c,amp=24,width=3){
        const dx=u-x,dy=v-y,len=Math.max(1,Math.hypot(dx,dy));
        const z=new Path2D();
        z.moveTo(x,y);
        for(let k=1;k<12;k++){
            const f=k/12, d=amp*sin(k*17.342+Math.floor(phase*23)*11.4+u*.6)*sin(PI*f);
            z.lineTo(x+f*dx-d*dy/len,y+f*dy+d*dx/len);
        }
        z.lineTo(u,v);
        paint(z,null,c,width*5,.19);paint(z,null,c,width*2.1,.74);paint(z,null,paper,width);
    }
    function spokes(n,r,turn,fn){
        for(let i=0;i<n;i++){
            const a=turn+TAU*i/n;
            at(r*cos(a),r*sin(a),a,1,1,()=>fn(i));
        }
    }
    function streaks(t,c,count=48,reach=420){
        const s=pulse(t,0,1);
        if(s<=0)return;
        spokes(count,0,.32,i=>{
            const d=reach*(.12+.84*out(t))*(.42+(i*19%31)/43);
            stroke(d,0,d+s*(i%4===0?112:24),0,i%4===0?4:1,i%3?c:paper,s*.67);
        });
    }
    const shard=path('M-7 -4L24 0 -9 6 -3 0Z');
    function shatter(t,c,n=28,reach=325){
        if(t<=0||t>=1)return;
        for(let i=1;i<=n;i++){
            const a=i*2.4,d=reach*out(t)*(.3+(i*37%50)/58),s=(.33+i%5*.29)*sin(PI*(t**.66));
            at(d*cos(a),d*.56*sin(a)+t*t*98,a+t*(i%2?4:-4),s,s,()=>paint(shard,i%5?c:paper));
        }
    }
    function hammer(x,y,b,s){
        at(x,y,b,s,s,()=>{
            // Leather wrap, steel end caps and the leather loop move as one.
            paint(path('M0 154 Q-7 217 25 184 Q39 159 0 146'),null,'#af7545',6);
            stroke(0,10,0,150,24,'#192343');
            stroke(0,18,0,155,17,'#94452e');
            for(let i=0;i<9;i++)stroke(-9,45+i*12,9,40+i*12,5,i%2?gold:silver);
            stroke(-11,153,11,153,9,silver);
            paint(path('M-92 -43L-77 -59 69 -59 92 -39 92 14 75 35 -72 35 -92 17Z'),'#263859',ice,4);
            paint(path('M-88 -40L-74 -54 68 -54 86 -39Z M-65 -34H59V22H-65Z'),'#557ea5');
            paint(path('M-76 -53L-63 -36 -63 22 -76 31 -89 14 -89 -38Z M68 -53 L86 -38 88 12 70 30 60 21 60 -35Z'),silver);
            paint(path('M-60 -33L30 -33 -41 21 -60 21Z M-8 20 L45 -29 57 -5 57 20Z'),ice,null,0,.36);
            paint(path('M-30 -6 L-14 -26 3 -1 19 -26 34 -7 0 14Z'),dark,ice,3);
            stroke(-75,31,75,31,4,cyan);
        });
    }
    function thor(p,ult,slot,c){
        const chain=slot===1||slot===2||slot===3;
        const strike=ult ? .46 : .38,fall=out(p/strike),flash=clamp((p-strike)/.49);
        const x=chain?0:(ult?-75:-404)*(1-fall);
        const y=-47-(1-fall)*(ult?282:88)+18*sin(PI*flash);
        const a=ult?-.64:chain?0:.53;
        for(let i=0;i<(ult?6:3);i++){
            const bx=sin(i*4+1.4)*365;
            bolt(bx,-223,x,y,1.3*p+i,cyan,32+8*i,i%2?2:4);
        }
        for(const d of [-1,1]){
            const q=out((p-.29)*4);
            if(ult||chain){
                bolt(x,y,q*301*d,63+35*sin(p*17),p+3*d,ice,29,3);
                star(q*301*d,63+35*sin(p*17),47*pulse(p,.23,.71),paper,p);
            }
            brush(0,38,158+58*flash,d*PI/2+4*p,2.3,8,c,.7,.42);
        }
        if(ult)streaks(flash,cyan);
        glow(x,y,185,c,.76);
        hammer(x,y,a+(1-fall)*PI*2.1,(ult?1.18:.95)*out(p*6));
        impact(x,y+23,flash,c,ult?351:227);
        star(x-57,y-42,43*fall,paper,p*3);
    }
    function crosshair(r,c,p){
        for(let i=0;i<4;i++)arc(0,0,r,c,3,.85,PI*i/2+.09,1.38);
        spokes(4,0,0,()=>{
            stroke(r*.56,0,r*1.18,0,3,c);
            stroke(r*.91,-8,r*.91,8,3,c);
        });
        spokes(32,r*.79,p,i=>stroke(0,0,i%4?5:11,0,2,c,.72));
    }
    const hour=path('M-56 -85H56L13 -1 56 85H-56L-13 -1Z');
    function widow(p,ult,slot,c){
        const hack=[1,2,3].includes(slot), lock=out(p*3.7), t=clamp((p-.42)*2.15);
        const scan=326-646*lock;
        if(hack||ult){
            for(let i=0;i<11;i++)stroke(scan+3*i,-160,scan+3*i,159,i?3:6,red,.76-i*.069);
            for(let i=0;i<34;i++){
                const x=(i*123%660)-327,y=i*79%280-139;
                stroke(x,y,x+14,y,2,c,.22+.22*sin(23*p+i));
            }
        }
        crosshair(237-94*lock,c,p*.72);
        for(const d of [-1,1]){
            const shake=12*sin(35*p)*pulse(p,.33,.31);
            at(d*(315-315*lock+shake),0,d*(1.28-.56*lock),1,1,()=>{
                stroke(0,-184,0,173,23,dark);
                stroke(0,-179,0,73,13,'#6487b5');
                stroke(-4,-178,-4,66,3,silver);
                for(let n=0;n<7;n++)stroke(-7,88+n*12,7,88+n*12,6,'#894563');
                stroke(-10,81,10,81,9,red);
                if(ult||!hack)bolt(0,-184,0,-16,p+d,ice,13,2);
                star(0,-175,29,ice,p*4);
            });
        }
        const scale=out((p-.23)*5)*(ult?1.13:.72);
        glow(0,0,181,c,.67);
        if(ult)spokes(8,94,.4,i=>{
            paint(path('M-42 7L43 -12 78 -42 149 -48 85 -20 63 7 0 25Z'),dark,red,2,.8);
        });
        at(0,0,0,scale,scale,()=>{
            disc(0,0,99,'#180e20');ring(99,c,5);
            paint(hour,red,paper,3);
            paint(path('M-38 -69H37L4 -9Z M-38 67H37L0 15Z'),'#7d0e30');
        });
        shatter(t,red,25,335);
        if(ult)impact(0,1,t,c,297);
    }
    function magicWheel(t,r,c,detail){
        arc(0,0,r,c,3);arc(0,0,r-6,gold,1);arc(0,0,r*.77,c,2);
        const n=detail?32:16;
        spokes(n,r*.875,t,i=>{
            if(i%3===0)paint(path('M-9 -5L7 -5 0 4 9 7 M-9 5L0 0'),null,gold,2);
            else if(i%3===1)paint(path('M-8 -5L6 0 -9 6 M1 -6L0 5'),null,c,2);
            else paint(path('M-7 5L-8 -6 6 -3 -2 6Z'),null,paper,1.5);
        });
        for(const sign of [-1,1])at(0,0,sign*(t+.24),r/165,r/165,()=>{
            paint(path('M-90 -90H90V90H-90Z M0 -125 L125 0 0 125 -125 0Z'),null,c,2.5);
            spokes(8,126,0,()=>disc(0,0,4,gold));
        });
    }
    function strange(p,ult,slot,c){
        const q=out(p*3),bound=slot===4,t=clamp((p-.4)*2);
        if(bound||ult){
            for(const d of [-1,1]){
                for(let i=0;i<3;i++){
                    const y0=-74+i*74;
                    const curl=new Path2D();
                    curl.moveTo(424*d,y0-30*d);
                    curl.bezierCurveTo(244*d,-162*d+y0,161*d,151*d-y0,(424-520*q)*d,y0);
                    paint(curl,null,'#a4163a',18,.87);
                    paint(curl,null,'#ff6c46',7);
                    paint(curl,null,gold,2);
                }
            }
        }
        if(ult){
            const r=175*q;
            for(let i=0;i<68;i++){
                const a=2.4*i+1.14*p,s=(i%9/9+p*2)%1;
                stroke((r+56*s)*cos(a),(r+56*s)*sin(a),
                       (r+60*s)*cos(a-.088),(r+60*s)*sin(a-.088)+37*s*s,1+i%3,i%2?ember:gold,1-s);
            }
        }
        const r=ult?165:129;
        at(0,0,0,q,q,()=>{
            disc(0,0,r,'#221528',.94);
            magicWheel(1.22*p,r,ember,ult);
            ring(r*.61,c,2,.8);
            const open=.07+.96*out((p-.18)*3.6);
            at(0,0,0,ult?1:.74,open*(ult?1:.74),()=>{
                paint(path('M-114 0Q-10 -117 114 0Q10 117 -114 0Z'),'#042337',gold,7);
                paint(path('M-95 0Q-3 -85 95 0Q3 85 -95 0Z'),ice);
                disc(0,0,45,dark);ring(38,teal,4);
                spokes(19,33,p*2,()=>stroke(0,0,-10,0,2,mint));
                disc(0,0,22,'#00342e');
                disc(3,-4,13,mint);star(1,-8,24,paper,.4);
            });
        });
        if(ult){
            for(const d of [-1,1])at(d*(152+133*out(t)),0,d*p*2,.58*q,.58*q,()=>{
                disc(0,0,128,'#201128',.85);magicWheel(-2*p,126,c,false);
                star(0,0,41,ice,1.2-p);
            });
            glow(0,0,148,mint,.38);streaks(t,gold,27);
        }
    }

    function silk(r,n,c,a){
        spokes(n,0,.12,i=>{
            const da=TAU/n;
            stroke(0,0,r,0,2,c,a);
            for(let j=1;j<=5;j++){
                const d=r*j/5;
                const section=new Path2D();
                section.moveTo(d,0);
                section.quadraticCurveTo(.81*d*cos(da*.5),.81*d*sin(da*.5),d*cos(da),d*sin(da));
                paint(section,null,c,j===5?2.3:1.5,a);
            }
        });
    }
    function spider(x,y,s,angle){
        at(x,y,angle,s,s,()=>{
            for(const d of [-1,1])at(0,0,0,d,1,()=>{
                const legs=path('M5 -22L56 -72 85 -141 76 -61 22 -9 95 -48 138 -91 106 -28 24 1 102 20 142 79 91 39 18 14 67 81 72 145 51 89 6 40Z');
                paint(legs,dark,'#180f25',12);paint(legs,red,red,3);
                stroke(21,-19,54,-58,2,paper);
            });
            paint(path('M-17 -68L0 -54 17 -68 35 -24 26 -7 39 24 0 94 -39 24 -26 -7 -35 -24Z'),dark,red,5);
            for(const d of [-1,1])at(0,0,0,d,1,()=>{
                paint(path('M7 -13 Q3 -27 29 -47 Q25 -7 7 -13Z'),paper);
                paint(path('M4 12 26 4 29 25 4 66Z'),'#cf1838');
            });
        });
    }
    function miles(p,ult,slot,c){
        const q=out(p*3),hit=clamp((p-.36)*1.91),electric=ult||slot===5;
        const spin=.18*sin(p*4)*(1-hit);
        for(const side of [-1,1]){
            const x=side*415,y=-214;
            for(let k=0;k<5;k++)stroke(x,y+(k-2)*20,x*(1-q),y*(1-q),k===2?5:1.5,silver,.83);
        }
        at(0,0,spin,1,.71,()=>silk((ult?383:236)*q,12,silver,.82));
        if(electric){
            for(let i=0;i<7;i++)bolt(0,0,409*cos(i*2.4),226*sin(i*2.4),p+i,gold,32,3);
            impact(0,14,hit,gold,358);
        }
        const s=(ult?1.09:slot===3 ? .53:.79)*out((p-.12)*3.6);
        glow(0,0,166,c,.8);
        spider(0,-119*(1-q),s,-.24+spin);
        if(ult)shatter(hit,gold,27);
    }

    function honeycomb(x,y,r,a,c){
        at(x,y,0,r,r,()=>{
            paint(path('M0 -1L.866 -.5V.5L0 1 -.866 .5V-.5Z'),'#231154',c,.052,a);
        });
    }
    function claw(t,c,d){
        if(t<=0)return;
        const q=out(t*2.55),glint=pulse(t,0,.86);
        at(d*65+38,-14,-.22,1,1,()=>{
            const curve=new Path2D();
            curve.moveTo(149,-139);
            curve.quadraticCurveTo(133-80*q,-137+134*q,149-333*q,-139+276*q);
            curve.quadraticCurveTo(119-111*q,-137+118*q,149,-139);
            paint(curve,'#7237e9',c,11);
            paint(curve,silver,paper,3);
            star(149-333*q,-139+276*q,58*glint,paper,.91);
            spray(149-333*q,-139+276*q,t,lilac,14,96);
        });
    }
    function panther(p,ult,slot,c){
        const q=out(p*3.6),t=clamp((p-.36)*1.96),burst=slot===-2;
        const absorb=slot===1||slot===6;
        for(let x=-6;x<=6;x++)for(let y=-3;y<=3;y++){
            const u=x*54+(y%2)*27,v=y*47,dist=Math.hypot(u,v);
            let a=pulse(p-dist/1440,0,.72);
            if(a>.04)honeycomb(u,v,29,(absorb ? .92:.64)*a,lilac);
        }
        if(ult||absorb||burst){
            for(let i=0;i<3;i++){
                const f=(1+i/3+1.42*p)%1, rad=absorb?1-f:f;
                arc(0,8,309*rad,c,9*(1-f)+1,1-f,0,TAU,.61,-.12);
            }
            const size=(burst ? .83:1)*q;
            at(0,-32,0,size,size,()=>{
                for(const d of [-1,1])at(0,0,0,d,1,()=>{
                    paint(path('M0 -56L46 -58 93 -97 86 -23 67 67 0 118Z'),'#18112c',lilac,4);
                    paint(path('M13 -29L82 -79 78 -23 52 39 0 72Z'),'#311d63',indigo,3);
                    paint(path('M5 2Q34 -14 68 -11L41 18 21 15Z'),paper);
                    paint(path('M1 43L29 70 10 87 0 85Z'),lilac);
                    paint(path('M46 43L62 23 51 64 27 80Z'),silver);
                });
            });
            shatter(t,lilac,46);
            glow(0,27,229,c,.38+.4*pulse(p,.28,.62));
        }
        if(!absorb && !burst)for(let i=-1;i<=1;i++)
            claw(clamp((p-(ult ? .43:.09)-(i+1)*.063)*2.4),c,i);
        if(ult||burst)impact(0,103,t,lilac,346);
    }
    const ruby='#ff2467',pink='#ff99d1';
    function hexDie(x,y,s,b,n){
        at(x,y,b,s,s,()=>{
            paint(path('M-53 -34L-24 -62 55 -48 35 -20Z'),'#ff80b9',pink,2);
            paint(path('M35 -20L55 -48 48 33 23 59Z'),'#850d4a',pink,2);
            paint(path('M-53 -34L35 -20 23 59 -63 45Z'),'#380826',pink,3);
            for(let i=0;i<n;i++){
                const u=(i%2?1:-1)*21,v=-20+Math.floor(i/2)*23;
                if(i===n-1 && n%2)disc(-14,11,7,paper);
                else disc(-14+u-v*.13,11+v+u*.15,7,pink);
            }
        });
    }
    function hexCrown(t,s){
        at(0,0,0,s,s,()=>{
            for(const d of [-1,1])at(0,0,0,d,1,()=>{
                paint(path('M0 -43 Q45 -65 133 -158 Q152 -57 113 -22 Q92 7 107 58 L51 101 81 35 Q43 45 0 109 L0 61 Q33 -5 82 -26 L84 -61 0 40Z'),'#5b092c',ruby,6);
                paint(path('M0 -40L124 -143 75 -66 0 34Z M108 -24Q73 6 100 55L66 85Q113 7 74 29Z'),ruby);
                paint(path('M5 -41L122 -140 59 -68Z M81 -35 L127 -105 97 -30 84 -10Z'),pink);
                paint(path('M15 48 Q40 -4 73 -11 Q57 37 15 48Z'),paper);
                stroke(9,-28,29,-40,2,pink);
            });
            paint(path('M0 -58L26 -20 0 26 -26 -20Z'),'#930137',pink,3);
            star(0,-20,29+9*sin(18*t),paper,.14);
        });
    }
    function witch(p,ult,slot,c){
        const q=out(p*3.2),t=clamp((p-.33)*1.73),dice=ult||slot===3||slot===5;
        const s=ult?1:.7;
        for(let i=0;i<6;i++){
            const a=(i%2?-1:1)*(5*p+1.06*i);
            brush(0,5,(145+i*29)*q,a,2.3,9+i%4,i%2?ruby:c,.85,.57);
            const r=157+29*i;
            star(r*q*cos(a),5+r*q*.57*sin(a),12,silver,a);
        }
        if(dice){
            for(let i=0;i<(ult?6:3);i++){
                const a=TAU*i/(ult?6:3)+p*3.61;
                const r=(126+128*q+57*t);
                hexDie(r*cos(a),r*.46*sin(a),(.38+.09*sin(a))*q,2*a,(i+1));
            }
        }
        if(slot===2 && !ult){
            for(const d of [-1,1])at(0,25,0,d*q,q,()=>{
                paint(path('M0 -71Q63 -110 152 -90L169 91Q57 69 0 113Z'),'#340828',ruby,8);
                for(let i=0;i<7;i++)stroke(28,-49+20*i,112+i%3*10,-60+20*i,5,pink,.8);
            });
        }
        glow(0,0,183,ruby,.78);
        if(ult||slot===5)hexCrown(p,q*s);
        else{
            disc(0,0,70*q,ruby,.66);ring(76*q,pink,4);
            spokes(6,68*q,-4*p,i=>star(0,0,23,paper,p+i));
            star(0,0,68*q,paper,p);
        }
        if(ult)for(let i=0;i<5;i++){
            const a=i*2.4;
            bolt(66*cos(a),42*sin(a),405*cos(a),205*sin(a),p+i,ruby,18,1.65);
        }
        shatter(t,pink,41,371);
    }
    function novaStar(x,y,s,angle){
        at(x,y,angle,s,s,()=>{
            spokes(8,0,0,i=>{
                const outer=i%2?104:145;
                at(0,0,0,outer/145,1,()=>{
                    paint(path('M12 -29L143 0 12 29Z'),'#fa871b',gold,4);
                    paint(path('M0 -22L142 0 2 6Z'),paper);
                    paint(path('M22 12L86 6 9 25Z'),'#c1401d');
                });
            });
            disc(0,0,37,paper);ring(31,ember,3);disc(0,0,23,gold);
            star(0,0,32,paper,0);
        });
    }
    function captain(p,ult,slot,c){
        const q=out(p*2.4),bang=clamp((p-.39)*2),flight=slot===4||slot===6;
        const land=flight?269:0;
        for(const d of [-1,1]){
            const x=land+d*335*(1-q),y=103*sin(q*PI)*d;
            for(let i=-4;i<=4;i++){
                const cut=Math.abs(i);
                stroke(x+i*8,y+10*i,470*d,74*i-85*d,22-cut*5,i%2?red:c,.7);
                stroke(x,y+10*i,470*d,74*i-85*d,4-cut*.65,i%2?gold:paper,.79);
            }
            glow(x,y,141,ember,.96);
            if(ult)novaStar(x,y,.55,d*p*3);
        }
        const scale=(ult?1.01:.65)*out((p-.25)*4);
        glow(land,0,235,gold,.52);
        if(ult){
            streaks(bang,ember,60);
            for(const d of [-1,1])for(let i=0;i<2;i++)arc(0,0,149+34*i,gold,3-i,.78,0,TAU,.41,d*(.63+sin(6*p)*.32));
            for(const d of [-1,1]){
                const a=(d<0?PI:0)+6*p;
                novaStar(218*cos(a),133*sin(a),.32*scale,-a);
            }
        }
        novaStar(land,0,scale,.785*(1-q));
        impact(land,65,bang,gold,ult?362:239);
        star(land,0,65*pulse(p,.36,.39),paper,p*1.6);
    }
    const royal='#ffdc73',jade='#43efa0';
    function trickCard(x,y,angle,s,w,seal){
        at(x,y,angle,s*w,s,()=>{
            paint(path('M-63 -99H63Q72 -99 72 -90V90Q72 99 63 99H-63Q-72 99 -72 90V-90Q-72 -99 -63 -99Z'),'#073334',royal,5);
            paint(path('M-50 -84H50L59 -75V75L50 84H-50L-59 75V-75Z M0 -72L52 0 0 72 -52 0Z'),'#121427',jade,2);
            for(const d of [-1,1])at(0,0,0,d,d,()=>{
                paint(path('M-57 -52L-56 -82 -26 -83 -40 -75Z'),gold);
                star(-44,-65,13,jade,.22);
            });
            if(seal){
                arc(0,-8,22,gold,7,1,PI,PI);
                paint(path('M-32 -6H32V39H-32Z'),gold);
                stroke(0,9,0,25,7,dark);disc(0,8,7,dark);
            }else{
                paint(path('M-46 0 Q0 -58 46 0 Q0 58 -46 0Z'),'#157f52',mint,2);
                disc(0,0,16,dark);star(0,0,13,gold);
            }
        });
    }
    function diadem(s){
        at(0,13,0,s,s,()=>{
            for(const d of [-1,1])at(0,0,0,d,1,()=>{
                paint(path('M2 -30L34 -60 Q102 -103 100 -170 Q139 -74 58 -21 L51 41 7 77 33 23 14 -10Z'),'#b07923',royal,4);
                paint(path('M19 -34Q106 -91 100 -166 Q112 -90 28 -17Z M44 9L53 -14 48 39 18 65Z'),paper);
            });
            paint(path('M0 12L-60 -41 0 -25 60 -41Z'),royal);
            star(0,-22,21,mint);
        });
    }
    function loki(p,ult,slot,c){
        const q=out(p*3.9),flip=clamp((p-.21)*2.5),seal=slot===5||slot===6;
        for(let i=0;i<30;i++){
            const t=(i*.683+p)%1, x=sin(i*11)*347+sin(p*8)*25;
            const y=176-362*t;
            star(x,y,(4+i%4*3)*sin(PI*t),i%3?jade:royal,p+i);
        }
        for(const d of [-1,1]){
            brush(0,42,301*q,d*PI/2+p*6,3.8,10,c,.8,.38);
            const x=d*(ult?221:167)*q;
            const a=cos(flip*PI+d*.24);
            glow(x,37,128,jade,.5);
            trickCard(x,23,.31*d,q*.93,Math.abs(a)+.018,seal||(ult && a<0));
        }
        glow(0,33,202,c,.52);
        trickCard(0,37,0,1.21*q,Math.abs(cos(flip*PI))+.02,seal);
        if(ult||slot===4){
            const s=out((p-.32)*4)*(ult?1.03:.83);
            diadem(s);
            shatter(clamp((p-.39)*1.9),jade,28,295);
        }
        impact(0,119,clamp((p-.37)*1.79),c,271);
    }
    Arena.hammerTrail=(x,y,size,angle,t,returning)=>{
        const k=size/204,view=angle*PI/180;
        glow(x,y,size*.93,returning?mint:cyan,.57);
        for(const s of [-1,1]){
            const b=view+s*PI*.6;
            bolt(x,y,x+size*.91*cos(b),y+size*.67*sin(b),t+s,returning?mint:ice,8,1.3);
        }
        hammer(x+sin(view)*k*30,y-cos(view)*k*30,view,k);
        return 1;
    };
    Arena.marvelToken=(id,x,y,p,delta,compact)=>{
        if(p<=0||p>=1)return 1;
        const t=sin(p*PI),k=(compact ? .57 : .84)*t,spin=(delta>0?1:-1)*p*5;
        g.save();
        try{
            g.translate(x,y);g.scale(k,k);g.globalAlpha=t;
            switch(id){
            case 'bolt':case 'break':case 'hammer':
                for(let i=0;i<5;i++){
                    const a=spin*.48+TAU*i/5;
                    bolt(20*cos(a),20*sin(a),84*cos(a),84*sin(a),p+i,cyan,13,2);
                }
                break;
            case 'bomb1':case 'bomb2':case 'covert':case 'agile':
                crosshair(65,red,spin);
                stroke(-73,58*sin(spin),73,58*sin(spin),4,red);
                break;
            case 'foresight':case 'again':case 'bands':
                magicWheel(spin*.6,79,id==='bands'?red:ember,false);
                break;
            case 'combo':case 'stealth':case 'web':
                silk(91,8,silver,.88);
                if(id==='combo')bolt(-54,46,53,-45,p,gold,8,2.1);
                break;
            case 'kinetic_energy':case 'vibranium_suit':
                spokes(6,57,spin*.26,()=>honeycomb(0,0,29,.95,lilac));
                if(delta<0)shatter(p,lilac,13,137);
                break;
            case 'prob':case 'twist':case 'magic':case 'blast':
                spokes(3,58,spin,i=>hexDie(0,0,i+spin,.26,2*i+1));
                arc(0,0,68,ruby,4);
                break;
            case 'beam':case 'flare':case 'light':
                novaStar(0,0,.68,p);glow(0,0,77,ember,.77);
                if(id==='beam'&&delta<0 && !compact){
                    const end=x<720?680:-680;
                    stroke(0,0,end,0,17,ember,.55);stroke(0,0,end,0,4,paper);
                }
                break;
            case 'illusion':case 'trick':case 'seal':
                for(const d of [-1,1])trickCard(d*56,0,.37*d,.41,1,id==='seal');
                break;
            default:return 0;
            }
        }finally{g.restore();}
        return 1;
    };
    return {thor,black_widow:widow,doctor_strange:strange,miles_morales:miles,black_panther:panther,
            scarlet_witch:witch,captain_marvel:captain,loki};
};
