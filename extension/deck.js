(()=>{
if(globalThis.__asideDeck)return;globalThis.__asideDeck=true;
const pop=location.protocol==='chrome-extension:',send=(op,more={})=>chrome.runtime.sendMessage({op,...more});
let c,host,root,box,field,list,mode,tabs=[],focus,generation=0,selected=0,actions=[],manual;
const read=async()=>{const s=await chrome.storage.local.get('prefs');c={...deckDefaults,...s.prefs}};read();
const el=(tag,parent,text='',cls='')=>{let e=document.createElement(tag);e.className=cls;e.textContent=text;parent.append(e);return e};
function button(parent,label,tip,fn,cls=''){let b=el('button',parent,label,cls);b.title=tip;b.setAttribute('aria-label',tip);b.onclick=e=>{if(e.isTrusted)fn()};return b}
let delay,localTimer,revision=0,suggestions=[],past=[],completions=[],icons=new Map();
function mark(r,url,kind='search'){
 if(!c.showIcons)return;
 const a=el('span',r,'','glyph');r.prepend(a);a.setAttribute('aria-hidden','true');
 const svg=document.createElementNS('http://www.w3.org/2000/svg','svg');svg.setAttribute('viewBox','0 0 24 24');svg.setAttribute('width','18');svg.setAttribute('height','18');svg.setAttribute('fill','none');svg.setAttribute('stroke','currentColor');svg.setAttribute('stroke-width','1.7');svg.setAttribute('stroke-linecap','round');const line=document.createElementNS(svg.namespaceURI,'path');line.setAttribute('d',kind==='history'?'M3 12a9 9 0 1 0 3-6.7L3 8m0-5v5h5m4-1v5l3 2':kind==='tab'?'M3 5h18v14H3zM3 9h18':kind==='settings'?'M4 7h16M4 17h16M8 4v6m8 4v6':'M16 16l5 5M18 10.5a7.5 7.5 0 1 1-15 0 7.5 7.5 0 1 1 15 0');svg.append(line);a.append(svg);
 if(!url||!/^https?:\/\//i.test(url))return;
 if(!icons.has(url))icons.set(url,send('icon',{url}).catch(()=>null));icons.get(url).then(src=>{if(!a.isConnected||typeof src!=='string'||!src.startsWith('data:image/png;base64,'))return;const img=document.createElement('img');img.width=img.height=18;img.alt='';img.onload=()=>a.replaceChildren(img);img.src=src});
}
function pretty(url){try{const u=new URL(url);return u.host+(u.pathname==='/'?'':u.pathname)}catch{return ''}}
function resetSuggest(){clearTimeout(delay);clearTimeout(localTimer);revision++;suggestions=[];past=[]}
function changed(e){resetSuggest();render();const text=field.value.trim(),stamp=revision;
 if(mode==='palette'&&text&&!e?.isComposing&&c.historySuggestions){localTimer=setTimeout(async()=>{try{const found=await send('history',{text});if(stamp===revision&&host&&field.value.trim()===text&&selected===0&&Array.isArray(found)){past=found;render()}}catch{}},70)}
 if(mode!=='palette'||!c.googleSuggestions||e?.isComposing||text.length<c.minCharacters||text.length>160||Object.hasOwn(c.aliases,text.split(/\s+/)[0])&&text.includes(' ')||/[@:/\\]|^www\.|^\S+\.\S+|^\d{5,}/i.test(text))return;
 delay=setTimeout(async()=>{try{const items=await send('suggest',{text});if(stamp!==revision||!host||field.value.trim()!==text||selected!==0||!Array.isArray(items)||!items.length)return;suggestions=items.slice(0,c.suggestionCount);render()}catch{}},c.suggestionDelay)
}
function close(){resetSuggest();icons.clear();generation++;host?.remove();host=null;mode=null;if(pop)window.close();else focus?.focus?.({preventScroll:true})}
function domain(url){try{return new URL(url).hostname.replace(/^www\./,'')}catch{return ''}}
async function act(op,id,more={}){const result=await send(op,{id,...more});if(result?.error){field.value='';field.placeholder=result.error;return}close()}
function resolve(q){let [alias,...words]=q.split(/\s+/);if(words.length&&Object.hasOwn(c.aliases,alias))return c.aliases[alias].replace('%s',encodeURIComponent(words.join(' ')));if(/^(aside|chrome|chrome-extension):\/\/\S+$|^about:blank$/i.test(q))return q.replace(/^aside:/i,'chrome:');if(!/\s/.test(q)&&/^(https?:\/\/|localhost[:/]|[^/:]+\.[a-z]{2,}(:|\/|$))/i.test(q))try{return new URL(/^https?:/i.test(q)?q:'https://'+q).href}catch{}return c.searchURL.replace('%s',encodeURIComponent(q))}
function go(q,here=false){return act('open',null,{url:resolve(q),here})}
function highlight(){[...list.querySelectorAll('.choice')].forEach((x,i)=>{x.classList.toggle('sel',i===selected);if(i===selected)x.scrollIntoView({block:'nearest'})})}
// Protected-page popup: resize the window to its results. Only the height changes, so the field stays put.
let frame;
async function fit(){
 if(!pop||!location.search.startsWith('?source=')||!list?.isConnected)return;
 const rows=[...list.children].reduce((h,x)=>h+x.offsetHeight,0),need=field.offsetHeight+(rows?rows+(c.fullWidthRows?0:6):0)+(c.fullWidthRows?0:2*c.popupPadding)+2;
 const [zoom,win]=await Promise.all([chrome.tabs.getZoom(),chrome.windows.getCurrent()]);
 frame??={left:win.left,top:win.top,width:win.width};
 const height=Math.min(c.popupHeight,Math.round(win.height+(need-innerHeight)*zoom));
 if(Math.abs(height-win.height)>1)await chrome.windows.update(win.id,{...frame,height});
}
function render(){setTimeout(()=>fit().catch(()=>{}));list.replaceChildren();actions=[];completions=[];selected=0;const q=field.value.trim();let filtered=tabs.filter(t=>(t.title+' '+t.url).toLowerCase().includes(q.toLowerCase()));
function row(label,tip,fn,extra='',parent=list){const r=el('div',parent,'','choice');actions.push(fn);button(r,label,tip,fn,'name');if(extra)el('small',r,extra);r.onclick=e=>{if(e.isTrusted&&!e.target.closest('button'))fn()};return r}
if(q){const dest=resolve(q);const search=dest===c.searchURL.replace('%s',encodeURIComponent(q));const title=search?(dest.startsWith('https://www.google.com/search?')?'Search with Google':'Search the web'):'Open URL';const first=row(q,dest,()=>go(q),title);mark(first,search?null:dest,'search')}
 if(!c.showSearchTabs)filtered=[];const seen=new Set(filtered.map(t=>t.url)),local=[];
 for(const h of past){if(!seen.has(h.url)&&local.length<c.historyCount){seen.add(h.url);local.push(h)}}
 const queue=[];if(q&&'settings'.startsWith(q.toLowerCase()))queue.push({type:'settings'});
 const groups=[filtered.map(t=>({type:'tab',t})),local.map(t=>({type:'history',t})),suggestions.map(t=>({type:'google',t}))];
 const room=c.results-(q?1:0);while(queue.length<room&&groups.some(g=>g.length)){for(const g of groups)if(g.length&&queue.length<room)queue.push(g.shift())}
 for(const {type,t} of queue){if(type==='settings'){mark(row('Tweaks for Aside','Open extension settings',()=>act('settings')),null,'settings');continue}
 if(type==='google'){completions[actions.length]=t;mark(row(t,t,()=>act('open',null,{url:c.searchURL.replace('%s',encodeURIComponent(t)),here:false}),'Google'),null);continue}
 const live=type==='tab';const r=row(t.title||domain(t.url)||'Untitled',t.url,live?()=>act('switch',t.id):()=>act('open',null,{url:t.url,here:false}),live?(t.active?'Current tab':'Switch to Tab  ↗'):'History');mark(r,t.url,type);
 if(!live||c.showDomain)el('span',r.querySelector('button'),'  —  '+pretty(t.url),'detail');
 }highlight()}
async function show(){if(mode){close();return}const ticket=++generation;await read();const data=await send('list');if(ticket!==generation||!data?.length)return;tabs=data;if(c.tabOrder==='recent')tabs.sort((a,b)=>b.last-a.last);if(c.tabOrder==='title')tabs.sort((a,b)=>(a.title||'').localeCompare(b.title||''));if(!host)focus=document.activeElement;host?.remove();resetSuggest();mode='palette';host=document.createElement('div');host.style.cssText='all:initial!important;position:fixed!important;inset:0!important;pointer-events:none!important;z-index:2147483647!important';root=host.attachShadow({mode:'closed'});
// Page shortcuts such as Google's "/" skip editable targets; the host is what they see.
if(!pop)host.contentEditable='plaintext-only';if(pop){document.body.append(host);host.style.setProperty('position','relative','important');host.style.setProperty('display','block','important')}else document.documentElement.append(host);
const light=c.theme==='light'||(c.theme==='system'&&matchMedia('(prefers-color-scheme: light)').matches);const style=el('style',root);style.textContent=
':host{color-scheme:'+(light?'light':'dark')+'}*{box-sizing:border-box;font:'+c.fontSize+'px "'+c.font+'",system-ui,sans-serif;color:inherit}section{pointer-events:auto;position:absolute;display:flex;flex-direction:column;gap:6px;color:'+(light?'#19191d':c.text)+';background:color-mix(in srgb,'+(light?'#ffffff':c.background)+' '+c.opacity+'%,transparent);backdrop-filter:blur('+c.blur+'px);border:1px solid #8884;border-radius:'+c.radius+'px;box-shadow:0 12px 55px rgb(0 0 0 / '+c.shadow+'%);padding:'+c.padding+'px;max-width:96vw;'+('width:'+c.paletteWidth+'px;left:50%;top:50%;transform:translate(-50%,-50%);max-height:'+(pop?94:Math.min(c.paletteMaxHeight,94))+'vh')+'}article:empty{display:none}article{overscroll-behavior:contain;overflow:auto;scrollbar-width:thin}nav,.choice{display:flex;align-items:center;gap:3px}.choice{border-radius:8px;min-height:'+c.rowHeight+'px;padding:0 4px}.choice:hover,.sel,button:hover,input{background:#8882}.current{color:'+(light?'#184f9a':c.accent)+'}input,button{border:none;border-radius:8px;padding:7px;min-width:0}input{width:100%;padding:11px;font-size:'+(c.fontSize+4)+'px;outline:none}button{background:transparent;cursor:pointer;white-space:nowrap;text-overflow:ellipsis;overflow:hidden}button.name{flex-basis:0;text-align:left;flex:1;align-self:stretch}small{font-size:11px;color:'+(light?'#555':c.muted)+';flex-shrink:0;max-width:36%;overflow:hidden;white-space:nowrap}aside{position:absolute;inset:0;background:#0004;pointer-events:auto}';
style.textContent+='.glyph{display:flex;align-items:center;justify-content:center;width:27px;flex:none;pointer-events:none}.detail{opacity:.63;font-size:.92em}.choice{padding:0 9px;border-radius:5px;cursor:pointer}.choice.sel{background:#92929755}.choice .name:hover{background:none}.choice small{font-size:12px}.choice:hover{background:#8883}';
style.textContent+='section{gap:10px}input{background:none;border-radius:0;border-bottom:1px solid #8883;padding:14px;font-size:'+c.fontSize+'px}article{min-height:0}.choice{min-height:'+Math.max(40,c.rowHeight)+'px}';
if(pop)style.textContent+='section{position:relative;inset:auto;transform:none;width:100%;max-width:none;max-height:570px;border:0;border-radius:0;box-shadow:none}';
style.textContent+='section{border:1px solid '+(light?'#0002':'#ffffff23')+';background:color-mix(in srgb,'+(light?'#faf9fb':c.background)+' '+c.opacity+'%,transparent)}.choice,.choice.sel,.choice:hover{border-radius:6px;padding:0 5px}.choice:hover,.choice.sel,.current{background:color-mix(in srgb,'+(light?'#222127':'white')+' '+c.hoverStrength+'%,transparent)}.choice button:not(.name){padding:4px}.choice button.name{padding:6px 4px}input{font-weight:450}'+(c.showActiveStripe?'.current{box-shadow:inset 2px 0 '+(light?'#555':c.accent)+'}':'');
if(pop&&location.search.startsWith('?source=')){document.body.style.width='100%';
// The Windhawk mod finds this window by title and reads the corner radius from it.
document.title='Tweaks for Aside \u00b7 r'+c.popupRadius;
style.textContent+='section{height:100vh;max-height:100vh;padding:'+c.popupPadding+'px;gap:6px}section>input{flex:none}section>article{flex:1 1 0;min-height:0;overflow-y:auto;scrollbar-width:none}section>article>.choice{height:'+c.popupRowHeight+'px;min-height:'+c.popupRowHeight+'px;margin:0}'}style.textContent+='.choice,.choice.sel,.choice:hover{border-radius:'+c.rowRadius+'px}';
if(c.fullWidthRows)style.textContent+='section{padding:0;gap:0;overflow:hidden}section>input{padding:15px 18px}section>article>.choice{padding:0 14px!important;margin:0;flex:none}';
if(!pop&&c.showBackdrop)el('aside',root).onclick=close;box=el('section',root);box.setAttribute('role','dialog');box.setAttribute('aria-label','Tweaks for Aside');
field=el('input',box);field.placeholder='Search the web, history and open tabs';field.autocomplete='off';field.spellcheck=false;field.setAttribute('aria-label',field.placeholder);field.oninput=changed;field.oncompositionend=()=>changed();list=el('article',box);render();
// Center once for the opening results, then hold the top edge: typing only changes the height.
if(!pop){const top=Math.max(12,Math.round((innerHeight-box.offsetHeight)/2));box.style.top=top+'px';box.style.transform='translateX(-50%)';box.style.maxHeight=Math.min(innerHeight-top-12,innerHeight*c.paletteMaxHeight/100)+'px'}
root.addEventListener('keydown',e=>{e.stopPropagation();if(e.isComposing)return;if(e.key==='Escape'){e.preventDefault();close()}else if(e.target===field){if(e.key==='Tab'&&completions[selected]){e.preventDefault();field.value=completions[selected];changed()}else if(e.key==='Enter'){e.preventDefault();if(!field.value.trim()){act('blank');return}if(e.shiftKey&&field.value.trim())go(field.value.trim(),true);else actions[selected]?.()}else if(['ArrowDown','ArrowUp'].includes(e.key)&&actions.length){e.preventDefault();selected=(selected+(e.key==='ArrowDown'?1:-1)+actions.length)%actions.length;highlight()}}});field.focus();
// Keep focus if the page tries to take it while the bar is open.
field.addEventListener('blur',()=>setTimeout(()=>{if(host&&field.isConnected&&document.hasFocus())field.focus()},0));
}
chrome.runtime.onMessage.addListener((m,s,reply)=>{if(m.mode==='palette'){reply(true);show()}});chrome.storage.onChanged.addListener(()=>{read();if(host&&!pop)close()});
window.addEventListener('pointerdown',e=>{if(host&&e.target!==host&&!pop)close()},true);
// A page listener that ran first may have swallowed "/"; type it ourselves.
window.addEventListener('keydown',e=>{if(!host||pop||!e.isTrusted||e.key!=='/'||!e.defaultPrevented)return;e.stopImmediatePropagation();field.focus();field.setRangeText('/',field.selectionStart,field.selectionEnd,'end');changed()},true);
window.addEventListener('blur',()=>{if(host&&(!pop||location.search.startsWith('?source=')))close()});if(pop)show();
})();