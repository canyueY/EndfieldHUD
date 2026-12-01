const HOME_APPS = [
  { label: 'Microsoft Edge', english: 'WEB BROWSER', icon: 'edge', action: 'app.launch' },
  { label: 'Word', english: 'DOCUMENT', icon: 'word', action: 'app.launch' },
  { label: 'Excel', english: 'SPREADSHEET', icon: 'excel', action: 'app.launch' },
  { label: 'PowerPoint', english: 'PRESENTATION', icon: 'powerpoint', action: 'app.launch' },
  { label: '记事本', english: 'TEXT EDITOR', icon: 'notepad', action: 'app.launch' },
  { label: '资源管理器', english: 'FILE EXPLORER', icon: 'folder', action: 'app.launch' },
  { label: '计算器', english: 'CALCULATOR', icon: 'calculator', action: 'app.launch' },
  { label: 'Windows 设置', english: 'SYSTEM CONTROL', icon: 'settings', action: 'system.openTool' }
];

const HOME_RECENT = [
  { label: '终末地UI-首页布局.png', detail: '图像 · 设计稿', time: '02 MIN', icon: 'image', action: 'recent.open' },
  { label: '开始菜单交互说明.txt', detail: '文档 · 项目记录', time: '18 MIN', icon: 'file', action: 'recent.open' },
  { label: '设计令牌.json', detail: '数据 · 界面规范', time: '01 HR', icon: 'code', action: 'recent.open' }
];

const HOME_CATEGORIES = [
  { label: '效率工具', english: 'PRODUCTIVITY', icon: 'grid', target: 'apps.all' },
  { label: '开发工具', english: 'DEVELOPMENT', icon: 'terminal', target: 'apps.all' },
  { label: '系统位置', english: 'SYSTEM PLACES', icon: 'folder', target: 'system.tools' },
  { label: 'HUD 模块', english: 'WATCH MODULES', icon: 'modules', target: 'hud.tools' }
];

const homeState = { compact: false };
let homeClockTimer = 0;

// Search reaches beyond the home tiles: the module / system / app / recent
// libraries and every settings line, so "便笺" or "电池提醒" also match.
function homeSearchCatalog() {
  const out = [];
  for (const id of ['hud.tools', 'system.tools', 'apps.all', 'recent.all']) {
    const page = PAGES.find(p => p.id === id);
    if (!page) continue;
    for (const item of page.items || []) out.push({ label: item.label, detail: item.value || page.title, action: item.action, target: item.target });
  }
  for (const [group, lines] of Object.entries(settingsGroups))
    for (const line of lines) out.push({ label: line.split('|')[0], detail: group + '设置', setting: group });
  return out;
}

