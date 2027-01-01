const $=s=>document.querySelector(s),msg=t=>$('output').textContent=t,hosts=['https://*/*','http://*/*'];
const ranges={hoverStrength:[0,40],historyDays:[1,3650],historyCount:[1,15],suggestionCount:[1,10],suggestionDelay:[80,1500],minCharacters:[1,8],fontSize:[10,28],opacity:[30,100],blur:[0,60],radius:[0,40],shadow:[0,100],railWidth:[160,640],maxHeightPercent:[25,98],edgeGap:[0,64],edgeWidth:[1,32],openDelay:[0,3000],hideDelay:[0,5000],rowHeight:[24,76],padding:[0,32],pinColumns:[1,8],paletteWidth:[280,1400],paletteY:[3,65],results:[1,30]};
function validUrl(v){return typeof v==='string'&&/^https:\/\//.test(v)&&v.includes('%s')&&!!new URL(v).hostname}
function check(p){if(!p||Array.isArray(p)||typeof p!=='object')throw Error('Expected a JSON object');for(const [k,v] of Object.entries(p)){if(!Object.hasOwn(deckDefaults,k)||typeof v!==typeof deckDefaults[k])throw Error('Unknown key or wrong type: '+k);if(ranges[k]&&(!Number.isInteger(v)||v<ranges[k][0]||v>ranges[k][1]))throw Error(k+': use '+ranges[k].join(' to '));if(['text','muted','accent','background'].includes(k)&&!/^#[a-f0-9]{6}$/i.test(v))throw Error(k+': use #RRGGBB');if(k==='font'&&!/^[\p{L}\d _-]{1,60}$/u.test(v))throw Error('Use one font name');const allowed={theme:['system','dark','light'],tabOrder:['browser','recent','title'],tabPlacement:['default','after','first','end'],side:['left','right'],verticalAlign:['top','center','bottom']}[k];if(allowed&&!allowed.includes(v))throw Error(k+': '+allowed.join(', '));if(k==='searchURL'&&!validUrl(v))throw Error('Use an HTTPS URL with %s');if(k==='aliases'&&(!v||Array.isArray(v)||!Object.values(v).every(validUrl)))throw Error('Check aliases');}return {...deckDefaults,...p}}

const groups={
'Appearance':['Type, color and spacing for the command bar and floating rail. Custom colors apply in dark mode.','theme font fontSize background text muted accent opacity blur radius shadow hoverStrength padding showIcons'],
'Tab behavior':['Controls tabs opened through Tweaks. Does not change links opened by other apps.','tabPlacement matchOpenTabs tabOrder switchExisting showLastTab showMove showDuplicates showActiveStripe'],
'Floating rail':['Use Alt+Shift+S on a website. Enable edge hover under Data & access.','side railWidth maxHeightPercent verticalAlign edgeGap edgeWidth openDelay hideDelay rowHeight pinColumns showPinnedGrid showPins showTabNumbers showClose closeOnHover showMute showNewTab showLabels showDomain'],
'Navigation':['Choose the controls at the top of the floating rail.','showNavigation showBackForward showReload showAddress showCopy showSettings'],
'Command bar':['Use Ctrl+Shift+Y on a website. Change keyboard bindings in chrome://extensions/shortcuts.','paletteWidth paletteY results showBackdrop showSearchTabs'],
'Search sources':['History stays local. When Google autocomplete is enabled, partial searches are sent to Google.','historySuggestions historyDays historyCount googleSuggestions suggestionCount suggestionDelay minCharacters searchURL aliases'],
'Data & access':['Back up or restore the entire configuration. Import creates a draft. Only import trusted search URLs.',''],
'Advanced JSON':['Edit all values directly. Save to apply. Switching sections validates the draft.','']};
const labels={tabPlacement:'Open new tabs',tabOrder:'Display order',matchOpenTabs:'Reuse an exact URL match',switchExisting:'Reuse tabs from rail address field',showMove:'Move tab buttons',showDuplicates:'Duplicate tab button',showLastTab:'Last active tab button',showActiveStripe:'Mark the active tab',showPinnedGrid:'Pinned site grid',showNavigation:'Navigation buttons',showSearchTabs:'Include open tabs',closeOnHover:'Reveal actions on hover only',fontSize:'Font size (px)',railWidth:'Rail width (px)',maxHeightPercent:'Maximum height (%)',hoverStrength:'Hover fill (%)',paletteY:'Distance from top (%)',searchURL:'Search URL',suggestionDelay:'Typing delay (ms)',hideDelay:'Hide delay (ms)',openDelay:'Open delay (ms)',historyDays:'Look back (days)',edgeGap:'Edge gap (px)',showBackForward:'Back and forward',showDomain:'Show site domain'};
const hints={tabOrder:'Sorting affects the display only, not the native tab strip.',showMove:'Available in browser order. Moves real, unpinned tabs.',matchOpenTabs:'Off by default so Enter opens a new tab.',showDuplicates:'Creates another copy of the selected tab.',searchURL:'HTTPS template with %s for your query.',showNavigation:'Controls back, forward and reload.',aliases:'Use a prefix, for example gh browser. Values must contain %s.'};
const choices={theme:{system:'System',dark:'Dark',light:'Light'},side:{left:'Left',right:'Right'},verticalAlign:{top:'Top',center:'Center',bottom:'Bottom'},tabOrder:{browser:'Browser order',recent:'Recently used',title:'Alphabetical'},tabPlacement:{default:'Browser default',after:'After current',first:'After pinned tabs',end:'At the end'}};
let draft={...deckDefaults},page='Appearance';const add=(p,t,s='')=>{const n=document.createElement(t);n.textContent=s;p.append(n);return n};
function sync(){try{if(page==='Advanced JSON')draft=check(JSON.parse($('#raw').value));if($('#aliases'))draft.aliases=JSON.parse($('#aliases').value);draft=check(draft);return true}catch(e){msg(e.message);return false}}
function draw(){const raw=page==='Advanced JSON',tool=page==='Data & access',filter=$('#filter').value.trim().toLowerCase();$('h1').textContent=filter?'Search results':page;$('p').textContent=filter?'Edit any matching preference.':groups[page][0];$('#tools').hidden=!tool||!!filter;const area=$('#items');area.replaceChildren();area.hidden=raw||tool;$('#raw').hidden=!raw;if(raw)$('#raw').value=JSON.stringify(draft,null,2);for(const n of document.querySelectorAll('nav button'))n.classList.toggle('active',!filter&&n.textContent===page);if(raw||tool)return;
for(const k of (filter?Object.keys(deckDefaults):groups[page][1].split(' '))){const title=labels[k]||k[0].toUpperCase()+k.slice(1).replace(/[A-Z]/g,x=>' '+x.toLowerCase());if(filter&&!(k+' '+title).toLowerCase().includes(filter))continue;const row=add(area,'label');row.className=k==='aliases'?'group':'row';const span=add(row,'span',title);if(hints[k])add(span,'small',hints[k]);const val=draft[k];const inp=add(row,choices[k]?'select':k==='aliases'?'textarea':'input');if(choices[k])for(const [v,label] of Object.entries(choices[k]))add(inp,'option',label).value=v;else if(k==='aliases'){inp.id=k;inp.rows=6}else inp.type=typeof val==='boolean'?'checkbox':ranges[k]?'number':['text','background','muted','accent'].includes(k)?'color':'text';if(ranges[k])[inp.min,inp.max]=ranges[k];if(inp.type==='checkbox')inp.checked=val;else inp.value=k==='aliases'?JSON.stringify(val,null,2):val;inp.oninput=()=>{if(k!=='aliases')draft[k]=inp.type==='checkbox'?inp.checked:inp.type==='number'?inp.valueAsNumber:inp.value;msg('Unsaved changes')};}if(!area.children.length)add(area,'div','No matching settings').className='group'}
for(const key of Object.keys(groups))add($('nav'),'button',key).onclick=()=>{if(sync()){$('#filter').value='';page=key;draw()}};
add($('nav'),'hr');const link=add($('nav'),'a','GitHub ↗');link.href='https://github.com/cloudkreme/tweaks-for-aside';link.target='_blank';link.rel='noreferrer';
$('#filter').oninput=()=>{if(sync()){page='Appearance';draw()}};$('#raw').oninput=()=>msg('Unsaved changes');
async function load(){const p=(await chrome.storage.local.get('prefs')).prefs||{};delete p.showHints;draft={...deckDefaults,...p};draw();msg('')}
$('#undo').onclick=load;$('#save').onclick=async()=>{if(sync()){await chrome.storage.local.set({prefs:draft});draw();msg('Saved. Reopen the panel to apply.')}};
$('#preset').onchange=e=>{const v=e.target.value;if(!v)return;const visual=groups.Appearance[1]+' railWidth rowHeight maxHeightPercent paletteWidth paletteY showBackdrop';for(const k of visual.split(' '))draft[k]=deckDefaults[k];Object.assign(draft,v==='Compact'?{rowHeight:28,padding:5,fontSize:13,railWidth:218,paletteWidth:550}:v==='Roomy'?{railWidth:315,fontSize:16,rowHeight:46,padding:14,paletteWidth:770}:{});e.target.value='';draw();msg(v+' preset ready to save')};
$('#export').onclick=()=>{if(!sync())return;const a=document.createElement('a');a.href=URL.createObjectURL(new Blob([JSON.stringify(draft,null,2)],{type:'application/json'}));a.download='tweaks-for-aside.json';a.click();setTimeout(()=>URL.revokeObjectURL(a.href),3000)};$('#import').onclick=()=>$('#file').click();$('#file').onchange=async e=>{try{draft=check(JSON.parse(await e.target.files[0].text()));draw();msg('Imported. Review before saving.')}catch(err){msg(err.message)}e.target.value=''};
const refresh=async()=>$('#edge').textContent=(await chrome.permissions.contains({origins:hosts})?'Disable':'Enable')+' edge hover';
$('#edge').onclick=async()=>{try{if($('#edge').textContent.startsWith('Enable'))await chrome.permissions.request({origins:hosts});else await chrome.permissions.remove({origins:hosts});await refresh();msg('Reload your pages.')}catch(e){msg(e.message)}};
load();refresh();

// Manual only. GitHub's public API allows cross-origin requests without extra host permissions.
const updateButton = document.getElementById('checkRelease');
const updateStatus = document.getElementById('releaseStatus');
const installedVersion = chrome.runtime.getManifest().version;
document.getElementById('installedVersion').textContent = installedVersion;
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
