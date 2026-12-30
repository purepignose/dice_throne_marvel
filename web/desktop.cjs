// Desktop layout and real pointer checks, including letterboxing and high-DPI scaling.
const {chromium}=require('playwright');
const assert=require('node:assert/strict');
const url=process.env.GAME_URL || 'http://127.0.0.1:8123/';
(async()=>{
    const browser=await chromium.launch({channel:process.env.BROWSER_CHANNEL||'chrome',headless:true});
    try{
        const errors=[];
        for(const [width,height,scale] of [[1440,900,1],[1280,720,1.5],[2560,1440,1],[1024,768,1]]){
            const p=await browser.newPage({viewport:{width,height},deviceScaleFactor:scale});
            p.on('pageerror',e=>errors.push(e.message));
            p.on('console',m=>{if(m.type()==='error')errors.push(m.text());});
            const wait=()=>p.evaluate(()=>new Promise(done=>
                requestAnimationFrame(()=>requestAnimationFrame(()=>requestAnimationFrame(()=>done())))));
            const snap=async name=>{
                if(process.env.SNAPSHOTS)await p.screenshot({path:'web/.build/'+name+'-'+width+'.png'});
            };
            const state=()=>p.evaluate(()=>JSON.parse(Module.ccall('visible_state','string',[],[])));
            const target=new URL(url);
            if(width===1440){
                target.searchParams.set('v','10');
                target.hash='room=01234567';
            }
            await p.goto(target.href,{waitUntil:'networkidle'});
            await p.waitForSelector('#modes:enabled');
            if(width===1440){
                await p.waitForSelector('#code');
                assert.equal(await p.inputValue('#code'),'01234567');
                assert.equal(p.url(),new URL(url).href);
                await p.keyboard.press('Escape');
                await p.waitForSelector('#dialog',{state:'hidden'});
            }
            assert(await p.evaluate(()=>document.body.scrollHeight<=innerHeight && document.body.scrollWidth<=innerWidth));
            assert.equal(await p.title(),'王权骰铸');
            assert.equal(await p.locator('h1').innerText(),'王权骰铸');
            const lineup=async()=>{
                await p.waitForFunction(()=>document.querySelectorAll('.art div[data-hero] img').length===3);
                const ids=await p.locator('.art div').evaluateAll(els=>els.map(e=>e.dataset.hero).sort());
                assert.equal(ids.length,3);
                assert.equal(new Set(ids).size,3);
                assert(ids.every(Boolean));
                return ids;
            };
            const initial=await lineup();
            const colors=await p.evaluate(()=>JSON.parse(Module.ccall('roster_info','string',[],[]))
                .map(h=>h[5].accent.join(',')));
            assert.equal(new Set(colors).size,colors.length);
            if(width===1440){
                await p.reload({waitUntil:'networkidle'});
                await p.waitForSelector('#modes:enabled');
                assert.notDeepEqual(await lineup(),initial);
            }
            // The room link disables the menu until its dialog has closed.
            if (process.env.SNAPSHOTS) await p.evaluate(()=>
                Promise.all(document.getAnimations().filter(a=>a instanceof CSSTransition).map(a=>a.finished)));
            await snap('home');
            if(width===1440){
                await p.click('#openAtlas');
                await p.locator('#atlasHeroes button:visible').last().click();
                await p.click('#atlasTabs button:last-child');
                await p.getByRole('tab',{name:'第一季'}).click();
                assert.equal(await p.locator('#atlasHeroes button:visible').count(),8);
                assert.equal(await p.innerText('#atlasName'),'野蛮人');
                await p.locator('#atlasHeroes button:visible').last().click();
                assert.equal(await p.innerText('#atlasName'),'树精');
                assert.equal(await p.locator('#atlasPage button').count(),15);
                for(const name of ['第二季','圣诞特别']){
                    await p.getByRole('tab',{name}).click();
                    assert.equal(await p.locator('#atlasHeroes button:visible').count(),name==='第二季'?8:2);
                    assert(!await p.isVisible('#atlas .comingSoon') && await p.isVisible('#atlasPage.deckView'));
                }
                await p.getByRole('tab',{name:'漫威版'}).click();
                assert.equal(await p.innerText('#atlasName'),'洛基');
                assert(await p.isVisible('#atlasPage.deckView'));
                await p.keyboard.press('Escape');
            }
            await p.click('#solo');await p.waitForSelector('#bots');
            const bots=p.getByRole('radio');
            assert.equal(await bots.count(),8);
            assert(await bots.nth(7).isChecked());
            await p.keyboard.press('ArrowLeft');
            assert(await bots.nth(6).isChecked());
            await p.getByRole('radio',{name:'奇异博士'}).check();
            await p.waitForLoadState('networkidle');await p.waitForTimeout(500);await snap('bot');
            await p.keyboard.press('Enter');await p.waitForSelector('canvas');await wait();
            const canvas=p.locator('canvas');
            async function hit(x,y){
                const r=await canvas.boundingBox();
                await p.mouse.click(r.x+x*r.width/1440,r.y+y*r.height/900);
                await wait();
            }
            const rect=await canvas.boundingBox();
            const pixels=await canvas.evaluate(c=>c.width);
            assert(Math.abs(rect.width/rect.height-1.6)<.005);
            assert(pixels>=1440 && pixels<=2880 && pixels>=Math.min(2880,rect.width*scale)-4);
            assert((await state()).selecting,'Entering the roster must not auto-lock the default hero');
            if(width===1440){
                await hit(892,39);await hit(1280,665);
                assert.equal((await state()).cursor[0],23);
                await hit(1049,39);await hit(800,665);
                assert.equal((await state()).cursor[0],25);
                assert.equal((await state()).locked[0],false);
                await hit(735,39);await hit(1280,665);
                assert.equal((await state()).cursor[0],15);
                await hit(578,39);
            }
            await hit(1280,665);
            assert.equal((await state()).cursor[0],7);
            await p.waitForTimeout(420);await snap('versus');
            await hit(721,835);
            // A bot move invalidates clicks on the previous snapshot. Wait for a stable turn.
            await p.waitForFunction(()=>{
                const j=JSON.parse(Module.ccall('visible_state','string',[],[]));
                return j?.heroes && j.actor===j.me;
            });
            assert.deepEqual((await state()).heroes,[7,2]);
            await p.waitForTimeout(600);
            await snap('table');
            await p.evaluate(()=>{
                const label=Arena.label.bind(Arena);
                window.visibleRuns=[];
                const clear=Arena.clear.bind(Arena);
                Arena.clear=c=>{visibleRuns=[];clear(c);};
                Arena.label=(...args)=>{visibleRuns.push(args[0]);label(...args);};
            });
            const has=s=>p.evaluate(needle=>visibleRuns.some(t=>t.includes(needle)),s);
            await hit(650,165);assert(await has('对局记录'));
            await hit(6,60);assert(!await has('对局记录'));
            await hit(780,155);assert(await has('确认离开'));
            await p.keyboard.press('Escape');await wait();assert(!await has('确认离开'));
            await p.click('#exit');await wait();assert(await has('确认离开'));
            await hit(600,490);assert(!await has('确认离开'));
            if(width===1440 && await p.isVisible('#full')){
                await p.click('#full');await p.waitForFunction(()=>!!document.fullscreenElement);
                await p.click('#full');await p.waitForFunction(()=>!document.fullscreenElement);
            }
            await p.close();
            console.log(width+'x'+height,'DPR',scale,'canvas width',pixels,'OK');
        }
        assert.deepEqual(errors,[]);
    } finally {await browser.close();}
})().catch(e=>{console.error(e);process.exitCode=1;});