function homeGlyph(name) {
  const shapes = {
    edge: '<path d="M4 13a8 8 0 1 1 15.7 2.5c-2.2-2.8-5.1-4.1-8.3-2.7-2.1.9-3.3 2.5-3.5 4.7"/><path d="M4 13c2.6 1.1 5 .7 6.5-1.7M7.9 17.5c.7 2.1 3 3.2 5.6 2.5 2.2-.6 3.8-2 4.7-4"/>',
    word: '<path d="M5 3h14v18H5zM8 7l1.4 7L12 8l2.6 6L16 7M8 17h8"/>',
    excel: '<path d="M4 4h16v16H4zM9 4v16M4 9h16M4 15h16M12 7l5 5m0-5-5 5"/>',
    powerpoint: '<path d="M4 5h12v14H4zM7 9h4a2.5 2.5 0 0 1 0 5H7z"/><path d="M15 3h5v5M17 8a5 5 0 1 0 3 3"/>',
    notepad: '<path d="M5 4h14v16H5zM9 8h6M9 12h6M9 16h4M8 2v4m4-4v4m4-4v4"/>',
    folder: '<path d="M3 6h7l2 2h9v11H3zM3 9h18"/>',
    calculator: '<rect x="5" y="2.5" width="14" height="19"/><path d="M8 6h8v3H8zM8 13h1m3 0h1m3 0h1M8 17h1m3 0h1m3 0h1"/>',
    settings: '<circle cx="12" cy="12" r="3"/><path d="M12 2v3m0 14v3M2 12h3m14 0h3M5 5l2 2m10 10 2 2M19 5l-2 2M7 17l-2 2"/><circle cx="12" cy="12" r="8"/>',
    image: '<rect x="3" y="4" width="18" height="16"/><circle cx="8" cy="9" r="1.5"/><path d="m4 18 5-5 3 3 3-4 5 6"/>',
    file: '<path d="M6 2h8l4 4v16H6zM14 2v5h4M9 12h6M9 16h6"/>',
    code: '<path d="M5 3h14v18H5zM9 8l-3 4 3 4m6-8 3 4-3 4m-2-10-2 12"/>',
    grid: '<rect x="3" y="3" width="7" height="7"/><rect x="14" y="3" width="7" height="7"/><rect x="3" y="14" width="7" height="7"/><rect x="14" y="14" width="7" height="7"/>',
    terminal: '<rect x="3" y="4" width="18" height="16"/><path d="m7 9 3 3-3 3m6 0h4"/>',
    modules: '<path d="m12 2 8 5v10l-8 5-8-5V7zM4 7l8 5 8-5M12 12v10M8 4.5l8 5"/>',
    search: '<circle cx="10.5" cy="10.5" r="6.5"/><path d="m15.5 15.5 5 5"/>',
    arrow: '<path d="M5 12h14m-5-5 5 5-5 5"/>',
    network: '<path d="M4 17a11 11 0 0 1 16 0M7 20a7 7 0 0 1 10 0M10 23a3 3 0 0 1 4 0M12 3v2M3.5 7l2 2m15-2-2 2"/>'
  };
  const svg = document.createElementNS('http://www.w3.org/2000/svg', 'svg');
  svg.setAttribute('viewBox', '0 0 24 24');
  svg.setAttribute('aria-hidden', 'true');
  svg.setAttribute('focusable', 'false');
  svg.innerHTML = shapes[name] || shapes.grid;
  return svg;
}

function homeHeading(index, label, english, actionLabel, action) {
  const heading = make('div', '');
  heading.className = 'home-section-heading';
  const number = make('span', index);
  number.className = 'home-section-index';
  const title = make('div', '');
  title.className = 'home-section-title';
  title.append(make('h2', label), make('small', english));
  const count = make('span', '00');
  count.className = 'home-section-count';
  heading.append(number, title, count);
  if (actionLabel) {
    const button = make('button', actionLabel);
    button.type = 'button';
    button.className = 'home-section-action';
    button.append(homeGlyph('arrow'));
    button.onclick = action;
    heading.append(button);
  }
  return heading;
}

