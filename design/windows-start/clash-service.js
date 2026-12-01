const http = require('node:http');
const fs = require('node:fs');
const path = require('node:path');
const crypto = require('node:crypto');
const { spawn } = require('node:child_process');

const ROOT = __dirname;
const RUNTIME = path.join(ROOT, 'runtime');
const CONNECTION_PATH = path.join(RUNTIME, 'controller.json');
const connection = fs.existsSync(CONNECTION_PATH) ? JSON.parse(fs.readFileSync(CONNECTION_PATH, 'utf8')) : {};
const CORE_PATH = process.env.CLASH_CORE_PATH || path.join(RUNTIME, 'mihomo.exe');
const CONFIG_PATH = process.env.CLASH_CONFIG_PATH || path.join(RUNTIME, 'config.yaml');
let CONTROLLER = new URL(process.env.CLASH_CONTROLLER || connection.address || 'http://127.0.0.1:9090');
const PORT = Number(process.env.CLASH_UI_PORT || 4174);
let secret = process.env.CLASH_SECRET ?? connection.secret ?? (fs.existsSync(CORE_PATH) ? crypto.randomBytes(24).toString('hex') : '');
const { discover, scalar } = require('./clash-controller');
const client = require('./cfw-client');
let clientMutation = false;
let controllerConfigPath;
let localRefresh;
let discoveryTime = 0;
let discovering;
async function resolveController() {
  if (process.env.CLASH_CONTROLLER || child || Date.now() - discoveryTime < 5000) return;
  if (!discovering) discovering = discover().then(found => {
    if (found) { CONTROLLER = new URL(found.address); secret = found.secret; controllerConfigPath=found.configPath; }
  }).catch(() => {}).finally(() => { discoveryTime = Date.now(); discovering = null; });
  await discovering;
}
const logs = [];
let logSocket;
function connectLogs() {
  if (logSocket && logSocket.url.startsWith(CONTROLLER.origin.replace(/^http/, 'ws') + '/') && logSocket.readyState < 2) return;
  if (logSocket) logSocket.close();
  const url = new URL('/logs', CONTROLLER);
  url.protocol = url.protocol === 'https:' ? 'wss:' : 'ws:';
  url.searchParams.set('level', 'debug');
  if (secret) url.searchParams.set('token', secret);
  logSocket = new WebSocket(url);
  logSocket.addEventListener('error', () => {});
  logSocket.addEventListener('message', event => {
    try {
      const data = JSON.parse(event.data);
      logs.push({ clock: new Date().toLocaleTimeString('zh-CN', { hour12: false }), level: String(data.type || 'info').toUpperCase(), message: String(data.payload || '').slice(0, 2048) });
      if (logs.length > 200) logs.shift();
    } catch { /* invalid controller event */ }
  });
}
let child = null;
let starting = null;
let lastError = '';

if (!['127.0.0.1', 'localhost', '::1'].includes(CONTROLLER.hostname)) {
  throw new Error('CLASH_CONTROLLER 仅允许本机回环地址');
}

function json(response, status, value) {
  response.writeHead(status, { 'Content-Type': 'application/json; charset=utf-8', 'Cache-Control': 'no-store' });
  response.end(JSON.stringify(value));
}

async function readBody(request, limit = 16384) {
  request.setEncoding('utf8');
  let text = '';
  for await (const chunk of request) {
    text += chunk;
    if (text.length > limit) throw new Error('请求内容过大');
  }
  return text ? JSON.parse(text) : {};
}

async function controllerRequest(method, endpoint, body, timeout = 6000) {
  const response = await fetch(new URL(endpoint, CONTROLLER), {
    method,
    headers: {
      Authorization: `Bearer ${secret}`,
      ...(body === undefined ? {} : { 'Content-Type': 'application/json' })
    },
    body: body === undefined ? undefined : JSON.stringify(body),
    signal: AbortSignal.timeout(timeout)
  });
  if (response.status === 204) return null;
  const text = await response.text();
  let value = null;
  if (text) {
    try { value = JSON.parse(text); }
    catch { value = { message: text.slice(0, 300) }; }
  }
  if (!response.ok) throw new Error(value?.message || `控制器返回 ${response.status}`);
  return value;
}

