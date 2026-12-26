'use strict';
const canvas = document.querySelector('canvas');
const ctx = canvas.getContext('2d',{alpha:false});
const palette=new Map();
function css(n){
    if(!palette.has(n)){
        if(palette.size>4096)palette.clear();
        palette.set(n,'rgba('+(n&255)+','+((n>>>8)&255)+','+((n>>>16)&255)+','+((n>>>24)/255)+')');
    }
    return palette.get(n);
}
function stroke(line,edge){
    if(!line)return;
    ctx.strokeStyle=css(edge);ctx.lineWidth=Math.abs(line);ctx.stroke();
}
function font(n,b,i){
    ctx.font=(i?'italic ':'')+(b?'700 ':'400 ')+n+'px "Microsoft YaHei","PingFang SC","Noto Sans CJK SC",sans-serif';
}
const Arena={
    items:[null], keys:new Map(), sounds:new Map(),
    async prepare(){
        const r=await fetch('art.json');
        if(!r.ok)throw Error('素材目录加载失败');
        this.art=await r.json();
        // Pixel access is synchronous only for the small dice sheets.
        await Promise.all(Object.keys(this.art).filter(k=>/\/art\/dice\./.test(k))
            .map(k=>this.items[this.asset(k)].ready));
    },
    asset(path){
        const parts=[];
        for(const p of path.split('/')){if(p==='..')parts.pop();else if(p && p!=='.')parts.push(p);}
        const key=parts.join('/');
        if(this.keys.has(key))return this.keys.get(key);
        if(!this.art[key]){console.error('Missing texture',key);return 0;}
        const [w,h,file]=this.art[key],img=new Image();
        const ready=new Promise((resolve,reject)=>{
            let retries=0;
            img.onload=resolve;
            img.onerror=()=>{
                if(++retries<=3){
                    setTimeout(()=>{img.src=file+'?retry='+retries;},300*retries);
                }else{
                    reject(Error('无法加载 '+file));
                    if(playing)console.warn('资源暂不可用',file);
                }
            };
            img.src=file;
        });
        // Non-dice textures stream in after the connection is up. Never end a match on image failure.
        ready.catch(()=>{});
        const id=this.items.push({w,h,img,ready})-1;
        this.keys.set(key,id);
        return id;
    },
    readPixels(id){
        const {img,w,h}=this.items[id], c=document.createElement('canvas');
        c.width=w;c.height=h;
        const d=c.getContext('2d');
        d.drawImage(img,0,0,w,h);
        return d.getImageData(0,0,w,h).data;
    },
    upload(heap,ptr,w,h){
        const img=document.createElement('canvas');
        img.width=w;img.height=h;
        const bytes=new Uint8ClampedArray(heap.buffer,ptr,w*h*4);
        img.getContext('2d').putImageData(new ImageData(bytes,w,h),0,0);
        return this.items.push({w,h,img})-1;
    },
    sprite(id,l,t,w,h,x,y,sx,sy,alpha,ox=0,oy=0,angle=0){
        const item=this.items[id],img=item.img;
        if(!img.width || !img.height)return;
        const u=img.width/item.w,v=img.height/item.h;
        ctx.globalAlpha=alpha/255;
        if(angle || ox || oy){
            ctx.save();
            ctx.translate(x,y);
            ctx.rotate(angle*Math.PI/180);
            ctx.drawImage(img,l*u,t*v,w*u,h*v,-ox*sx,-oy*sy,w*sx,h*sy);
            ctx.restore();
        }else ctx.drawImage(img,l*u,t*v,w*u,h*v,x,y,w*sx,h*sy);
        ctx.globalAlpha=1;
    },
    clear(color){ctx.fillStyle=css(color);ctx.fillRect(0,0,1440,900);},
    rect(x,y,w,h,fill,line,edge){
        if(fill>>>24){ctx.fillStyle=css(fill);ctx.fillRect(x,y,w,h);}
        if(line){
            ctx.lineWidth=Math.abs(line);ctx.strokeStyle=css(edge);
            ctx.strokeRect(x-line/2,y-line/2,w+line,h+line);
        }
    },
    measure(s,n,b,i){font(n,b,i);return ctx.measureText(s).width;},
    label(s,x,y,n,b,i,sx,sy,ox,oy,angle,color,line,edge){
        ctx.save();font(n,b,i);ctx.textBaseline='middle';
        ctx.translate(x,y);ctx.rotate(angle*Math.PI/180);ctx.scale(sx,sy);
        if(line){ctx.lineWidth=line*2;ctx.strokeStyle=css(edge);ctx.strokeText(s,-ox,n/2-oy);}
        ctx.fillStyle=css(color);ctx.fillText(s,-ox,n/2-oy);ctx.restore();
    },
    shape(f,ptr,n,x,y,fill,line,edge){
        let k=ptr>>>2;
        ctx.beginPath();
        for(let i=0;i<n;i++)ctx.lineTo(x+f[k++],y+f[k++]);
        ctx.closePath();ctx.fillStyle=css(fill);ctx.fill();stroke(line,edge);
    },
    vertices(f,u,ptr,n,type){
        const k=ptr>>>2;
        if(type===2){
            for(let i=k+3;i<k+(n-1)*3;i+=3){
                ctx.beginPath();ctx.moveTo(f[k],f[k+1]);ctx.lineTo(f[i],f[i+1]);ctx.lineTo(f[i+3],f[i+4]);
                ctx.fillStyle=css(u[i+2]);ctx.fill();
            }
            return;
        }
        const end=k+3*(n-1);
        const grad=ctx.createLinearGradient(f[k],f[k+1],f[end],f[end+1]);
        grad.addColorStop(0,css(u[k+2]));grad.addColorStop(1,css(u[end+2]));
        ctx.beginPath();
        for(let i=k;i<=end;i+=3)ctx.lineTo(f[i],f[i+1]);
        if(type===0){ctx.lineWidth=1;ctx.strokeStyle=grad;ctx.stroke();}
        else{ctx.closePath();ctx.fillStyle=grad;ctx.fill();}
    },
    unlock(){
        if(!window.AudioContext)return;
        if(!this.ac){
            this.ac=new AudioContext();
            for(const name of ['roll','stop','card','hit','skill']){
                const path='assets/audio/'+name+'.wav';
                const entry={};
                this.sounds.set(path,entry);
                fetch(path).then(r=>r.arrayBuffer()).then(a=>this.ac.decodeAudioData(a))
                    .then(buf=>entry.buffer=buf).catch(console.warn);
            }
        }
        this.ac.resume().catch(console.warn);
    },
    volume(path,v){const e=this.sounds.get(path);if(e?.gain)e.gain.gain.value=v/100;},
    sound(path,v,loop){
        const e=this.sounds.get(path);
        if(!e?.buffer)return;
        this.stop(path);
        e.node=this.ac.createBufferSource();e.node.buffer=e.buffer;e.node.loop=!!loop;
        e.gain=this.ac.createGain();this.volume(path,v);
        e.node.connect(e.gain).connect(this.ac.destination);e.node.start();
    },
    stop(path){const e=this.sounds.get(path);if(e?.node){e.node.stop();e.node=null;}}
};
window.Arena=Arena;
