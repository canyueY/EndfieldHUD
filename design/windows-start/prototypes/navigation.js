const destinations=[
  ['system','home','首页','start.home'],['display','clash','Clash','network.overview'],
  ['hotkeys','todo','待办','preview.todo'],['about','settings','设置','start.settings']
];
const settingsGroups={
  系统:['语言|简体中文','登录时启动|关闭','失去焦点时关闭|开启','显示器|鼠标所在显示器','恢复系统默认设置|恢复'],
  显示:['界面缩放|1.00×','界面位置 X|0%','界面位置 Y|0%','视差强度|100%','透视强度|100%','背景亮度|37%','模糊程度|75%','主题|深色','时间格式|24 小时','时钟样式|默认','中心标志|ENDFIELD','打开时显示|首页','模块布局|排列','界面元素|配置','应用 / 菜单栏图标|选择','主题颜色|默认黄色','电池提醒|配置','关闭提示|开启','持续环境动画|开启','减少动态效果|关闭','低功耗视觉模式|关闭','录制模式|关闭','每日启动日志|开启','恢复显示默认设置|恢复'],
  快捷键:['呼出界面|CTRL + 反引号','使用快捷键打开|开启','恢复默认快捷键|恢复'],
  关于:['EndfieldHUD|系统界面','检查更新|检查','GitHub 最新版本|查看','自动更新|关闭','问题反馈|打开','GitHub|项目主页','制作人员|致谢']
};
let settingsGroup='系统';
const TASK_STORE='endfieldhud.tasks';
function loadTasks(){
  try{
    const raw=localStorage.getItem(TASK_STORE);
    if(raw){const arr=JSON.parse(raw);
      if(Array.isArray(arr))return arr.filter(t=>t&&typeof t.title==='string').map(t=>({title:t.title.slice(0,160),done:!!t.done,remindAt:Number.isFinite(t.remindAt)?t.remindAt:null,reminded:!!t.reminded}));}
  }catch{}
  return [];
}
const taskItems=loadTasks();
function saveTasks(){try{localStorage.setItem(TASK_STORE,JSON.stringify(taskItems))}catch{}}
// "H:MM"/"HH:MM" -> the next local wall-clock instant (today if still ahead, else tomorrow).
function parseTaskClock(hhmm){
  const m=/^(\d{1,2}):(\d{2})$/.exec(String(hhmm).trim());if(!m)return null;
  const h=+m[1],mi=+m[2];if(h>23||mi>59)return null;
  const at=new Date();at.setHours(h,mi,0,0);if(at.getTime()<=Date.now())at.setDate(at.getDate()+1);
  return at.getTime();
}
function formatTaskClock(ms){const d=new Date(ms);return String(d.getHours()).padStart(2,'0')+':'+String(d.getMinutes()).padStart(2,'0')}
let todoRefresh=null;
function checkTaskReminders(){
  const now=Date.now();let fired=false;
  for(const task of taskItems){
    if(task.done||task.reminded||!task.remindAt||task.remindAt>now)continue;
    task.reminded=true;fired=true;
    dialog('待办提醒 · '+task.title,[['知道了','todo.remind',close]]);
  }
  if(fired){saveTasks();todoRefresh?.();}
}
setInterval(checkTaskReminders,1000);
function initRail(){
  const nav=make('nav','');nav.id='moduleRail';nav.setAttribute('aria-label','主导航');
  for(const [slot,icon,label,target] of destinations){
    const button=make('button','');button.dataset.slot=slot;button.dataset.target=target;
    const img=new Image();img.alt='';img.src='../assets/nav/'+icon+'.svg';
    button.append(img,make('span',label));button.onclick=()=>routeNavigate(target);nav.append(button);
  }
  $('shell').append(nav);
}
function syncRail(id){
  for(const button of $('moduleRail').children){
    const active=button.dataset.target===id||(button.dataset.slot==='display'&&id.startsWith('network.'));
    if(active)button.setAttribute('aria-current','page');else button.removeAttribute('aria-current');
  }
}
const displayRanges={
  '界面缩放':[0.2,2,0.01,1], '界面位置 X':[-50,50,1,0], '界面位置 Y':[-50,50,1,0],
  '视差强度':[0,200,1,100], '透视强度':[0,200,1,100], '背景亮度':[0,100,1,37], '模糊程度':[0,100,1,75]
};
const previewValues=new Map();
function displayControl(plate,label){
  const [min,max,step,initial]=displayRanges[label];
  const input=make('input','');input.type='range';input.min=min;input.max=max;input.step=step;
  input.value=previewValues.get(label)??initial;input.setAttribute('aria-label',label);
  const output=make('output','');output.className='readout';
  function update(){
    const n=input.valueAsNumber;
    const text=label==='界面缩放'?n.toFixed(2)+'×':n+'%';
    output.textContent='[ '+text+' ]';input.setAttribute('aria-valuetext',text);
    input.style.setProperty('--fill',(100*(n-min)/(max-min))+'%');
    previewValues.set(label,n);
  }
  input.oninput=update;update();plate.append(input,output);
}
function plateHeader(label,english,count){
  $('title').replaceChildren(document.createTextNode(label),make('span',english));
  const rule=$('panel').querySelector('.rule');rule.replaceChildren();rule.dataset.count=String(count).padStart(2,'0');
}
function readerTabKeys(nav){
  nav.onkeydown=event=>{
    if(!['q','e','Q','E'].includes(event.key))return;
    const buttons=[...nav.querySelectorAll('button')],current=buttons.findIndex(button=>button.getAttribute('aria-pressed')==='true');
    const direction=['q','Q'].includes(event.key)?-1:1,next=(Math.max(0,current)+direction+buttons.length)%buttons.length;
    event.preventDefault();buttons[next]?.focus();buttons[next]?.click();
  };
}
let settingsSwapToken=0,settingsSwapTimer=0,settingsEntranceTimer=0;
function cancelSettingsMotion(){++settingsSwapToken;clearTimeout(settingsSwapTimer);clearTimeout(settingsEntranceTimer)}
const REPO_URL='https://github.com/canyueY/EndfieldHUD';
const AUTO_UPDATE_STORE='endfieldhud.autoUpdate';
let updateFeed=null;
function updateStatusLine(text){$('status').textContent=text;$('status').classList.remove('status-flash');void $('status').offsetWidth;$('status').classList.add('status-flash')}
async function fetchUpdateFeed(){
  const response=await fetch('/api/update/appcast');
  if(!response.ok)throw new Error('更新源不可读');
  updateFeed=await response.json();
  if(!updateFeed.latest)throw new Error('更新源没有发布条目');
  return updateFeed;
}
async function checkUpdate(button,detail){
  button.disabled=true;const old=button.textContent;button.textContent='检查中…';
  try{
    const latest=(await fetchUpdateFeed()).latest;
    detail.textContent=latest.version+(latest.build?' (build '+latest.build+')':'')+' · '+latest.pubDate+(latest.notes?'\n'+latest.notes:'');
    updateStatusLine('最新版本 '+latest.version+' · '+latest.pubDate);
  }catch(error){detail.textContent='';updateStatusLine('检查更新失败 · '+error.message)}
  finally{button.disabled=false;button.textContent=old}
}
function aboutControl(plate,label,value){
  if(label==='检查更新'){
    const detail=make('em','');detail.className='update-detail';
    const button=make('button',value);button.className='clash-action';button.onclick=()=>checkUpdate(button,detail);
    plate.append(detail,button);return;
  }
  if(label==='GitHub 最新版本'){
    const button=make('button',value);button.className='clash-action';
    button.onclick=async()=>{button.disabled=true;
      try{const latest=(await fetchUpdateFeed()).latest;window.open(latest.releaseUrl||latest.link||REPO_URL+'/releases','_blank','noopener')}
      catch(error){updateStatusLine('检查更新失败 · '+error.message)}
      finally{button.disabled=false}};
    plate.append(button);return;
  }
  if(label==='自动更新'){
    let initial=false;try{initial=localStorage.getItem(AUTO_UPDATE_STORE)==='1'}catch{}
    snapshots.set('update.setAutomatic',initial?'开启':'关闭');
    const toggle=clashToggle(label,'update.setAutomatic',initial);
    toggle.addEventListener('click',()=>{try{localStorage.setItem(AUTO_UPDATE_STORE,snapshots.get('update.setAutomatic')==='开启'?'1':'0')}catch{}});
    plate.append(toggle);return;
  }
  const links={'问题反馈':REPO_URL+'/issues','GitHub':REPO_URL,'制作人员':REPO_URL+'/blob/HEAD/CREDITS.md'};
  if(links[label]){
    const button=make('button',value);button.className='clash-action';
    button.onclick=()=>window.open(links[label],'_blank','noopener');
    plate.append(button);return;
  }
  plate.append(make('span',value));
}
function settingsBody(body){
  body.replaceChildren();const box=make('div','');box.className='settings-layout';
  const nav=make('nav','');nav.className='reader-tabs settings-tabs';nav.setAttribute('aria-label','设置分类');readerTabKeys(nav);
  const content=make('section','');content.className='settings-content';
  function paint(group,direction){
    content.getAnimations().forEach(animation=>animation.cancel());
    plateHeader(group,({系统:'System',显示:'Display',快捷键:'Hotkeys',关于:'About'})[group],settingsGroups[group].length+(group==='系统'?scene.items.length:0));
    content.replaceChildren();content.scrollTop=0;
    for(const item of settingsGroups[group]){
      const [label,value]=item.split('|');const plate=make('div','');plate.className='setting-line';
      plate.append(make('b',label));
      if(group==='显示' && displayRanges[label])displayControl(plate,label);
      else if(group==='显示' && label==='主题'){
        const select=make('select','');select.setAttribute('aria-label','主题');
        for(const theme of ['深色','浅色'])select.add(new Option(theme,theme));
        select.value=document.body.classList.contains('light')?'浅色':'深色';
        select.onchange=()=>document.body.classList.toggle('light',select.value==='浅色');plate.append(select);
      }else if(group==='关于')aboutControl(plate,label,value);
      else plate.append(make('span',value));
      content.append(plate);
    }
    if(group==='系统')for(const it of scene.items)content.append(row(it,()=>activate(it.action,it.label,it.target)));
    content.classList.remove('settings-entering');clearTimeout(settingsEntranceTimer);
    if(!direction||!clashMotionAllowed())return;
    content.style.setProperty('--standard-enter-x',36*direction+'px');
    [...content.children].forEach((child,index)=>child.style.setProperty('--stagger',Math.min(index,14)));
    void content.offsetWidth;content.classList.add('settings-entering');
    settingsEntranceTimer=setTimeout(()=>content.classList.remove('settings-entering'),950);
  }
  function show(group,animated){
    const previous=settingsGroup,order=Object.keys(settingsGroups),direction=Math.sign(order.indexOf(group)-order.indexOf(previous))||1;
    settingsGroup=group;for(const button of nav.children)button.setAttribute('aria-pressed',String(button.textContent===group));
    const token=++settingsSwapToken;clearTimeout(settingsSwapTimer);clearTimeout(settingsEntranceTimer);content.classList.remove('settings-entering');
    if(!animated||previous===group||!clashMotionAllowed()){paint(group,0);return}
    content.getAnimations().forEach(animation=>animation.cancel());
    content.animate([{opacity:1,transform:'translateX(0)'},{opacity:0,transform:`translateX(${-21.6*direction}px)`}],{duration:130,easing:'cubic-bezier(.25,.1,.25,1)',fill:'forwards'});
    settingsSwapTimer=setTimeout(()=>{if(token===settingsSwapToken)paint(group,direction)},130);
  }
  for(const group of Object.keys(settingsGroups)){
    const button=make('button',group);button.onclick=()=>show(group,true);nav.append(button);
  }
  box.append(nav,content);body.append(box);show(settingsGroup,false);
}
function todoBody(body){
  const form=make('form','');form.className='todo-entry';
  const field=make('input','');field.placeholder='添加待办事项';field.setAttribute('aria-label','待办事项');field.maxLength=160;
  const clock=make('input','');clock.placeholder='HH:MM';clock.maxLength=5;clock.className='todo-time';clock.setAttribute('aria-label','提醒时间（可选）');clock.title='提醒时间（可选，HH:MM）';
  const submit=make('button','添加');submit.className='standard-action';form.append(field,clock,submit);
  const list=make('div','');list.className='todo-list';
  function refresh(animateLast=false){
    plateHeader('待办','Tasks',taskItems.length);list.replaceChildren();
    if(!taskItems.length){const empty=make('p','暂无待办');empty.className='setting-line';list.append(empty)}
    taskItems.forEach((task,index)=>{
      const label=make('label','');label.className='setting-line todo-row';
      const check=make('input','');check.type='checkbox';check.checked=task.done;check.setAttribute('aria-label','完成 '+task.title);
      check.onchange=()=>{task.done=check.checked;if(task.done)task.reminded=true;saveTasks();refresh()};
      const title=make('span',task.title);
      const time=make('input','');time.className='todo-time';time.maxLength=5;time.placeholder='HH:MM';
      time.value=task.remindAt?formatTaskClock(task.remindAt):'';
      time.setAttribute('aria-label','提醒时间 '+task.title);time.title='提醒时间（留空取消）';
      const applyTime=()=>{
        const raw=time.value.trim();
        if(!raw){task.remindAt=null;task.reminded=false;saveTasks();refresh();return}
        const at=parseTaskClock(raw);
        if(at===null){$('status').textContent='时间格式为 HH:MM';time.value=task.remindAt?formatTaskClock(task.remindAt):'';return}
        task.remindAt=at;task.reminded=false;saveTasks();refresh();
      };
      time.onchange=applyTime;
      time.onkeydown=e=>{if(e.key==='Enter'&&!e.isComposing){e.preventDefault();applyTime();time.blur()}};
      const remove=make('button','删除');remove.type='button';remove.className='todo-delete';remove.setAttribute('aria-label','删除 '+task.title);
      remove.onclick=()=>{taskItems.splice(index,1);saveTasks();refresh()};
      label.append(check,title,time,remove);list.append(label);
    });
    if(animateLast&&clashMotionAllowed())list.lastElementChild?.classList.add('task-enter');
  }
  todoRefresh=()=>{if(scene?.id==='preview.todo')refresh()};
  form.onsubmit=e=>{
    e.preventDefault();
    const title=field.value.trim();if(!title){field.focus();return}
    const raw=clock.value.trim();let remindAt=null;
    if(raw){remindAt=parseTaskClock(raw);
      if(remindAt===null){$('status').textContent='时间格式为 HH:MM';clock.focus();return}}
    taskItems.push({title,done:false,remindAt,reminded:false});saveTasks();refresh(true);
    field.value='';clock.value='';field.focus();
  };
  body.append(form,list);refresh();
}

