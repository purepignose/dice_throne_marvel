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
    const browser=await chromium.launch({channel:'chrome',headless:true});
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
            await guest.waitForSelector('canvas',{timeout:30000});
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
        await Promise.all([click(host,1270,650),click(guest,460,650)]);
        await until(async()=>pages.length && (await state(guest)).cursor.join()==='7,2');
        await delay(350);await snap(host,'duel');
        await Promise.all(pages.map(p=>p.keyboard.press('Enter')));
        await until(async()=>!!(await state(guest)).heroes);
        const check=async()=>{
            await delay(200);
            const pair=await Promise.all(pages.map(state));
            for(const [i,j] of pair.entries()){
                assert.equal(j.me,i);assert.deepEqual(j.heroes,[7,2]);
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
            await delay(200);j=await check();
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
        await snap(host,'loki');await snap(guest,'doctor');
        console.log('WebRTC: both seats agree after manual stop',j.dice);
        await click(pages[j.actor],933,308);
        await click(pages[j.actor],990,590);
        await until(async()=>(await state(guest)).spin===30);
        await delay(200);await pages[j.actor].keyboard.press('Space');
        await delay(850);assert.equal((await check()).dice[0],j.dice[0]);
        await host.keyboard.press('Tab');await delay(300);await host.keyboard.press('Tab');
        await click(host,170,203);await delay(300);await host.keyboard.press('Escape');
        if(process.env.FULL_MATCH){
            await Promise.all(pages.map(p=>p.evaluate(()=>{
                Module._input_key(9,0);
                const click=(x,y)=>Module._paint(x,y,1);
                window.steps=0;
                let last='',repeats=0;
                const turn=setInterval(()=>{
                    const body=Module.ccall('visible_state','string',[],[]);
                    const j=JSON.parse(body);
                    if(j.phase===9||!playing){clearInterval(turn);return;}
                    if(j.actor!==j.me)return;
                    if(body===last && ++repeats<10)return;
                    last=body;repeats=0;window.steps++;
                    Module._paint(-1,-1,0);
                    const has=n=>j.moves.some(m=>m[0]===n);
                    if(has(-5))click(1100,580);
                    else if(has(-7)){
                        if(j.question.startsWith('幻象 · 从左'))click(720,730);
                        else if(j.question.startsWith('幻象 · 是否推荐'))click(720,730);
                        else if(j.question.startsWith('选择幻象'))click(720,744);
                        else if(j.illusion!==-1)click(720,690);
                        else click(400,260);
                    }else if(has(-2))click(952,436);
                    else if(has(-1))click(990,594);
                    else if(has(0))click(1270,594);
                    else if(j.phase===8){click(230,760);click(775,265);}
                },45);
            })));
            try{
                await host.waitForFunction(()=>JSON.parse(Module.ccall('visible_state','string',[],[])).phase===9,null,{timeout:75000});
                const final=await check();
                console.log('Finished',final.turn,final.result,final.players.map(p=>p.hp));
                await snap(host,'victory');
            }catch(e){
                for(const p of pages){
                    const j=await state(p);console.log(j.turn,j.phase,j.actor,j.question,j.moves.slice(0,3));
                    await snap(p,'blocked'+j.me);
                }
                throw e;
            }
        }
        await host.close();
        const first=await load();
        const opened=first.waitForEvent('popup');await first.click('#local');
        const second=await opened;monitor(second);
        await first.waitForSelector('canvas');await second.waitForSelector('canvas');
        await until(async()=>!!(await state(second))?.selecting);
        await first.keyboard.press('Enter');await second.keyboard.press('Enter');
        await until(async()=>!!(await state(second)).heroes);
        console.log('Same-browser: two windows in game');
        if(process.env.ALL_HEROES){
            for(let i=0;i<8;i++){
                const p=await load();
                await p.click('#solo');await p.selectOption('#bot',String((i+1)%8));
                await p.click('#next');await p.waitForSelector('canvas');
                await delay(150);await click(p,160+i*160,665);
                await until(async()=>(await state(p)).cursor[0]===i);
                await p.keyboard.press('Enter');
                await until(async()=>!!(await state(p)).heroes);
                assert.equal((await state(p)).heroes[0],i);
                await delay(300);
                await p.keyboard.press('Tab');await delay(200);
                await p.keyboard.press('Tab');await delay(100);
                await click(p,160,207);await delay(200);await p.keyboard.press('Escape');
                assert(await p.locator('canvas').isVisible());
                await p.close();
            }
            console.log('Eight solo selections, panel switches and guides passed');
        }
        assert.deepEqual(errors,[]);
    }finally{console.log('Browser errors:',errors);await browser.close();}
})().catch(e=>{console.error(e);process.exitCode=1;});