function homeBody(body) {
  clearInterval(homeClockTimer);
  body.classList.add('home-active');
  body.classList.toggle('home-compact', homeState.compact);
  plateHeader('首页', 'Home', HOME_APPS.length + HOME_RECENT.length + HOME_CATEGORIES.length);

  const command = make('section', '');
  command.className = 'home-command';
  command.setAttribute('aria-label', '全局搜索与系统状态');
  const search = make('div', '');
  search.className = 'home-search';
  search.append(homeGlyph('search'));
  const input = make('input', '');
  input.type = 'search';
  input.autocomplete = 'off';
  input.spellcheck = false;
  input.placeholder = '搜索应用、文件和设置';
  input.setAttribute('aria-label', '搜索应用、文件和设置');
  const keycap = make('kbd', 'CTRL  K');
  search.append(input, keycap);

  const system = make('div', '');
  system.className = 'home-system';
  const online = make('button', '');
  online.type = 'button';
  online.className = 'home-online';
  online.append(make('i', ''), make('span', 'SYSTEM ONLINE'));
  online.title = '打开网络概览';
  online.onclick = () => routeNavigate('network.overview');
  const clock = make('time', '--:--:--');
  clock.id = 'homeClock';
  const result = make('output', '08 PINNED / 03 RECENT');
  result.className = 'home-result';
  system.append(online, clock, result);
  command.append(search, system);
  body.append(command);

  const pinned = make('section', '');
  pinned.className = 'home-section home-pinned';
  const compactButton = make('button', homeState.compact ? '详细视图' : '简略视图');
  compactButton.type = 'button';
  compactButton.className = 'home-section-action home-view-toggle';
  compactButton.setAttribute('aria-pressed', String(homeState.compact));
  compactButton.onclick = () => {
    homeState.compact = !homeState.compact;
    body.classList.toggle('home-compact', homeState.compact);
    compactButton.textContent = homeState.compact ? '详细视图' : '简略视图';
    compactButton.setAttribute('aria-pressed', String(homeState.compact));
  };
  const pinnedHeading = homeHeading('01', '已固定', 'PINNED APPLICATIONS');
  pinnedHeading.append(compactButton);
  const pinnedGrid = make('div', '');
  pinnedGrid.className = 'home-pinned-grid';
  HOME_APPS.forEach((app, index) => {
    const button = make('button', '');
    button.type = 'button';
    button.className = 'home-app';
    button.style.setProperty('--order', index);
    button.dataset.search = `${app.label} ${app.english}`.toLowerCase();
    button.dataset.action = app.action;
    button.title = `启动 ${app.label}`;
    const number = make('span', `A / ${String(index + 1).padStart(2, '0')}`);
    number.className = 'home-app-no';
    const icon = make('span', '');
    icon.className = 'home-app-icon';
    icon.append(homeGlyph(app.icon));
    const copy = make('span', '');
    copy.className = 'home-app-copy';
    copy.append(make('b', app.label), make('em', app.english));
    const sheen = make('i', '');
    sheen.className = 'home-sheen';
    button.append(number, icon, copy, sheen);
    button.onclick = () => activate(app.action, app.label);
    pinnedGrid.append(button);
  });
  pinned.append(pinnedHeading, pinnedGrid);
  body.append(pinned);

  const recent = make('section', '');
  recent.className = 'home-section home-recent-section';
  recent.append(homeHeading('02', '最近使用', 'RECENT ACTIVITY', '全部显示', () => routeNavigate('recent.all')));
  const recentList = make('div', '');
  recentList.className = 'home-recent-list';
  HOME_RECENT.forEach((item, index) => {
    const button = make('button', '');
    button.type = 'button';
    button.className = 'home-recent';
    button.style.setProperty('--order', index);
    button.dataset.search = `${item.label} ${item.detail}`.toLowerCase();
    button.dataset.action = item.action;
    button.title = `打开 ${item.label}`;
    const icon = make('span', '');
    icon.className = 'home-recent-icon';
    icon.append(homeGlyph(item.icon));
    const copy = make('span', '');
    copy.className = 'home-recent-copy';
    copy.append(make('b', item.label), make('em', item.detail));
    const time = make('span', item.time);
    time.className = 'home-recent-time';
    button.append(icon, copy, time);
    button.onclick = () => activate(item.action, item.label);
    recentList.append(button);
  });
  recent.append(recentList);
  body.append(recent);

  const directory = make('section', '');
  directory.className = 'home-section home-directory';
  directory.append(homeHeading('03', '全部', 'APPLICATION LIBRARY', '应用目录', () => routeNavigate('apps.all')));
  const categories = make('div', '');
  categories.className = 'home-categories';
  HOME_CATEGORIES.forEach((category, index) => {
    const button = make('button', '');
    button.type = 'button';
    button.className = 'home-category';
    button.style.setProperty('--order', index);
    button.dataset.search = `${category.label} ${category.english}`.toLowerCase();
    button.dataset.target = category.target;
    button.append(homeGlyph(category.icon));
    const copy = make('span', '');
    copy.append(make('b', category.label), make('small', category.english));
    const arrow = make('span', '›');
    arrow.className = 'home-category-arrow';
    button.append(copy, arrow);
    button.onclick = () => routeNavigate(category.target);
    categories.append(button);
  });
  directory.append(categories);
  body.append(directory);

  const matches = make('section', '');
  matches.className = 'home-section home-matches';
  matches.hidden = true;
  const matchesHeading = homeHeading('04', '搜索匹配', 'SEARCH MATCHES');
  const matchesList = make('div', '');
  matchesList.className = 'home-search-results';
  matches.append(matchesHeading, matchesList);
  body.append(matches);
  const catalog = homeSearchCatalog();

  const empty = make('div', '');
  empty.className = 'home-empty';
  empty.hidden = true;
  empty.append(homeGlyph('search'), make('b', '未检索到匹配项目'), make('span', '尝试应用名称、文件类型或系统设置关键词'));
  body.append(empty);

  const updateClock = () => {
    const now = new Date();
    clock.textContent = now.toLocaleTimeString('zh-CN', { hour12: false });
    clock.dateTime = now.toISOString();
  };
  updateClock();
  homeClockTimer = setInterval(() => {
    if (!clock.isConnected) { clearInterval(homeClockTimer); return; }
    updateClock();
  }, 1000);

  const filter = () => {
    const query = input.value.trim().toLowerCase();
    let visible = 0;
    for (const item of body.querySelectorAll('[data-search]')) {
      if (matchesList.contains(item)) continue;
      const matchesQuery = !query || item.dataset.search.includes(query);
      item.hidden = !matchesQuery;
      if (matchesQuery) ++visible;
    }
    matchesList.replaceChildren();
    if (query) {
      const seen = new Set();
      for (const item of catalog) {
        const key = item.label + '|' + item.detail;
        if (seen.has(key) || !(item.label + ' ' + item.detail).toLowerCase().includes(query)) continue;
        seen.add(key);
        const button = make('button', '');
        button.type = 'button';
        button.className = 'home-category';
        button.dataset.search = (item.label + ' ' + item.detail).toLowerCase();
        button.title = item.setting ? '打开' + item.detail : '打开 ' + item.label;
        button.append(homeGlyph(item.setting ? 'settings' : item.action === 'recent.open' ? 'file' : 'grid'));
        const copy = make('span', '');
        copy.append(make('b', item.label), make('small', item.detail));
        const arrow = make('span', '›');
        arrow.className = 'home-category-arrow';
        button.append(copy, arrow);
        button.onclick = () => {
          if (item.setting) { settingsGroup = item.setting; routeNavigate('start.settings'); return; }
          if (item.target) { routeNavigate(item.target); return; }
          activate(item.action, item.label);
        };
        matchesList.append(button);
      }
    }
    const matchCount = matchesList.children.length;
    for (const section of body.querySelectorAll('.home-section')) {
      const count = [...section.querySelectorAll('[data-search]')].filter(item => !item.hidden).length;
      const readout = section.querySelector('.home-section-count');
      if (readout) readout.textContent = String(count).padStart(2, '0');
      section.hidden = section === matches ? !query || count === 0 : !!query && count === 0;
    }
    result.textContent = query ? `${String(visible + matchCount).padStart(2, '0')} MATCHES` : '08 PINNED / 03 RECENT';
    empty.hidden = visible + matchCount !== 0;
    body.classList.toggle('home-searching', !!query);
  };
  input.oninput = filter;
  input.onkeydown = event => {
    if (event.key === 'Escape') { input.value = ''; filter(); return; }
    if (event.key === 'Enter' && !event.isComposing) {
      event.preventDefault();
      const first = body.querySelector('[data-search]:not([hidden])') || matchesList.querySelector('button');
      first?.click();
    }
  };
  filter();
}

window.addEventListener('keydown', event => {
  if (!event.ctrlKey || event.key.toLowerCase() !== 'k') return;
  const input = document.querySelector('#body.home-active .home-search input');
  if (!input) return;
  event.preventDefault();
  input.focus();
  input.select();
});