let standardMotionDirection=0,standardSwapToken=0,standardSwapTimer=0,standardEntranceTimer=0;
const standardRoots=['start.home','network.overview','preview.todo','start.settings'];
const standardParents={'apps.all':'start.home','search.results':'start.home','pins.folder':'start.home','recent.all':'start.home','system.account':'start.home','system.power':'start.home','system.tools':'start.home','hud.tools':'start.home','system.capabilities':'start.settings'};
function standardRoot(id){return id?.startsWith('network.')?'network.overview':standardParents[id]||id}
function standardDirection(previous,next){
  if(!previous)return 1;
  const from=standardRoot(previous),to=standardRoot(next);
  if(from!==to)return Math.sign(standardRoots.indexOf(to)-standardRoots.indexOf(from))||1;
  if(previous===from&&next!==from)return 1;
  if(next===from&&previous!==from)return -1;
  return 1;
}
function standardQueueEntrance(previous,next){
  ++standardSwapToken;clearTimeout(standardSwapTimer);
  if(next&&!next.startsWith('network.')&&next!==previous)standardMotionDirection=standardDirection(previous,next);
  else if(next?.startsWith('network.'))standardMotionDirection=0;
}
function routeNavigate(target){
  if(target===scene?.id)return;
  if(scene?.id.startsWith('network.')&&target.startsWith('network.')&&$('variant').value==='normal')clashNavigate(target);
  else standardNavigate(target);
}
function standardNavigate(target){
  if(target===scene?.id)return;
  const direction=standardDirection(scene?.id,target),token=++standardSwapToken;
  clearTimeout(standardSwapTimer);++clashSwapToken;clearTimeout(clashSwapTimer);
  if(!clashMotionAllowed()){navigate(target);return}
  for(const element of [$('body'),$('title'),$('crumb'),document.querySelector('#panel .rule')]){
    element?.getAnimations().forEach(animation=>animation.cancel());
    element?.animate([{opacity:1,transform:'translateX(0)'},{opacity:0,transform:`translateX(${-26.4*direction}px)`}],{duration:130,easing:'cubic-bezier(.25,.1,.25,1)',fill:'forwards'});
  }
  standardSwapTimer=setTimeout(()=>{if(token===standardSwapToken)navigate(target)},130);
}
function playStandardEntrance(){
  const direction=standardMotionDirection;standardMotionDirection=0;clearTimeout(standardEntranceTimer);clearTimeout(clashEntranceTimer);
  const panel=$('panel');panel.classList.remove('standard-entering');panel.classList.remove('clash-entering');
  if(!direction||!clashMotionAllowed())return;
  for(const element of [$('body'),$('title'),$('crumb'),document.querySelector('#panel .rule')])element?.getAnimations().forEach(animation=>animation.cancel());
  panel.style.setProperty('--standard-enter-x',44*direction+'px');
  const items=panel.querySelectorAll('#body .list>*,#body .settings-content>*,#body .todo-list>*');
  items.forEach((child,index)=>child.style.setProperty('--stagger',Math.min(index,14)));
  void panel.offsetWidth;panel.classList.add('standard-entering');
  standardEntranceTimer=setTimeout(()=>panel.classList.remove('standard-entering'),1100);
}

