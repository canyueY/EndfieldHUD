const clashRuntime = (() => {
  let state = { ready: false, running: false, managed: false, mode: 'rule', version: '未连接', groups: [] };
  let error = '正在连接本机 Clash 控制器';
  let pending = null;
  let refreshedAt = 0;

  async function request(path, options = {}) {
    const response = await fetch('/api/clash' + path, {
      ...options,
      headers: { ...(options.body ? { 'Content-Type': 'application/json' } : {}), ...options.headers },
      signal: AbortSignal.timeout(options.timeout || 15000)
    });
    const data = await response.json();
    if (!response.ok) throw new Error(data.error || `控制服务返回 ${response.status}`);
    return data;
  }

  async function refresh(force = false) {
    if (pending) return pending;
    if (!force && Date.now() - refreshedAt < 1500) return state;
    pending = request('/state').then(value => {
      state = value;
      error = '';
      refreshedAt = Date.now();
      return state;
    }).catch(reason => {
      state = { ...state, ready: false, running: false };
      error = reason.message || '无法连接 Clash 控制器';
      refreshedAt = Date.now();
      return state;
    }).finally(() => { pending = null; });
    return pending;
  }

  async function setMode(mode) {
    const result = await request('/mode', { method: 'PUT', body: JSON.stringify({ mode }) });
    state = { ...state, ready: true, running: true, mode: result.mode };
    return result;
  }

  async function select(group, name) {
    const result = await request('/proxies/select', { method: 'PUT', body: JSON.stringify({ group, name }) });
    state = { ...state, groups: state.groups.map(item => item.name === group ? { ...item, now: result.now } : item) };
    return result;
  }

  async function delay(group, name = '', testUrl = '') {
    const query = new URLSearchParams({ group, timeout: '5000' });
    if (name) query.set('name', name);
    if (testUrl) query.set('url', testUrl);
    const result = await request('/proxies/delay?' + query, { timeout: 12000 });
    state = { ...state, groups: state.groups.map(item => item.name === group ? {
      ...item,
      options: item.options.map(option => Number.isFinite(result.delays?.[option.name]) ? { ...option, delay: result.delays[option.name], alive: true } : option)
    } : item) };
    return result.delays || {};
  }

  async function importYaml(yaml) {
    state = await request('/config', { method: 'POST', body: JSON.stringify({ yaml }), timeout: 20000 });
    error = '';
    refreshedAt = Date.now();
    return state;
  }

  return {
    get state() { return state; },
    get error() { return error; },
    set error(value) { error = String(value || ''); },
    refresh, setMode, select, delay, importYaml
  };
})();
