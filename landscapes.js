'use strict';
// Draw each panorama once in a fixed coordinate system. No input or game RNG involved.
(()=>{
    const cache=new Map();
    function paint(id,primary,accent){
        const art=document.createElement('canvas');
        art.width=1536;art.height=246;
        const g=art.getContext('2d'), dark='#0b0b1b', near='#17132a', shine='#fff3cc';
        function shape(path,color,opacity=1){
            g.globalAlpha=opacity;g.fillStyle=color;g.fill(new Path2D(path));g.globalAlpha=1;
        }
        function dot(x,y,r,c,a=1){
            g.beginPath();g.arc(x,y,r,0,2*Math.PI);g.fillStyle=c;
            g.globalAlpha=a;g.fill();g.globalAlpha=1;
        }
        function rect(x,y,w,h,c){
            g.fillStyle=c;g.fillRect(x,y,w,h);
        }
        function place(x,y,s,fn){
            g.save();g.translate(x,y);g.scale(s,s);fn();g.restore();
        }
        function sky(c,low){
            const b=g.createLinearGradient(0,0,0,238);
            b.addColorStop(0,dark);b.addColorStop(.62,c);b.addColorStop(1,low);
            rect(0,0,1536,246,b);
        }
        function ridge(h,f,color){
            let d='M0 246';
            for(let x=0;x<=1570;x+=22)
                d+=' L'+x+' '+(h+(Math.sin(x*.023+f)+Math.sin(x*.013+2*f)*.7+Math.cos(x*.127)*.31)*25);
            shape(d+' L1536 246Z',color);
        }
        sky(primary,accent);
        if(id==='gunslinger'){
            sky('#b25b40','#eda950');
            dot(1235,110,71,'#ffbf5d');dot(1235,110,55,shine);
            for(let k=0;k<7;k++)rect(1120,119+8*k,239,k*.9,'#e2974a');
            ridge(164,1,'#7f3749');
            for(const [x,y,s] of [[43,21,1.2],[926,61,.93],[1295,80,.8],[1430,29,1.5]]){
                place(x,y,s,()=>{
                    shape('M-65 197L-29 131 7 117 13 64 25 68 34 6 68 0 73 15 82 21 86 97 119 103 159 199Z','#442039');
                    shape('M33 6 67 0 48 10 36 71 29 95Z M13 64 24 70 19 110 89 112 7 117Z','#cf6b40');
                });
            }
            ridge(199,3,near);
            for(const [x,y,s] of [[150,0,1.1],[305,36,.8],[1100,69,.69],[1380,31,.94]]){
                place(x,y,s,()=>{
                    shape('M-9 246V160Q-47 155 -47 108V94Q-38 76 -32 94V124Q-30 143 -9 141V60Q1 42 9 60V108Q27 106 26 89V75Q33 58 41 75L40 94Q36 126 9 126V246Z',dark);
                });
            }
        }
        if(id==='samurai'){
            sky('#bf4739','#ffb732');
            dot(1175,126,89,'#ffd177');
            ridge(137,4,'#74293e');ridge(178,1,near);
            for(const [x,y,s] of [[58,48,.68],[941,47,.69],[1279,9,1]]){
                place(x,y,s,()=>{
                    shape('M0 42Q118 69 247 42L220 72 204 73 209 246H186L181 78H67L62 246H38L41 74 22 69Z',dark);
                    rect(18,97,208,10,dark);rect(116,65,12,38,dark);
                    rect(40,76,5,127,'#ad3c37');rect(181,76,4,127,'#ad3c37');
                });
            }
        }
        if(id==='tactician'){
            sky('#344c69','#ff7653');dot(1316,134,66,'#ffc293');ridge(163,6,'#544051');
            for(let i=0;i<9;i++)place(45+i*173,190+9*Math.cos(i*1.34),.8+.4*(i%2),()=>{
                shape('M-66 35L-30 -8 -15 -12 -8 -64 4 -67 8 -48 9 -12 22 -10 28 -40 38 -41 42 -6 72 23Z',near);
                rect(-6,-126,4,85,dark);shape('M-2 -125Q21 -115 48 -122L29 -103 50 -94Q22 -86 -2 -94Z','#cb3e39');
                dot(0,-128,3,shine);
            });
            ridge(206,3,dark);
        }
        if(id==='huntress'){
            sky('#285440','#f7ce73');dot(1320,100,69,'#ffee9b');ridge(149,8,'#37432e');
            for(let i=0;i<19;i++)place(i*89,248,.86+.12*Math.sin(i*4),()=>{
                shape('M-33 5Q4 -94 -18 -289L6 -295Q42 -81 14 -30L43 5Z',near);
                shape('M-20 -115Q-74 -139 -83 -96Q-53 -92 -20 -115Q-27 -193 -83 -201Q-68 -154 -20 -115 M13 -184Q24 -257 87 -279Q71 -214 13 -184Z',dark);
            });
            for(let i=0;i<73;i++)dot(i*97%1511,24+i*23%180,1+i%3,'#daf852',.69);
            shape('M1197 207Q1221 156 1246 158Q1328 130 1352 170L1388 138 1420 122 1425 92 1401 108Q1385 94 1361 105L1339 86 1341 127 1320 147 1252 143Q1210 136 1182 130L1204 148 1229 151 1188 190Z',dark);
            for(let i=0;i<2;i++)dot(1363+i*30,121,4,'#ccff43');
        }
        if(id==='cursed_pirate'){
            sky('#58285d','#fa7758');dot(1306,100,74,'#ffd681');
            rect(0,158,1536,92,'#2b173d');
            for(let i=0;i<46;i++)rect(1250+Math.cos(i*27)*37,159+i*2,80*(.4+Math.sin(i)**2),1,'#d36671');
            for(let x of [176,986,1360])place(x,163,x>1200?1:.68,()=>{
                shape('M-117 -27Q-71 -11 65 -24L111 -34 77 1 -72 3Z',dark);
                for(let k=-1;k<=1;k++){
                    let h=k===0?139:98;
                    rect(k*54,-h,4,h,dark);
                    place(k*54,-h,.84,()=>{
                        shape('M1 17Q14 64 49 81L-26 83Q-5 42 1 17M-2 1L-46 -3 -38 14 -10 11Z',near);
                        dot(-26,5,5,shine);rect(-29,5,6,7,shine);
                    });
                    dot(k*54,-11,3,accent);
                }
            });
            ridge(220,4,dark);
        }
        if(id==='artificer'){
            sky('#204774','#f1a052');ridge(160,2,'#223456');
            for(let i=0;i<26;i++)place(34+i*62,218,.64+.36*Math.cos(i*2),()=>{
                rect(-26,-138,51,172,dark);rect(-12,-175,26,47,dark);
                rect(-5,-195,10,20,dark);dot(0,-195,4,primary);
                for(let y=0;y<6;y++)rect(-17,-122+y*18,y%2?12:33,5,accent);
            });
            for(let [x,y,r] of [[1143,151,51],[1260,100,64],[1398,163,94],[1510,51,52]]){
                place(x,y,r/86,()=>{
                    for(let i=0;i<16;i++){g.rotate(Math.PI/8);rect(60,-9,27,18,dark);}
                    dot(0,0,70,dark);dot(0,0,52,'#37476b');
                    for(let i=0;i<6;i++){g.rotate(Math.PI/3);rect(0,-5,54,10,dark);}
                    dot(0,0,24,dark);dot(0,0,12,primary);
                });
            }
        }
        if(id==='seraph'){
            sky('#497799','#ffcb6f');dot(1325,91,68,shine);
            for(let x=32;x<1536;x+=64)place(x,223,.56+.4*Math.cos(x*.113),()=>{
                shape('M-25 0V-119H-16V-147H-9L0 -223 9 -147H16V-119H25V0Z','#243352');
                rect(-8,-112,16,68,accent);rect(-2,-112,4,68,near);
            });
            for(let x=0;x<1598;x+=32)dot(x,199+14*Math.cos(x*.038),15+x%31,'#88b1c4',.68);
            for(let x=0;x<1620;x+=47)dot(x,232+12*Math.sin(x*.032),33+x%36,'#e1cbc0',.69);
        }
        if(id==='vampire_lord'){
            sky('#762044','#ec8284');
            dot(1345,89,74,'#ffd4b3');dot(1345,89,68,'#ff5362');
            ridge(168,9,'#471632');
            for(let i=0;i<18;i++)place(1180+i*21,49+Math.sin(i*7)*31,i%4*.16+.41,()=>{
                shape('M-23 -7Q-12 -12 0 1Q10 -11 23 -7Q7 -6 0 7Q-7 -7 -23 -7',near);
            });
            const tower='M-25 0L-24 -65 -31 -75 -20 -75 0 -149 20 -75 31 -75 24 -66 25 0Z';
            for(let x of [110,1048,1432])for(let i=-2;i<3;i++)place(x+42*i,208,1.19-Math.abs(i)*.25,()=>{
                shape(tower,dark);
                for(let k=-1;k<2;k++)rect(k*10-1,-61,3,17,'#f96568');
            });
            ridge(213,4,dark);
        }
        if(id==='santa'){
            sky('#197563','#c0d8ea');
            dot(1322,71,46,'#feeed4');
            for(let i=0;i<117;i++)dot((i*131)%1535,15+(i*49)%161,1+i%3*.52,'#d5fffe',.71);
            ridge(163,1,'#123350');ridge(194,3,'#9ac9da');
            for(let i=0;i<16;i++)place(i*102,217,.71+.27*Math.sin(18*i),()=>{
                shape('M-52 -17L-31 -60 -45 -59 -19 -99 -33 -95 0 -172 35 -97 18 -102 43 -58 30 -62 54 -17Z','#113137');
                shape('M-29 -101L0 -173 33 -98 8 -118 -7 -111 -11 -117Z','#d3fbf5');
                for(let j=0;j<4;j++)dot(Math.sin(j*4+i)*21,-32-j*21,3,j%2?primary:shine);
            });
            place(1377,202,1,()=>{
                rect(-49,-71,100,72,'#622332');rect(25,-110,17,51,near);
                shape('M-71 -59L0 -124 71 -59Z','#e83948');shape('M-82 -57L0 -133 82 -57 60 -60 0 -113 -60 -60Z',shine);
                for(let i=-2;i<2;i++)rect(5+i*21,-49,13,19,'#ffba65');
                for(let i=-5;i<6;i++)dot(i*12,-63,3,i%2?accent:'#fff');
            });
            ridge(221,6,'#cdecee');
        }
        if(id==='krampus'){
            sky('#4b225f','#f284ee');
            dot(1396,88,76,'#d9ee57');
            dot(1362,69,65,'#52265e');
            ridge(161,3,'#351b46');
            for(let i=0;i<16;i++)place(31+i*105,215,.8+(i%3)*.18,()=>{
                shape('M-17 0L-8 -96 -33 -103 -54 -148 -18 -111 -8 -113 -22 -157 -36 -176 -8 -164 0 -137 23 -192 9 -120 49 -152 25 -114 9 -97 13 0Z',dark);
            });
            for(let i=0;i<6;i++)place(1170+i*72,196-(i%2)*20,.65+(i%3)*.1,()=>{
                rect(-38,-62,76,67,near);rect(-44,-69,88,17,dark);
                rect(-5,-69,10,75,i%2?primary:accent);
                dot(-15,-32,5,'#b5fd5a');dot(15,-36,5,'#b5fd5a');
            });
            ridge(224,1,dark);
        }
        ridge(235,1,dark);
        for(let y=3;y<246;y+=6)for(let x=(y%12);x<1536;x+=8)
            dot(x,y,.85,dark,.23);
        return art;
    }
    Arena.landscape=(id,x,y,w,h,a,color,accent)=>{
        if(!cache.has(id))cache.set(id,paint(id,color,accent));
        const width=Math.min(1536,Math.round(w*246/h));
        ctx.save();ctx.globalAlpha=a/255;
        ctx.drawImage(cache.get(id),1536-width,0,width,246,x,y,w,h);
        ctx.restore();
    };
})();