async function waitForController() {
  let failure;
  for (let attempt = 0; attempt < 40; attempt++) {
    try {
      await controllerRequest('GET', '/version', undefined, 800);
      return;
    } catch (error) {
      failure = error;
      if (!child) break;
      await new Promise(resolve => setTimeout(resolve, 150));
    }
  }
  throw failure || new Error('核心未能启动');
}

async function startCore() {
  if (child) return waitForController();
  if (starting) return starting;
  if (!fs.existsSync(CORE_PATH)) throw new Error('未找到 Mihomo 核心，请安装核心或连接已有控制器');
  if (!fs.existsSync(CONFIG_PATH)) throw new Error('未找到 Clash 配置文件 runtime/config.yaml');
  starting = new Promise((resolve, reject) => {
    try {
      child = spawn(CORE_PATH, [
        '-d', RUNTIME,
        '-f', CONFIG_PATH,
        '-ext-ctl', CONTROLLER.host,
        '-secret', secret
      ], { shell: false, windowsHide: true, stdio: ['ignore', 'pipe', 'pipe'] });
      child.once('error', error => {
        lastError = error.message;
        child = null;
      });
      child.once('exit', code => {
        if (code) lastError = `核心退出，代码 ${code}`;
        child = null;
      });
      child.stdout.resume();
      child.stderr.resume();
      waitForController().then(resolve, reject);
    } catch (error) {
      child = null;
      reject(error);
    }
  }).catch(error => {
    lastError = error.message;
    if (child) {
      child.kill();
      child = null;
    }
    throw error;
  }).finally(() => { starting = null; });
  return starting;
}

function latestDelay(proxy) {
  const history = Array.isArray(proxy?.history) ? proxy.history : [];
  const delay = history.at(-1)?.delay;
  return Number.isFinite(delay) && delay > 0 ? delay : null;
}

async function coreState() {
  const [version, configs, proxyData, connectionData] = await Promise.all([
    controllerRequest('GET', '/version'),
    controllerRequest('GET', '/configs'),
    controllerRequest('GET', '/proxies'),
    controllerRequest('GET', '/connections')
  ]);
  const proxies = proxyData?.proxies || {};
  const groups = Object.entries(proxies).filter(([, proxy]) => Array.isArray(proxy.all)).map(([name, proxy]) => ({
    name,
    type: proxy.type,
    now: proxy.now || '',
    selectable: proxy.type === 'Selector',
    options: proxy.all.map(option => ({
      name: option,
      type: proxies[option]?.type || 'Unknown',
      alive: proxies[option]?.alive !== false,
      delay: latestDelay(proxies[option])
    }))
  }));
  connectLogs();
  const clientState = await client.call('state', {}, 1500).catch(() => ({ connected: false, profiles: [] }));
  if(localRefresh&&clientState.profiles?.some(p=>p.id===localRefresh.id&&p.selected&&!p.remote))clientState.localRefresh=localRefresh;
  return {
    ready: true,
    running: true,
    managed: Boolean(child),
    mode: configs.mode || 'rule',
    version: version?.version || '未知版本',
    premium: Boolean(version?.premium),
    meta: Boolean(version?.meta),
    groups,
    controller: CONTROLLER.origin,
    client: clientState,
    settings: { port: configs['mixed-port'] || configs.port || 0, allowLan: Boolean(configs['allow-lan']), ipv6: Boolean(configs.ipv6), logLevel: configs['log-level'] || 'info' },
    connections: (connectionData?.connections || []).slice(0, 500).map(item => ({
      id: item.id,
      host: `${item.metadata?.host || item.metadata?.destinationIP || '?'}:${item.metadata?.destinationPort || ''}`,
      detail: `${(item.chains || []).join(' → ')} · ${item.metadata?.network || ''} · ↓${Math.round((item.download || 0) / 1024)} KB ↑${Math.round((item.upload || 0) / 1024)} KB`
    })),
    logs: logs.slice(-200)
  };
}

function validName(value) {
  return typeof value === 'string' && value.length > 0 && value.length <= 256;
}

function validTestUrl(value) {
  const url = new URL(value);
  if (!['http:', 'https:'].includes(url.protocol) || url.username || url.password) throw new Error('测速地址无效');
  return url.href;
}

