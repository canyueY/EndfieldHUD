const $=id=>document.getElementById(id);
const make=(tag,text)=>Object.assign(document.createElement(tag),{textContent:text});
const powerActions=PAGES.find(page=>page.id==='system.power').items.map(item=>[item.label,item.action]);
const userActions=[['账户设置','account.openSettings'],['切换用户','session.switchUser'],['注销','session.signOut']];
const snapshots=new Map();
let scene,query='',origin=null;
PAGES.push({id:'preview.todo',title:'待办',subtitle:'TASKS',section:'待办事项',items:[]});
initRail();
for(const page of PAGES)$('pages').add(new Option(page.title,page.id));
function navigate(id){
  cancelSettingsMotion();clashQueueEntrance(scene?.id,id);standardQueueEntrance(scene?.id,id);
  scene=PAGES.find(p=>p.id===id)||PAGES[1];query='';for(const option of [...$('variant').options].slice(6))option.remove();for(const [code,message] of SHELL.states[scene.id]||[]) if(![...$('variant').options].some(o=>o.value===code))$('variant').add(new Option(message,code));$('pages').value=scene.id;$('variant').value='normal';render();
  if(!scene.id.startsWith('network.'))playStandardEntrance();
}
function row(item,fn){const b=make(item.action?'button':'div','');b.className='row';b.title=item.label;const glyph=document.createElement('img');glyph.alt='';const actionIcon=powerActions.concat(userActions).some(([,id])=>id===item.action)?item.action:item.component;const systemIcon={'记事本':'notepad','资源管理器':'explorer','计算器':'calc'}[item.label];glyph.src=systemIcon?'../baseline/windows-icons/'+systemIcon+'.png':'../assets/icons/'+actionIcon+'.svg';const text=make('span','');text.append(make('b',item.label),make('em',item.value||''));b.append(glyph,text);if(item.action){b.append(clashSheen());b.onclick=fn}return b}
function close(){if($('sheet').open)$('sheet').close()}
function report(action,label,real=false){close();$('status').textContent=(real?'核心已确认 · ':'模拟操作 · ')+label;$('status').classList.remove('status-flash');void $('status').offsetWidth;$('status').classList.add('status-flash');window.dispatchEvent(new CustomEvent('hud-action',{detail:{contractVersion:CONTRACT.contractVersion,requestId:crypto.randomUUID(),expectedRevision:0,actionId:action,payload:{},real}}))}
function dialog(title,items,trigger){if(trigger || !$('sheet').open)origin=trigger||document.activeElement;$('sheetTitle').textContent=title;$('options').replaceChildren();for(const [label,action,fn] of items){$('options').append(row({label,action,component:origin?.id==='profileIdentity'?'AccountSessionCard':'PowerActionSheet'},fn||(()=>activate(action,label))))}$('sheet').classList.toggle('power-list',items===powerActions);if($('variant').value==='unsupported'&&items===powerActions){
 const sleep=$('options').children[1];sleep.disabled=true;sleep.querySelector('em').textContent=SHELL.capabilities['power.sleep'].unavailableReason;
 }
 if(!$('sheet').open)$('sheet').showModal();
 placeSheet();
 $('options').querySelector('button')?.focus()}
