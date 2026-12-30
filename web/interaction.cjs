// Replay guest snapshots in the real canvas. No test hooks in the shipped game.
const {chromium}=require('playwright');
const assert=require('node:assert/strict');
const url=process.env.GAME_URL || 'http://127.0.0.1:8123/';
(async()=>{
    const browser=await chromium.launch({channel:process.env.BROWSER_CHANNEL||'chrome',headless:true});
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
        await solo.click('#solo');await solo.getByRole('radio',{name:'奇异博士'}).check();await solo.click('#next');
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
            const cast=Arena.seasonCast, token=Arena.seasonToken;
            window.finishers=new Set();
            window.tokenCues=new Set();
            Arena.seasonCast=(hero,slot,t,ultimate,...colors)=>{
                const drawn=cast(hero,slot,t,ultimate,...colors);
                if(drawn && ultimate && slot===8 && t>.25)finishers.add(hero);
                return drawn;
            };
            Arena.seasonToken=(id,...args)=>{token(id,...args);tokenCues.add(id);};
            const landscape=Arena.landscape;
            Arena.landscape=(hero,...args)=>{
                landscape(hero,...args);
                window.scene=['landscape',hero];
            };
            const sprite=Arena.sprite.bind(Arena);
            Arena.sprite=(id,left,top,...args)=>{
                const src=Arena.items[id].img.src;
                if(src?.includes('/assets/ui/skylines-')){
                    window.scene=[src.split('/').pop(), Math.floor(top/256)];
                }
                sprite(id,left,top,...args);
            };
            const label=Arena.label.bind(Arena);
            Arena.label=(...args)=>{
                labels.set(args[0],{bold:!!args[4],size:args[3]});
                label(...args);
            };
            transport={readyState:'open',send:body=>sent.push(JSON.parse(body)),close:()=>{}};
            play(1);
        });
        let revision=0;
        const frames=()=>p.evaluate(()=>new Promise(resolve=>requestAnimationFrame(()=>requestAnimationFrame(()=>requestAnimationFrame(()=>resolve())))));
        const packets=()=>p.evaluate(()=>sent.map(m=>m[2]));
        const roster=await p.evaluate(()=>JSON.parse(Module.ccall('roster_info','string',[],[])));
        const expectScene=async h=>assert.deepEqual(await p.evaluate(()=>window.scene),
            h>=16?['landscape',roster[h][1].split('/')[2]]:
            ['skylines-'+(1+Math.floor(h/4))+'.webp',h%4]);
        async function show(question,n,moves){
            j.question=question;
            j.moves=Array.from({length:n},(_,i)=>[-7,'翻开第 '+(i+1)+' 张',i,0]);
            if(moves || !question)j.moves=moves||[[0,'确认技能',0,0]];
            await p.evaluate(packet=>receive(JSON.stringify(packet)),[++revision,(await packets()).length,j]);
            await frames();
            assert(await p.locator('canvas').isVisible());
        }
        async function snap(name){
            if(process.env.SNAPSHOTS)await p.screenshot({path:'web/.build/'+name+'.png'});
        }
        const cardX=i=>j.hand.length>=9 ? 236+i*124 : 720+(i-(j.hand.length-1)/2)*(j.hand.length===8?138:152);
        async function tap(x,y=400){await p.mouse.click(.8*x,.8*y);await frames();}
        async function drag(x,to){
            await p.mouse.move(.8*x,320);await p.mouse.down();
            await p.mouse.move(.8*to,320,{steps:5});await p.mouse.up();await frames();
        }
        // A stale click from the previous view cannot accept an unseen action.
        j.question='';j.moves=[[0,'确认伤害',0,0]];
        await p.evaluate(packet=>{receive(JSON.stringify(packet));Module._paint(1270,590,1);},[++revision,0,j]);
        await frames();assert.deepEqual(await packets(),[]);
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
        // Even with a full discard pile, the open space to the right of the hand is inert.
        await tap(1350,756);assert(!await seen('1 – 10  /  15'));
        await tap(cardX(1),750);
        assert(await seen('费用不足，还差 2 CP。'));
        await close();await tap(cardX(0),750);await snap('play');
        await tap(775,265);
        assert.equal((await packets()).at(-1),1);
        await show('',0,choices);
        await tap(cardX(0),750);await tap(1060,790);
        assert.equal((await packets()).at(-1),0);
        await show('',0,choices);
        async function touch(x,y){await p.touchscreen.tap(.8*x,.8*y);await frames();}
        await touch(644,164);await touch(1140,51);await touch(1140,51);
        assert(await seen('测试记录 35'));
        await close();await touch(625,80);await touch(1140,51);
        assert(await seen('6 – 15  /  15'));
        await tap(770,51);await close();
        assert.equal((await packets()).length,20);
        const smallHand=j.hand;
        j.hand=Array.from({length:11},(_,i)=>i+1);
        await show('',0,j.hand.map(id=>[id,'出售  +1 CP',-1,0]));
        await tap(1350,756);assert(await seen('下次一定'));
        await close();await tap(138,840);
        await p.evaluate(()=>labels.clear());
        await tap(720,760);assert(await seen('意不意外'));
        await close();await tap(46,842);
        await p.evaluate(()=>labels.clear());
        await tap(236,760);assert(await seen('乾坤大挪移'));
        await close();assert.equal((await packets()).length,20);
        Object.assign(j,{hand:smallHand,phase:1,dice:[1,1,1,1,1],rolls:0});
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
        await touch(cardX(0),750);await touch(775,265);
        assert.equal((await packets()).length,23);
        console.log('Resume choice, skip guard, CP, sale, play and touch pagination passed');
        Object.assign(j,{phase:0,hand:[13,10],dice:[],active:1,roller:1});
        j.players[1].cp=3;
        await show('',0,[[13,'出售  +1 CP',-1,0],[10,'出售  +1 CP',-1,0]]);
        await touch(cardX(0),750);
        assert(await seen('可在「技能响应」改进攻骰，也可在效果判定时修改效果骰。'));
        await snap('timing13');await close();
        await touch(cardX(1),750);
        assert(await seen('等到「伤害结算」，在确认扣血前选择要保护的玩家。'));
        await close();
        Object.assign(j,{phase:2,active:0,roller:0,dice:[1,2,3,4,5],skill:'slot0',announcement:'预兆'});
        await show('',0,[[0,'确认技能',0,0],[13,'骰 1 改为 6',0,6]]);
        await p.waitForTimeout(560);
        assert(await seen('投掷阶段 · 技能响应') && await seen('改骰 · 2 CP'));
        await snap('window13');
        await touch(cardX(0),750);await touch(730,360);await touch(730,620);await touch(1120,760);
        assert.equal((await packets()).length,24);
        assert.equal((await packets()).at(-1),1);
        Object.assign(j,{phase:6,hand:[10],dice:[],passes:1});
        j.players[1].hit=8;j.players[1].cp=1;
        await show('',0,[[0,'结束响应',0,0],[10,'保护洛基',1,0,{forecast:[[1,'cp',1,0],[1,'hit',8,2]]}]]);
        await p.waitForTimeout(560);
        assert(await seen('投掷阶段 · 伤害结算') && await seen('减伤 · 1 CP'));
        await snap('window10');
        await touch(cardX(0),750);
        assert(await seen('保护自己 · 将受 8 点'));
        assert(await seen('8  →  2') && await seen('1  →  0'));
        await snap('guard-preview');
        await touch(775,265);
        assert.equal((await packets()).length,25);
        assert.equal((await packets()).at(-1),1);
        console.log('Roll card timing, opponent die edit and damage prevention passed');
        Object.assign(j,{phase:0,active:1,passes:0,hand:[28,14],cardBlocks:{14:'需要两颗点数不同的己方骰子。'}});
        j.players[1].cp=3;
        await show('',0,[[28,'出售  +1 CP',-1,0],[28,'打出',0,0],[28,'额外 2 CP',2,0,{forecast:[[1,'cp',3,0],[1,'illusion',0,2]]}]]);
        await touch(cardX(0),750);
        assert(await seen('3 CP · 获得两枚幻象'));
        await p.mouse.move(840,212);await frames();
        assert(await seen('3  →  0') && await seen('0  →  2'));
        await snap('illusion-cost');
        await snap('costs');await close();
        Object.assign(j,{phase:1,dice:[2,2,2,2,2],roller:1});
        await show('',0,[[0,'放弃进攻',0,0]]);
        await touch(cardX(1),750);
        assert(await seen('需要两颗点数不同的己方骰子。'));
        await snap('blocked');await close();
        Object.assign(j,{phase:8,hand:[9],cardBlocks:{}});
        await show('',0,[[9,'出售  +1 CP',-1,0],[9,'打出',0,0]]);
        await touch(cardX(0),750);await touch(775,265);
        assert.equal((await packets()).at(-1),1);
        Object.assign(j,{phase:0,heroes:[7,2],hand:[20],cardBlocks:{20:'本回合已准备过法术，请等到下个自己的回合。'}});
        j.players[1].book=[19];
        await show('',0,[[20,'出售  +1 CP',-1,0]]);
        await touch(cardX(0),750);
        assert(await seen('本回合已准备过法术，请等到下个自己的回合。'));
        await close();await touch(416,450);await touch(133,242);
        assert(await seen('法术已准备，等待允许施法的技能或卡牌。'));
        await close();await close();
        assert.equal((await packets()).length,26);
        console.log('Card guides, variable costs, disabled cards, discard and prepared spells passed');
        const mark=(id,count,max)=>({id,count,max});
        const hover=async(x,y)=>{
            await p.evaluate(()=>labels.clear());
            await p.mouse.move(.8*x,.8*y);
            await frames();
            await p.evaluate(()=>Promise.all(Arena.items.filter(Boolean).map(item=>item.ready)));
            await frames();
        };
        Object.assign(j,{phase:0,active:1,actor:1,roller:1,heroes:[2,7],dice:[],hand:[4,10,13,27],
                         log:['洛基打出 多美好啊','奇异博士获得预感'],cardBlocks:{},passes:0,turn:4});
        Object.assign(j.players[0],{name:'房主 · 奇异博士',hit:0,up:[],used:[],book:[19,20,24],
                                   tray:[mark('foresight',2,3),mark('again',1,1),mark('trick',1,2)]});
        Object.assign(j.players[1],{name:'挑战者 · 洛基',hit:0,cp:4,cards:4,up:[],used:[],book:[],
                                   tray:[mark('illusion',2,2),mark('bands',1,1)]});
        await show('',0,[[4,'出售  +1 CP',-1,0],[4,'房主 · 即视感',0,2,{targetStatus:'again'}],
                         [4,'房主 · 预感',0,14,{targetStatus:'foresight',forecast:[[1,'cp',4,3],[0,'foresight',2,1]]}],
                         [4,'房主 · 诡计多端',0,2001,{targetStatus:'trick'}],[4,'挑战者 · 深红系带',1,4,{targetStatus:'bands'}],
                         [27,'打出',0,0],[0,'进入投掷',0,0]]);
        await p.waitForTimeout(640);
        await hover(855,642);await snap('table-loki');
        await tap(219,543);
        await p.waitForTimeout(320);
        await hover(686,459);
        assert(await seen('诡计多端'));
        await snap('status-ability');
        await close();
        await hover(316,76);
        assert(await seen('幻象'));
        await snap('status-tray');
        await tap(cardX(0),750);
        await hover(1110,270);
        assert(await seen('预感'));
        assert(await seen('我方 CP 4 → 3    对方 2 → 1    '));
        await snap('status-remove');
        await hover(799,335);
        assert(await seen('诡计多端'));
        assert.equal((await packets()).length,26);
        await tap(1110,270);
        assert.equal((await packets()).at(-1),2);
        const abilities=['预兆','星际侵入','宇宙感知','秘术雷击','束缚术','瓦图姆魔杖'];
        await show('封印 · 选择敌方进攻能力',0,abilities.map((title,k)=>[-7,title,k,0,{seat:0,skill:'slot'+k}]));
        await hover(364,277);
        assert(await seen('奇异博士  /  基础技能'));
        await hover(642,345);
        await snap('status-seal');
        assert.equal((await packets()).length,27);
        await tap(642,345);
        assert.equal((await packets()).at(-1),3);
        Object.assign(j,{heroes:[4,7]});
        Object.assign(j.players[0],{name:'房主',book:[],up:[19],tray:[mark('kinetic_energy',3,8)]});
        await show('封印 · 选择敌方进攻能力',0,[[-7,'振金爪击',0,0,{seat:0,skill:'claw_strike'}],
                    [-7,'心形草',1,0,{seat:0,skill:'heart_shaped_herb'}]]);
        await hover(364,277);
        assert(await seen('黑豹  /  已升级'));
        await snap('status-upgrade');
        await close();
        await show('食言 · 检索费用不超过 2 的牌',0,[[-7,'多美好啊',0,0,{card:28,seat:1,cardAction:'展示并拿取'}],
            [-7,'欺天诳地',1,0,{card:29,seat:1,cardAction:'展示并拿取'}]]);
        await hover(418,400);assert(await seen('多美好啊'));
        await tap(650,400);await hover(838,189);
        assert(await seen('欺天诳地') && await seen('展示并拿取'));
        await snap('status-search');
        assert.equal((await packets()).length,28);
        await close();
        const statuses = ['again','agile','bands','beam','blast','bolt','bomb1','bomb2','break','combo',
            'covert','flare','foresight','hammer','illusion','light','magic','prob','seal','stealth',
            'trick','twist','web','kinetic_energy','vibranium_suit',
            'concussion','stun','blind','entangle','evade','target','fire','burn','knockdown',
            'shadow','sneak','poison','parry','critical','guard','accuracy','blessing','chi','purify',
            'delayedPoison','smoke','ninjutsu','seed','sapling','dryad','vines','well',
            'reload','bounty','honor','dishonor','riposte','advantage','constrict','bond','bleed',
            'nyra','nyraDown','coin','keg','wither','truce','synth','nano',
            'healBot','healBot2','shockBot','shockBot2','nanoBot','nanoBot2',
            'flight','glare','presence','blood','hypnosis','bell','nog','coal','gift',
            'doll0','doll1','doll2','doll3','doll4','doll5'];
        for(let start=0;start<statuses.length;start+=3){
            j.players[1].tray=statuses.slice(start,start+3).map(id=>mark(id,1,2));
            await show('',0,[[0,'进入投掷',0,0]]);
            await hover(314,76);
            assert(await seen('我方 1 / 2    '));
        }
        assert.equal((await packets()).length,28);
        const seasonIds=statuses.slice(statuses.indexOf('concussion'));
        assert.deepEqual(await p.evaluate(ids=>ids.filter(id=>!tokenCues.has(id)),seasonIds),[]);
        console.log(statuses.length,'status textures, tray, removal, base and upgraded seal targets and card previews passed');
        Object.assign(j,{heroes:[2,7],phase:6,active:0,actor:1,hand:[10,7,28],dice:[],passes:1,
            log:[j.players[1].name+'  普通伤害   2 点',j.players[1].name+'打出 下次一定',
                 '攻击伤害 8  可防御',j.players[0].name+'宣告 秘术雷击','进攻投掷   4  4  4  5  6',
                 j.players[0].name+'收入  +1 CP',j.players[0].name+' 获得预感 ×1',
                 j.players[1].name+'出售 乾坤大挪移',j.players[0].name+'  反击伤害   1 点',
                 j.players[1].name+'  普通伤害   3 点',j.players[0].name+'打出 下次一定','攻击伤害 9  可防御']});
        j.history=[6,6,4,2,1,0,0,7,6,6,6,4].map((phase,i)=>[i<7?4:3,phase,i<7?0:1]);
        j.history[0].push({seat:1,before:25,after:23,absorbed:6,detail:'基础 8   下次一定 −6   →   2 点'});
        j.history[8].push({seat:0,before:36,after:35,absorbed:0,detail:'基础 1   →   1 点'});
        j.history[9].push({seat:1,before:28,after:25,absorbed:6,detail:'基础 9   下次一定 −6   →   3 点'});
        Object.assign(j.players[1],{hp:23,cards:3,tray:[]});
        await show('',0);await tap(644,164);await hover(676,143);
        assert(await seen('HP   25 → 23'));
        await snap('journal');await tap(640,535);await hover(420,790);
        assert(await seen('基础 1   →   1 点'));
        await close();await hover(30,620);
        await p.evaluate(()=>labels.clear());
        Object.assign(j,{phase:0,active:1,actor:1,heroes:[1,0],passes:0,hammerMoves:[0,0],hand:[1,4,10,28],
                        log:['雷神获得驭电','先手跳过首次收入']});
        Object.assign(j.players[0],{name:'房主 · 黑寡妇',tray:[],up:[],book:[]});
        Object.assign(j.players[1],{name:'挑战者 · 雷神',tray:[mark('hammer',1,2),mark('bolt',2,4)]});
        await show('',0,[[0,'进入进攻投掷',0,0]]);
        await tap(1050,67);await hover(315,70);
        assert(await seen('妙尔尼尔') && !await seen('状态托盘'));
        await hover(652,165);assert(await seen('对局记录'));
        await hover(1382,244);assert(await seen('可出牌、升级或卖牌换 CP，准备好后进入投掷。'));
        await hover(10,630);await p.waitForTimeout(600);await snap('clean-table');
        // The hand belongs to Thor even while looking at the other player's board.
        await expectScene(0);
        await tap(210,207);await hover(10,630);await expectScene(0);
        await tap(80,207);await hover(10,630);await expectScene(0);
        j.hammerMoves[1]=2;
        await show('',0,[[0,'进入进攻投掷',0,0]]);
        await p.waitForTimeout(185);await snap('hammer-flight');
        await p.waitForTimeout(480);await snap('hammer-recall');
        await p.waitForTimeout(700);
        j.heroes=[2,7];j.active=0;j.players[1].name='挑战者 · 洛基';j.players[1].tray=[];
        const sentBeforeHover=(await packets()).length;
        Object.assign(j,{heroes:[7,3],active:0,actor:1,roller:1,phase:5,passes:0,hand:[6,11],dice:[],
            log:['房主 · 洛基打出 多美好啊','房主 · 洛基宣告 嘲弄'],
            history:[[4,0,0,{seat:0,card:28}],[4,2,0,{seat:0,skill:'slot0',title:'嘲弄',up:[]}]]});
        Object.assign(j.players[1],{name:'挑战者 · 蜘蛛侠',cards:2,up:[],tray:[]});
        Object.assign(j.players[0],{name:'房主 · 洛基',cards:3,up:[19],tray:[]});
        await show('选择防御能力',0,[[-7,'反击 · 投三颗',0,0,{seat:1,skill:'slot4'}],
                                      [-7,'蜘蛛感应 · 投两颗',1,0,{seat:1,skill:'slot7'}]]);
        await hover(445,257);assert(await seen('防御投掷 · 3 颗骰子'));
        await snap('counter-choice');
        await hover(918,259);assert(await seen('防御投掷 · 2 颗骰子'));
        await snap('sense-choice');
        await close();
        await show('定时炸弹 02 · 掷 6 拆除',0,[[-7,'投掷拆弹骰',0,0]]);
        await hover(480,395);assert(await seen('掷出 6 拆除炸弹，其他结果翻到 01 面。'));
        await snap('bomb-choice');await close();
        await show('收入 · 是否花费预感？',0,[[-7,'正常抽牌',0,0],[-7,'花费 1 枚 · 抽二还一',1,0]]);
        await hover(880,395);assert(await seen('花 1 枚预感抽 2 张，留 1 张，另 1 张放回牌顶或牌底。'));
        await snap('foresight-choice');await close();
        Object.assign(j,{phase:2,skill:'slot0',announcement:'嘲弄',roller:0,dice:[1,1,1,2,3]});
        await show('',0);await hover(1100,475);
        assert(await seen('对方 · 嘲弄 II'));await p.waitForTimeout(200);await snap('enemy-skill');
        Object.assign(j,{reply:'多美好啊 · 额外 2 CP',replyCard:{seat:0,card:28}});
        await show('',0,[[0,'允许结算',0,0]]);await hover(1100,475);
        assert(await seen('多美好啊') && await seen('对方 · 洛基'));await snap('enemy-card');
        await hover(1100,521);assert(await seen('对方 · 嘲弄 II'));
        delete j.replyCard;Object.assign(j,{reply:'',phase:0,dice:[],announcement:'',skill:''});
        await show('',0,[[0,'结束响应',0,0]]);await hover(1090,441);
        assert(await seen('多美好啊'));await snap('recent-card');
        await hover(1090,484);assert(await seen('嘲弄') && !await seen('嘲弄 II'));
        await tap(640,165);await hover(570,148);assert(await seen('多美好啊'));
        await snap('history-card');await close();
        assert.equal((await packets()).length,sentBeforeHover);
        console.log('Defence choices, upgraded skill, interrupt card, original skill and historical previews passed');
        const savedDesk=structuredClone(j);
        // Two identical faces must still select the intended positions. The
        // host supplies the allowed subsets for the upgraded Ninja defence.
        Object.assign(j,{heroes:[7,14],phase:5,active:0,actor:1,roller:1,dice:[1,1,6],passes:0,
                         hand:[],effectRolling:false,announcement:'嘲弄',defenseRerollLimit:2});
        Object.assign(j.players[1],{up:[26],name:'挑战者 · 忍者',cards:0});
        await show('',0,[...[1,2,3,4,5,6].map(x=>[-1,'重投所选',x,2]),[0,'确认防御',0,0]]);
        await tap(930,315);await tap(1034,315);
        assert.equal((await packets()).length,sentBeforeHover);
        await hover(1360,645);assert(await seen('我方   ·   可重投至多 2 颗防御骰'));
        await snap('ninja-reroll');await tap(981,590);
        delete j.defenseRerollLimit;
        assert.equal((await packets()).at(-1),2);
        // The tax is an ability on a single die. Selection alone must not pay.
        Object.assign(j,{heroes:[7,12],phase:0,active:1,dice:[2,4],effectRolling:true,effectName:'神佑'});
        Object.assign(j.players[1],{up:[],name:'挑战者 · 圣骑士',cp:2});
        await show('',0,[...[0,1].map(k=>[-6,'教会税',k,0,{diceMask:1<<k,seat:1,skill:'slot0',
            targetFace:0,status:'cp',forecast:[[1,'cp',2,1]]}]),[0,'确认效果骰',0,0]]);
        await tap(425,516);await tap(797,355);await hover(990,685);
        assert(await seen('花费 1 CP 重投选中的骰子'));
        assert.equal((await packets()).length,sentBeforeHover+1);
        await snap('paladin-tax');await tap(990,685);
        assert.equal((await packets()).at(-1),1);
        Object.assign(j,structuredClone(savedDesk));
        const beforeEffects=(await packets()).length;
        Object.assign(j,{heroes:[0,0],phase:2,active:1,actor:1,roller:1,hand:[13],passes:0,
            skill:'slot6',announcement:'奥丁之力',dice:[2,4,5,6,1],effectRolling:true,effectReroll:true,
            effectName:'奥丁之力 II',rolls:1,log:['挑战者 · 雷神掷出  2 4 5 6 1'],history:[[1,2,1]]});
        Object.assign(j.players[1],{name:'挑战者 · 雷神',up:[23],tray:[],cp:2,cards:1});
        Object.assign(j.players[0],{name:'房主 · 雷神',up:[],tray:[
            {...mark('hammer',1,1),owner:0},{...mark('hammer',1,1),owner:1}]});
        await show('',0,[[-1,'重投未锁定骰子',0,0],[0,'确认效果骰',0,0]]);
        await hover(1077,61);
        assert(await seen('我方的锤 · 已飞掷    '));
        await tap(1077,61);
        assert(await seen('我方的妙尔尼尔') && await seen('对方的妙尔尼尔'));
        await snap('hammer-owners');await close();
        await hover(972,441);
        assert(await seen('效果骰判定') && await seen('奥丁之力 II'));
        for(const i of [0,2,4])await tap(930+i*104,315);
        await hover(1422,600);await snap('effect-lock');
        assert.equal((await packets()).length,beforeEffects);
        await tap(981,590);
        assert.deepEqual(await p.evaluate(()=>sent.at(-1).slice(2)),[0,21]);
        Object.assign(j,{phase:4,active:0,roller:0,effectReroll:false,passes:1,effectName:'破防',
            skill:'slot5',announcement:'瓶中闪电',dice:[2],rolls:0,log:['房主 · 雷神掷出  2']});
        await show('',0,[[13,'骰 1 改为 4',0,4],[13,'骰 1 改为 5',0,5],[0,'结束响应',0,0]]);
        await hover(144,610);
        assert(await seen('破防') && await seen('对方已确认'));
        await snap('effect-break');
        await tap(930,315);
        assert(await seen('骰 1    从 2 改为'));
        await tap(736,616);
        assert.equal((await packets()).length,beforeEffects+1);
        await tap(1140,758);
        assert.equal((await packets()).at(-1),0);
        Object.assign(j,{effectName:'彩虹桥',phase:0,skill:'',announcement:'',effectCard:{seat:0,card:34}});
        await show('',0,[[0,'结束响应',0,0]]);
        await hover(992,448);
        assert(await seen('卡牌骰判定') && await seen('对方 · 雷神') && await seen('彩虹桥'));
        await snap('effect-card');
        delete j.effectCard;
        Object.assign(j,{hand:[23,28,31],effectRolling:false,dice:[],active:1,actor:1});
        const beforePick=(await packets()).length;
        await show('',0,[[-6,'花费 4 驭电抽 1 张',0,0],
            ...j.hand.map((card,k)=>[-6,'飞掷 · 弃牌',k+1,0,{card,seat:1,cardAction:'弃牌飞掷'}])]);
        await tap(425,515);await tap(300,422);await tap(534,422);
        await hover(838,189);assert(await seen('当之无愧') && await seen('弃牌飞掷'));
        await snap('hammer-discard');
        assert.equal((await packets()).length,beforePick);
        await tap(1100,751);assert.equal((await packets()).at(-1),2);
        j.heroes=[0,2];
        await show('预感 · 归还一张新抽到的牌',0,[19,20].flatMap((card,k)=>
            ['放回牌顶','放回牌底'].map((cardAction,i)=>[-7,cardAction,k*2+i,0,{card,seat:1,cardAction}])));
        await tap(650,420);await tap(1199,750);
        assert.deepEqual((await packets()).slice(beforePick),[2,3]);
        j.heroes=[1,2];
        j.reveal={seat:0,title:'隐蔽行动 · 展示牌顶',shown:[1,28,5]};
        await show(j.reveal.title,0,[[-7,'确定',0,0]]);
        await hover(1290,710);assert(await seen('对方 · 黑寡妇') && await seen('确定'));
        await snap('covert-reveal');await close();
        await tap(1270,592);await tap(45,407);await tap(1270,592);
        assert.deepEqual((await packets()).slice(beforePick),[2,3]);
        await tap(720,766);assert.deepEqual((await packets()).slice(beforePick),[2,3,0]);
        delete j.reveal;
        Object.assign(j,savedDesk);
        console.log('Effect roll ownership, held-dice packet, instant edit, confirmation and card source passed');
        j.heroes=[2,7];j.players[1].name='挑战者 · 洛基';j.players[0].up=[];
        assert.equal(roster.length,26);
        for(let h=0;h<roster.length;h++){
            j.heroes[0]=h;j.announcement=roster[h][5].skills[8].name;j.activated=false;
            j.skill='slot8';
            j.phase=4;j.players[1].cards=3;j.players[1].hp=23;
            j.players[0].name='房主 · '+roster[h][0];
            await show('',0);j.activated=true;j.ultimate=true;
            await show('',0);await p.waitForTimeout(380);
            await snap('ultimate-'+h);
            const folder=roster[h][1].split('/')[2];
            await p.waitForFunction(name=>finishers.has(name),folder,{timeout:4000});
            await snap('finisher-'+h);
        }
        console.log(roster.length,'finishers and',seasonIds.length,'token effects passed');
        // An open panel must not mask a result. Lost connections after the last update
        // must not send the remaining player back to the lobby.
        await tap(640,165);
        j.phase=9;j.activated=false;j.ultimate=false;j.result='挑战者 · 洛基获胜';
        j.heroes[0]=2;j.players[0].hp=0;j.players[1].hp=23;
        await show('',0,[]);await hover(580,150);
        assert(await seen('胜利') && !(await seen('伤害明细')));
        await p.waitForTimeout(480);await snap('result-win');
        await tap(650,202);await tap(640,165);await hover(540,179);
        assert(await seen('胜利') && !(await seen('伤害明细')));
        j.players[0].hp=7;j.players[1].hp=0;
        await show('',0,[]);await hover(500,160);assert(await seen('落败'));
        for(let h=0;h<roster.length;h++){
            j.heroes[0]=h;
            await show('',0,[]);await hover(500,160);
            await expectScene(h);
            await snap('winner-'+h);
        }
        console.log('Hand ownership and',roster.length,'victory scenes passed');
        j.heroes[0]=2;j.players[0].hp=0;
        await show('',0,[]);await hover(500,160);assert(await seen('平局'));
        await p.evaluate(()=>receive('bye'));
        assert(await p.locator('canvas').isVisible());
        await tap(915,761);await hover(620,140);
        assert(await seen('伤害明细'));
        assert.deepEqual(errors,[]);
        console.log('Drag, tap swap, cancel, recommendation, reveal and skill response passed');
    } finally {await browser.close();}
})().catch(e=>{console.error(e);process.exitCode=1;});
