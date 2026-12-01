// Controller credentials are read only in this Node process. Never return them
// in API responses or write them into the native UI's model.
const fs = require('node:fs');
const path = require('node:path');
const { execFile } = require('node:child_process');
const { promisify } = require('node:util');
const run = promisify(execFile);

function scalar(source, key) {
  const match = source.match(new RegExp('^' + key + ':[ \\t]*([^\\r\\n]*)$', 'm'));
  if (!match) return '';
  const value = match[1];
  if (value.startsWith('"')) { try { return JSON.parse(value); } catch { return ''; } }
  if (value.startsWith("'")) return value.slice(1, value.lastIndexOf("'")).replace(/''/g, "'");
  return value.replace(/\s+#.*$/, '').trim();
}
function fromConfig(file) {
  const source = fs.readFileSync(file, 'utf8');
  const address = scalar(source, 'external-controller');
  if (!address) return null;
  const url = new URL('http://' + address);
  if (!['127.0.0.1', 'localhost', '[::1]'].includes(url.hostname)) return null;
  return { address: url.origin, secret: scalar(source, 'secret'), configPath: path.resolve(file) };
}
async function discover() {
  if (process.platform !== 'win32') return null;
  const script = "[Console]::OutputEncoding=[System.Text.UTF8Encoding]::new($false); @(Get-CimInstance Win32_Process | Where-Object { $_.Name -match '^(clash.*|mihomo.*)\\.exe$' } | Select-Object CommandLine,ExecutablePath) | ConvertTo-Json -Compress";
  const { stdout } = await run('powershell.exe', ['-NoProfile', '-NonInteractive', '-Command', script], { windowsHide: true, timeout: 5000, maxBuffer: 128 * 1024 });
  const data = JSON.parse(stdout.trim() || '[]');
  const processes = Array.isArray(data) ? data : [data];
  const files=[];
  for (const process of processes) {
    const command=typeof process==='string'?process:process.CommandLine;
    if (typeof command !== 'string') continue;
    const dir = command.match(/(?:^|\s)-d\s+(?:"([^"]+)"|(.+?)(?=\s+-[a-zA-Z]|$))/);
    const config = command.match(/(?:^|\s)-f\s+(?:"([^"]+)"|(.+?)(?=\s+-[a-zA-Z]|$))/);
    const file = config ? (config[1] || config[2]).trim() : dir ? path.join((dir[1] || dir[2]).trim(), 'config.yaml') : null;
    if(file)files.push(file);
  }
  // Elevated core command lines are hidden from the ordinary HUD. CFW's GPU
  // process remains queryable and identifies the portable installation root.
  for(const process of processes){
    const executable=process?.ExecutablePath;
    if(executable&&path.basename(executable).toLowerCase()==='clash for windows.exe')files.push(path.join(path.dirname(executable),'data','config.yaml'));
  }
  if(processes.length)files.push(path.join(require('node:os').homedir(),'.config','clash','config.yaml'));
  for(const file of new Set(files)){
    if(!fs.existsSync(file))continue;
    try{
      const controller=fromConfig(file);if(!controller)continue;
      const response=await fetch(new URL('/version',controller.address),{headers:{Authorization:'Bearer '+controller.secret},signal:AbortSignal.timeout(1000)});
      if(response.ok)return controller;
    }catch{ /* stale configuration or another core */ }
  }
  return null;
}
module.exports = { scalar, fromConfig, discover };
