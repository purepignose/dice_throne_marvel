'use strict';
// A last resort for two browsers that can reach the signaling server but cannot
// exchange ICE packets. Only the PeerJS offer carries the random session key.
// The public broker sees two unrelated-to-the-room topics and opaque frames.
function relayInvite(){
    return {id:crypto.randomUUID(),key:Array.from(crypto.getRandomValues(new Uint8Array(32)))};
}
function validInvite(invite){
    return /^[0-9a-f-]{36}$/.test(invite?.id) && Array.isArray(invite.key) &&
        invite.key.length===32 && invite.key.every(n=>Number.isInteger(n)&&n>=0&&n<=255);
}
function relayChannel(invite,host){
    const client=new Paho.Client('wss://broker.emqx.io:8084/mqtt','dt'+crypto.randomUUID().slice(0,20));
    const prefix='dt/1/'+invite.id+'/';
    const to=prefix+(host?'guest':'host'), from=prefix+(host?'host':'guest');
    const key=crypto.subtle.importKey('raw',new Uint8Array(invite.key),'AES-GCM',false,['encrypt','decrypt']);
    const enc=new TextEncoder(),dec=new TextDecoder();
    const events={};
    let closed=false, ping, will, sent=0, received=0;
    let incoming=Promise.resolve(),outgoing=Promise.resolve();

    async function seal(text){
        const iv=crypto.getRandomValues(new Uint8Array(12));
        const encrypted=await crypto.subtle.encrypt({name:'AES-GCM',iv,additionalData:enc.encode(to)},
            await key,enc.encode(text));
        const bytes=new Uint8Array(12+encrypted.byteLength);
        bytes.set(iv);bytes.set(new Uint8Array(encrypted),12);
        const message=new Paho.Message(bytes);
        message.destinationName=to;
        return message;
    }
    function stop(){
        if(closed)return;
        closed=true;
        clearInterval(ping);
        channel.open=false;
        if(client.isConnected()){
            if(will)client.send(will);
            client.disconnect();
        }
    }
    function lost(){
        if(closed)return;
        stop();
        events.close();
    }
    function send(text){
        // WebCrypto is asynchronous. Preserve the engine's reliable, ordered
        // packet contract, including the start message before the first view.
        outgoing=outgoing.then(async()=>{
            if(closed)return;
            const msg=await seal(text);
            if(!closed)client.send(msg);
        }).catch(lost);
    }
    async function read(bytes){
        if(closed || bytes.length<28 || bytes.length>524400)return;
        let text;
        try{
            const plain=await crypto.subtle.decrypt({name:'AES-GCM',iv:bytes.slice(0,12),
                additionalData:enc.encode(from)},await key,bytes.slice(12));
            text=dec.decode(plain);
        }catch{return;} // Ignore unrelated messages on the public service.
        if(closed)return;
        if(text==='leave'){lost();return;}
        if(!channel.open){
            channel.open=true;
            clearInterval(ping);
            send('hello');
            events.open();
        }
        if(text==='hello')return;
        const [seq,body]=JSON.parse(text);
        if(seq<=received)return;
        if(seq!==received+1 || typeof body!=='string'){lost();return;}
        received=seq;
        events.data(body);
    }
    const channel={
        open:false,relay:true,
        on:(event,callback)=>{events[event]=callback;},
        send:body=>send(JSON.stringify([++sent,body])),
        close:stop
    };
    client.onConnectionLost=lost;
    client.onMessageArrived=msg=>{
        if(closed || msg.retained || msg.destinationName!==from)return;
        incoming=incoming.then(()=>read(msg.payloadBytes)).catch(lost);
    };
    seal('leave').then(message=>{
        if(closed)return;
        will=message;
        client.connect({useSSL:true,mqttVersion:4,timeout:10,keepAliveInterval:25,
            cleanSession:true,willMessage:will,onFailure:lost,
            onSuccess(){
                if(closed){client.disconnect();return;}
                client.subscribe(from,{qos:0,timeout:6,onFailure:lost,onSuccess(){
                    if(closed || channel.open)return;
                    send('hello');
                    ping=setInterval(()=>send('hello'),1500);
                }});
            }});
    }).catch(lost);
    return channel;
}
