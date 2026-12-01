// Loaded by the local CFW main process. Only a fixed set of client actions is
// exposed over an authenticated Windows named pipe; no debugger or HTTP port.
const net = require('node:net');
const fs = require('node:fs');
const crypto = require('node:crypto');
const allowed = new Set(['state','systemProxy','tun','add','update','select','rename','remove']);

async function rendererAction(op, args) {
  const walk = root => { const all=[], queue=[root]; while(queue.length){const v=queue.shift();if(!v||all.includes(v))continue;all.push(v);queue.push(...(v.$children||[]));}return all; };
  const vue=document.querySelector('#app')?.__vue__;
  if(!vue)throw Error('CLIENT_NOT_READY');
  const main=walk(vue).find(v=>v.$store&&typeof v.loadConfData==='function'&&typeof v.refreshProfile==='function');
  if(!main)throw Error('CLIENT_VERSION_UNSUPPORTED');
  const store=main.$store, app=store.state.app;
  const snapshot=()=>({connected:true,systemProxy:!!app.isSystemProxyOn,tun:!!app.isTunEnable,profiles:(app.profiles?.files||[]).map((p,i)=>({id:p.time,name:p.name||p.time,remote:!!p.url,selected:i===app.profiles.index,detail:i===app.profiles.index?'当前配置':p.url?'订阅配置':'本地配置'}))});
  const refresh=async()=>{const r=await main.refreshProfile();if(r?.success===false)throw Error('CORE_REJECTED_CLIENT_CONFIG');};
  if(op==='state')return snapshot();
  if(op==='systemProxy') {
    if(typeof args.enabled!=='boolean')throw Error('INVALID_BOOLEAN');
    const previous=!!app.isSystemProxyOn;
    if(previous===args.enabled)return snapshot();
    const accepted=await main.$setSystemProxy(args.enabled,app.confData);
    if(!accepted)throw Error('SYSTEM_PROXY_REJECTED');
    store.commit('SET_IS_SYSTEM_PROXY_ON',{isOn:args.enabled});
    await main.$nextTick();return snapshot();
  }
  if(op==='tun') {
    if(typeof args.enabled!=='boolean')throw Error('INVALID_BOOLEAN');
    const previous=!!app.isTunEnable;
    if(previous===args.enabled)return snapshot();
    const readTun=async()=>{
      const result=await main.clashAxiosClient.get('/configs');
      if(typeof result.data?.tun?.enable==='boolean')return result.data.tun.enable;
      // Premium 2023 omits tun from GET /configs. Confirm the actual Windows
      // device instead of treating an absent API field as "disabled".
      const expected=String(app.currentProfilePayload?.tun?.device||'Clash');
      const script="[Console]::OutputEncoding=[System.Text.UTF8Encoding]::new($false); @(Get-NetAdapter -IncludeHidden -ErrorAction Stop | Select-Object Name,InterfaceDescription,Status) | ConvertTo-Json -Compress";
      const output=await new Promise((resolve,reject)=>require('child_process').execFile('powershell.exe',['-NoProfile','-NonInteractive','-Command',script],{windowsHide:true,timeout:5000,maxBuffer:256*1024},(error,stdout)=>error?reject(Error('TUN_STATE_UNAVAILABLE')):resolve(stdout)));
      let devices;try{const parsed=JSON.parse(String(output).trim()||'[]');devices=Array.isArray(parsed)?parsed:[parsed];}catch{throw Error('TUN_STATE_UNAVAILABLE');}
      return devices.some(device=>device.Name===expected&&device.Status==='Up'&&/tun|clash/i.test(String(device.InterfaceDescription)));
    };
    const applyTun=async enabled=>{
      // CFW's isTunEnable watcher already refreshes the core. Await that
      // request instead of racing it with a second configuration reload.
      const original=main.refreshProfile,inflight=[];
      const tracked=function(...parameters){const result=original.apply(this,parameters);inflight.push(Promise.resolve(result));return result;};
      main.refreshProfile=tracked;
      try{
        store.commit('CHANGE_IS_TUN_ENABLE',{isTun:enabled});await main.$nextTick();
        if(!inflight.length)tracked.call(main);
        for(const pending of inflight){const result=await pending;if(result?.success===false)throw Error('CORE_REJECTED_CLIENT_CONFIG');}
      }finally{if(main.refreshProfile===tracked)main.refreshProfile=original;}
    };
    try {
      await applyTun(args.enabled);
      const deadline=Date.now()+8000;
      do{
        if(await readTun()===args.enabled)return snapshot();
        await new Promise(r=>setTimeout(r,250));
      }while(Date.now()<deadline);
      throw Error('TUN_NOT_ACTIVE');
    }catch(error){
      try{
        await applyTun(previous);
        if(await readTun()!==previous)throw Error();
      }catch{throw Error('TUN_ROLLBACK_FAILED');}
      throw error;
    }
  }
  let index=(app.profiles?.files||[]).findIndex(p=>p.time===args.id);
  if(op!=='add'&&index<0)throw Error('PROFILE_NOT_FOUND');
  if(op==='select') {
    const previous=app.profiles.index;
    try{store.commit('CHANGE_PROFILES_INDEX',{index});await refresh();}
    catch(error){store.commit('CHANGE_PROFILES_INDEX',{index:previous});try{await refresh();}catch{throw Error('PROFILE_ROLLBACK_FAILED');}throw error;}
    return snapshot();
  }
  if(op==='rename') {
    const name=String(args.name||'').trim();if(!name||name.length>100)throw Error('INVALID_PROFILE_NAME');
    store.commit('CHANGE_PROFILE',{index,profile:{...app.profiles.files[index],name}});return snapshot();
  }
  if(op==='remove') {
    if(index===app.profiles.index)throw Error('CANNOT_REMOVE_ACTIVE_PROFILE');
    const selected=app.profiles.index;
    // Retain the downloaded YAML for recovery; CFW's list is the authority.
    store.commit('DELETE_PROFILE',{index});
    if(index<selected)store.commit('CHANGE_PROFILES_INDEX',{index:selected-1});
    return snapshot();
  }
  const routes=main.$router.options.routes.find(r=>r.path==='/home')?.children||[];
  const route=routes.find(r=>{const c=r.component?.options||r.component;return typeof c?.methods?.updateConfig==='function'&&typeof c?.methods?.switchProfile==='function';});
  if(!route)throw Error('PROFILE_CLIENT_UNSUPPORTED');
  const oldRoute=main.$route.fullPath;
  try{
    await main.$router.push('/home/'+route.path).catch(e=>{if(e.name!=='NavigationDuplicated')throw e;});
    await main.$nextTick();
    const manager=walk(vue).find(v=>typeof v.updateConfig==='function'&&typeof v.switchProfile==='function');
    if(!manager)throw Error('PROFILE_CLIENT_NOT_READY');
    const profile=app.profiles.files[index];
    let url=op==='add'?args.url:profile.url;
    if(typeof url!=='string'||url.length>8192)throw Error('INVALID_SUBSCRIPTION_URL');
    const parsed=new URL(url);if(!['https:','http:'].includes(parsed.protocol)||parsed.username||parsed.password)throw Error('INVALID_SUBSCRIPTION_URL');
    const ok=await manager.updateConfig({url,headers:op==='update'?profile.headers:undefined,selectAfterUpdated:false});
    if(!ok)throw Error('SUBSCRIPTION_DOWNLOAD_FAILED');
    await refresh();
    return snapshot();
  }finally{
    if(main.$route.fullPath!==oldRoute)await main.$router.push(oldRoute).catch(()=>{});
  }
}

