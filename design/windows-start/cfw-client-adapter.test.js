const assert=require('node:assert/strict');
const {rendererAction,start}=require('./cfw-client-adapter.cjs');
const net=require('node:net');
const crypto=require('node:crypto');
const fs=require('node:fs');
const os=require('node:os');
const path=require('node:path');

(async()=>{
  const state={isSystemProxyOn:true,isTunEnable:false,confData:{},profiles:{index:0,files:[{time:'one.yml',name:'One',url:'https://example.test/sub'},{time:'two.yml',name:'Two'}]}};
  let rejectCore=false, rejectTun=false, proxyCalls=0, rejectedProxy=false, coreTun=false, downloads=0;
  const store={state:{app:state},commit(name,args){
    if(name==='SET_IS_SYSTEM_PROXY_ON')state.isSystemProxyOn=args.isOn;
    if(name==='CHANGE_IS_TUN_ENABLE')state.isTunEnable=args.isTun;
    if(name==='CHANGE_PROFILES_INDEX')state.profiles.index=args.index;
    if(name==='CHANGE_PROFILE')state.profiles.files[args.index]=args.profile;
    if(name==='DELETE_PROFILE')state.profiles.files.splice(args.index,1);
  }};
  const main={$store:store,$children:[],loadConfData(){},async refreshProfile(){coreTun=state.isTunEnable;if((rejectCore&&state.profiles.index===1)||(rejectTun&&state.isTunEnable))return{success:false};return{success:true};},
    async $setSystemProxy(){proxyCalls++;return !rejectedProxy;},async $nextTick(){},
    clashAxiosClient:{async get(){return{data:{tun:{enable:coreTun}}};}},
    $route:{fullPath:'/home/general'}};
  main.$router={options:{routes:[{path:'/home',children:[{path:'profiles',component:{methods:{updateConfig(){},switchProfile(){}}}}]}]},async push(route){main.$route.fullPath=route;}};
  const manager={switchProfile(){},async updateConfig(args){downloads++;assert.equal(args.selectAfterUpdated,false);return true;}};
  main.$children.push(manager);global.document={querySelector(){return{__vue__:main};}};
  assert.equal((await rendererAction('state',{})).profiles.length,2);
  assert.equal((await rendererAction('systemProxy',{enabled:true})).systemProxy,true);assert.equal(proxyCalls,0);
  assert.equal((await rendererAction('systemProxy',{enabled:false})).systemProxy,false);assert.equal(proxyCalls,1);
  rejectedProxy=true;await assert.rejects(rendererAction('systemProxy',{enabled:true}),/SYSTEM_PROXY_REJECTED/);assert.equal(state.isSystemProxyOn,false);
  assert.equal((await rendererAction('tun',{enabled:true})).tun,true);
  assert.equal(coreTun,true);assert.equal((await rendererAction('tun',{enabled:false})).tun,false);
  rejectTun=true;await assert.rejects(rendererAction('tun',{enabled:true}),/CORE_REJECTED/);assert.equal(state.isTunEnable,false);assert.equal(coreTun,false);rejectTun=false;
  const childProcess=require('child_process'),originalExec=childProcess.execFile,originalGet=main.clashAxiosClient.get;
  let legacyReads=0;
  try{
    main.clashAxiosClient.get=async()=>({data:{}});
    childProcess.execFile=(file,args,options,callback)=>{legacyReads++;callback(null,JSON.stringify([{Name:'Clash',InterfaceDescription:'Wintun Userspace Tunnel',Status:coreTun?'Up':'Disconnected'}]));};
    assert.equal((await rendererAction('tun',{enabled:true})).tun,true);
    assert.equal((await rendererAction('tun',{enabled:false})).tun,false);assert.equal(legacyReads,2);
  }finally{childProcess.execFile=originalExec;main.clashAxiosClient.get=originalGet;}
  rejectCore=true;await assert.rejects(rendererAction('select',{id:'two.yml'}),/CORE_REJECTED/);assert.equal(state.profiles.index,0);rejectCore=false;
  await rendererAction('select',{id:'two.yml'});assert.equal(state.profiles.index,1);
  await rendererAction('rename',{id:'one.yml',name:'Renamed'});assert.equal(state.profiles.files[0].name,'Renamed');
  await rendererAction('update',{id:'one.yml'});await rendererAction('add',{url:'https://example.test/new'});assert.equal(downloads,2);assert.equal(main.$route.fullPath,'/home/general');
  await assert.rejects(rendererAction('remove',{id:'two.yml'}),/ACTIVE_PROFILE/);
  await rendererAction('remove',{id:'one.yml'});assert.equal(state.profiles.index,0);assert.equal(state.profiles.files.length,1);
  await assert.rejects(rendererAction('add',{url:'file:///etc/passwd'}),/INVALID_SUBSCRIPTION_URL/);

  const directory=fs.mkdtempSync(path.join(os.tmpdir(),'ehud-cfw-adapter-'));
  const config={pipe:'endfield-cfw-'+crypto.randomBytes(16).toString('hex'),token:crypto.randomBytes(32).toString('hex')};
  const file=path.join(directory,'config.json');fs.writeFileSync(file,JSON.stringify(config));
  let executions=0;
  const server=start(file,{app:{once(){}},webContents:{getAllWebContents(){return[{isDestroyed(){return false;},getURL(){return'file:///test/app.asar/dist/electron/index.html';},async executeJavaScript(source){executions++;return eval(source);}}];}}});
  await new Promise(resolve=>server.once('listening',resolve));
  const request=message=>new Promise((resolve,reject)=>{
    const socket=net.connect('\\\\.\\pipe\\'+config.pipe);socket.on('error',reject);let data='';socket.on('connect',()=>socket.write(JSON.stringify(message)+'\n'));socket.on('data',bytes=>data+=bytes);socket.on('end',()=>resolve(JSON.parse(data)));
  });
  try{
    assert.equal((await request({token:'00',op:'state'})).ok,false);
    assert.equal((await request({token:config.token,op:'eval',args:{source:'process.exit()'}})).ok,false);assert.equal(executions,0);
    assert.equal((await request({token:config.token,op:'state'})).value.connected,true);assert.equal(executions,1);
  }finally{await new Promise(resolve=>server.close(resolve));fs.rmSync(directory,{recursive:true});}
  console.log('PASS client adapter: proxy actions, TUN readback, profile rollback/CRUD, route restore and authenticated pipe allowlist');
})().catch(error=>{console.error(error);process.exitCode=1;});
