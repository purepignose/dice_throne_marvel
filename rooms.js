'use strict';
// PeerJS is used for discovery only. The host continues to send Game::view(1).
let endpoint=null, alarm, isHost=false, releaseRelay;
// Keep room discovery stable, but reject mixed rulesets before exchanging any game state.
const roomPrefix='dt-marvel-v1-', protocol=3;
const readyMessage='ready-v'+protocol, startMessage='start-v'+protocol;
const versionMismatch='双方版本不符，请刷新后重试。';
function closeRoom(){
    clearTimeout(alarm);
    const old=endpoint;
    endpoint=null;
    releaseRelay?.();
    releaseRelay=null;
    old?.destroy();
}
function roomMessage(text){$('roomMessage').textContent=text;}
function openRoom(host,code=''){
    teardown();
    isHost=host;
    $('classic').hidden=true;
    $('rooms').hidden=false;
    $('title').textContent=host?'创建房间':'加入房间';
    $('hint').textContent=host?'保持窗口打开。优先直连，失败时尝试 EMQX 加密中继。':'输入朋友的房间号，双方连通后进入选人。';
    $('code').readOnly=host;
    $('code').placeholder=host?'正在建房…':'8 位房间号';
    $('code').value=code;
    $('share').hidden=true;
    $('connect').hidden=host;
    $('connect').disabled=false;
    $('connect').textContent=host?'重新创建':'加入房间';
    $('manual').onclick=()=>openDialog(host?'create':'join');
    $('code').onkeydown=e=>{if(!host && e.key==='Enter')$('connect').click();};
    $('connect').onclick=()=>connectRoom(host);
    roomMessage('优先直连，失败时自动尝试 EMQX 加密中继。仅与信任的朋友分享。');
    if(!dialog.open)dialog.showModal();
    if(host)connectRoom(true);
    else $('code').focus();
}
function randomCode(){
    return String(crypto.getRandomValues(new Uint32Array(1))[0]%100000000).padStart(8,'0');
}
// PeerJS discovery and WebRTC negotiation have separate lifetimes. Only a
// channel acknowledged by both peers owns the game; failed ICE is not a room exit.
function roomConfig(){
    const base=peerjs.util.defaultConfig;
    const iceServers=[...base.iceServers,{urls:'stun:stun.cloudflare.com:3478'}];
    for(const server of base.iceServers){
        const urls=[].concat(server.urls).filter(u=>u.startsWith('turn:')&&!u.includes('?'));
        if(urls.length)iceServers.push({...server,urls:urls.map(u=>u+'?transport=tcp')});
    }
    return {...base,iceServers};
}
function connectRoom(host,retries=0){
    const code=host?randomCode():$('code').value.replace(/[\s-]/g,'');
    if(!/^\d{8}$/.test(code)){
        roomMessage('请填写 8 位数字房间号。');
        $('code').focus();
        return;
    }
    const config=roomConfig();
    Arena.unlock();
    closeRoom();
    $('connect').disabled=true;
    $('code').readOnly=true;
    roomMessage(host?'正在注册房间…':'正在查找房间…');
    const target=roomPrefix+code, label=roomPrefix+'battle', reverse=label+'-return';
    const paths=new Set();
    let node,guest,chosen,second=false,answered=false;
    const active=()=>node===endpoint;
    let relayTimer,relay;
    releaseRelay=()=>{
        clearTimeout(relayTimer);
        relay?.close();
        relay=null;
    };
    function scheduleRelay(invite){
        if(!validInvite(invite))return;
        relayTimer=setTimeout(()=>{
            if(!active() || playing || chosen || !guest)return;
            roomMessage('直连较慢，正在尝试加密中继…');
            try{
                relay=relayChannel(invite,host);
                bind(relay);
            }catch{roomMessage('中继暂不可用，仍在尝试直连…');}
        },4500);
    }
    function failed(message){
        if(node && !active())return;
        if(playing){Arena.fail(message,true);return;}
        closeRoom();
        $('connect').disabled=false;
        $('connect').hidden=false;
        $('share').hidden=true;
        $('code').readOnly=host;
        if(host){$('code').value='';$('code').placeholder='房间未连接';}
        roomMessage(message);
    }
    function timeout(fn,ms){
        clearTimeout(alarm);
        alarm=setTimeout(()=>{if(active()&&!playing)fn();},ms);
    }
    function discard(conn){
        paths.delete(conn);
        conn.close();
    }
    function reset(message){
        clearTimeout(alarm);
        if(!host || node.disconnected){failed(message);return;}
        releaseRelay();
        guest=chosen=null;
        second=false;
        for(const conn of paths)discard(conn);
        $('share').hidden=false;
        roomMessage(message+' 房间号已保留，等待朋友重新加入。');
    }
    function expired(){
        reset(!host && !answered?'尚未收到房主回应，请确认房主仍在线后重试。':
            '直连和中继都未连通，请重试或切换网络。');
    }
    function start(conn){
        chosen=conn;
        clearTimeout(relayTimer);
        clearTimeout(alarm);
        for(const other of paths)if(other!==conn)discard(other);
        transport={
            relay:!!conn.relay,
            get readyState(){return conn.open?'open':'closed';},
            send:body=>conn.send(body),
            close:()=>conn.close()
        };
        node.disconnect();
        play(host?0:1);
    }
    function dial(id,name,metadata){
        const conn=node.connect(id,{label:name,metadata,reliable:true,serialization:'json'});
        if(conn)bind(conn);
    }
    // Keep the first path live while the host sends an independent offer.
    // Tie the return path to this guest's original connection, never a third seat.
    function reverseDial(){
        if(second || !guest || playing)return;
        second=true;
        if(!relay)roomMessage('正在尝试由房主反向连接…');
        timeout(expired,22000);
        dial(guest.peer,reverse,{replyTo:guest.connectionId});
    }
    function lost(conn){
        if(!active() || !paths.has(conn))return;
        if(playing){failed('对方已离开或网络已断开。');return;}
        discard(conn);
        if(chosen===conn){reset('握手中断，请重试。');return;}
        if(host && !second)reverseDial();
        else if(second && !paths.size && relay)expired();
    }
    function bind(conn){
        paths.add(conn);
        conn.on('error',()=>lost(conn));
        conn.on('close',()=>lost(conn));
        if(!host && conn.label===label){
            guest=conn;
            roomMessage('请求已发送，等待房主回应…');
            const pc=conn.peerConnection;
            pc.addEventListener('signalingstatechange',()=>{
                if(active() && paths.has(conn) && pc.remoteDescription && !second && !chosen && !playing){
                    answered=true;
                    roomMessage('房主已回应，正在连接…');
                }
            });
            timeout(expired,34000);
        }
        conn.on('open',()=>{
            if(!active() || !paths.has(conn) || playing)return;
            if(!host && !chosen){
                chosen=conn;
                roomMessage('已连通，正在确认游戏版本…');
                timeout(()=>failed('未收到开局确认，请重试。'),10000);
                conn.send(readyMessage);
            }
        });
        conn.on('data',body=>{
            if(!active() || !paths.has(conn) || (chosen && chosen!==conn))return;
            if(playing){receive(body);return;}
            if(host && body===readyMessage){
                conn.send(startMessage);
                start(conn);
            }else if(!host && body===startMessage)start(conn);
            else reset(versionMismatch);
        });
    }
    try{
        node=endpoint=new Peer(host?target:roomPrefix+'guest-'+crypto.randomUUID(),{secure:true,config});
        timeout(()=>failed('房间服务响应超时，请重试或使用手动连接。'),18000);
        node.on('open',()=>{
            if(!active() || playing)return;
            if(!host){
                const invite=relayInvite();
                dial(target,label,{reverse:true,invite});
                scheduleRelay(invite);
                return;
            }
            clearTimeout(alarm);
            $('code').value=code;
            $('share').hidden=false;
            $('connect').hidden=true;
            roomMessage('分享房间号或链接，等待朋友加入…　1 / 2');
        });
        node.on('connection',conn=>{
            if(!active() || playing){conn.close();return;}
            if(host && !guest && conn.label===label){
                guest=conn;
                $('share').hidden=true;
                roomMessage('收到加入请求，正在连接…');
                bind(conn);
                scheduleRelay(conn.metadata?.invite);
                if(conn.metadata?.reverse)timeout(reverseDial,6500);
                else timeout(expired,25000);
            }else if(!host && guest && !second && conn.peer===target && conn.label===reverse &&
                     conn.metadata?.replyTo===guest.connectionId){
                answered=second=true;
                if(!chosen && !relay)roomMessage('房主已回应，正在尝试反向连接…');
                bind(conn);
            }else conn.close();
        });
        node.on('disconnected',()=>{
            if(active() && !transport && !playing)failed('房间服务连接中断，请重试。');
        });
        node.on('error',err=>{
            if(!active() || playing)return;
            if(host && err.type==='unavailable-id' && retries<3){connectRoom(true,retries+1);return;}
            // A late or unusable ICE candidate must not tear down the other path.
            if(err.type==='webrtc' && guest)return;
            if(host && err.type==='peer-unavailable')return;
            failed(err.type==='peer-unavailable'?'房间不存在、已满或已关闭。请核对号码。':'无法连接房间服务，请重试或使用手动连接。');
        });
    }catch{failed('房间服务不可用，请重试或使用手动连接。');}
}
async function shareRoom(link){
    const code=$('code').value;
    if(!isHost || !endpoint || !code)return;
    const url=new URL(location.href);
    url.hash='room='+code;
    const value=link?url.href:code;
    try{
        await navigator.clipboard.writeText(value);
        roomMessage(link?'已复制邀请链接，等待朋友加入…':'已复制房间号，等待朋友加入…');
    }catch{
        if(link)roomMessage(value);
        else{$('code').select();roomMessage('请手动复制已选中的房间号。');}
    }
}
document.addEventListener('DOMContentLoaded',()=>{
    $('copyCode').onclick=()=>shareRoom(false);
    $('copyLink').onclick=()=>shareRoom(true);
});
