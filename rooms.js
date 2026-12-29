'use strict';
// PeerJS is used for discovery only. The host continues to send Game::view(1).
let endpoint=null, alarm, isHost=false;
// Keep room discovery stable, but reject mixed rulesets before exchanging any game state.
const roomPrefix='dt-marvel-v1-', protocol=2;
const readyMessage='ready-v'+protocol, startMessage='start-v'+protocol;
const versionMismatch='双方版本不符，请刷新后重试。';
function closeRoom(){
    clearTimeout(alarm);
    const old=endpoint;
    endpoint=null;
    old?.destroy();
}
function roomMessage(text){$('roomMessage').textContent=text;}
function openRoom(host,code=''){
    teardown();
    isHost=host;
    $('classic').hidden=true;
    $('rooms').hidden=false;
    $('title').textContent=host?'创建房间':'加入房间';
    $('hint').textContent=host?'把房间号或链接发给一位朋友，保持此窗口打开。':'输入朋友的房间号，双方连通后进入选人。';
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
    roomMessage('使用 PeerJS 公共服务和 WebRTC，仅与信任的朋友分享。');
    if(!dialog.open)dialog.showModal();
    if(host)connectRoom(true);
    else $('code').focus();
}
function randomCode(){
    return String(crypto.getRandomValues(new Uint32Array(1))[0]%100000000).padStart(8,'0');
}
function connectRoom(host,retries=0){
    const code=host?randomCode():$('code').value.replace(/[\s-]/g,'');
    if(!/^\d{8}$/.test(code)){
        roomMessage('请填写 8 位数字房间号。');
        $('code').focus();
        return;
    }
    Arena.unlock();
    closeRoom();
    $('connect').disabled=true;
    $('code').readOnly=true;
    roomMessage(host?'正在注册房间…':'正在查找房间…');
    let node,channel;
    function failed(message){
        if(node && node!==endpoint)return;
        if(playing){Arena.fail(message,true);return;}
        closeRoom();
        $('connect').disabled=false;
        $('connect').hidden=false;
        $('share').hidden=true;
        $('code').readOnly=host;
        if(host){$('code').value='';$('code').placeholder='房间未连接';}
        roomMessage(message);
    }
    function timeout(){
        clearTimeout(alarm);
        alarm=setTimeout(()=>failed('连接超时，请换个网络重试，或使用下方的手动连接。'),25000);
    }
    function start(){
        if(endpoint!==node || playing)return;
        clearTimeout(alarm);
        // Only one guest per game. Remove the room from the public signaling server.
        transport={
            get readyState(){return channel.open?'open':'closed';},
            send:body=>channel.send(body),
            close:()=>channel.close()
        };
        node.disconnect();
        play(host?0:1);
    }
    function bind(conn){
        if(node!==endpoint || channel || playing || conn.label!==roomPrefix+'battle'){
            conn.close();return;
        }
        channel=conn;
        timeout();
        $('share').hidden=true;
        roomMessage('已找到对方，正在建立游戏连接…');
        conn.on('error',()=>failed('对战连接失败，请重新连接。'));
        conn.on('close',()=>failed('对方已离开或网络已断开。'));
        conn.on('open',()=>{
            if(node!==endpoint)return;
            if(!host)conn.send(readyMessage);
        });
        conn.on('data',body=>{
            if(node!==endpoint)return;
            if(!playing){
                if(host && body===readyMessage){
                    conn.send(startMessage);
                    start();
                }else if(!host && body===startMessage)start();
                else failed(versionMismatch);
            }else receive(body);
        });
    }
    try{
        node=endpoint=new Peer(host?roomPrefix+code:roomPrefix+'guest-'+crypto.randomUUID(),{secure:true});
        timeout();
        node.on('open',()=>{
            if(node!==endpoint || playing)return;
            if(!host){
                bind(node.connect(roomPrefix+code,{label:roomPrefix+'battle',reliable:true,serialization:'json'}));
                return;
            }
            clearTimeout(alarm);
            $('code').value=code;
            $('share').hidden=false;
            $('connect').hidden=true;
            roomMessage('等待朋友加入…　1 / 2');
        });
        node.on('connection',conn=>{
            if(host)bind(conn);else conn.close();
        });
        node.on('disconnected',()=>{
            if(node===endpoint && !transport && !playing && !channel)failed('房间服务连接中断，请重试。');
        });
        node.on('error',err=>{
            if(node!==endpoint || playing)return;
            if(host && err.type==='unavailable-id' && retries<3){connectRoom(true,retries+1);return;}
            failed(err.type==='peer-unavailable'?'房间不存在、已满或已关闭。请核对号码。':'无法连接房间服务，请重试或使用手动连接。');
        });
    }catch{failed('房间服务不可用，请使用手动连接。');}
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
