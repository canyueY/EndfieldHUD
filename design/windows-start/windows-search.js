const {spawn}=require('node:child_process');
function powershell(script,input){return new Promise((resolve,reject)=>{
 const child=spawn('powershell.exe',['-NoProfile','-NonInteractive','-Command',"[Console]::OutputEncoding=[System.Text.UTF8Encoding]::new($false); [Console]::InputEncoding=[System.Text.UTF8Encoding]::new($false); "+script],{windowsHide:true,stdio:['pipe','pipe','ignore']});child.stdout.setEncoding('utf8');child.stdin.on('error',()=>{});let text='';const timer=setTimeout(()=>{child.kill();reject(Error('Windows search timeout'));},8000);
 child.on('error',e=>{clearTimeout(timer);reject(e);});child.stdout.on('data',d=>{text+=d;if(text.length>2*1024*1024)child.kill();});child.on('exit',code=>{clearTimeout(timer);try{if(code!==0)throw Error();resolve(JSON.parse(text.trim()||'[]'));}catch{reject(Error('Windows search unavailable'));}});child.stdin.end(input||'');
});}
let appsCache,appsAt=0;
async function apps(){if(!appsCache||Date.now()-appsAt>300000){appsCache=powershell('@(Get-StartApps | Select-Object Name,AppID) | ConvertTo-Json -Compress');appsAt=Date.now();}try{return await appsCache;}catch{appsCache=null;return[];}}
const settings=[['显示 分辨率 亮度 display brightness','显示设置','display'],['声音 音量 sound volume','声音设置','sound'],['蓝牙 bluetooth','蓝牙设备','bluetooth'],['网络 wifi 网络连接 internet','网络设置','network'],['更新 update','Windows 更新','windowsupdate'],['应用 卸载 apps uninstall','已安装的应用','appsfeatures'],['壁纸 主题 personalization wallpaper','个性化','personalization'],['隐私 privacy','隐私设置','privacy'],['日期 时间 date time','日期和时间','dateandtime'],['打印机 printer','打印机和扫描仪','printers'],['鼠标 mouse','鼠标设置','mousetouchpad'],['通知 notification','通知','notifications']];
async function search(query){
 const q=String(query||'').trim().slice(0,160);if(!q)return{results:[],filesAvailable:true};
 const lower=q.toLocaleLowerCase();const allApps=await apps();const list=Array.isArray(allApps)?allApps:[allApps];
 const matched=list.filter(a=>String(a.Name).toLocaleLowerCase().includes(lower)).sort((a,b)=>Number(String(b.Name).toLocaleLowerCase().startsWith(lower))-Number(String(a.Name).toLocaleLowerCase().startsWith(lower))).slice(0,18);
 const results=matched.map((a,i)=>({id:'os.app.'+i,title:a.Name,value:'应用',target:'app:'+a.AppID}));
 for(const [terms,title,uri]of settings)if((terms+' '+title).toLocaleLowerCase().includes(lower))results.push({id:'os.setting.'+uri,title,value:'Windows 设置',target:'ms-settings:'+uri});
 let filesAvailable=true;
 try{
  const script=`$ErrorActionPreference='Stop'; $q=[Console]::In.ReadToEnd() | ConvertFrom-Json; $safe=$q.Replace("'","''"); $connection=New-Object -ComObject ADODB.Connection; try {$connection.Open('Provider=Search.CollatorDSO;Extended Properties="Application=Windows"');$connection.CommandTimeout=4;$rows=$connection.Execute("SELECT TOP 20 System.ItemNameDisplay,System.ItemPathDisplay FROM SYSTEMINDEX WHERE SCOPE='file:' AND System.FileName LIKE '%"+$safe+"%' ORDER BY System.DateModified DESC");$output=@();while(!$rows.EOF){$p=[string]$rows.Fields.Item(1).Value;if($p -match '^[A-Za-z]:\\\\|^\\\\\\\\'){$output+=@{name=[string]$rows.Fields.Item(0).Value;path=$p}};$rows.MoveNext()};ConvertTo-Json -InputObject @($output) -Compress}finally{if($connection.State -eq 1){$connection.Close()}}`;
  const data=await powershell(script,JSON.stringify(q));for(const file of(Array.isArray(data)?data:[data]))if(file.path)results.push({id:'os.file.'+results.length,title:file.name||file.path,value:'文件 · '+file.path,target:file.path});
 }catch{filesAvailable=false;}
 results.push({id:'os.files',title:'在 Windows 中搜索文件：'+q,value:filesAvailable?'更多索引结果':'Windows 索引暂不可用，打开系统文件搜索',target:'search-ms:query='+encodeURIComponent(q)});
 results.push({id:'os.web',title:'搜索网页：'+q,value:'使用默认浏览器打开 Bing',target:'https://www.bing.com/search?q='+encodeURIComponent(q)});
 return{results,filesAvailable};
}
module.exports={search};