function start(configFile, electron = require('electron')) {
  const config=JSON.parse(fs.readFileSync(configFile,'utf8'));
  if(!/^endfield-cfw-[a-f0-9]{32}$/.test(config.pipe)||!/^[a-f0-9]{64}$/.test(config.token))throw Error('INVALID_ADAPTER_CONFIG');
  const token=Buffer.from(config.token,'hex');
  let queue=Promise.resolve();
  const server=net.createServer(socket=>{
    socket.setEncoding('utf8');
    socket.setTimeout(60000,()=>socket.destroy());let buffer='';let received=false;
    socket.on('error',()=>{});
    socket.on('data',bytes=>{
      if(received)return;buffer+=bytes.toString('utf8');
      if(buffer.length>32768){socket.destroy();return;}
      const end=buffer.indexOf('\n');if(end<0)return;received=true;
      let message;
      try{message=JSON.parse(buffer.slice(0,end));const supplied=Buffer.from(String(message.token||''),'hex');if(supplied.length!==token.length||!crypto.timingSafeEqual(supplied,token)||!allowed.has(message.op))throw Error();}
      catch{socket.end(JSON.stringify({ok:false,error:'ADAPTER_REQUEST_DENIED'})+'\n');return;}
      queue=queue.catch(()=>{}).then(async()=>{
        const contents=electron.webContents.getAllWebContents().find(w=>!w.isDestroyed()&&/\/app\.asar\/dist\/electron\/index\.html/.test(w.getURL().replace(/\\/g,'/')));
        if(!contents)throw Error('CLIENT_NOT_READY');
        return contents.executeJavaScript('('+rendererAction.toString()+')('+JSON.stringify(message.op)+','+JSON.stringify(message.args||{})+')',false);
      });
      queue.then(value=>socket.end(JSON.stringify({ok:true,value})+'\n'),error=>{
        // Client download errors may contain subscription URLs. Return codes only.
        const match=String(error.message).match(/\b(?:CLIENT_[A-Z_]+|PROFILE_[A-Z_]+|CORE_REJECTED_CLIENT_CONFIG|SYSTEM_PROXY_REJECTED|TUN_[A-Z_]+|INVALID_[A-Z_]+|CANNOT_REMOVE_ACTIVE_PROFILE|SUBSCRIPTION_DOWNLOAD_FAILED)\b/);
        socket.end(JSON.stringify({ok:false,error:match?match[0]:'CLIENT_OPERATION_FAILED'})+'\n');
      });
    });
  });
  server.on('error',()=>{});
  // The client can run elevated while the HUD stays at normal integrity.
  // Pipe connectivity is not authorization: the per-user 256-bit token and
  // fixed operation allowlist are checked before any client code executes.
  server.listen({path:'\\\\.\\pipe\\'+config.pipe,readableAll:true,writableAll:true});
  electron.app.once('will-quit',()=>server.close());
  return server;
}
module.exports={start,rendererAction};
