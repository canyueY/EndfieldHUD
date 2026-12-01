"""Build the design interchange package from the project's C++ authorities."""
import json, re, hashlib, shutil
from pathlib import Path
from PIL import Image, ImageDraw
D=Path(__file__).resolve().parent
R=D.parents[1]
def save(rel,value):
    p=D/rel;p.parent.mkdir(parents=True,exist_ok=True)
    p.write_text(json.dumps(value,ensure_ascii=False,indent=2),encoding='utf8')
def read(p):return (R/p).read_text(encoding='utf8')
contract=json.loads(read('docs/windows-start-menu/contracts.v1.json'))
ids=contract['screenIds']; comps=contract['componentIds']
rows=json.loads((D/'source/pages.json').read_text(encoding='utf8'))
tokens=read('windows/modules/hud_design_tokens.hpp')
core=read('windows/core/motion.hpp')
curves={k:[float(v) for v in vals.split(',')] for k,vals in re.findall(r'CubicTiming (\w+)\{([.\d, ]+)\}',core) if len(vals.split(','))==4}
def constants(src):return {k:float(v) for k,v in re.findall(r'(\w+) = (\.?\d+(?:\.\d+)?)(?=[,;])',src)}
motion=constants(tokens.split('namespace duration {')[1].split('}')[0])
motion.update(constants(core.split('struct DesignMotion {')[1].split('// With')[0]));motion['listSlide']=.18
palette={k:{'dark':'#'+v,'light':'#'+z} for k,v,z in re.findall(r'ThemeToken::(\w+), 0x(\w{6}), 0x(\w{6})',tokens)}
token={'theme':palette,'configuredAccent':'#FAD41F','authoredStops':['#FFFC6B','#FFFA00','#E9CF12','#F1DD10'],'typeDefinitions':re.findall(r'TextStyle (\w+\([^)]*\)) \{ return (.*?); \}',read('windows/modules/hud_design_tokens.cpp')),'metric':constants(tokens.split('namespace metric {')[1].split('}')[0]),'order':constants(tokens.split('namespace order {')[1].split('}')[0]),'curves':curves,'seconds':motion,'start.onAccent':{'rule':'choose black or white with the higher WCAG relative luminance contrast','default':'#111111'},'start.focus':{'width':2,'inset':3},'network.status':['未测试','测试中','可用','超时','不可达'],'sources':['windows/core/motion.hpp','windows/modules/hud_design_tokens.hpp','windows/modules/hud_design_tokens.cpp']}
token['start.centerPanel.darkBackdrop']={'rgb':'#000000','alpha':0.20,'layer':'center panel background only','scope':'plate-view dark theme'}
save('tokens/design-tokens.json',token)
(D/'baseline').mkdir(exist_ok=True)
for name,frame in [('shell',720),('module-list',330),('opening',45)]:
    im=Image.open(R/('docs/media/readme/'+('opening' if name=='opening' else 'modules')+'.gif'));im.seek(min(frame,im.n_frames-1));im.convert('RGB').save(D/f'baseline/{name}.png')
