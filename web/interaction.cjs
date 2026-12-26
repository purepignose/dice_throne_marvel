// Replay guest snapshots in the real canvas. No test hooks in the shipped game.
const {chromium}=require('playwright');
const assert=require('node:assert/strict');
const url=process.env.GAME_URL || 'http://127.0.0.1:8123/';
(async()=>{
    const browser=await chromium.launch({channel:'chrome',headless:true});
    try {
        const errors=[];
        async function load(){
            const page=await browser.newPage({hasTouch:true,viewport:{width:1152,height:720}});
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
        j.heroes.reverse();j.players.reverse();delete j.cardBlocks;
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
        async function show(question,n,moves){
            j.question=question;
            j.moves=Array.from({length:n},(_,i)=>[-7,'翻开第 '+(i+1)+' 张',i,0]);
            if(!question)j.moves=moves||[[0,'确认技能',0,0]];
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
        const close=async()=>{await p.keyboard.press('Escape');await frames();};
        const seen=text=>p.evaluate(t=>labels.has(t),text);
        await show('幻象 · 从左至右安排牌序',6);
        await drag(428,1012);await close();await tap(1270,590);
        await tap(720,730);
        assert.equal((await packets()).at(-1),5);
        Object.assign(j,{phase:1,active:1,roller:1,rolls:1});
        await show('',0,[[-1,'重投未锁定骰子',0,0],[0,'放弃进攻',0,0]]);
        await tap(1270,590);assert(await seen('确认放弃'));
        await snap('skip');await tap(560,520);
        await tap(1270,590);await tap(80,440);
        assert.equal((await packets()).length,17);
        await tap(1270,590);await tap(860,520);
        assert.equal((await packets()).at(-1),1);
        Object.assign(j,{phase:0,dice:[],hand:[3,11],log:Array.from({length:36},(_,i)=>'测试记录 '+i)});
        Object.assign(j.players[1],{cp:1,used:Array.from({length:15},(_,i)=>i+1)});
        const sale=[3,'出售  +1 CP',-1,0];
        const choices=[sale,[3,'打出',0,0],[11,'出售  +1 CP',-1,0]];
        await show('',0,choices);
        await tap(356,750);
        assert(await seen('费用不足，还差 2 CP。'));
        await close();await tap(230,750);await snap('play');
        await tap(775,265);
        assert.equal((await packets()).at(-1),1);
        await show('',0,choices);
        await tap(230,750);await tap(1060,790);
        assert.equal((await packets()).at(-1),0);
        await show('',0,choices);
        async function touch(x,y){await p.touchscreen.tap(.8*x,.8*y);await frames();}
        await touch(644,164);await touch(1140,51);await touch(1140,51);
        assert(await seen('测试记录 35'));
        await close();await touch(625,80);await touch(1140,51);
        assert(await seen('6 – 15  /  15'));
        await tap(770,51);await close();
        assert.equal((await packets()).length,20);
        Object.assign(j,{phase:1,dice:[1,1,1,1,1],rolls:0});
        await show('',0,[[-2,'测试技能',0,0,'slot0',0],[0,'放弃进攻',0,0]]);
        await touch(1270,590);
        assert(await seen('还有技能可以宣告。放弃后，本次进攻不会发动技能。'));
        await close();await touch(950,435);
        assert.equal((await packets()).at(-1),0);
        await show('',0,[[0,'放弃进攻',0,0]]);
        await touch(1270,590);
        assert.equal((await packets()).length,22);
        Object.assign(j,{phase:8,dice:[],hand:[3,11,1,2,4,5,6]});
        await show('',0,[sale]);
        await touch(230,750);await touch(775,265);
        assert.equal((await packets()).length,23);
        console.log('Resume choice, skip guard, CP, sale, play and touch pagination passed');
        Object.assign(j,{phase:0,hand:[13,10],dice:[],active:1,roller:1});
        j.players[1].cp=3;
        await show('',0,[[13,'出售  +1 CP',-1,0],[10,'出售  +1 CP',-1,0]]);
        await touch(230,750);
        assert(await seen('想改对方的进攻骰，在「技能响应」时出牌。'));
        await snap('timing13');await close();
        await touch(355,750);
        assert(await seen('等到「伤害结算」，在确认扣血前选择要保护的玩家。'));
        await close();
        Object.assign(j,{phase:2,active:0,roller:0,dice:[1,2,3,4,5],skill:'slot0',announcement:'预兆'});
        await show('',0,[[0,'确认技能',0,0],[13,'骰 1 改为 6',0,6]]);
        assert(await seen('投掷阶段 · 技能响应') && await seen('改骰 · 2 CP'));
        await snap('window13');
        await touch(230,750);await touch(730,360);await touch(730,620);await touch(1120,760);
        assert.equal((await packets()).length,24);
        assert.equal((await packets()).at(-1),1);
        Object.assign(j,{phase:6,hand:[10],dice:[],passes:1});
        j.players[1].hit=8;j.players[1].cp=1;
        await show('',0,[[0,'结束响应',0,0],[10,'保护洛基',1,0]]);
        assert(await seen('投掷阶段 · 伤害结算') && await seen('减伤 · 1 CP'));
        await snap('window10');
        await touch(230,750);
        assert(await seen('保护自己 · 将受 8 点'));
        await touch(775,265);
        assert.equal((await packets()).length,25);
        assert.equal((await packets()).at(-1),1);
        console.log('Roll card timing, opponent die edit and damage prevention passed');
        Object.assign(j,{phase:0,active:1,passes:0,hand:[28,14],cardBlocks:{14:'需要两颗点数不同的己方骰子。'}});
        j.players[1].cp=3;
        await show('',0,[[28,'出售  +1 CP',-1,0],[28,'打出',0,0],[28,'额外 2 CP',2,0]]);
        await touch(230,750);
        assert(await seen('3 CP · 获得两枚幻象'));
        await snap('costs');await close();
        Object.assign(j,{phase:1,dice:[2,2,2,2,2],roller:1});
        await show('',0,[[0,'放弃进攻',0,0]]);
        await touch(355,750);
        assert(await seen('需要两颗点数不同的己方骰子。'));
        await snap('blocked');await close();
        Object.assign(j,{phase:8,hand:[9],cardBlocks:{}});
        await show('',0,[[9,'出售  +1 CP',-1,0],[9,'打出',0,0]]);
        await touch(230,750);await touch(775,265);
        assert.equal((await packets()).at(-1),1);
        Object.assign(j,{phase:0,heroes:[7,2],hand:[20],cardBlocks:{20:'本回合已准备过法术，请等到下个自己的回合。'}});
        j.players[1].book=[19];
        await show('',0,[[20,'出售  +1 CP',-1,0]]);
        await touch(230,750);
        assert(await seen('本回合已准备过法术，请等到下个自己的回合。'));
        await close();await touch(416,450);await touch(133,242);
        assert(await seen('法术已准备，等待允许施法的技能或卡牌。'));
        await close();await close();
        assert.equal((await packets()).length,26);
        console.log('Card guides, variable costs, disabled cards, discard and prepared spells passed');
        assert.deepEqual(errors,[]);
        console.log('Drag, tap swap, cancel, recommendation, reveal and skill response passed');
    } finally {await browser.close();}
})().catch(e=>{console.error(e);process.exitCode=1;});
