// Replay guest snapshots in the real canvas. No test hooks in the shipped game.
const {chromium}=require('playwright');
const assert=require('node:assert/strict');
const url=process.env.GAME_URL || 'http://127.0.0.1:8123/';
(async()=>{
    const browser=await chromium.launch({channel:'chrome',headless:true});
    try {
        const errors=[];
        async function load(){
            const page=await browser.newPage({viewport:{width:1152,height:720}});
            page.on('pageerror',err=>errors.push(err.message));
            await page.goto(url);
            await page.waitForSelector('#modes:enabled');
            return page;
        }
        const solo=await load();
        await solo.click('#solo');await solo.selectOption('#bot','2');await solo.click('#next');
        await solo.waitForSelector('canvas');
        await solo.mouse.click(1024,532);
        const state=()=>JSON.parse(Module.ccall('visible_state','string',[],[]));
        await solo.waitForFunction(()=>JSON.parse(Module.ccall('visible_state','string',[],[])).cursor[0]===7);
        await solo.keyboard.press('Enter');
        await solo.waitForFunction(()=>!!JSON.parse(Module.ccall('visible_state','string',[],[])).heroes);
        const j=await solo.evaluate(state);
        await solo.close();
        j.heroes.reverse();j.players.reverse();
        Object.assign(j,{me:1,active:0,actor:1,phase:6,roller:0,dice:[3,4,6,6,2]});
        const p=await load();
        await p.evaluate(()=>{
            window.sent=[];
            window.labels=new Map();
            const label=Arena.label.bind(Arena);
            Arena.label=(...args)=>{
                labels.set(args[0],{bold:!!args[4],size:args[3]});
                label(...args);
            };
            transport={readyState:'open',send:body=>sent.push(JSON.parse(body))};
            play(1);
        });
        let revision=0;
        const frames=()=>p.evaluate(()=>new Promise(resolve=>requestAnimationFrame(()=>requestAnimationFrame(()=>requestAnimationFrame(()=>resolve())))));
        const packets=()=>p.evaluate(()=>sent.map(m=>m[2]));
        async function show(question,n){
            j.question=question;
            j.moves=Array.from({length:n},(_,i)=>[-7,'翻开第 '+(i+1)+' 张',i,0]);
            if(!question)j.moves=[[0,'确认技能',0,0]];
            await p.evaluate(packet=>receive(JSON.stringify(packet)),[++revision,(await packets()).length,j]);
            await frames();
            assert(await p.locator('canvas').isVisible());
        }
        async function snap(name){
            if(process.env.SNAPSHOTS)await p.screenshot({path:'web/.build/'+name+'.png'});
        }
        async function tap(x,y=400){await p.mouse.click(.8*x,.8*y);await frames();}
        async function drag(x,to){
            await p.mouse.move(.8*x,320);await p.mouse.down();
            await p.mouse.move(.8*to,320,{steps:5});await p.mouse.up();await frames();
        }
        await show('幻象 · 从左至右安排牌序',6);
        await drag(428,100);await drag(428,1012);
        await tap(428);await tap(720);
        await snap('order');
        assert.deepEqual(await packets(),[]);
        await tap(720,730);
        assert.deepEqual(await packets(),[3]); // [1,2,0]
        await show('幻象 · 是否推荐位置？',4);
        await tap(428);await tap(428);await tap(1012);await tap(720);
        await snap('suggest');
        assert.deepEqual(await packets(),[3]);
        await tap(720,730);
        assert.deepEqual(await packets(),[3,2]);
        await show('选择幻象 · 对方推荐第 2 张',4);
        await snap('backs');
        await tap(720);
        assert.deepEqual(await packets(),[3,2,1]);
        Object.assign(j,{phase:2,announcement:'预兆',skill:'slot0'});
        await show('',1);
        await p.mouse.move(900,380);await p.waitForTimeout(450);
        await snap('response');
        assert(await p.evaluate(()=>labels.get('预兆')?.bold && labels.get('预兆').size>=28
            && labels.has('对方 · 预兆') && labels.has('确认「预兆」')));
        await tap(1250,590);
        assert.deepEqual(await packets(),[3,2,1,0]);
        j.reply='瞬时行动测试';
        await show('',1);
        assert(await p.evaluate(()=>labels.get('瞬时行动测试')?.bold && labels.has('原技能   /   预兆')));
        Object.assign(j,{phase:6,reply:'',announcement:'',skill:''});
        const swaps=[[],[[1,2]],[[0,1]],[[0,1],[1,2]],[[1,2],[0,1]],[[0,2]]];
        for (const [i,pairs] of swaps.entries()){
            await show('幻象 · 从左至右安排牌序',6);
            for(const [a,b] of pairs)await drag(428+292*a,428+292*b);
            await tap(720,730);
            assert.equal((await packets()).at(-1),i);
            await show('幻象 · 是否推荐位置？',4);
            await tap(720);await tap(720);
            await tap(720,730);
            assert.equal((await packets()).at(-1),0);
        }
        assert.equal((await packets()).length,16);
        assert.deepEqual(errors,[]);
        console.log('Drag, tap swap, cancel, recommendation, reveal and skill response passed');
    } finally {await browser.close();}
})().catch(e=>{console.error(e);process.exitCode=1;});
