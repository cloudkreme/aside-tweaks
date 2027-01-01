const $=s=>document.querySelector(s),msg=t=>$('output').textContent=t;
const ranges={hoverStrength:[0,40],historyDays:[1,3650],historyCount:[1,15],suggestionCount:[1,10],suggestionDelay:[80,1500],minCharacters:[1,8],fontSize:[10,28],opacity:[30,100],blur:[0,60],radius:[0,40],shadow:[0,100],rowHeight:[24,76],padding:[0,32],paletteWidth:[280,1400],paletteMaxHeight:[20,100],popupWidth:[360,1400],popupHeight:[220,900],popupRadius:[0,40],rowRadius:[0,40],popupPadding:[0,24],popupRowHeight:[30,76],results:[1,30]};
const removed='popupOpacity railWidth maxHeightPercent verticalAlign side edgeGap edgeWidth openDelay hideDelay showNavigation showAddress showCopy showSettings showPins pinColumns showTabNumbers showClose closeOnHover showMute showNewTab showLabels paletteY switchExisting showDuplicates showMove showLastTab showReload showBackForward showPinnedGrid'.split(' '),known=p=>Object.fromEntries(Object.entries(p).filter(([k])=>!removed.includes(k)));
function validUrl(v){return typeof v==='string'&&/^https:\/\//.test(v)&&v.includes('%s')&&!!new URL(v).hostname}
function check(p){if(!p||Array.isArray(p)||typeof p!=='object')throw Error('Expected a JSON object');p=known(p);for(const [k,v] of Object.entries(p)){if(!Object.hasOwn(deckDefaults,k)||typeof v!==typeof deckDefaults[k])throw Error('Unknown key or wrong type: '+k);if(ranges[k]&&(!Number.isInteger(v)||v<ranges[k][0]||v>ranges[k][1]))throw Error(k+': use '+ranges[k].join(' to '));if(['text','muted','accent','background'].includes(k)&&!/^#[a-f0-9]{6}$/i.test(v))throw Error(k+': use #RRGGBB');if(k==='font'&&!/^[\p{L}\d _-]{1,60}$/u.test(v))throw Error('Use one font name');const allowed={theme:['system','dark','light'],tabOrder:['browser','recent','title'],tabPlacement:['default','after','first','end']}[k];if(allowed&&!allowed.includes(v))throw Error(k+': '+allowed.join(', '));if(k==='searchURL'&&!validUrl(v))throw Error('Use an HTTPS URL with %s');if(k==='aliases'&&(!v||Array.isArray(v)||!Object.values(v).every(validUrl)))throw Error('Check aliases');}return {...deckDefaults,...p}}

let draft={...deckDefaults},timer;
const add=(p,t,s='',c='')=>{const n=document.createElement(t);n.textContent=s;if(c)n.className=c;p.append(n);return n};
function save(){clearTimeout(timer);preview();dim();timer=setTimeout(async()=>{try{draft=check(draft);await chrome.storage.local.set({prefs:draft});msg('Saved')}catch(e){msg('Not saved. '+e.message)}},250)}
const set=(k,v)=>{draft[k]=v;save()};
// [key, question in plain words, hint, control, extra, depends on]
const page=[
['Look','How the command bar looks.',[
 ['theme','Theme','',"seg",{system:'Match Windows',dark:'Dark',light:'Light'}],
 ['background','Background colour','Dark theme only','color'],
 ['text','Text colour','Dark theme only','color'],
 ['radius','Corner roundness','','slide',[0,40,'px']],
 ['rowRadius','Highlight roundness','The bar behind the selected result','slide',[0,40,'px']],
 ['hoverStrength','Highlight strength','','slide',[0,40,'%']],
 ['opacity','Solidness','Lower lets the page show through','slide',[30,100,'%']],
 ['blur','Blur behind','Visible when not fully solid','slide',[0,60,'px']],
 ['shadow','Shadow','','slide',[0,100,'%']],
 ['showBackdrop','Dim the page behind','','check'],
 ['showIcons','Site icons','','check']]],
['Size','How big it is on screen.',[
 ['fontSize','Text size','','slide',[10,28,'px']],
 ['font','Font','Name of an installed font','text'],
 ['paletteWidth','Width','','slide',[280,1400,'px']],
 ['rowHeight','Result height','','slide',[40,76,'px']],
 ['paletteMaxHeight','Tallest it can get','Share of the screen','slide',[20,100,'%']]]],
['Results','What shows up as you type.',[
 ['results','Number of results','','slide',[1,12,'']],
 ['showSearchTabs','Open tabs','','check'],
 ['tabOrder','Tab order','','seg',{browser:'As in sidebar',recent:'Recent',title:'A to Z'},'showSearchTabs'],
 ['showActiveStripe','Mark the current tab','','check',null,'showSearchTabs'],
 ['showDomain','Website address next to tabs','','check',null,'showSearchTabs'],
 ['historySuggestions','Pages from your history','Stays on this computer','check'],
 ['historyCount','How many from history','','slide',[1,15,''],'historySuggestions'],
 ['historyDays','How far back','','slide',[1,365,' days'],'historySuggestions'],
 ['googleSuggestions','Google suggestions','Sends what you type to Google','check'],
 ['suggestionCount','How many from Google','','slide',[1,10,''],'googleSuggestions'],
 ['suggestionDelay','Wait before asking Google','','slide',[80,1500,' ms'],'googleSuggestions'],
 ['minCharacters','Ask Google after','','slide',[1,8,' letters'],'googleSuggestions']]],
['Opening things','What happens when you pick a result.',[
 ['tabPlacement','Where new tabs go','','seg',{default:'Default',after:'Next to current',first:'Top',end:'Bottom'}],
 ['matchOpenTabs','Jump to the tab if already open','Instead of opening it twice','check'],
 ['searchURL','Search engine address','%s is replaced by your words','text']]]];
const dependents=[];
function control(row,[k,title,,type,extra]){const v=draft[k];
 if(type==='seg'){const g=add(row,'div','','seg');g.setAttribute('role','group');g.setAttribute('aria-label',title);for(const [value,label] of Object.entries(extra)){const b=add(g,'button',label);b.setAttribute('aria-pressed',v===value);b.onclick=()=>{for(const o of g.children)o.setAttribute('aria-pressed',o===b);set(k,value)}}return}
 const box=type==='slide'?add(row,'div','','slide'):row,i=add(box,'input');i.setAttribute('aria-label',title);
 if(type==='slide'){const [min,max,unit]=extra;i.type='range';i.min=min;i.max=Math.max(max,v);i.value=v;const out=add(box,'span',i.value+unit);i.oninput=()=>{out.textContent=i.value+unit;set(k,Number(i.value))};return}
 i.type=type==='check'?'checkbox':type;if(type==='check')i.checked=v;else i.value=v;i.oninput=()=>set(k,type==='check'?i.checked:i.value)}
function dim(){for(const [row,key] of dependents)row.classList.toggle('off',!draft[key])}
function section(title,text){const s=add($('#sections'),'section');add(s,'h2',title);add(s,'p',text);return add(s,'div','','card')}
function aliases(){const card=section('Shortcut words','Type the word, a space, then your search. Example: yt lofi');let list=Object.entries(draft.aliases);
 const commit=()=>set('aliases',Object.fromEntries(list.filter(([a,u])=>a&&validUrlSafe(u))));
 const paint=()=>{card.replaceChildren();list.forEach((pair,n)=>{const r=add(card,'div','','alias');['Word','Search address with %s'].forEach((label,j)=>{const i=add(r,'input');i.type='text';i.value=pair[j];i.placeholder=label;i.setAttribute('aria-label',label);i.oninput=()=>{pair[j]=i.value.trim();commit()}});add(r,'button','Remove').onclick=()=>{list.splice(n,1);paint();commit()}});add(card,'button','Add shortcut word').onclick=()=>{list.push(['','']);paint()};card.lastChild.style.margin='10px 16px 14px'};paint()}
function validUrlSafe(u){try{return validUrl(u)}catch{return false}}
function draw(){$('#sections').replaceChildren();dependents.length=0;
 for(const [title,text,rows] of page){const card=section(title,text);for(const def of rows){const [k,label,hint,type,,needs]=def,row=add(card,type==='seg'?'div':'label','','row'),name=add(row,'span',label);if(hint)add(name,'small',hint);control(row,def);if(needs)dependents.push([row,needs])}}
 aliases();
 const card=section('Keyboard and browser','Extensions cannot change these, so they live elsewhere.');
 const keys=add(card,'div','','row');const t=add(keys,'span','Keyboard shortcut');add(t,'small','Set "Open command bar"');add(keys,'button','Open shortcuts').onclick=()=>chrome.tabs.create({url:'chrome://extensions/shortcuts'});
 const nat=add(card,'div','','row');add(add(nat,'span','Alt-click Peek, interface size, font, Vault row'),'small','In Windhawk: Tweaks for Aside, Settings tab');
 const backup=section('Backup and updates','');const tools=add(backup,'div','','tools');
 add(tools,'button','Export').onclick=()=>{const a=document.createElement('a');a.href=URL.createObjectURL(new Blob([JSON.stringify(draft,null,2)],{type:'application/json'}));a.download='tweaks-for-aside.json';a.click();setTimeout(()=>URL.revokeObjectURL(a.href),3000)};
 const file=add(tools,'input');file.type='file';file.accept='application/json';file.hidden=true;add(tools,'button','Import').onclick=()=>file.click();
 file.onchange=async()=>{try{draft=check(JSON.parse(await file.files[0].text()));draw();save()}catch(e){msg(e.message)}};
 add(tools,'button','Reset everything').onclick=()=>{if(confirm('Reset all settings to default?')){draft={...deckDefaults};draw();save()}};
 const up=add(tools,'button','Check for updates');up.id='checkRelease';const st=add(backup,'div','','row');st.id='releaseStatus';st.textContent='Checks GitHub only when you click.';
 add(tools,'button','GitHub').onclick=()=>chrome.tabs.create({url:'https://github.com/cloudkreme/tweaks-for-aside'});
 bindUpdates();dim();preview()}
function preview(){const c=draft,light=c.theme==='light'||c.theme==='system'&&matchMedia('(prefers-color-scheme: light)').matches,p=$('#pv'),k=Math.min(1,380/c.paletteWidth);p.replaceChildren();
 p.style.cssText='width:'+c.paletteWidth*k+'px;border-radius:'+c.radius+'px;color:'+(light?'#19191d':c.text)+';background:color-mix(in srgb,'+(light?'#faf9fb':c.background)+' '+c.opacity+'%,transparent);box-shadow:0 12px 55px rgb(0 0 0/'+c.shadow+'%);font-size:'+c.fontSize+'px;font-family:"'+c.font+'",system-ui';
 add(p,'div','Search the web, history and open tabs','q').style.cssText='white-space:nowrap;overflow:hidden';
 const samples=[['Your current tab','Current tab',c.showSearchTabs],['Another open tab','Switch to Tab',c.showSearchTabs],['A page you visited','History',c.historySuggestions],['a google suggestion','Google',c.googleSuggestions],['One more result','History',c.historySuggestions]].filter(s=>s[2]).slice(0,c.results);
 samples.forEach(([name,kind],n)=>{const r=add(p,'div','','r');r.style.height=Math.max(40,c.rowHeight)+'px';if(!n){r.style.background='color-mix(in srgb,'+(light?'#222127':'white')+' '+c.hoverStrength+'%,transparent)';r.style.borderRadius=c.rowRadius+'px'}if(c.showIcons)add(r,'i');add(r,'b',name);add(r,'em',kind).style.color=light?'#555':c.muted})}
async function load(){const p=(await chrome.storage.local.get('prefs')).prefs||{};delete p.showHints;draft={...deckDefaults,...known(p)};draw()}
$('#installedVersion').textContent=chrome.runtime.getManifest().version;
function bindUpdates(){
const updateButton = document.getElementById('checkRelease');
const updateStatus = document.getElementById('releaseStatus');
const installedVersion = chrome.runtime.getManifest().version;

updateButton.onclick = async () => {
  updateButton.disabled = true;
  updateStatus.textContent = 'Checking GitHub…';
  try {
    const response = await fetch('https://api.github.com/repos/cloudkreme/tweaks-for-aside/releases/latest', {
      credentials: 'omit', cache: 'no-store', referrerPolicy: 'no-referrer', signal: AbortSignal.timeout(10000)
    });
    if (response.status === 404) { updateStatus.textContent = 'No stable release published yet.'; return; }
    if (!response.ok) throw Error();
    const {tag_name: tag} = await response.json();
    if (!/^v\d+\.\d+\.\d+$/.test(tag)) throw Error();
    const current = installedVersion.split('.').map(Number);
    const difference = tag.slice(1).split('.').map((v,i) => Number(v) - current[i]).find(n => n !== 0);
    updateStatus.textContent = difference > 0 ? tag + ' available. Run scripts/Update-Aside.ps1, then reload the extension.' : 'No newer release. Installed: ' + installedVersion;
  } catch { updateStatus.textContent = 'Could not check GitHub. Try again later or open Releases.'; }
  finally { updateButton.disabled = false; }
};

}
load();