native=['TextField','ArchiveTile','ArchiveTile','RowPlate','SegmentedControl','ListCard','ListCard','RowPlate','ConfirmBar','IconButton','RowPlate','Chip','ListCard','RowPlate','RowPlate','Chip','BigNumeral','ListCard','RowPlate','Popover','ConfirmBand']
fields=['SearchResults.query','AppEntry','PinEntry','AppEntry','AppEntry.displayName','SearchResults.items','RecentDocument','Session','PowerAction','Location','Capability','ProxyState','Profile','Group','ProxyNode','ProxyNode.delayStatus','Traffic','Connection','Rule','ConfigDiff','Recovery']
actions=['search.query','app.launch','screen.navigate','app.launch','search.query','recent.open','recent.open','account.openSettings','power.shutdown','system.openLocation','system.delegate','screen.navigate','proxy.applyProfile','screen.navigate','proxy.selectNode','proxy.testDelay',None,'proxy.closeConnection','proxy.updateOverrides','proxy.applyProfile','proxy.restoreOwnedNetwork']
states={'normal':'原始底板','hover':'提亮与原生 sheen','pressed':'原生按钮压下','focus':'双线焦点轮廓','selected':'勾标与左侧标记','disabled':'35% 不透明且禁止激活','loading':'进度条与等待标签','empty':'空态文字与恢复入口','error':'错误符号与原因','offline':'断线标记与重连','stale':'上次读回时间','dragging':'提升被拖对象','drop-target':'插入线和位置描述'}
paths=['M4 4h14v10H4z M8 18h6','M4 4h6l2 3h8v11H4z','M4 6h16M4 11h16M4 16h10','M4 17l5-7 4 3 6-9','M12 3v7m-5-5a8 8 0 1 0 10 0','M3 8h6v8H3z M15 3h6v6h-6z M9 12h4V6h2','M4 3h10l5 5v13H4z M8 13h7m-7 4h5','M5 18l7-14 7 14z M12 9v4m0 2v1']
components={}
for i,c in enumerate(comps):
    sz=[140,62] if 'Tile' in c else [78,22] if c.endswith(('Badge','Capsule')) else [350,155] if c.endswith(('Sheet','Banner')) else [340,48]
    path=paths[[2,0,1,0,2,6,6,0,4,1,7,5,6,5,5,3,3,5,2,6,7][i]]
    svg=f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24"><g id="ink" fill="none" stroke="currentColor" stroke-width="1.6" stroke-linejoin="bevel"><path d="{path}"/></g></svg>'
    out=D/f'assets/icons/{c}.svg';out.parent.mkdir(parents=True,exist_ok=True);out.write_text(svg,encoding='utf8')
    obj={'id':c,'nativeBase':native[i],'size':sz,'minimum':[min(sz[0],72),sz[1]],'anchor':'topLeft','padding':[12,6],'hitShape':'native control rect clipped by scroll viewport','icon':f'assets/icons/{c}.svg','opticalSize':16,'layers':['plate','edge','glyph','label','value','state','focus'],'type':'rowLabel / rowSublabel','bind':fields[i],'action':actions[i],'states':states,'resize':'stretch plate, reserve value, ellipsize label','motion':f'motion/{c}.json'}
    save('components/'+c+'.json',obj);components[c]=obj
    save(obj['motion'],{'id':c,'hover':{'seconds':motion['hover'],'curve':'standard'},'press':{'seconds':motion['press'],'curve':'standard'},'enter':{'native':'DesignMotion::enterAt','seconds':motion['entrance'],'delay':'staggerDelay(index)'},'leave':{'native':'DesignMotion::leaveAt','seconds':motion['leave']},'interrupt':'sample presentation transform before retarget','reducedMotion':'apply end pose immediately'})
pages=[]
types=[10,1,3,5,1,6,7,8,9,9,3,10,13,12,14,18,17,3,3,20]
for i,(sid,row) in enumerate(zip(ids,rows,strict=True)):
    items=[]
    for j,line in enumerate(row[3:]):
        parts=line.split('|'); act=parts[2] if len(parts)>2 else None
        target=act[1:] if act and act.startswith('@') else None
        if target:act='screen.navigate';assert target in ids
        assert act is None or act in contract['actionIds']
        component=comps[types[i]]
        if i==1:component=comps[[1,1,1,2,3,6,11][j]]
        items.append(dict(id=f'{sid}.{j}',component=component,label=parts[0],value=parts[1],action=act,target=target))
    scene=dict(id=sid,title=row[0],subtitle=row[1],section=row[2],viewport=[590,510],layout='tiles' if i in [1,4,8,9] else 'rows',scroll='body',items=items,header='HUDModuleTitle',motion='DesignMotion::enterAt',fixture=True)
    if sid=='system.account':
        scene['layout']='personalProfile'
        scene['identity']={'component':'AccountSessionCard','anchor':'card.topRight','referenceCanvas':[2560,1440],'referenceRect':[1507,396,150,39],'background':'transparent','attachment':'existing profile panel; transform with artwork','brand':'assets/brand/microsoft.svg','brandWhen':'session.accountType == microsoft','lines':['session.displayName','session.email'],'hideMissingEmail':True,'actions':[item['action'] for item in items]}
        scene['identity']['typography']={'family':'HarmonyOS Sans','referenceFontPx':{'name':14,'email':11.8},'weights':{'name':700,'email':400},'previewMatrix':[1,-.038,.064,1,0,0],'nativeTransform':'inherit profile canvas projection once'}
    pages.append(scene);save('scenes/'+sid+'.json',scene)
