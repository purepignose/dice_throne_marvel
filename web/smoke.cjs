// Start the static server first. Set NODE_PATH if Playwright is installed outside the project.
const {chromium}=require('playwright');
const assert=require('node:assert/strict');
const url=process.env.GAME_URL || 'http://127.0.0.1:8123/';
const state=p=>p.evaluate(()=>JSON.parse(Module.ccall('visible_state','string',[],[])));
const click=(p,x,y)=>p.mouse.click(x*.8,y*.8);
const delay=ms=>new Promise(r=>setTimeout(r,ms));
async function until(fn){
    for(let i=0;i<90;i++){if(await fn())return;await delay(100);}
    throw Error('Timeout: '+fn.toString());
}
(async()=>{
    const browser=await chromium.launch({channel:process.env.BROWSER_CHANNEL||'chrome',headless:true});
    const errors=[];
    function monitor(page){
        page.on('pageerror',e=>{errors.push(String(e));console.error(e.message);});
        page.on('console',m=>{if(m.type()==='error')console.error(m.text().slice(0,180));});
        page.on('console',m=>{if(m.type()==='error')errors.push(m.text());});
        page.setDefaultTimeout(35000);
    }
    const snap=async(p,name)=>{
        if(process.env.SNAPSHOTS)await p.screenshot({path:'web/.build/'+name+'.png'});
    };
    try{
        async function load(){
            const p=await browser.newPage({viewport:{width:1152,height:720}});
            if(process.env.NO_DIRECT)await p.addInitScript(()=>{
                const RTC=window.RTCPeerConnection;
                window.RTCPeerConnection=class extends RTC{
                    constructor(config){super({...config,iceServers:[],iceTransportPolicy:'relay'});}
                };
            });
            monitor(p);await p.goto(url);await p.waitForSelector('#modes:enabled');return p;
        }
        const [host,guest]=await Promise.all([load(),load()]);
        await snap(host,'lobby');
        if(!process.env.MANUAL){
            if(process.env.ROOM_EDGES){
                await host.click('#create');
                await host.waitForSelector('#share');
                const cancelled=await host.inputValue('#code');
                await host.click('#cancel');
                await guest.click('#join');
                await guest.fill('#code','123');
                await guest.click('#connect');
                assert.match(await guest.innerText('#roomMessage'),/8 位/);
                await guest.fill('#code',cancelled);
                await guest.click('#connect');
                await guest.waitForSelector('#connect:enabled');
                assert.match(await guest.innerText('#roomMessage'),/不存在|关闭/);
                await guest.click('#cancel');
                console.log('Invalid input and cancelled room rejected');
            }
            await host.click('#create');
            await host.waitForSelector('#share',{timeout:30000});
            const code=await host.inputValue('#code');
            assert.match(code,/^\d{8}$/);
            if(process.env.LINK){
                await guest.goto(url+'#room='+code);
                await guest.waitForSelector('#code');
                assert.equal(await guest.inputValue('#code'),code);
            }else{
                await guest.click('#join');
                await guest.fill('#code',code);
            }
            await guest.click('#connect');
            try{await guest.waitForSelector('canvas',{timeout:42000});}
            catch(e){
                for(const page of [host,guest])console.log(await page.textContent('#roomMessage'));
                throw e;
            }
            if(process.env.NO_DIRECT){
                for(const page of [host,guest])assert(await page.evaluate(()=>transport?.relay));
                console.log('Both players connected through relay with all ICE candidates disabled');
            }
            console.log('Room connected');
            if(process.env.ROOM_EDGES){
                const extra=await load();
                await extra.click('#join');
                await extra.fill('#code',code);
                await extra.click('#connect');
                await extra.waitForSelector('#connect:enabled');
                assert.match(await extra.innerText('#roomMessage'),/已满/);
                assert(await host.isVisible('canvas') && await guest.isVisible('canvas'));
                await extra.close();
                console.log('Third player rejected without interrupting match');
            }
        }else{
            for(const [p,btn] of [[host,'create'],[guest,'join']]){
                await p.click('#'+btn);await p.click('#manual');await p.uncheck('#stun');
            }
            await host.click('#next');await host.waitForSelector('#outgoing');
            await guest.fill('#incoming',await host.inputValue('#outgoing'));
            await guest.click('#next');await guest.waitForSelector('#outgoing');
            await host.fill('#incoming',await guest.inputValue('#outgoing'));
            await host.click('#next');
        }
        const pages=[host,guest];
        await Promise.all(pages.map(p=>p.waitForSelector('canvas')));
        await until(async()=>!!(await state(guest))?.selecting);
        const roster=process.env.ROSTER?process.env.ROSTER.split(',').map(Number):process.env.REVERSE?[2,7]:[7,2];
        const teams=await host.evaluate(()=>JSON.parse(Module.ccall('roster_series','string',[],[])));
        const tabOf=id=>teams.findIndex(s=>id>=s.first && id<s.first+s.count);
        assert(roster.length===2 && roster.every(id=>Number.isInteger(id) && tabOf(id)>=0));
        const selectHeroes=()=>Promise.all(pages.map(async(p,i)=>{
            const tab=tabOf(roster[i]),team=teams[tab];
            await click(p,578+157*tab,39);
            await delay(150);
            await click(p,800-80*team.count+160*(roster[i]-team.first),650);
        }));
        await selectHeroes();
        await until(async()=>(await state(guest)).cursor.join()===roster.join());
        await delay(350);await snap(host,'duel');
        await Promise.all(pages.map(p=>p.keyboard.press('Enter')));
        await until(async()=>!!(await state(guest)).heroes);
        const check=async()=>{
            await delay(200);
            const pair=await Promise.all(pages.map(state));
            for(const [i,j] of pair.entries()){
                assert.equal(j.me,i);assert.deepEqual(j.heroes,roster);
                assert.equal(j.hand.length,j.players[i].cards);
                assert(!('hand' in j.players[1-i]));
                if(j.actor!==i){
                    assert.equal(j.moves.length,0);
                    assert(!('cardBlocks' in j));
                }else if(j.phase!==9){
                    const blocked=Object.keys(j.cardBlocks||{}).map(Number);
                    assert(blocked.every(id=>j.hand.includes(id)));
                    for(const id of j.hand){
                        const canUse=j.moves.some(m=>m[0]===id && m[2]!==-1);
                        assert.equal(blocked.includes(id),!canUse);
                    }
                }
                for(const key of ['hand','intel','moves','me','extra','cardBlocks'])delete j[key];
            }
            assert.deepEqual(pair[0],pair[1]);
            return pair[0];
        };
        let j=await check();
        for(let i=0;i<2;i++){
            await click(pages[j.actor],1270,590);
            await until(async()=>(await Promise.all(pages.map(state))).every(s=>s.phase!==j.phase || s.passes!==j.passes));
            j=await check();
        }
        assert.equal(j.phase,1);
        await click(pages[j.actor],990,590);
        await until(async()=>(await state(guest)).spin>0);
        await delay(700);
        j=await check();assert(j.spin);
        await pages[j.actor].keyboard.press('Space');
        await until(async()=>!(await state(host)).spin && !(await state(guest)).spin);
        await delay(900);j=await check();
        assert(j.dice.length===5 && j.dice.every(n=>n>=1&&n<=6));
        for(const [i,p] of pages.entries())await snap(p,'seat-'+roster[i]);
        console.log('Both seats agree after manual stop',j.dice);
        await click(pages[j.actor],933,308);
        await click(pages[j.actor],990,590);
        await until(async()=>(await state(guest)).spin===30);
        await delay(200);await pages[j.actor].keyboard.press('Space');
        await until(async()=>(await Promise.all(pages.map(state))).every(s=>!s.spin));
        await delay(850);assert.equal((await check()).dice[0],j.dice[0]);
        await host.keyboard.press('Tab');await delay(300);await host.keyboard.press('Tab');
        await click(host,170,203);await delay(300);await host.keyboard.press('Escape');
        if(process.env.FULL_MATCH){
            await Promise.all(pages.map(p=>p.evaluate(()=>{
                Module._input_key(9,0);
                const click=(x,y)=>Module._paint(x,y,1);
                window.steps=0;
                // Read the first visible choice from the canvas text run. Compact prompts,
                // card browsers and skill selectors have different vertical positions.
                const label=Arena.label.bind(Arena);
                let firstChoiceY=null;
                Arena.label=(...a)=>{
                    const [,x,y,size,,,,sy]=a;
                    if(firstChoiceY===null && x>=260 && x<865 && y>=239 && y<474 && size===20)
                        firstChoiceY=y+size*sy/2;
                    label(...a);
                };
                let last='',repeats=0;
                const turn=setInterval(()=>{
                    const body=Module.ccall('visible_state','string',[],[]);
                    const j=JSON.parse(body);
                    if(j.phase===9||!playing){clearInterval(turn);return;}
                    if(j.actor!==j.me)return;
                    if(body===last && ++repeats<10)return;
                    last=body;repeats=0;window.steps++;
                    firstChoiceY=null;
                    Module._paint(-1,-1,0);
                    const has=n=>j.moves.some(m=>m[0]===n);
                    if(has(-5))click(1100,580);
                    else if(has(-7)){
                        if(j.moves[0][4]?.diceMask){
                            const n=j.effectDice.length, bits=j.moves[0][4].diceMask;
                            for(let i=0;i<n;i++)if(bits&(1<<i))click(720+(i-(n-1)/2)*(n>4?160:n>3?195:213),448);
                            click(992,620);
                        }else if(j.reveal)click(720,766);
                        else if(j.choiceCards?.length)click(700,665);
                        else if(j.moves.some(m=>m[4]?.card || m[4]?.doll!=null)){
                            const count=new Set(j.moves.map(m=>m[4]?.card || -(1+m[4]?.doll)).filter(Boolean)).size;
                            click(500,count>5?320:420);
                            click(1030,750);
                        }else if(j.question.startsWith('幻象 · 从左'))click(720,730);
                        else if(j.question.startsWith('幻象 · 是否推荐'))click(720,730);
                        else if(j.question.startsWith('选择幻象'))click(720,744);
                        else if(j.illusion!==-1)click(720,690);
                        else click(400,firstChoiceY??260);
                    }else if(has(-2))click(952,436);
                    else if(has(-1) && j.singleReroll)click(935,309);
                    else if(j.moves.some(m=>m[0]===-1 && m[3]>0)){click(935,309);click(990,594);}
                    else if(has(-1))click(990,594);
                    else if(has(0))click(1270,594);
                    else if(j.phase===8){
                        const n=j.hand.length;
                        const idx=j.hand.findIndex(id=>j.moves.some(m=>m[0]===id&&m[2]===-1&&
                            !j.moves.some(a=>a[0]===id&&a[2]!==-1)));
                        const i=idx<0 || idx>=10 ? 0 : idx;
                        click(n>=9?236+i*124:720+(i-(n-1)/2)*(n===8?138:152),760);
                        if(j.moves.some(m=>m[0]===j.hand[i]&&m[2]!==-1))click(1050,790);
                        else click(775,265);
                    }
                },45);
            })));
            try{
                await host.waitForFunction(()=>JSON.parse(Module.ccall('visible_state','string',[],[])).phase===9,null,{timeout:process.env.NO_DIRECT?300000:75000});
                await until(async()=>(await state(guest)).phase===9);
                const final=await check();
                console.log('Finished',final.turn,final.result,final.players.map(p=>p.hp));
                await snap(host,'victory');
                assert.equal(final.hpByTurn.length,final.turn+1);
                assert.deepEqual(final.hpByTurn[0],[50,50]);
                assert.deepEqual(final.hpByTurn.at(-1),final.players.map(p=>p.hp));
                await delay(550);await snap(guest,'rematch-guest');
                if(process.env.REMATCH){
                    async function respond(p,x,from,declined=-1){
                        await click(p,x,684);
                        await until(async()=>(await Promise.all(pages.map(state))).every(s=>
                            s.rematch?.from===from && s.rematch.declined===declined));
                        await delay(120);
                    }
                    await respond(guest,1050,1);
                    await snap(host,'rematch-invitation');
                    await respond(guest,1050,-1);
                    await respond(host,1050,0);
                    await respond(guest,1220,-1,1);
                    await respond(guest,1050,1);
                    await click(host,935,684);
                    await until(async()=>(await Promise.all(pages.map(state))).every(s=>s.selecting));
                    for(const s of await Promise.all(pages.map(state))){
                        assert.deepEqual(s.locked,[false,false]);
                        assert.deepEqual(s.cursor,roster);
                    }
                    await delay(240);await snap(guest,'rematch-select');
                    roster.splice(0,2,0,5);
                    await selectHeroes();
                    await until(async()=>(await state(guest)).cursor.join()===roster.join());
                    await delay(150);await Promise.all(pages.map(p=>p.keyboard.press('Enter')));
                    await until(async()=>!!(await state(guest)).heroes);
                    const fresh=await check();
                    assert.equal(fresh.turn,1);assert.equal(fresh.phase,0);
                    assert.deepEqual(fresh.players.map(p=>p.hp),[50,50]);
                    assert(!fresh.rematch && !fresh.hpByTurn && fresh.log.length===2);
                    await click(pages[fresh.actor],1270,590);
                    await until(async()=>(await state(guest)).passes===1);
                    await check();
                    console.log('Invite, cancel, decline, accept, reselect and second game passed');
                    assert.deepEqual(errors,[]);
                    return;
                }
            }catch(e){
                for(const p of pages){
                    const j=await state(p);console.log(j.turn,j.phase,j.actor,j.question,j.moves.slice(0,3));
                    await snap(p,'blocked'+j.me);
                }
                throw e;
            }
        }
        await host.close();
        if(process.env.FULL_MATCH){
            await delay(500);
            assert(await guest.locator('canvas').isVisible());
            await until(async()=>(await state(guest))?.peerLeft===true);
            assert.equal((await state(guest)).phase,9);
            await click(guest,915,761);await delay(250);await snap(guest,'guest-postgame');
            await guest.keyboard.press('Escape');await delay(100);
            await click(guest,1200,761);await guest.waitForSelector('#modes:enabled');
            assert.equal(new URL(guest.url()).hash,'');
            console.log('Guest kept the result after the host left and returned to the lobby');
        }
        const first=await load();
        const opened=first.waitForEvent('popup');await first.click('#local');
        const second=await opened;monitor(second);
        await first.waitForSelector('canvas');await second.waitForSelector('canvas');
        await until(async()=>!!(await state(second))?.selecting);
        await first.keyboard.press('Enter');await second.keyboard.press('Enter');
        await until(async()=>!!(await state(second)).heroes);
        assert.equal(new URL(second.url()).hash,'');
        // Sell a card on the opening turn. Compare both copies of the public discard count.
        const windows=[first,second], seller=(await state(first)).active;
        const before=await state(windows[seller]), saleCard=before.hand[0];
        await delay(700);
        await click(windows[seller],492,762);
        await delay(170);await click(windows[seller],1060,790);
        for(const p of windows){
            await until(async()=>(await state(p)).players[seller].used.at(-1)===saleCard);
            const after=(await state(p)).players[seller];
            assert.equal(after.cards,before.hand.length-1);
            assert.equal(after.cp,before.players[seller].cp+1);
        }
        await windows[seller].mouse.move(682,509);
        await delay(1170);await snap(windows[seller],'after-sale');
        await second.reload();
        await second.waitForSelector('#modes:enabled');
        await first.waitForSelector('#status button');
        assert.match(await first.innerText('#status'),/已离开/);
        await first.click('#status button');await first.waitForSelector('#modes:enabled');
        await Promise.all([first.close(),second.close()]);
        console.log('Same-browser: two windows in game, reload returns both to a usable lobby');
        if(process.env.ALL_HEROES){
            const total=teams.reduce((n,s)=>n+s.count,0);
            for(let i=0;i<total;i++){
                const tab=tabOf(i),team=teams[tab],pos=i-team.first;
                const p=await load();
                await p.click('#solo');
                if(tab)await p.click('#botSeries'+tab);
                await p.getByRole('radio').nth((pos+1)%team.count).check();
                await p.click('#next');await p.waitForSelector('canvas');
                await delay(150);if(tab){await click(p,578+157*tab,39);await delay(150);}
                await click(p,800-team.count*80+pos*160,665);
                await until(async()=>(await state(p)).cursor[0]===i);
                await p.keyboard.press('Enter');
                await until(async()=>!!(await state(p)).heroes);
                assert.deepEqual((await state(p)).heroes,[i,team.first+(pos+1)%team.count]);
                await delay(600);
                await snap(p,'solo-'+i);
                await p.keyboard.press('Tab');await delay(200);
                await p.keyboard.press('Tab');await delay(100);
                await click(p,160,207);await delay(200);await p.keyboard.press('Escape');
                assert(await p.locator('canvas').isVisible());
                await p.close();
            }
            console.log(total,'solo selections, panel switches and guides passed');
        }
        assert.deepEqual(errors,[]);
    }finally{console.log('Browser errors:',errors);await browser.close();}
})().catch(e=>{console.error(e);process.exitCode=1;});
