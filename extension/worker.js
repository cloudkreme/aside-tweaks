importScripts('config.js');
// 0.8.0 removed edge hover: drop the content script older versions registered.
chrome.runtime.onInstalled.addListener(async()=>{try{await chrome.scripting.unregisterContentScripts({ids:['edge']})}catch{}await chrome.storage.local.remove('edge')});
const floating=chrome.runtime.getURL('fallback.html')+'?source=';
// Aside's own pages do not allow extensions to draw on them: open a normal new tab and say why.
async function unavailable(tab){
 await chrome.tabs.create({windowId:tab.windowId});
 if(/^(aside|chrome):\/\/(newtab|new-tab-page)/i.test(tab.url||''))return;
 await chrome.notifications.clear('unsupported');
 await chrome.notifications.create('unsupported',{type:'basic',title:'Tweaks for Aside',message:"Can't open here. Opened a new tab.",iconUrl:chrome.runtime.getURL('icon128.png'),silent:true});
 setTimeout(()=>chrome.notifications.clear('unsupported').catch(()=>{}),4000);
}
async function originTab(s){
 if(s.url?.startsWith(floating)){
  const a=new URL(s.url).searchParams,t=await chrome.tabs.get(Number(a.get('source')));
  if(t.windowId===Number(a.get('win'))&&t.active&&!t.incognito)return t;
  return;
 }
 return s.url===chrome.runtime.getURL('fallback.html')?(await chrome.tabs.query({active:true,lastFocusedWindow:true}))[0]:s.tab;
}
async function launch(tab){if(!tab)[tab]=await chrome.tabs.query({active:true,lastFocusedWindow:true});if(!tab)return;
try{await chrome.scripting.executeScript({target:{tabId:tab.id},files:['config.js','deck.js']});await chrome.tabs.sendMessage(tab.id,{mode:'palette'},{frameId:0});}
catch{return unavailable(tab)}}
async function previous(tab){
 const a=(await chrome.tabs.query({windowId:tab.windowId})).filter(t=>t.id!==tab.id).sort((a,b)=>b.lastAccessed-a.lastAccessed)[0];
 if(a)await chrome.tabs.update(a.id,{active:true});
}
chrome.commands.onCommand.addListener(async(m,t)=>{
 if(!t)[t]=await chrome.tabs.query({lastFocusedWindow:true,active:true});if(!t)return;
 if(m==='previousTab')return previous(t);
 if(m==='copyPage'){try{await chrome.scripting.executeScript({target:{tabId:t.id},func:()=>navigator.clipboard.writeText(location.href)})}catch{}return}
 if(m==='palette')return launch(t);
});
chrome.runtime.onMessage.addListener((m,s,reply)=>{if(s.id!==chrome.runtime.id)return; (async()=>{
const tab=await originTab(s);
if(!tab)return;
const win=tab.windowId,id=tab.id;
if(m.op==='history'){
 const text=String(m.text||'').trim();if(tab.incognito||!text||text.length>160)return [];
 const {prefs}=await chrome.storage.local.get('prefs');if(prefs?.historySuggestions===false)return [];
 const days=prefs?.historyDays||90;
 const hits=await chrome.history.search({text,startTime:Date.now()-86400000*days,maxResults:60});
 const term=text.toLowerCase(),score=h=>{const u=new URL(h.url);return (u.hostname.replace(/^www\./,'').startsWith(term)?12:0)+((h.title||'').toLowerCase().startsWith(term)?6:0)+Math.log2(1+(h.visitCount||0))+4/(1+(Date.now()-h.lastVisitTime)/86400000)};
 return hits.filter(h=>{try{const u=new URL(h.url);return /^https?:$/.test(u.protocol)&&!u.username&&!u.password&&!/\/(?:oauth|callback|setsid|logout|signout)(?:[/?#]|$)/i.test(u.pathname)&&!/[?&](?:token|code|access_token|key|password|session)=/i.test(u.search)}catch{return false}}).sort((a,b)=>score(b)-score(a)).slice(0,35).map(h=>({title:h.title||new URL(h.url).hostname,url:h.url}));
}
if(m.op==='icon'){
 if(tab.incognito||!/^https?:\/\//i.test(m.url))return null;
 try{const url=new URL(chrome.runtime.getURL('/_favicon/'));url.searchParams.set('pageUrl',m.url);url.searchParams.set('size','32');const r=await fetch(url);if(!r.ok)return null;const bytes=new Uint8Array(await r.arrayBuffer());if(!bytes.length||bytes.length>60000)return null;return 'data:image/png;base64,'+btoa(String.fromCharCode(...bytes))}catch{return null}
}
if(m.op==='suggest'){
 const text=String(m.text||'').trim();
 if(!text||text.length>160||tab.incognito||/[@:/\\]|^www\.|^\S+\.\S+|^\d{5,}/i.test(text))return [];
 const {prefs}=await chrome.storage.local.get('prefs');if(prefs?.googleSuggestions===false)return [];
 try{const res=await fetch('https://suggestqueries.google.com/complete/search?client=firefox&q='+encodeURIComponent(text),{credentials:'omit',referrerPolicy:'no-referrer',cache:'no-store',signal:AbortSignal.timeout(2500)});if(!res.ok)return [];
 const data=JSON.parse(new TextDecoder((res.headers.get('content-type')||'').match(/charset=([\w-]+)/i)?.[1]||'utf-8').decode(await res.arrayBuffer()));
 if(data[0]!==text||!Array.isArray(data[1]))return [];
 return [...new Set(data[1].filter(v=>typeof v==='string'&&v.length>0&&v.length<=200&&v.toLowerCase()!==text.toLowerCase()))].slice(0,10);
 }catch{return []}
}

const list=await chrome.tabs.query({windowId:win});if(!list.some(t=>t.id===id))return;
if(m.op==='list')return list.map(t=>({id:t.id,last:t.lastAccessed||0,title:t.title,url:t.url,active:t.id===id}));
if(m.op==='settings')return chrome.runtime.openOptionsPage();
if(m.op==='open'||m.op==='blank'){
 const cfg=(await chrome.storage.local.get('prefs')).prefs||{};
 const create={windowId:win};
 if(m.op==='open'){
   const url=new URL(m.url);if(!['http:','https:','chrome:','chrome-extension:','about:'].includes(url.protocol))throw Error('Unsupported link');
   if(m.here)return chrome.tabs.update(id,{url:url.href});
   const same=cfg.matchOpenTabs&&list.find(t=>t.url===url.href);if(same)return chrome.tabs.update(same.id,{active:true});
   create.url=url.href;
 }
 if(cfg.tabPlacement==='after')create.index=tab.index+1;
 if(cfg.tabPlacement==='end')create.index=list.length;
 if(cfg.tabPlacement==='first')create.index=list.filter(t=>t.pinned).length;
 return chrome.tabs.create(create);
}
const t=list.find(t=>t.id===m.id);if(!t)return;
if(m.op==='switch'){await chrome.tabs.update(t.id,{active:true});return chrome.windows.update(win,{focused:true})}
})().then(v=>reply(['list','suggest','icon','history'].includes(m.op)?v:true),e=>reply({error:e.message}));return true;});
// Browsers may skip a suggested shortcut (already taken, even by a disabled copy). Extensions cannot
// assign one themselves, so show the shortcuts page once when the command bar has none.
chrome.runtime.onInstalled.addListener(async({reason})=>{
 if(reason!=='install')return;
 const palette=(await chrome.commands.getAll()).find(c=>c.name==='palette');
 if(!palette?.shortcut)await chrome.tabs.create({url:'chrome://extensions/shortcuts'});
});

// The toolbar icon opens Options.
chrome.action.onClicked.addListener(()=>chrome.runtime.openOptionsPage());
// 0.9.0 lowered the default result count; move installs still on the old default.
chrome.runtime.onInstalled.addListener(async()=>{const {prefs}=await chrome.storage.local.get('prefs');if(prefs?.results===9)await chrome.storage.local.set({prefs:{...prefs,results:5}})});
