const assert = require('node:assert/strict');
const http = require('node:http');
const path = require('node:path');
const fs = require('node:fs');
const os = require('node:os');
const { spawn } = require('node:child_process');
const { once } = require('node:events');
const net=require('node:net');
const crypto=require('node:crypto');
const { scalar, fromConfig } = require('./clash-controller');

(async () => {
  assert.equal(scalar("secret: 'a''b'\n", 'secret'), "a'b");
  assert.equal(scalar('secret: "quoted"\n', 'secret'), 'quoted');
  const temp=fs.mkdtempSync(path.join(os.tmpdir(),'ehud-clash-test-'));
  const file=path.join(temp,'config.yaml');
  fs.writeFileSync(file,"external-controller: '0.0.0.0:9090'\nsecret: dummy\n");
  assert.equal(fromConfig(file), null);
  fs.writeFileSync(file,"external-controller: '127.0.0.1:9090'\nsecret: ''\n");
  assert.equal(fromConfig(file).address,'http://127.0.0.1:9090');
  fs.rmSync(temp,{recursive:true});
  let mode='rule', selected='Node One', removed=false;
  const secret='isolated-test-secret';
  const mock=http.createServer(async(req,res)=>{
    const url=new URL(req.url,'http://localhost');
    if(url.pathname==='/logs') {
      assert.equal(url.searchParams.get('token'),secret);
      res.writeHead(426);res.end();return;
    }
    assert.equal(req.headers.authorization,`Bearer ${secret}`);
    let body='';for await(const chunk of req)body+=chunk;
    const values={
      '/version':{version:'test-core'},
      '/configs':{mode,'mixed-port':7899,'allow-lan':false,ipv6:true,'log-level':'info'},
      '/proxies':{proxies:{PROXY:{type:'Selector',now:selected,all:['Node One','DIRECT']},'Node One':{type:'Shadowsocks'},DIRECT:{type:'Direct'}}},
      '/connections':{connections:removed?[]:[{id:'test-123',metadata:{host:'example.test',destinationPort:'443',network:'tcp'},chains:['PROXY'],download:1024}]},
      '/proxies/PROXY':{now:selected},
      '/proxies/Node%20One/delay':{delay:38}
    };
    if(req.method==='PATCH'&&url.pathname==='/configs')mode=JSON.parse(body).mode;
    if(req.method==='PUT'&&url.pathname==='/proxies/PROXY')selected=JSON.parse(body).name;
    if(req.method==='DELETE'&&url.pathname.startsWith('/connections'))removed=true;
    res.setHeader('Content-Type','application/json');res.end(JSON.stringify(values[url.pathname]||{}));
  });
  mock.listen(0,'127.0.0.1');await once(mock,'listening');
  const reserve=http.createServer();reserve.listen(0,'127.0.0.1');await once(reserve,'listening');
  const port=reserve.address().port;await new Promise(resolve=>reserve.close(resolve));
  const origin=`http://127.0.0.1:${port}`;
  const clientTemp=fs.mkdtempSync(path.join(os.tmpdir(),'ehud-client-route-'));
  const adapter={pipe:'endfield-cfw-'+crypto.randomBytes(16).toString('hex'),token:crypto.randomBytes(32).toString('hex')};
  const adapterConfig=path.join(clientTemp,'config.json');fs.writeFileSync(adapterConfig,JSON.stringify(adapter));
  fs.mkdirSync(path.join(clientTemp,'profiles'));fs.writeFileSync(path.join(clientTemp,'profiles','one.yml'),'proxies: []\nproxy-groups: []\n');
  let selectedCalls=0;
  const clientState={connected:true,systemProxy:true,tun:false,profiles:[{id:'one.yml',name:'Actual profile',detail:'Current',remote:true,selected:true}]};
  const pipe=net.createServer(socket=>{socket.setEncoding('utf8');let buffer='';socket.on('data',bytes=>{
    buffer+=bytes;if(!buffer.includes('\n'))return;const message=JSON.parse(buffer.slice(0,buffer.indexOf('\n')));assert.equal(message.token,adapter.token);
    if(message.op==='tun')clientState.tun=message.args.enabled;
    if(message.op==='systemProxy')clientState.systemProxy=message.args.enabled;
    if(message.op==='rename')clientState.profiles[0].name=message.args.name;
    if(message.op==='select'){assert.equal(message.args.id,'one.yml');selectedCalls++;}
    socket.end(JSON.stringify({ok:true,value:clientState})+'\n');
  });});pipe.listen('\\\\.\\pipe\\'+adapter.pipe);await once(pipe,'listening');
  const bridge=spawn(process.execPath,[path.join(__dirname,'clash-service.js')],{windowsHide:true,stdio:'ignore',env:{...process.env,ENDFIELDHUD_CFW_ADAPTER_CONFIG:adapterConfig,CLASH_CONFIG_PATH:path.join(clientTemp,'config.yaml'),CLASH_UI_PORT:String(port),CLASH_CONTROLLER:`http://127.0.0.1:${mock.address().port}`,CLASH_SECRET:secret,CLASH_CORE_PATH:path.join(os.tmpdir(),'missing-test-core.exe')}});
  try {
    let state;
    for(let i=0;i<50;i++){try{const response=await fetch(origin+'/api/clash/state');state=await response.json();if(state.ready)break;}catch{}await new Promise(r=>setTimeout(r,50));}
    assert.equal(state?.ready,true);assert.equal(state.groups[0].now,'Node One');assert.equal(state.connections[0].host,'example.test:443');assert.equal(state.settings.port,7899);
    assert.ok(!JSON.stringify(state).includes(secret));
    const call=async(route,method='GET',body)=>fetch(origin+'/api/clash/'+route,{method,headers:{'Content-Type':'application/json'},body:body?JSON.stringify(body):undefined});
    assert.equal(state.client.connected,true);assert.equal(state.client.profiles[0].name,'Actual profile');
    const clientToggle=await(await call('client','POST',{action:'systemProxy',value:'off'})).json();assert.equal(clientToggle.client.systemProxy,false);
    assert.equal((await(await call('client','POST',{action:'tun',value:'on'})).json()).client.tun,true);
    assert.equal((await(await call('client','POST',{action:'rename',id:'one.yml',value:'真实订阅'})).json()).client.profiles[0].name,'真实订阅');
    assert.equal((await call('client','POST',{action:'eval',value:'process.exit()'})).status,400);
    assert.equal((await call('client','POST',{action:'add',value:'file:///secret'})).status,400);
    assert.equal((await call('client','POST',{action:'refreshLocal',id:'one.yml'})).status,503);assert.equal(selectedCalls,0);
    clientState.profiles[0].remote=false;
    const localBytes=fs.readFileSync(path.join(clientTemp,'profiles','one.yml'));
    const refreshed=await(await call('client','POST',{action:'refreshLocal',id:'one.yml'})).json();
    assert.equal(refreshed.client.localRefresh.id,'one.yml');assert.equal(refreshed.client.localRefresh.hash,crypto.createHash('sha256').update(localBytes).digest('hex'));assert.equal(selectedCalls,1);
    assert.deepEqual(fs.readFileSync(path.join(clientTemp,'profiles','one.yml')),localBytes);assert.equal(refreshed.client.profiles[0].selected,true);
    fs.renameSync(path.join(clientTemp,'profiles','one.yml'),path.join(clientTemp,'profiles','one.saved.yml'));
    assert.equal((await call('client','POST',{action:'refreshLocal',id:'one.yml'})).status,503);assert.equal(selectedCalls,1);
    assert.equal((await fetch(origin+'/runtime/cfw-adapter.json')).status,404);
    assert.ok(!JSON.stringify(clientToggle).includes(adapter.token));
    assert.equal((await call('mode','PUT',{mode:'invalid'})).status,400);
    assert.equal((await (await call('mode','PUT',{mode:'global'})).json()).mode,'global');
    assert.equal((await (await call('proxies/select','PUT',{group:'PROXY',name:'DIRECT'})).json()).now,'DIRECT');
    assert.equal((await (await call('proxies/delay?group=PROXY&name=Node%20One&timeout=1000')).json()).delays['Node One'],38);
    assert.equal((await call('connections/test-123','DELETE')).status,200);assert.equal(removed,true);
    assert.equal((await call('config','POST',{yaml:'never-import-this'})).status,409);
    assert.equal((await fetch(origin+'/runtime/controller.json')).status,404);
    assert.equal((await fetch(origin+'/api/clash/mode',{method:'PUT',headers:{Origin:'https://foreign.invalid','Content-Type':'application/json'},body:'{"mode":"direct"}'})).status,403);
    if(process.argv[2]) {
      // execFileSync would block our mock HTTP server's event loop.
      const native=spawn(process.argv[2],[origin,'query'],{windowsHide:true,stdio:['ignore','pipe','pipe']});
      let output='';native.stdout.on('data',data=>output+=data);native.stderr.on('data',data=>output+=data);
      const [code]=await once(native,'exit');assert.equal(code,0,output);process.stdout.write(output);
    }
    console.log('PASS isolated bridge routes, core readback, external-profile protection, credential isolation and origin/static boundaries');
  } finally {bridge.kill();mock.closeAllConnections();await new Promise(resolve=>mock.close(resolve));await new Promise(resolve=>pipe.close(resolve));fs.rmSync(clientTemp,{recursive:true});}
})().catch(error=>{console.error(error);process.exitCode=1;});