async function selectProxy(body) {
  if (!validName(body.group) || !validName(body.name)) throw new Error('策略组或节点名称无效');
  await controllerRequest('PUT', `/proxies/${encodeURIComponent(body.group)}`, { name: body.name });
  const readback = await controllerRequest('GET', `/proxies/${encodeURIComponent(body.group)}`);
  if (readback?.now !== body.name) throw new Error('核心未确认节点选择');
  return { group: body.group, now: readback.now };
}

async function testDelay(query) {
  const group = query.get('group');
  const name = query.get('name');
  if (!validName(group)) throw new Error('策略组名称无效');
  const timeout = Math.max(1000, Math.min(10000, Number(query.get('timeout')) || 5000));
  const testUrl = validTestUrl(query.get('url') || 'https://www.gstatic.com/generate_204');
  const suffix = `url=${encodeURIComponent(testUrl)}&timeout=${timeout}`;
  if (name) {
    if (!validName(name)) throw new Error('节点名称无效');
    const result = await controllerRequest('GET', `/proxies/${encodeURIComponent(name)}/delay?${suffix}`, undefined, timeout + 2500);
    return { delays: { [name]: result.delay } };
  }
  try {
    const delays = await controllerRequest('GET', `/group/${encodeURIComponent(group)}/delay?${suffix}`, undefined, timeout + 3500);
    return { delays };
  } catch (error) {
    const state = await coreState();
    const selected = state.groups.find(item => item.name === group);
    if (!selected) throw error;
    const results = await Promise.allSettled(selected.options.map(async option => {
      const result = await controllerRequest('GET', `/proxies/${encodeURIComponent(option.name)}/delay?${suffix}`, undefined, timeout + 2500);
      return [option.name, result.delay];
    }));
    return { delays: Object.fromEntries(results.filter(result => result.status === 'fulfilled').map(result => result.value)) };
  }
}

async function importConfig(body) {
  if (typeof body.yaml !== 'string' || !body.yaml.trim()) throw new Error('YAML 配置为空');
  if (body.yaml.length > 4 * 1024 * 1024) throw new Error('YAML 配置超过 4 MB');
  const candidate = path.join(RUNTIME, `importing-${process.pid}.yaml`);
  fs.writeFileSync(candidate, body.yaml, { encoding: 'utf8', flag: 'w' });
  try {
    await controllerRequest('PUT', '/configs', { path: candidate });
  } catch (error) {
    fs.unlinkSync(candidate);
    throw new Error(`核心拒绝配置：${error.message}`);
  }
  if (fs.existsSync(CONFIG_PATH)) fs.copyFileSync(CONFIG_PATH, CONFIG_PATH + '.backup');
  fs.renameSync(candidate, CONFIG_PATH);
  return coreState();
}

