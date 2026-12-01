const fs=require('node:fs');
const path=require('node:path');
const net=require('node:net');
const CONFIG=process.env.ENDFIELDHUD_CFW_ADAPTER_CONFIG||path.join(__dirname,'runtime','cfw-adapter.json');
function call(op,args={},timeout=45000){
  return new Promise((resolve,reject)=>{
    let config;try{config=JSON.parse(fs.readFileSync(CONFIG,'utf8'));}catch{return reject(Error('客户端联动适配器尚未加载'));}
    const socket=net.connect('\\\\.\\pipe\\'+config.pipe);socket.setEncoding('utf8');let buffer='',settled=false;
    const fail=()=>{if(!settled){settled=true;socket.destroy();reject(Error('无法连接 Clash 客户端适配器'));}};
    socket.setTimeout(timeout,fail);socket.once('error',fail);socket.once('end',()=>{if(!settled)fail();});
    socket.once('connect',()=>socket.write(JSON.stringify({token:config.token,op,args})+'\n'));
    socket.on('data',data=>{
      buffer+=data.toString('utf8');if(buffer.length>1024*1024)return fail();
      if(!buffer.includes('\n'))return;
      try{const reply=JSON.parse(buffer.slice(0,buffer.indexOf('\n')));settled=true;socket.destroy();
        if(reply.ok)resolve(reply.value);else reject(Error('Clash 客户端操作未完成（'+String(reply.error||'FAILED')+'）'));
      }catch{fail();}
    });
  });
}
module.exports={call};
