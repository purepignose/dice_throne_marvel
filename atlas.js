'use strict';
// Both readers use the same series and global hero IDs as the in-game selector.
function seriesTabs(prefix,series,show){
    const group=$(prefix+'Series'),panel=$(prefix+'Collection'),soon=panel.querySelector('.comingSoon');
    function select(index){
        const current=series[index];
        for(const tab of group.children){
            const active=tab===group.children[index];
            tab.setAttribute('aria-selected',active);
            tab.tabIndex=active?0:-1;
        }
        panel.setAttribute('aria-labelledby',group.children[index].id);
        soon.hidden=!!current.count;
        panel.parentElement.toggleAttribute('data-upcoming',!current.count);
        show(current);
    }
    series.forEach(({name},i)=>{
        const tab=document.createElement('button');
        tab.id=prefix+'Series'+i;
        tab.textContent=name;
        tab.setAttribute('role','tab');
        tab.setAttribute('aria-controls',panel.id);
        tab.onclick=()=>select(i);
        tab.onkeydown=e=>{
            const n=series.length;
            const index={ArrowLeft:(i+n-1)%n,ArrowRight:(i+1)%n,Home:0,End:n-1}[e.key];
            if(index===undefined || e.ctrlKey || e.metaKey || e.altKey)return;
            e.preventDefault();
            select(index);group.children[index].focus();
        };
        group.append(tab);
    });
    return select;
}

