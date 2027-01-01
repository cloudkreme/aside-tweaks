importScripts('config.js');
const hosts=['https://*/*','http://*/*'];
async function syncEdge(){const allowed=await chrome.permissions.contains({origins:hosts});const exists=(await chrome.scripting.getRegisteredContentScripts({ids:['edge']})).length;if(allowed&&!exists)await chrome.scripting.registerContentScripts([{id:'edge',matches:hosts,js:['config.js','deck.js'],runAt:'document_idle'}]);if(!allowed&&exists)await chrome.scripting.unregisterContentScripts({ids:['edge']});await chrome.storage.local.set({edge:allowed});}
for(const event of [chrome.runtime.onInstalled,chrome.runtime.onStartup,chrome.permissions.onAdded,chrome.permissions.onRemoved])event.addListener(()=>syncEdge());
async function launch(mode,tab){if(!tab)[tab]=await chrome.tabs.query({active:true,lastFocusedWindow:true});if(!tab)return;
try{await chrome.scripting.executeScript({target:{tabId:tab.id},files:['config.js','deck.js']});await chrome.tabs.sendMessage(tab.id,{mode},{frameId:0});}
catch{try{await chrome.action.openPopup({windowId:tab.windowId})}catch{await chrome.action.setTitle({tabId:tab.id,title:'Click to open Tweaks for Aside here'})}}}
async function previous(tab){
 const a=(await chrome.tabs.query({windowId:tab.windowId})).filter(t=>t.id!==tab.id).sort((a,b)=>b.lastAccessed-a.lastAccessed)[0];
 if(a)await chrome.tabs.update(a.id,{active:true});
}
chrome.commands.onCommand.addListener(async(m,t)=>{
 if(!t)[t]=await chrome.tabs.query({lastFocusedWindow:true,active:true});if(!t)return;
 if(m==='previousTab')return previous(t);
 if(m==='copyPage'){try{await chrome.scripting.executeScript({target:{tabId:t.id},func:()=>navigator.clipboard.writeText(location.href)})}catch{}return}
 if(['palette','rail'].includes(m))return launch(m,t);
});
chrome.runtime.onMessage.addListener((m,s,reply)=>{if(s.id!==chrome.runtime.id)return; (async()=>{
const popup=s.url===chrome.runtime.getURL('fallback.html');
const tab=popup?(await chrome.tabs.query({active:true,lastFocusedWindow:true}))[0]:s.tab;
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
if(m.op==='list')return list.map(t=>({id:t.id,last:t.lastAccessed||0,title:t.title,url:t.url,active:t.id===id,pin:t.pinned,sound:t.audible,mute:t.mutedInfo?.muted}));
if(m.op==='settings')return chrome.runtime.openOptionsPage();
if(m.op==='previous')return previous(tab);
if(m.op==='open'||m.op==='blank'){
 const cfg=(await chrome.storage.local.get('prefs')).prefs||{};
 const create={windowId:win};
 if(m.op==='open'){
   const url=new URL(m.url);if(!['http:','https:'].includes(url.protocol))throw Error('Web links only');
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
switch(m.op){case 'duplicate':return chrome.tabs.duplicate(t.id);case 'move':return chrome.tabs.move(t.id,{index:Math.min(list.length-1,Math.max(list.filter(x=>x.pinned).length,t.index+(m.delta===-1?-1:1)))});case 'switch':await chrome.tabs.update(t.id,{active:true});return chrome.windows.update(win,{focused:true});case 'mute':return chrome.tabs.update(t.id,{muted:!t.mutedInfo?.muted});case 'pin':return chrome.tabs.update(t.id,{pinned:!t.pinned});case 'close':return chrome.tabs.remove(t.id);case 'back':return chrome.tabs.goBack(t.id);case 'forward':return chrome.tabs.goForward(t.id);case 'reload':return chrome.tabs.reload(t.id);}
})().then(v=>reply(['list','suggest','icon','history'].includes(m.op)?v:true),e=>reply({error:e.message}));return true;});