async function api(request, response, url) {
  await resolveController();
  if (request.method === 'POST' && url.pathname === '/api/clash/client') {
    const body=await readBody(request);
    if(!['systemProxy','tun','add','update','select','rename','remove','refreshLocal'].includes(body.action))return json(response,400,{error:'客户端操作无效'});
    if(clientMutation)return json(response,409,{error:'正在等待 Clash 客户端完成上一次操作'});
    if(['systemProxy','tun'].includes(body.action)&&!['on','off'].includes(body.value))return json(response,400,{error:'开关值无效'});
    if(['update','select','rename','remove','refreshLocal'].includes(body.action)&&!validName(body.id))return json(response,400,{error:'配置标识无效'});
    if(body.action==='add'){
      try{const u=new URL(body.value);if(!['https:','http:'].includes(u.protocol)||u.username||u.password||u.href.length>8192)throw Error();}
      catch{return json(response,400,{error:'订阅地址无效'});}
    }
    clientMutation=true;
    const lastLog=logs.at(-1);
    try{
      let source,sourceHash,sourceSize;
      if(body.action==='refreshLocal'){
        const state=await client.call('state');
        const profile=state.profiles?.find(p=>p.id===body.id&&p.selected&&!p.remote);
        if(!profile)throw Error('请先选择正在使用的免费或本地配置');
        const directory=path.dirname(controllerConfigPath||CONFIG_PATH);
        const settingsFile=path.join(directory,'cfw-settings.yaml');
        const custom=fs.existsSync(settingsFile)?scalar(fs.readFileSync(settingsFile,'utf8'),'profilePath'):'';
        const profileDirectory=fs.realpathSync(custom?path.resolve(directory,custom):path.join(directory,'profiles'));
        if(path.basename(profile.id)!==profile.id)throw Error('本地配置标识无效');
        source=fs.realpathSync(path.join(profileDirectory,profile.id));
        if(!source.toLowerCase().startsWith((profileDirectory+path.sep).toLowerCase()))throw Error('本地配置路径无效');
        const stat=fs.statSync(source);if(!stat.isFile()||stat.size===0||stat.size>4*1024*1024)throw Error('本地 YAML 不可读或大小无效');
        sourceSize=stat.size;sourceHash=crypto.createHash('sha256').update(fs.readFileSync(source)).digest('hex');
        // CFW's existing select-current action re-reads its on-disk YAML and
        // applies it through the original refreshProfile, without switching.
        await client.call('select',{id:profile.id});
        if(crypto.createHash('sha256').update(fs.readFileSync(source)).digest('hex')!==sourceHash)throw Error('刷新期间 YAML 已变化，请重新刷新');
      }else await client.call(body.action,{id:body.id,name:body.value,url:body.value,enabled:body.value==='on'});
      discoveryTime=0;await resolveController();
      const state=await coreState();
      if(body.action==='refreshLocal'){
        if(!state.client.connected||!state.client.profiles?.some(p=>p.id===body.id&&p.selected&&!p.remote))throw Error('客户端尚未确认本地配置刷新');
        localRefresh={id:body.id,at:new Date().toISOString(),bytes:sourceSize,hash:sourceHash};state.client.localRefresh=localRefresh;
      }
      return json(response,200,state);
    }catch(error){
      const fresh=logs.slice(logs.indexOf(lastLog)+1);
      if(body.action==='tun'&&fresh.some(log=>/creating interface.*access is denied/i.test(log.message))){
        if(/ROLLBACK_FAILED/.test(error.message))throw Error('TUN 网卡创建被 Windows 拒绝，且未能确认回滚。请检查 Clash 客户端状态');
        throw Error('TUN 网卡创建被 Windows 拒绝，已恢复原开关。请在 Clash 启用服务模式或以管理员身份运行');
      }
      throw error;
    }finally{clientMutation=false;}
  }
  if (request.method === 'GET' && url.pathname === '/api/clash/state') {
    if (!child && fs.existsSync(CORE_PATH) && !starting) await startCore();
    return json(response, 200, await coreState());
  }
  if (request.method === 'POST' && url.pathname === '/api/clash/core/start') {
    await startCore();
    return json(response, 200, await coreState());
  }
  if (request.method === 'POST' && url.pathname === '/api/clash/config') {
    if (!child) return json(response, 409, { error: '当前接入外部 Clash，请在 Clash 客户端中管理订阅和配置' });
    return json(response, 200, await importConfig(await readBody(request, 4 * 1024 * 1024 + 8192)));
  }
  if (request.method === 'PUT' && url.pathname === '/api/clash/mode') {
    const body = await readBody(request);
    if (!['rule', 'global', 'direct'].includes(body.mode)) return json(response, 400, { error: '运行模式无效' });
    await controllerRequest('PATCH', '/configs', { mode: body.mode });
    const configs = await controllerRequest('GET', '/configs');
    if (configs.mode !== body.mode) throw new Error('核心未确认运行模式');
    return json(response, 200, { mode: configs.mode });
  }
  if (request.method === 'PUT' && url.pathname === '/api/clash/proxies/select') {
    return json(response, 200, await selectProxy(await readBody(request)));
  }
  if (request.method === 'GET' && url.pathname === '/api/clash/proxies/delay') {
    return json(response, 200, await testDelay(url.searchParams));
  }
  if (request.method === 'DELETE' && url.pathname.startsWith('/api/clash/connections')) {
    const suffix = url.pathname.slice('/api/clash/connections'.length);
    if (suffix && !/^\/[a-zA-Z0-9-]{1,128}$/.test(suffix)) return json(response, 400, { error: '连接标识无效' });
    await controllerRequest('DELETE', '/connections' + suffix);
    return json(response, 200, await coreState());
  }
  return json(response, 404, { error: '未知接口' });
}