// A read-only reader. Uses the same roster, skill bounds and card ids as the game.
function setupAtlas(heroes,series){
    const atlas=$('atlas'), detail=$('atlasDetail'), page=$('atlasPage'), content=$('detailPage');
    const rail=$('atlasHeroes'), tabs=Array.from($('atlasTabs').children);
    let hero=0, section=0, group=0, flipped=false;
    const lastViewed=new Map();
    const make=(tag,text)=>{
        const el=document.createElement(tag);
        if(text)el.textContent=text;
        return el;
    };
    function button(name,action){
        const el=make('button');
        el.setAttribute('aria-label',name);
        el.onclick=action;
        return el;
    }
    function image(path,name){
        const img=make('img');
        img.alt=name;img.draggable=false;img.src=Arena.art[path][2];
        return img;
    }
    function crop(path,name,[x,y,w,h]){
        const frame=make('span'),img=image(path,name);
        frame.className='crop';
        const [width,height]=Arena.art[path];
        frame.style.aspectRatio=(width*w)/(height*h);
        Object.assign(img.style,{width:100/w+'%',height:100/h+'%',left:-100*x/w+'%',top:-100*y/h+'%'});
        frame.append(img);
        return frame;
    }
    function cardFace(book,card){
        if(card.image)return crop(card.image,card.name,card.rect||[0,0,1,1]);
        const [w,h]=Arena.art[book.deck],rows=Math.round(h/(w/5*1.613));
        const i=(card.cell??card.id)-1;
        return crop(book.deck,card.name,[i%5/5,Math.floor(i/5)/rows,1/5,1/rows]);
    }
    function expand(name,type,...items){
        $('detailName').textContent=name;
        $('compareUpgrade').hidden=true;
        $('compareUpgrade').onclick=null;
        content.className=type;
        content.replaceChildren(...items);
        detail.showModal();
        content.scrollTop=0;
    }
    function skillInfo(book,skill,index){
        const notes=make('div');
        notes.append(make('b',skill.need));
        for(const line of skill.effects)notes.append(make('p',line));
        const original=crop(book.board,skill.name,skill.rect);
        expand(skill.name,index===8?'ultimate':'skill',original,notes);
        const upgrades=book.cards.filter(c=>c.slot===index);
        if(!upgrades.length)return;
        const toggle=$('compareUpgrade');
        toggle.hidden=false;
        toggle.textContent='对比升级';
        toggle.onclick=()=>{
            const show=content.className==='skill';
            toggle.textContent=show?'技能说明':'对比升级';
            content.className=show?'compare':'skill';
            content.replaceChildren(original,...(show?upgrades.map(c=>cardFace(book,c)):[notes]));
        };
    }
    function render(){
        const [name,path,,,,base]=heroes[hero];
        const book=base.reverse && flipped ? {...base,...base.reverse} : base;
        const toggle=$('turnBoard');
        toggle.hidden=!(base.reverse && section===0);
        $('atlasAlias').hidden=!toggle.hidden;
        toggle.textContent=flipped?'↻ 看人形':'↻ 看咒缚';
        toggle.onclick=()=>{flipped=!flipped;render();};
        for(const node of [atlas,detail])node.style.setProperty('--accent','rgb('+book.accent.join(' ')+')');
        $('atlasName').textContent=name;
        $('atlasAlias').textContent=book.title;
        Array.from(rail.children).forEach((b,i)=>b.setAttribute('aria-pressed',i===hero));
        tabs.forEach((tab,i)=>tab.setAttribute('aria-pressed',i===section));
        page.replaceChildren();
        page.className=['panelView','guideView','deckView'][section];
        if(section===0){
            const panel=make('div');
            panel.append(image(book.board,name+'人物面板'));
            book.skills.forEach((skill,i)=>{
                const b=button(skill.name,()=>skillInfo(book,skill,i));
                const [x,y,w,h]=skill.rect;
                Object.assign(b.style,{left:x*100+'%',top:y*100+'%',width:w*100+'%',height:h*100+'%'});
                panel.append(b);
            });
            page.append(panel);
        }else if(section===1){
            for(const [file,label] of [[path,'人物与常见问题'],[book.reference,'状态与骰面']]){
                const b=button(label,()=>expand(label,'guide',image(file,label)));
                b.append(image(file,label),make('span',label));
                page.append(b);
            }
        }else{
            for(const card of book.cards){
                const b=button(card.name,()=>expand(card.name,'single',cardFace(book,card)));
                b.append(cardFace(book,card));
                page.append(b);
            }
        }
        page.scrollTop=0;
    }
    heroes.forEach(([name],i)=>{
        const b=button(name,()=>{hero=i;render();});
        b.append($('bots').children[i].querySelector('.portrait').cloneNode(),make('b',name));
        rail.append(b);
    });
    tabs.forEach((tab,i)=>tab.onclick=()=>{section=i;render();});
    const showSeries=seriesTabs('atlas',series,({first,count})=>{
        if(!count)return;
        Array.from(rail.children).forEach((b,i)=>b.hidden=i<first || i>=first+count);
        lastViewed.set(group,hero);
        group=first;
        if(rail.children[hero].hidden){
            hero=lastViewed.get(first)??first;
            render();
        }else if(!atlas.open)render();
    });
    $('openAtlas').onclick=()=>{showSeries(0);atlas.showModal();rail.children[hero].focus();};
    atlas.onkeydown=e=>{
        if(e.defaultPrevented||e.altKey||e.metaKey||e.ctrlKey||atlas.hasAttribute('data-upcoming'))return;
        const dir={ArrowDown:1,ArrowUp:-1,ArrowLeft:-1,ArrowRight:1}[e.key];
        if(!dir)return;
        e.preventDefault();
        const list=e.key==='ArrowLeft'||e.key==='ArrowRight'?tabs:Array.from(rail.children).filter(b=>!b.hidden);
        const index=list===tabs?section:list.indexOf(rail.children[hero]);
        const next=list[(index+dir+list.length)%list.length];
        next.focus();next.click();
    };
    for(const box of [atlas,detail]){
        box.querySelector('.bookClose').onclick=()=>box.close();
        box.onclick=e=>{
            if(e.target!==box)return;
            const r=box.getBoundingClientRect();
            if(e.clientX<r.left||e.clientX>r.right||e.clientY<r.top||e.clientY>r.bottom)box.close();
        };
    }
}