save('fixtures/screens.json',pages)
for scale in range(1,5):
    im=Image.new('RGBA',(24*scale,8*scale));draw=ImageDraw.Draw(im)
    for x in range(-8,24,5):draw.line((x*scale,8*scale,(x+8)*scale,0),fill=(255,255,255,75),width=scale)
    p=D/f'assets/hatch@{scale}x.png';im.save(p)
(D/'prototypes/data.js').write_text('const PAGES='+json.dumps(pages,ensure_ascii=False)+';\nconst CONTRACT='+json.dumps(contract,ensure_ascii=False)+';\nconst COMPONENTS='+json.dumps(components,ensure_ascii=False)+';',encoding='utf8')
profile=R/'windows/resources/profile'
for sprite in json.loads((profile/'catalog.json').read_text())['files']:
    texture=Image.frombytes('RGBA',(sprite['textureWidth'],sprite['textureHeight']),(profile/sprite['path']).read_bytes(),'raw','BGRA',0,-1)
    texture.save(D/'baseline'/(Path(sprite['path']).stem+'.png'))
action_paths={
 'session.lock':'M5 10h14v11H5z M8 10V7a4 4 0 0 1 8 0v3 M12 14v3',
 'power.sleep':'M17 3a9 9 0 1 0 4 14A10 10 0 0 1 17 3z',
 'power.shutdown':'M12 2v10 M7 5a8 8 0 1 0 10 0',
 'power.restart':'M19 9a8 8 0 1 0 1 7 M20 3v7h-7',
 'account.openSettings':'M12 3a4 4 0 1 0 .1 0z M4 21v-2a8 8 0 0 1 16 0v2z',
 'session.switchUser':'M3 7h16l-4-4 M21 17H5l4 4',
 'session.signOut':'M11 3H4v18h7 M9 12h12l-4-4 M21 12l-4 4'
}
for aid,path in action_paths.items():
    (D/'assets/icons'/f'{aid}.svg').write_text(f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24"><path d="{path}" fill="none" stroke="currentColor" stroke-width="2" stroke-linejoin="bevel"/></svg>',encoding='utf8')
manifest=[]
for p in sorted((D/'assets').rglob('*')):
    if p.is_file() and p.suffix in ('.svg','.png'):
        manifest.append(dict(id=p.stem,path=p.relative_to(D).as_posix(),kind='vector' if p.suffix=='.svg' else 'raster',logicalSize=[24,24] if p.suffix=='.svg' else [24,8],pixelRatio=int(p.stem[-2]) if p.suffix=='.png' else None,pivot=[0,0],states=['normal'],source='Astra geometric drawing',license='project MIT',sha256=hashlib.sha256(p.read_bytes()).hexdigest()))
for asset in manifest:
    if asset['path'].startswith('assets/nav/'):
        asset.update(source='User supplied navigation icon, traced contour',license='user-supplied')
    if asset['path']=='assets/brand/microsoft.svg':
        asset.update(logicalSize=[100,22],source='Microsoft four-square and wordmark, user-supplied visual reference',license='Microsoft trademark')
save('assets/manifest.json',manifest)


shell=json.loads((D/'fixtures/shell.json').read_text(encoding='utf-8-sig'))
with (D/'prototypes/data.js').open('a',encoding='utf8') as output:
    output.write('\nconst SHELL='+json.dumps(shell,ensure_ascii=False)+';')