// The repository update feed, parsed server-side: the static whitelist stays
// assets/baseline/prototypes, so the signed XML itself is never served.
const APPCAST_PATH = path.join(ROOT, '..', '..', 'updates', 'appcast.xml');
function appcastFeed() {
  const xml = fs.readFileSync(APPCAST_PATH, 'utf8');
  const items = [...xml.matchAll(/<item>([\s\S]*?)<\/item>/g)].map(match => {
    const block = match[1];
    const pick = tag => (block.match(new RegExp('<' + tag + '>([\\s\\S]*?)</' + tag + '>')) || [])[1]?.trim() || '';
    const enclosure = (block.match(/<enclosure[^>]*url="([^"]+)"/) || [])[1] || '';
    const tag = (enclosure.match(/\/download\/([^/]+)\//) || [])[1] || '';
    const link = pick('link');
    return {
      version: pick('sparkle:shortVersionString') || pick('title'),
      build: pick('sparkle:version'),
      pubDate: pick('pubDate'),
      link,
      releaseUrl: tag && link ? link.replace(/\/+$/, '') + '/releases/tag/' + tag : link,
      notes: (block.match(/<description[^>]*>([\s\S]*?)<\/description>/) || [])[1]?.trim() || ''
    };
  }).filter(item => item.version);
  return { latest: items[0] || null, items };
}

const MIME = {
  '.html': 'text/html; charset=utf-8', '.css': 'text/css; charset=utf-8',
  '.js': 'text/javascript; charset=utf-8', '.json': 'application/json; charset=utf-8',
  '.svg': 'image/svg+xml', '.png': 'image/png', '.jpg': 'image/jpeg', '.jpeg': 'image/jpeg',
  '.webp': 'image/webp', '.woff2': 'font/woff2'
};

function serveStatic(response, pathname) {
  const relative = pathname === '/' ? 'prototypes/index.html' : decodeURIComponent(pathname).replace(/^\/+/, '');
  if (!['assets', 'baseline', 'prototypes'].some(folder => relative.startsWith(folder + '/'))) {
    return json(response, 404, { error: '资源不存在' });
  }
  const file = path.resolve(ROOT, relative);
  if (!file.startsWith(ROOT + path.sep) || !fs.existsSync(file) || !fs.statSync(file).isFile()) {
    return json(response, 404, { error: '资源不存在' });
  }
  response.writeHead(200, { 'Content-Type': MIME[path.extname(file).toLowerCase()] || 'application/octet-stream' });
  fs.createReadStream(file).pipe(response);
}

const server = http.createServer(async (request, response) => {
  const url = new URL(request.url, 'http://127.0.0.1');
  try {
    if (request.headers.host !== `127.0.0.1:${PORT}` && request.headers.host !== `localhost:${PORT}`) return json(response, 403, { error: '仅允许本机访问' });
    if (request.headers.origin && ![`http://127.0.0.1:${PORT}`, `http://localhost:${PORT}`].includes(request.headers.origin)) return json(response, 403, { error: '请求来源无效' });
    if(request.method==='GET'&&url.pathname==='/api/search')return json(response,200,await require('./windows-search').search(url.searchParams.get('q')));
    if (url.pathname === '/generate_204') {
      response.writeHead(204, { 'Cache-Control': 'no-store' });
      return response.end();
    }
    if (url.pathname === '/api/update/appcast') {
      if (request.method !== 'GET') return json(response, 405, { error: '仅支持 GET' });
      try { return json(response, 200, appcastFeed()); }
      catch { return json(response, 503, { error: '更新源不可读' }); }
    }
    if (url.pathname.startsWith('/api/clash/')) return await api(request, response, url);
    return serveStatic(response, url.pathname);
  } catch (error) {
    const message = error instanceof SyntaxError ? '请求 JSON 无效' : error.message || lastError || '核心不可用';
    if (!response.headersSent) json(response, 503, { ready: false, error: message });
    else response.end();
  }
});

function stopCore() {
  if (child) {
    child.kill();
    child = null;
  }
}

process.on('SIGINT', () => { stopCore(); server.close(() => process.exit(0)); });
process.on('SIGTERM', () => { stopCore(); server.close(() => process.exit(0)); });
process.on('exit', stopCore);

server.listen(PORT, '127.0.0.1', () => {
  console.log(`EndfieldHUD Clash 服务：http://127.0.0.1:${PORT}/prototypes/index.html`);
  if (fs.existsSync(CORE_PATH)) startCore().catch(error => { lastError = error.message; });
  else console.log('未找到 runtime/mihomo.exe；将尝试连接已有本机控制器。');
});