function placeSheet(){
 const sheet=$('sheet');
 if(!sheet.open)return;
 const anchor=(origin?.isConnected?origin:$('power')).getBoundingClientRect();
 const box=sheet.getBoundingClientRect();
 const beside=origin===$('power');
 let x=beside?anchor.right+6:anchor.left;
 if(beside && x+box.width>innerWidth-8)x=anchor.left-box.width-6;
 const y=beside?anchor.bottom-box.height:anchor.top-box.height-6;
 sheet.style.left=Math.max(8,Math.min(innerWidth-box.width-8,x))+'px';
 sheet.style.top=Math.max(8,Math.min(innerHeight-box.height-8,y))+'px';
}
window.addEventListener('resize',placeSheet);
window.addEventListener('scroll',placeSheet,true);
$('sheet').addEventListener('click',e=>{
 if(e.target!==$('sheet')||!$('sheet').classList.contains('power-list'))return;
 const r=$('sheet').getBoundingClientRect();
 if(e.clientX<r.left||e.clientX>r.right||e.clientY<r.top||e.clientY>r.bottom)close();
});
function activate(action,label,target){if(target){close();routeNavigate(target);return}if(['power.shutdown','power.restart','session.signOut','proxy.closeConnection','recent.clearOwnedHistory'].includes(action)){dialog('确认'+label+'？',[['取消','cancel',()=>{if(origin===$('power')||origin?.id==='profileIdentity')origin.click();else close()}],['确认'+label,action,()=>report(action,label)]]);return}
if(['proxy.selectNode','proxy.applyProfile','proxy.setTun','proxy.setSystemProxy'].includes(action)){snapshots.set(action,label);render()}report(action,label)}
function render(){
 $('crumb').textContent='// HUD   /   '+(scene.id.startsWith('network')?'NETWORK':'START');
 $('title').replaceChildren(document.createTextNode(scene.title),make('span',scene.subtitle));const body=$('body');body.replaceChildren();body.classList.remove('home-active','home-compact','home-searching');
 const platePage=scene.id.startsWith('network.')||['start.home','start.settings','preview.todo','apps.all','search.results','pins.folder','recent.all'].includes(scene.id);
 $('shell').classList.toggle('plate-view',platePage);
 if(platePage)plateHeader(scene.id==='start.home'?'首页':scene.title,scene.id==='start.home'?'Home':scene.subtitle,scene.items.length);
 syncRail(scene.id);
 const profileVisible=scene.id==='system.account' && $('variant').value==='normal';
 $('shell').classList.toggle('profile-view',profileVisible);
 $('profileIdentity')?.remove();
 if(scene.id.startsWith('network.') && $('variant').value==='normal'){clashBody(body);return}
 if(scene.id==='start.settings' && $('variant').value==='normal'){settingsBody(body);return}
 if(scene.id==='preview.todo' && $('variant').value==='normal'){todoBody(body);return}
 if(scene.id==='start.home' && $('variant').value==='normal'){homeBody(body);return}
 if(profileVisible){
   renderProfile($('shell'));
   return;
 }
 if(['start.home','apps.all','search.results'].includes(scene.id)){const search=make('input','');search.placeholder='搜索应用、文件和设置';search.value=query;search.oninput=e=>{if(!e.isComposing){query=search.value;listItems()}};search.oncompositionend=()=>{query=search.value;listItems()};search.onkeydown=e=>{if(e.key==='Enter'&&!e.isComposing){body.querySelector('.list button')?.focus()}};body.append(search)}
 body.append(make('small',scene.section));const group=make('div','');group.className='list '+(scene.layout==='tiles'?'tiles':'');body.append(group);listItems();
 function listItems(){group.replaceChildren();let list=scene.items;if(query)list=(scene.id==='start.home'?PAGES[2].items.concat(PAGES[3].items):list).filter(it=>it.label.includes(query)||it.value.includes(query));
 let state=$('variant').value;
 if(scene.id==='apps.all'&&['largeLibrary','longName','brokenLink','missingIcon'].includes(state)){
   const sample={component:'AppListRow',label:'终末地工作站 · 桌面管理与跨设备文件索引工具 Enterprise Edition',value:'模拟应用',action:'app.launch'};
   if(state==='largeLibrary')list=Array.from({length:1024},(_,i)=>({...sample,label:'应用 '+String(i+1).padStart(4,'0')}));
   else if(state==='brokenLink')list=[{...sample,label:'旧版桌面工具',value:'! 快捷方式目标已移动 · 打开文件位置',action:'app.openLocation'}];
   else list=[{...sample,label:state==='missingIcon'?'无图标应用':sample.label}];
   if(query)list=list.filter(it=>it.label.includes(query));state='normal';
 }
 if(state!=='normal'||!list.length){group.className='list';const sample=(SHELL.states[scene.id]||[]).find(([code])=>code===state);const m=make('div',sample?.[1]||({empty:'暂无项目',error:'加载失败，请重试',loading:'正在读取…',offline:'连接已断开',stale:'显示上次读取的结果'})[state]||'没有匹配结果');m.className='state';group.append(m);return}
 group.className='list '+(scene.layout==='tiles'?'tiles':'');for(const it of list){const b=row(it,()=>activate(it.action,it.label,it.target));if(snapshots.get(it.action)===it.label)b.setAttribute('aria-pressed','true');group.append(b)}}
}
$('power').onclick=()=>dialog('电源',powerActions,$('power'));$('account').onclick=()=>routeNavigate('system.account');
$('sheet').oncancel=e=>{if($('sheetTitle').textContent.startsWith('确认') && (origin===$('power')||origin?.id==='profileIdentity')){e.preventDefault();origin.click()}};
$('sheet').onclose=()=>{if(!$('sheet').open)origin?.focus()};
$('variant').onchange=render;$('pages').onchange=()=>routeNavigate($('pages').value);$('home').onclick=()=>routeNavigate('start.home');$('net').onclick=()=>routeNavigate('network.overview');$('tools').onclick=()=>routeNavigate('hud.tools');$('theme').onclick=()=>document.body.classList.toggle('light');$('reduce').onclick=()=>document.body.classList.toggle('reduced');
new ResizeObserver(()=>{document.body.style.setProperty('--scale',Math.min($('plane').clientWidth/590,$('plane').clientHeight/510))}).observe($('plane'));
navigate('start.home');


function renderProfile(shell){
 const identity=make('button','');identity.id='profileIdentity';identity.type='button';
 const plane=make('div','');plane.className='profile-identity-plane';identity.append(plane);
 const session=SHELL.session;
 if(session.accountType==='microsoft'){
   const brand=new Image();brand.src='../assets/brand/microsoft.svg';brand.alt='Microsoft';plane.append(brand);
 }
 plane.append(make('strong',session.displayName));
 if(session.email)plane.append(make('span',session.email));
 identity.title=[session.displayName,session.email].filter(Boolean).join(' · ');
 identity.onclick=()=>dialog('用户账户',userActions,identity);
 shell.append(identity);
}
