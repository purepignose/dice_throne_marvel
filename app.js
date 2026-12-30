'use strict';
// Old shared bookmarks may contain a cache version. Keep invitations and other parameters intact.
const entry = new URL(location.href);
if(entry.searchParams.has('v')){
    entry.searchParams.delete('v');
    history.replaceState(history.state,'',entry);
}
const $ = id=>document.getElementById(id);
const keys=['ArrowLeft','ArrowRight','a','d','Enter','Escape','m','Tab',' ','F8','v'];
let playing=false, transport=null, peer=null, role='', generation=0;
let mouse=[-1,-1], clicks=[];
const dialog=$('dialog');
const invitePrefix='DT'+protocol+'.';
let showBotSeries;
// The splash uses the live roster, never the match RNG or either seat's selection.
// A tall strip needs an eye-line and more shoulder room than the square avatar.
// Coordinates are on the same 240-unit portrait as the character selector.
function showLineup(heroes){
    const framing={
        thor:[118,14,169], black_widow:[117,17,179], doctor_strange:[54,10,147],
        miles_morales:[138,13,161], black_panther:[138,4,148], scarlet_witch:[70,13,161],
        captain_marvel:[119,10,156], loki:[77,10,158], barbarian:[119,12,170],
        moon_elf:[47,13,141], pyromancer:[121,15,178], shadow_thief:[92,12,152],
        paladin:[50,10,139], monk:[51,4,121], ninja:[120,24,173], treant:[96,22,170],
        gunslinger:[77,5,156],
        samurai:[109,11,166],
        tactician:[84,18,155],
        huntress:[107,3,147],
        cursed_pirate:[162,4,153],
        artificer:[165,11,166],
        seraph:[121,29,155],
        vampire_lord:[109,8,161],
        santa:[128,13,165],
        krampus:[127,8,168]
    };
    const strips=Array.from(document.querySelectorAll('.art div'));
    const pool=heroes.filter(([,path])=>Arena.art[path]);
    const draw=()=>pool.splice(Math.floor(Math.random()*pool.length),1)[0];
    const lineup=strips.slice(0,pool.length).map(draw);
    const key='dice-throne.lineup';
    const signature=()=>lineup.map(h=>h[1]).sort().join('|');
    // Avoid the same trio in a different order, including after leaving a match.
    try{
        if(pool.length && localStorage.getItem(key)===signature())
            lineup[Math.floor(Math.random()*lineup.length)]=draw();
        localStorage.setItem(key,signature());
    }catch{} // Storage can be disabled. Random selection still works.
    function paint(strip,[name,path,x,,side,book]){
        const folder=path.split('/')[2];
        const [focus,top,height]=framing[folder]||[x+side/2,12,160];
        const img=new Image();
        img.alt='';
        img.style.width=24000/height+'cqh';
        img.style.top=-100*top/height+'cqh';
        img.style.transform='translateX('+(-100*focus/240)+'%)';
        img.onload=()=>{
            strip.dataset.hero=name;
            strip.style.setProperty('--accent','rgb('+book.accent.join(',')+')');
            strip.firstElementChild.replaceChildren(img);
        };
        img.onerror=()=>{if(pool.length)paint(strip,draw());};
        img.src=Arena.art[path][2];
    }
    lineup.forEach((hero,i)=>paint(strips[i],hero));
}
function buildRoster(){
    const heroes=JSON.parse(Module.ccall('roster_info','string',[],[]));
    showLineup(heroes);
    heroes.forEach(([name,path,x,y,side],id)=>{
        const [w,h,file]=Arena.art[path];
        const label=document.createElement('label'), input=document.createElement('input');
        input.type='radio';input.name='bot';input.value=String(id);input.checked=id===7;
        const portrait=document.createElement('span'), title=document.createElement('b');
        portrait.className='portrait';
        portrait.style.backgroundImage='url("'+file+'")';
        portrait.style.backgroundSize=24000/side+'% auto';
        portrait.style.backgroundPosition=(100*x/(240-side))+'% '+(100*y/(240*h/w-side))+'%';
        title.textContent=name;
        label.append(input,portrait,title);
        $('bots').append(label);
    });
    const series=JSON.parse(Module.ccall('roster_series','string',[],[]));
    setupAtlas(heroes,series);
    const lastBot=new Map([[0,7]]);
    let botGroup=0;
    showBotSeries=seriesTabs('bot',series,({first,count})=>{
        $('next').disabled=!count;
        if(!count)return;
        const choices=Array.from($('bots').children);
        choices.forEach((label,i)=>label.hidden=i<first || i>=first+count);
        lastBot.set(botGroup,choices.findIndex(label=>label.firstChild.checked));
        botGroup=first;
        choices[lastBot.get(first)??first].firstChild.checked=true;
    });
}
function teardown(){
    generation++;
    const old=transport;
    transport=null;
    closeRoom();
    old?.close();peer?.close();peer=null;
}
Arena.leave=()=>{
    if(transport instanceof BroadcastChannel)transport.postMessage('bye');
    teardown();
    history.replaceState(null,'',location.pathname+location.search);
    location.reload();
};
Arena.fail=(msg,disconnect=false)=>{
    // Once the final snapshot is here, the other player can leave without closing our journal.
    if(disconnect && playing && Module._match_ended()){
        Module._peer_left();
        teardown();
        return;
    }
    playing=false;
    teardown();
    for(const path of Arena.sounds.keys())Arena.stop(path);
    $('game').hidden=true;$('lobby').hidden=false;
    if(dialog.open)dialog.close();
    $('status').textContent=msg;
    $('modes').disabled=true;
    const reload=document.createElement('button');
    reload.textContent='返回大厅';reload.onclick=Arena.leave;
    $('status').append(' ',reload);
};
Arena.send=body=>{
    if(transport instanceof BroadcastChannel)transport.postMessage(body);
    else if(transport?.readyState==='open')transport.send(body);
    // The channel can start closing just before the disconnect event arrives.
    else if(playing && Module._match_ended())Arena.fail('对方已离开对局。',true);
    else throw Error('连接已经关闭');
};
function receive(body){
    const result=typeof body==='string' && body!=='bye' && body.length<=131072 &&
        Module.ccall('receive_packet','number',['string'],[body]);
    // Only a peer-only roster update leaves the local click targets intact.
    if(result!==2){
        cancelDrag();
        clicks.length=0;
    }
    if(body==='bye'){Arena.fail('对方已离开对局。',true);return;}
    if(!result)Arena.fail('双方版本或局面不一致，请重新连接。');
}
function draw(){
    if(!playing)return;
    const click=clicks.shift(),pos=click?.pos||mouse;
    try{Module._paint(pos[0],pos[1],click?.type||0);}
    catch(e){console.error(e);Arena.fail('对局出错，请重新连接。');return;}
    requestAnimationFrame(draw);
}
function play(mode){
    playing=true;
    if(dialog.open)dialog.close();
    $('lobby').hidden=true;$('game').hidden=false;
    sizeGameSurface();
    canvas.focus();
    Module._begin_match(mode,Number(document.querySelector('#bots input:checked').value));
    requestAnimationFrame(draw);
}
function point(e){
    const r=canvas.getBoundingClientRect();
    return [(e.clientX-r.left)*1440/r.width,(e.clientY-r.top)*900/r.height];
}
let pointer=null;
canvas.onpointermove=e=>{if(e.isPrimary && (pointer===null || pointer===e.pointerId))mouse=point(e);};
canvas.onpointerleave=()=>{if(pointer===null)mouse=[-1,-1];};
canvas.onpointerdown=e=>{
    if(!e.isPrimary || e.button!==0 || pointer!==null)return;
    Arena.unlock();canvas.focus();mouse=point(e);
    canvas.setPointerCapture(e.pointerId);
    pointer=e.pointerId;
    clicks.push({pos:mouse,type:1});
};
canvas.onpointerup=e=>{
    if(pointer!==e.pointerId)return;
    pointer=null;
    mouse=point(e);
    clicks.push({pos:mouse,type:2});
};
function cancelDrag(){
    if(pointer===null)return;
    pointer=null;
    mouse=[-1,-1];
    clicks.push({pos:mouse,type:3});
}
canvas.onpointercancel=canvas.onlostpointercapture=cancelDrag;
window.addEventListener('blur',cancelDrag);
canvas.addEventListener('wheel',e=>{
    if(!playing)return;
    e.preventDefault();Module._input_key(0,-Math.sign(e.deltaY));
},{passive:false});
window.addEventListener('keydown',e=>{
    if(!playing || e.defaultPrevented || e.ctrlKey || e.metaKey || e.altKey || e.target.closest?.('#controls'))return;
    const k=keys.indexOf(e.key.length===1?e.key.toLowerCase():e.key);
    if(k>=0 && !e.repeat){e.preventDefault();Arena.unlock();Module._input_key(k,0);}
});
$('exit').onclick=()=>{canvas.focus();Module._input_key(5,0);};
$('full').hidden=!document.fullscreenEnabled;
$('full').onclick=async()=>{
    try{
        if(document.fullscreenElement)await document.exitFullscreen();
        else await $('game').requestFullscreen();
    }catch{ /* The browser may decline fullscreen without affecting play. */ }
    canvas.focus();
};
document.addEventListener('fullscreenchange',()=>{
    const label=document.fullscreenElement?'退出全屏':'全屏';
    $('full').title=label;$('full').setAttribute('aria-label',label);
});
function localRoom(id,host){
    const channel=transport=new BroadcastChannel('dice-'+id);
    // Stay in the lobby until the other window is present. A stale link must not open a blank board.
    $('modes').disabled=true;
    $('status').textContent=host?'正在等待第二个窗口…':'正在连接第一个窗口…';
    const retry=message=>{
        teardown();
        $('modes').disabled=false;
        $('status').textContent=message;
    };
    channel.onmessage=({data})=>{
        if(channel!==transport)return;
        if(playing){receive(data);return;}
        if(data==='bye'){retry('另一个窗口已关闭。');return;}
        if(host){
            if(data===readyMessage)play(0);
            else retry(versionMismatch);
        }else{
            play(1);
            receive(data);
        }
    };
    setTimeout(()=>{
        if(channel===transport && !playing)retry('另一个窗口未就绪，请关闭它后重试。');
    },20000);
    if(!host)channel.postMessage(readyMessage);
}
window.addEventListener('pagehide',()=>{
    if(transport instanceof BroadcastChannel)transport.postMessage('bye');
    teardown();
});
$('local').onclick=()=>{
    Arena.unlock();
    const id=crypto.randomUUID();
    const tab=window.open(location.pathname+'#local='+id,'_blank');
    if(!tab){$('status').textContent='请允许此站点打开第二个标签页。';return;}
    localRoom(id,true);
};
function bindChannel(ch,host){
    transport=ch;
    ch.onopen=()=>{if(transport===ch)play(host?0:1);};
    ch.onmessage=e=>{if(transport===ch)receive(e.data);};
    ch.onclose=()=>{if(transport===ch)Arena.fail('对方已离开或网络已断开。',true);};
}
function makePeer(host){
    teardown();
    const pc=peer=new RTCPeerConnection({iceServers:$('stun').checked?
        [{urls:'stun:stun.l.google.com:19302'}]:[]});
    pc.onconnectionstatechange=()=>{
        if(peer===pc && pc.connectionState==='failed')
            Arena.fail('直连失败。请切换网络后重试，当前版本不提供中继。',true);
    };
    if(host)bindChannel(pc.createDataChannel('battle'),true);
    else pc.ondatachannel=e=>{if(pc===peer)bindChannel(e.channel,false);};
    return pc;
}
async function signal(pc,offer){
    if(offer)await pc.setRemoteDescription(offer);
    await pc.setLocalDescription();
    if(pc.iceGatheringState!=='complete'){
        await new Promise(resolve=>{
            const timer=setTimeout(resolve,7000);
            pc.onicegatheringstatechange=()=>{
                if(pc.iceGatheringState==='complete'){clearTimeout(timer);resolve();}
            };
        });
    }
    if(pc!==peer || playing)return;
    $('outgoing').value=invitePrefix+btoa(JSON.stringify(pc.localDescription));
    $('outbox').hidden=false;
    $('note').textContent=offer?'把回执码发给房主，在这里等待对方确认。':'把邀请码发给朋友，然后粘贴对方的回执码。';
    $('incoming').hidden=!!offer;
    $('next').hidden=!!offer;
    $('next').textContent='确认连接';
    $('next').disabled=false;
    $('network').hidden=true;
}
function decode(type){
    const code=$('incoming').value.trim();
    if(/^DT\d+\./.test(code) && !code.startsWith(invitePrefix))throw Error(versionMismatch);
    if(!code.startsWith(invitePrefix) || code.length>65536)throw Error('连接码格式无效');
    const desc=JSON.parse(atob(code.slice(invitePrefix.length)));
    if(desc.type!==type || typeof desc.sdp!=='string')throw Error('连接码类型不符');
    return desc;
}
function openDialog(mode){
    teardown();Arena.unlock();role=mode;
    $('rooms').hidden=true;$('classic').hidden=false;
    const bot=mode==='solo',host=mode==='create';
    $('title').textContent=bot?'选择练习对手':host?'创建对战':'加入对战';
    $('hint').textContent=bot?'':host?'先生成邀请码，再和朋友交换连接码。只发给信任的玩家，连接码可能包含网络地址。':'粘贴房主的邀请码，生成回执码后发回给房主。只与信任的玩家交换。';
    $('botPicker').hidden=!bot;$('network').hidden=bot;
    $('incoming').hidden=bot||host;
    $('incoming').value=$('outgoing').value=$('note').textContent='';
    $('outbox').hidden=true;$('copy').textContent='复制连接码';
    $('next').hidden=$('next').disabled=false;
    $('next').textContent=bot?'进入选人':host?'生成邀请码':'生成回执码';
    if(bot)showBotSeries(0);
    if(!dialog.open)dialog.showModal();
    if(bot)document.querySelector('#bots input:checked').focus({preventScroll:true});
}
$('bots').onkeydown=e=>{
    if(e.key==='Enter' && !e.repeat){e.preventDefault();$('next').click();}
};
$('solo').onclick=()=>openDialog('solo');
$('create').onclick=()=>openRoom(true);
$('join').onclick=()=>openRoom(false);
$('next').onclick=async()=>{
    if(role==='solo'){play(2);return;}
    $('next').disabled=true;
    let attempt=generation;
    try{
        if(role==='create' && peer){
            await peer.setRemoteDescription(decode('answer'));
            if(attempt===generation){
                $('note').textContent='正在连接…';
                setTimeout(()=>{
                    if(attempt===generation && !playing)
                        $('note').textContent='仍未连通。请确认双方网络允许直连，或关闭对话框重试。';
                },15000);
            }
        }else{
            const offer=role==='join'?decode('offer'):null;
            const pc=makePeer(!offer);
            attempt=generation;
            $('note').textContent='正在收集连接地址…';
            await signal(pc,offer);
        }
    }catch(err){
        if(attempt!==generation)return;
        $('note').textContent=err.message===versionMismatch?versionMismatch:'无法建立连接，请检查连接码，或关闭后重试。';
        $('next').disabled=false;
        console.warn(err);
    }
};
$('copy').onclick=async()=>{
    $('outgoing').select();
    try{await navigator.clipboard.writeText($('outgoing').value);$('copy').textContent='已复制';}
    catch{$('copy').textContent='请手动复制选中的连接码';}
};
$('cancel').onclick=()=>dialog.close();
dialog.onclose=()=>{if(!dialog.open && !playing && !(transport instanceof BroadcastChannel))teardown();};
dialog.onclick=e=>{
    const r=dialog.getBoundingClientRect();
    if(e.target===dialog && (e.clientX<r.left||e.clientX>r.right||e.clientY<r.top||e.clientY>r.bottom))dialog.close();
};
var Module={locateFile:file=>file+'?v=25'};
const engine=new Promise((resolve,reject)=>{
    Module.onRuntimeInitialized=resolve;
    Module.onAbort=reject;
    const script=document.createElement('script');script.src='game.js?v=25';script.onerror=reject;
    document.body.append(script);
});
function followInvite(){
    if(playing || $('modes').disabled || !/^#room=\d{8}$/.test(location.hash))return;
    $('atlasDetail').close();$('atlas').close();
    const code=location.hash.slice(6);
    history.replaceState(null,'',location.pathname+location.search);
    openRoom(false,code);
}
window.addEventListener('hashchange',followInvite);
Promise.all([engine,Arena.prepare()]).then(()=>{
    buildRoster();
    $('status').textContent='';
    $('modes').disabled=false;
    followInvite();
    if(/^#local=[a-f0-9-]{36}$/.test(location.hash)){
        const id=location.hash.slice(7);
        history.replaceState(null,'',location.pathname+location.search);
        localRoom(id,false);
    }
}).catch(err=>{console.error(err);$('status').textContent='加载失败，请通过 HTTP 服务打开游戏并刷新。';});
