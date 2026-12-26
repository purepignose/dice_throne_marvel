'use strict';
const $ = id=>document.getElementById(id);
const keys=['ArrowLeft','ArrowRight','a','d','Enter','Escape','m','Tab',' ','F8','v'];
let playing=false, transport=null, peer=null, role='', generation=0;
let mouse=[-1,-1], clicks=[];
const dialog=$('dialog');
const names=['雷神','黑寡妇','奇异博士','蜘蛛侠','黑豹','绯红女巫','惊奇队长','洛基'];
names.forEach((n,i)=>$('bot').add(new Option(n,String(i))));
$('bot').value='7';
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
Arena.fail=msg=>{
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
    else throw Error('连接已经关闭');
};
function receive(body){
    if(body==='bye'){Arena.fail('对方已离开对局。');return;}
    if(typeof body!=='string'||body.length>131072||!Module.ccall('receive_packet','number',['string'],[body]))
        Arena.fail('双方版本或局面不一致，请重新连接。');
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
    canvas.focus();
    Module._begin_match(mode,Number($('bot').value));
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
    if(!playing || e.ctrlKey || e.metaKey || e.altKey)return;
    const k=keys.indexOf(e.key.length===1?e.key.toLowerCase():e.key);
    if(k>=0 && !e.repeat){e.preventDefault();Arena.unlock();Module._input_key(k,0);}
});
$('exit').onclick=()=>Module._input_key(5,0);
$('full').onclick=()=>document.fullscreenElement?document.exitFullscreen():$('game').requestFullscreen?.();
function localRoom(id,host){
    const channel=transport=new BroadcastChannel('dice-'+id);
    channel.onmessage=({data})=>{
        if(channel!==transport)return;
        if(host && data==='ready' && !playing)play(0);
        else if(playing)receive(data);
    };
    if(!host){play(1);channel.postMessage('ready');}
}
window.addEventListener('pagehide',()=>{
    if(transport instanceof BroadcastChannel)transport.postMessage('bye');
    teardown();
});
$('local').onclick=()=>{
    Arena.unlock();
    const id=crypto.randomUUID();
    localRoom(id,true);
    const tab=window.open(location.pathname+'#local='+id,'_blank');
    if(!tab){teardown();$('status').textContent='请允许此站点打开第二个标签页。';return;}
    $('status').textContent='正在等待第二个标签页…';
    const attempt=generation;
    setTimeout(()=>{
        if(attempt===generation && !playing){
            teardown();$('status').textContent='第二个窗口未就绪，请关闭它后重新打开。';
        }
    },20000);
};
function bindChannel(ch,host){
    transport=ch;
    ch.onopen=()=>{if(transport===ch)play(host?0:1);};
    ch.onmessage=e=>{if(transport===ch)receive(e.data);};
    ch.onclose=()=>{if(transport===ch)Arena.fail('对方已离开或网络已断开。');};
}
function makePeer(host){
    teardown();
    const pc=peer=new RTCPeerConnection({iceServers:$('stun').checked?
        [{urls:'stun:stun.l.google.com:19302'}]:[]});
    pc.onconnectionstatechange=()=>{
        if(peer===pc && pc.connectionState==='failed')
            Arena.fail('直连失败。请切换网络后重试，当前版本不提供中继。');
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
    $('outgoing').value='DT1.'+btoa(JSON.stringify(pc.localDescription));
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
    if(!code.startsWith('DT1.') || code.length>65536)throw Error('连接码格式无效');
    const desc=JSON.parse(atob(code.slice(4)));
    if(desc.type!==type || typeof desc.sdp!=='string')throw Error('连接码类型不符');
    return desc;
}
function openDialog(mode){
    teardown();Arena.unlock();role=mode;
    $('rooms').hidden=true;$('classic').hidden=false;
    const bot=mode==='solo',host=mode==='create';
    $('title').textContent=bot?'单人练习':host?'创建对战':'加入对战';
    $('hint').textContent=bot?'选择对手，再进入选人界面。':host?'先生成邀请码，再和朋友交换连接码。只发给信任的玩家，连接码可能包含网络地址。':'粘贴房主的邀请码，生成回执码后发回给房主。只与信任的玩家交换。';
    $('bots').hidden=!bot;$('network').hidden=bot;
    $('incoming').hidden=bot||host;
    $('incoming').value=$('outgoing').value=$('note').textContent='';
    $('outbox').hidden=true;$('copy').textContent='复制连接码';
    $('next').hidden=$('next').disabled=false;
    $('next').textContent=bot?'进入选人':host?'生成邀请码':'生成回执码';
    if(!dialog.open)dialog.showModal();
}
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
        $('note').textContent='无法建立连接，请检查连接码，或关闭后重试。';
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
dialog.onclose=()=>{if(!playing)teardown();};
dialog.onclick=e=>{
    const r=dialog.getBoundingClientRect();
    if(e.target===dialog && (e.clientX<r.left||e.clientX>r.right||e.clientY<r.top||e.clientY>r.bottom))dialog.close();
};
var Module={locateFile:file=>file+'?v=10'};
const engine=new Promise((resolve,reject)=>{
    Module.onRuntimeInitialized=resolve;
    Module.onAbort=reject;
    const script=document.createElement('script');script.src='game.js?v=10';script.onerror=reject;
    document.body.append(script);
});
function followInvite(){
    if(playing || $('modes').disabled || !/^#room=\d{8}$/.test(location.hash))return;
    const code=location.hash.slice(6);
    history.replaceState(null,'',location.pathname+location.search);
    openRoom(false,code);
}
window.addEventListener('hashchange',followInvite);
Promise.all([engine,Arena.prepare()]).then(()=>{
    $('status').textContent='局域网与互联网直连　·　建议横屏游玩';
    $('modes').disabled=false;
    followInvite();
    if(/^#local=[a-f0-9-]{36}$/.test(location.hash))localRoom(location.hash.slice(7),false);
}).catch(err=>{console.error(err);$('status').textContent='加载失败，请通过 HTTP 服务打开游戏并刷新。';});