let clashMotionDirection=0,clashSwapToken=0,clashSwapTimer=0,clashEntranceTimer=0;
function clashMotionAllowed(){return !document.body.classList.contains('reduced')&&!matchMedia('(prefers-reduced-motion: reduce)').matches}
function clashDirection(previous,next){
  if(!previous?.startsWith('network.'))return 1;
  const order=clashTabs.map(tab=>tab[0]);
  return Math.sign(order.indexOf(next)-order.indexOf(previous))||1;
}
function clashQueueEntrance(previous,next){
  ++clashSwapToken;clearTimeout(clashSwapTimer);
  if(next?.startsWith('network.')&&next!==previous)clashMotionDirection=clashDirection(previous,next);
  else if(!next?.startsWith('network.'))clashMotionDirection=0;
}
function clashNavigate(target){
  if(target===scene.id)return;
  const direction=clashDirection(scene.id,target),token=++clashSwapToken;
  clearTimeout(clashSwapTimer);++standardSwapToken;clearTimeout(standardSwapTimer);
  for(const button of document.querySelectorAll('.clash-tab'))button.setAttribute('aria-pressed',String(button.dataset.target===target));
  if(!clashMotionAllowed()){navigate(target);return}
  for(const element of [$('body'),$('title'),$('crumb'),document.querySelector('#panel .rule')]){
    element?.getAnimations().forEach(animation=>animation.cancel());
    element?.animate([{opacity:1,transform:'translateX(0)'},{opacity:0,transform:`translateX(${-26.4*direction}px)`}],{duration:130,easing:'cubic-bezier(.25,.1,.25,1)',fill:'forwards'});
  }
  clashSwapTimer=setTimeout(()=>{if(token===clashSwapToken)navigate(target)},130);
}
function playClashEntrance(){
  const direction=clashMotionDirection;clashMotionDirection=0;clearTimeout(clashEntranceTimer);clearTimeout(standardEntranceTimer);
  const panel=$('panel');panel.classList.remove('clash-entering');panel.classList.remove('standard-entering');
  if(!direction||!clashMotionAllowed())return;
  for(const element of [$('body'),$('title'),$('crumb'),document.querySelector('#panel .rule')])element?.getAnimations().forEach(animation=>animation.cancel());
  panel.style.setProperty('--clash-enter-x',44*direction+'px');
  const content=panel.querySelector('.clash-content');const items=[...content.children];
  items.forEach((child,index)=>child.style.setProperty('--stagger',Math.min(index,14)));
  void panel.offsetWidth;panel.classList.add('clash-entering');
  clashEntranceTimer=setTimeout(()=>panel.classList.remove('clash-entering'),1100);
}
const clashTabs=[
  ['network.overview','常规','GENERAL'],['network.proxies','代理','PROXIES'],
  ['network.profiles','配置','PROFILES'],['network.logs','日志','LOGS'],
  ['network.connections','连接','CONNECTIONS'],['network.settings','设置','SETTINGS']
];
const clashMeta={
  'network.overview':['常规','GENERAL',13],'network.proxies':['代理','PROXIES',3],
  'network.profiles':['配置','PROFILES',2],'network.logs':['日志','LOGS',3],
  'network.connections':['连接','CONNECTIONS',3],'network.settings':['设置','SETTINGS',6]
};
function refreshClashView(force=false){
  const target=scene.id,previous=clashRuntime.state;
  return clashRuntime.refresh(force).then(result=>{
    if(result!==previous&&scene.id===target&&scene.id.startsWith('network.')&&$('variant').value==='normal')render();
    return result;
  });
}
function clashBody(body){
  const meta=clashMeta[scene.id];plateHeader(...meta);body.replaceChildren();refreshClashView();
  const layout=make('div','');layout.className='clash-layout';
  const nav=make('nav','');nav.className='reader-tabs clash-tabs';nav.setAttribute('aria-label','Clash 功能');readerTabKeys(nav);
  for(const [target,label,english] of clashTabs){
    const button=make('button','');button.append(make('b',label),make('small',english));
    button.className='clash-tab';button.dataset.target=target;button.setAttribute('aria-pressed',String(target===scene.id));button.onclick=()=>clashNavigate(target);nav.append(button);
  }
  const content=make('section','');content.className='clash-content';content.setAttribute('aria-label',meta[0]);
  layout.append(nav,content);body.append(layout);
  ({'network.overview':clashGeneral,'network.proxies':clashProxies,'network.profiles':clashProfiles,
    'network.logs':clashLogs,'network.connections':clashConnections,'network.settings':clashSettings}[scene.id])(content);
  playClashEntrance();
}
function clashRow(label,control,detail=''){
  const plate=make('div','');plate.className='setting-line clash-row';
  const copy=make('span','');copy.className='clash-copy';copy.append(make('b',label));
  if(detail)copy.append(make('em',detail));plate.append(copy);if(control)plate.append(control);return plate;
}
function clashValue(text){const value=make('span',text);value.className='clash-value';return value}
function clashBadge(text,tone=''){const badge=make('span',text);badge.className='clash-badge '+tone;return badge}
function clashSheen(){const sheen=make('i','');sheen.className='hud-sheen clash-sheen';sheen.setAttribute('aria-hidden','true');return sheen}
function clashButton(label,action,target){
  const button=make('button',label);button.className='clash-action';
  button.onclick=()=>target?clashNavigate(target):activate(action,label);return button;
}
function clashToggle(label,action,initial){
  const button=make('button','');button.className='hud-toggle';button.setAttribute('aria-label',label);
  const read=()=>snapshots.has(action)?snapshots.get(action)==='开启':initial;
  const paint=()=>{const on=read();button.setAttribute('aria-pressed',String(on));button.replaceChildren(make('span',''),make('b',on?'ON':'OFF'))};
  button.onclick=()=>{const on=!read();snapshots.set(action,on?'开启':'关闭');paint();report(action,label+(on?' 开启':' 关闭'))};paint();return button;
}
function clashSelect(label,values,action){
  const select=make('select','');select.setAttribute('aria-label',label);for(const value of values)select.add(new Option(value,value));
  select.value=snapshots.get(action)||values[0];
  select.onchange=()=>{snapshots.set(action,select.value);report(action,label+' '+select.value)};return select;
}
function clashStatus(){
  const live=clashRuntime.state,status=make('div','');status.className='clash-status';
  const brand=make('div','');brand.className='clash-brand';const icon=new Image();icon.src='../assets/nav/clash.svg';icon.alt='';
  const name=make('span','');name.append(make('b','CLASH CORE'),make('em',live.ready?live.version:'控制器未连接'));brand.append(icon,name);
  const traffic=make('div','');traffic.className='clash-traffic';
  for(const label of ['↑ UPLOAD','↓ DOWNLOAD']){const metric=make('span','');metric.append(make('small',label),make('b','-- KB/s'));traffic.append(metric)}
  const state=make('span','');state.className='clash-core-state';state.append(clashBadge(live.ready?'CORE RUNNING':'CORE OFFLINE',live.ready?'ok':'warn'),make('em',live.managed?'MANAGED CORE':'LOCAL CONTROLLER'));status.append(brand,traffic,state);return status;
}
function clashGeneral(content){
  content.append(clashStatus());
  const port=make('input','');port.type='number';port.value=snapshots.get('proxy.port')||'7890';port.min='1';port.max='65535';port.className='clash-input';port.setAttribute('aria-label','端口');port.onchange=()=>{if(!port.checkValidity()){port.value=snapshots.get('proxy.port')||'7890';return}snapshots.set('proxy.port',port.value);report('proxy.updateOverrides','监听端口 '+port.value)};
  content.append(clashRow('端口',port,'HTTP / SOCKS 监听端口'));
  content.append(clashRow('允许局域网连接入 Clash',clashToggle('允许局域网连接入 Clash','proxy.setAllowLan',true),'ALLOW LAN'));
  content.append(clashRow('当前日志级别',clashSelect('当前日志级别',['信息','调试','警告','错误'],'proxy.setLogLevel')));
  content.append(clashRow('IPv6',clashToggle('IPv6','proxy.setIPv6',true)));
  content.append(clashRow('Clash 核心（API 端口）',clashBadge(clashRuntime.state.ready?clashRuntime.state.version:'OFFLINE',clashRuntime.state.ready?'ok':'warn'),'API 9090 · '+(clashRuntime.state.ready?'控制器已连接':'控制器未连接')));
  content.append(clashRow('配置文件主目录',clashButton('打开目录','proxy.openProfileDirectory')));
  content.append(clashRow('UWP 应用代理限制解除工具',clashButton('启动助手','proxy.openUwpHelper')));
  content.append(clashRow('TAP 网络适配器',clashButton('管理','proxy.manageTap')));
  content.append(clashRow('服务模式',clashButton('管理','proxy.manageService')));
  content.append(clashRow('TUN 模式',clashToggle('TUN 模式','proxy.setTun',false),'增强模式 · 需要授权'));
  content.append(clashRow('Mixin',clashToggle('Mixin','proxy.setMixin',false)));
  content.append(clashRow('系统代理',clashToggle('系统代理','proxy.setSystemProxy',true)));
  content.append(clashRow('开机启动',clashToggle('开机启动','proxy.setLaunchAtLogin',false)));
}
const clashProxyPending=new Set();
async function runClashProxyAction(key,action,label,task){
  if(clashProxyPending.has(key))return;
  clashProxyPending.add(key);render();
  try{
    await task();clashRuntime.error='';report(action,label,true);
  }catch(error){
    clashRuntime.error=error.message||'核心操作失败';$('status').textContent='核心操作失败 · '+clashRuntime.error;
  }finally{
    clashProxyPending.delete(key);if(scene.id==='network.proxies')render();
  }
}
function clashProxies(content){
  const live=clashRuntime.state,modes=make('div','');modes.className='clash-segmented';
  const modeLabels={rule:'规则',global:'全局',direct:'直连'};
  for(const mode of ['rule','global','direct']){
    const button=make('button',modeLabels[mode]);button.setAttribute('aria-pressed',String(live.mode===mode));button.disabled=clashProxyPending.has('mode')||!live.ready;
    button.onclick=()=>runClashProxyAction('mode','proxy.setMode','运行模式 '+modeLabels[mode],()=>clashRuntime.setMode(mode));modes.append(button);
  }
  content.append(modes);
  if(clashRuntime.error){const error=make('div',clashRuntime.error);error.className='clash-runtime-error';content.append(error)}
  if(!live.ready){
    const empty=make('div','');empty.className='clash-core-empty';empty.append(make('strong','CLASH CONTROLLER OFFLINE'),make('span',clashRuntime.error||'正在读取核心状态'));
    const retry=clashButton('重新连接','proxy.connectController');retry.onclick=async()=>{retry.disabled=true;await refreshClashView(true);if(scene.id==='network.proxies')render()};empty.append(retry);content.append(empty);return;
  }
  if(!live.groups.length){const empty=make('div','核心未返回策略组');empty.className='state';content.append(empty);return}
  for(const group of live.groups){
    const section=make('section','');section.className='clash-proxy-group';
    const heading=make('div','');heading.className='clash-section-heading';heading.append(make('span',group.type.toUpperCase()+' / '+group.name));
    const testAll=clashButton(clashProxyPending.has('delay:'+group.name)?'测试中…':'全部测速','proxy.testDelay');testAll.disabled=clashProxyPending.has('delay:'+group.name);
    testAll.onclick=()=>runClashProxyAction('delay:'+group.name,'proxy.testDelay',group.name+' 延迟测试完成',()=>clashRuntime.delay(group.name));heading.append(testAll);section.append(heading);
    const list=make('div','');list.className='clash-proxy-nodes';
    for(const option of group.options){
      const row=make('article','');row.className='clash-node-row';
      const current=group.now===option.name,button=make('button','');button.className='setting-line clash-node';button.setAttribute('aria-pressed',String(current));
      button.disabled=!group.selectable||clashProxyPending.has('select:'+group.name);button.title=group.selectable?'选择 '+option.name:'该策略组由核心自动选择';
      const copy=make('span','');copy.className='clash-copy';copy.append(make('b',option.name),make('em',option.type+(group.selectable?'':' · 自动选择')));
      button.append(copy,clashBadge(current?'当前':option.type,current?'ok':''),clashSheen());
      button.onclick=()=>runClashProxyAction('select:'+group.name,'proxy.selectNode',group.name+' → '+option.name,()=>clashRuntime.select(group.name,option.name));
      const delay=clashProxyPending.has('delay:'+group.name)?'…':option.delay?option.delay+' ms':'测速';
      const test=clashButton(delay,'proxy.testDelay');test.classList.add('clash-node-test');test.disabled=clashProxyPending.has('delay:'+group.name);test.setAttribute('aria-label','测速 '+group.name+' '+option.name);
      if(option.alive===false&&!option.delay)test.classList.add('offline');
      test.onclick=()=>runClashProxyAction('delay:'+group.name,'proxy.testDelay',option.name+' 延迟测试完成',()=>clashRuntime.delay(group.name,option.name));
      row.append(button,test);list.append(row);
    }
    section.append(list);content.append(section);
  }
}
function clashProfiles(content){
  const importer=make('form','');importer.className='clash-profile-import';
  const address=make('input','');address.type='text';address.inputMode='url';address.placeholder='Download from a URL';address.setAttribute('aria-label','订阅地址');address.value=snapshots.get('proxy.subscriptionUrl')||'';
  const download=make('button','下载');download.className='clash-action';download.disabled=!address.value.trim();
  address.oninput=()=>{download.disabled=!address.value.trim()};
  importer.onsubmit=event=>{event.preventDefault();const url=address.value.trim();if(!url)return;snapshots.set('proxy.subscriptionUrl',url);report('proxy.updateProfile','下载订阅配置')};
  const local=clashButton('导入 YAML','proxy.importProfile');local.type='button';
  const file=make('input','');file.type='file';file.accept='.yaml,.yml,text/yaml';file.hidden=true;file.setAttribute('aria-label','选择 Clash YAML 配置');local.onclick=()=>file.click();
  file.onchange=async()=>{
    const selected=file.files?.[0];if(!selected)return;local.disabled=true;
    try{await clashRuntime.importYaml(await selected.text());report('proxy.importProfile','导入 '+selected.name,true);if(scene.id==='network.profiles')render()}
    catch(error){clashRuntime.error=error.message;$('status').textContent='核心拒绝配置 · '+error.message}
    finally{local.disabled=false;file.value=''}
  };
  importer.append(address,download,local,file);content.append(importer);
  const list=make('section','');list.className='clash-profile-list';list.setAttribute('aria-label','配置列表');
  for(const item of scene.items.slice(0,2)){
    const card=make('article','');card.className='clash-profile-card';
    const current=(snapshots.get('proxy.applyProfile')||'桌面配置 A')===item.label;
    const select=make('button','');select.className='setting-line clash-profile';select.setAttribute('aria-pressed',String(current));
    const copy=make('span','');copy.className='clash-copy';copy.append(make('b',item.label),make('em',item.value));
    select.append(copy,clashBadge(current?'正在使用':'启用',current?'ok':''),clashSheen());select.onclick=()=>activate('proxy.applyProfile',item.label);
    const update=clashButton('更新','proxy.updateProfile');update.classList.add('clash-profile-update');update.setAttribute('aria-label','更新 '+item.label);update.onclick=()=>report('proxy.updateProfile','更新 '+item.label);
    card.append(select,update);list.append(card);
  }
  content.append(list);
}
function clashLogs(content){
  content.classList.add('event-content');
  const controls=make('div','');controls.className='log-controls';
  const filter=clashSelect('日志筛选',['全部','信息','调试','警告','错误'],'proxy.logFilter');
  const clear=clashButton('清空','proxy.clearLog');clear.disabled=!!snapshots.get('proxy.clearLog');controls.append(filter,clear);
  const list=make('section','');list.className='event-list';list.setAttribute('aria-label','日志列表');content.append(controls,list);
  function paint(){
    const levelName=level=>({INFO:'信息',DEBUG:'调试',WARN:'警告',ERROR:'错误'})[level]||level;
    const entries=scene.items.filter(item=>!item.action).map(item=>{const [level,...message]=item.value.split(' · ');return{clock:item.label,level:levelName(level),tone:level==='WARN'?'yellow':level==='INFO'?'cyan':'dark',text:message.join(' · ')}});
    const selected=snapshots.get('proxy.logFilter')||'全部';
    const shown=snapshots.get('proxy.clearLog')?[]:entries.filter(entry=>selected==='全部'||entry.level===selected);
    list.replaceChildren();if(!shown.length){const empty=make('div','暂无日志');empty.className='state';list.append(empty);return}
    for(const entry of shown){
      const line=make('div','');line.className='setting-line event-row log-row';const time=make('span','');time.className='event-time';time.append(make('b',entry.clock));
      const chip=make('span',entry.level);chip.className='event-chip '+entry.tone;const text=make('span',entry.text);text.className='event-message';line.append(time,chip,text);list.append(line);
    }
  }
  filter.onchange=()=>{snapshots.set('proxy.logFilter',filter.value);report('proxy.setLogLevel','日志筛选 '+filter.value);paint()};
  clear.onclick=()=>{snapshots.set('proxy.clearLog','已清空');report('proxy.clearLog','清空日志');render()};paint();
}
const closedConnections=new Set();
function clashConnections(content){
  const active=scene.items.filter(item=>!closedConnections.has(item.label));
  const summary=make('div','');summary.className='clash-section-heading';summary.append(make('span','ACTIVE / '+active.length+' CONNECTIONS'));
  const closeAll=clashButton('全部关闭','proxy.closeConnection');closeAll.disabled=!active.length;summary.append(closeAll);content.append(summary);
  function closeItems(items){
    const label=items.length===scene.items.length?'全部连接':items[0].label;
    dialog('确认关闭 '+label+'？',[['取消','cancel',close],['确认关闭','proxy.closeConnection',()=>{items.forEach(item=>closedConnections.add(item.label));report('proxy.closeConnection','关闭 '+label);render()}]]);
  }
  closeAll.onclick=()=>closeItems(active);
  if(!active.length){const empty=make('div','暂无活动连接');empty.className='state';content.append(empty);return}
  for(const item of active){
    const button=make('button','');button.className='setting-line clash-connection';
    const copy=make('span','');copy.className='clash-copy';copy.append(make('b',item.label),make('em',item.value));button.append(copy,clashBadge('关闭','warn'),clashSheen());
    button.onclick=()=>closeItems([item]);content.append(button);
  }
}
function clashSettings(content){
  content.append(clashRow('语言',clashSelect('语言',['简体中文','English'],'proxy.setLanguage')));
  const theme=clashSelect('主题',['跟随系统','浅色','深色'],'proxy.setTheme');
  theme.onchange=()=>{snapshots.set('proxy.setTheme',theme.value);document.body.classList.toggle('light',theme.value==='浅色'||(theme.value==='跟随系统'&&matchMedia('(prefers-color-scheme: light)').matches));report('proxy.setTheme','主题 '+theme.value)};
  content.append(clashRow('主题',theme));
  content.append(clashRow('关闭时最小化到托盘',clashToggle('关闭时最小化到托盘','proxy.setMinimizeToTray',true)));
  content.append(clashRow('静默启动',clashToggle('静默启动','proxy.setSilentStart',false)));
  content.append(clashRow('自动检查更新',clashToggle('自动检查更新','proxy.setAutoUpdate',true)));
  const check=clashButton('检查','proxy.checkUpdate');check.onclick=()=>report('proxy.checkUpdate','检查更新');
  content.append(clashRow('检查更新',check,'CLASH FOR WINDOWS 0.20.16.4'));
}
