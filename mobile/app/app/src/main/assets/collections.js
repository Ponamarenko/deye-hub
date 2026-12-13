/* Horizontal saved tiles and folders; Native owns readings and persistence. */
(()=>{'use strict';
const $=id=>document.getElementById(id),card=window.directCard;
const node=(tag,text,cls)=>{const n=document.createElement(tag);if(text!=null)n.textContent=text;if(cls)n.className=cls;return n;};
const native=(name,...args)=>window.Native?.[name]?.(...args),send=data=>native('collections',JSON.stringify(data));
const wrap=window.listenDirect;
const refresh=$('refreshButton');
let refreshTarget='';
let model={groups:[],target:''},devices=[],active='',group=null,selecting=false,busy=false,chosen=new Set(),menuTarget=null,menuAnchor=null,pendingPicker=null,lastSum=null,groupReceivedAt=0;
const stack=node('section',null,'folder-stack');stack.id='multiCardStack';stack.hidden=true;stack.setAttribute('aria-label','Окремі інвертори');$('screenHost').after(stack);
const listPanel=node('section',null,'my-inverters');listPanel.open=true;listPanel.setAttribute('aria-label','Мої інвертори');listPanel.id='myInverters';listPanel.innerHTML='<div id="folderSelection" class="folder-selection" hidden><span id="folderSelectionCount" role="status"></span><button id="combineSelected" class="primary" type="button" disabled>Об’єднати</button><button id="cancelCombine" type="button">Скасувати</button></div><div id="inverterList" class="inverter-list"></div><p id="folderError" class="helper" role="alert"></p><button id="folderAddDevice" hidden type="button">Додати інвертор</button>';
$('mainTab').insertBefore(listPanel,$('deviceDetails'));
const menu=node('div',null,'inverter-menu');menu.id='inverterMenu';menu.hidden=true;menu.setAttribute('role','menu');menu.setAttribute('aria-label','Дії з інвертором');document.body.append(menu);
const cue=node('div',null,'tile-hold-cue');cue.id='tileHoldCue';cue.hidden=true;cue.setAttribute('role','status');cue.innerHTML='<svg class="tile-hold-ring" viewBox="0 0 40 40" aria-hidden="true"><circle class="tile-hold-track" cx="20" cy="20" r="16"/><circle class="tile-hold-progress" cx="20" cy="20" r="16" pathLength="100"/></svg><span>Утримуй, щоб відкрити меню</span>';document.body.append(cue);
let holding=null;
function cancelTileHold(){if(!holding)return;clearTimeout(holding.reveal);clearTimeout(holding.finish);holding.anchor.removeAttribute('data-holding');holding=null;cue.hidden=true;cue.classList.remove('visible');}
function startTileHold(e,anchor,target,gesture){
 if(window.isSimpleMode?.()||selecting||!listPanel.open||e.button>0||e.isPrimary===false)return;
 // A second finger cancels rather than starting another action. Panning stays native.
 if(holding){cancelTileHold();return;}
 gesture.suppress=false;const h={anchor,target,pointer:e.pointerId,x:e.clientX,y:e.clientY,gesture,started:performance.now()};holding=h;
 h.reveal=setTimeout(()=>{if(holding!==h)return;const r=anchor.getBoundingClientRect(),w=Math.min(280,innerWidth-16),height=70;
  cue.style.width=w+'px';cue.style.left=Math.max(8,Math.min(r.left+(r.width-w)/2,innerWidth-w-8))+'px';const above=r.top-height-12;cue.style.top=(above>=8?above:Math.min(innerHeight-height-8,r.bottom+12))+'px';
  const progress=cue.querySelector('.tile-hold-progress'),elapsed=Math.min(3000,performance.now()-h.started);progress.style.animation='none';progress.style.strokeDashoffset=String(100-elapsed/30);progress.getBoundingClientRect();progress.style.animation='tileHoldProgress '+Math.max(1,3000-elapsed)+'ms linear forwards';cue.hidden=false;cue.getBoundingClientRect();cue.classList.add('visible');anchor.setAttribute('data-holding','true');
 },500);
 h.finish=setTimeout(()=>{if(holding!==h||!anchor.isConnected||!listPanel.open||window.isSimpleMode?.())return cancelTileHold();gesture.suppress=true;cancelTileHold();showMenu(target,anchor);},3000);
}
function moveTileHold(e){if(!holding||(e.pointerId!=null&&e.pointerId!==holding.pointer))return;if(Math.hypot(e.clientX-holding.x,e.clientY-holding.y)>10){holding.gesture.suppress=true;cancelTileHold();}}
function endTileHold(e){if(holding&&(e.pointerId==null||e.pointerId===holding.pointer)){if(e.type==='pointercancel'||performance.now()-holding.started>=500)holding.gesture.suppress=true;cancelTileHold();}}
window.addEventListener('pointermove',moveTileHold,{passive:true});window.addEventListener('pointerup',endTileHold,{passive:true});window.addEventListener('pointercancel',endTileHold,{passive:true});
document.addEventListener('pointerdown',e=>{if(holding&&e.pointerId!==holding.pointer){holding.gesture.suppress=true;cancelTileHold();}},true);
function cancelTileInteraction(){if(holding)holding.gesture.suppress=true;cancelTileHold();closeMenu();}
document.addEventListener('scroll',cancelTileInteraction,{capture:true,passive:true});window.addEventListener('blur',cancelTileInteraction);window.addEventListener('resize',cancelTileInteraction);document.addEventListener('visibilitychange',()=>{if(document.hidden)cancelTileInteraction();});
const picker=node('dialog');picker.id='folderMemberPicker';picker.setAttribute('aria-labelledby','folderMemberTitle');picker.innerHTML='<div class="dialog-header"><h2 id="folderMemberTitle">Обери інвертор</h2><button id="closeFolderMember" class="close" type="button" aria-label="Закрити">×</button></div><div id="folderMemberChoices"></div>';document.body.append(picker);

let devicesReady=false,collectionsReady=false;let tileOrder=[];try{const saved=JSON.parse(localStorage.getItem('direct-tile-order')||'[]');if(Array.isArray(saved))tileOrder=saved.filter(k=>typeof k==='string');}catch{}
function saveOrder(){try{localStorage.setItem('direct-tile-order',JSON.stringify(tileOrder));}catch{window.onNotice?.('Не вдалося зберегти порядок');}}
function arrange(){const list=$('inverterList'),rows=[...list.querySelectorAll('.inverter-list-row')],key=r=>r.dataset.kind+':'+r.dataset.id;
 if(devicesReady&&collectionsReady){const valid=new Set([...devices.map(d=>'device:'+d.serial),...model.groups.map(g=>'folder:'+g.id)]);tileOrder=tileOrder.filter(k=>valid.has(k));for(const r of rows)if(!tileOrder.includes(key(r))){const g=r.dataset.kind==='folder'?model.groups.find(g=>g.id===r.dataset.id):null;const positions=g?g.members.map(id=>tileOrder.indexOf('device:'+id)).filter(i=>i>=0):[];if(positions.length)tileOrder.splice(Math.min(...positions),0,key(r));else tileOrder.push(key(r));}saveOrder();}
 const index=k=>tileOrder.includes(k)?tileOrder.indexOf(k):1e8;rows.sort((x,y)=>index(key(x))-index(key(y))).forEach(r=>list.append(r));
 const selected=rows.find(r=>r.querySelector('.inverter-row-main[aria-pressed=true]'));
 refresh.hidden=!selected||selecting||!!window.isSimpleMode?.();
 if(selected&&!refresh.hidden)selected.after(refresh);
 else document.querySelector('.connection-actions').append(refresh);
}

function moveTile(target,step){const key=target.kind+':'+target.id,list=[...$('inverterList').querySelectorAll('.inverter-list-row')].map(r=>r.dataset.kind+':'+r.dataset.id),i=list.indexOf(key),to=step==='first'?0:i+(step==='left'?-1:1);if(i<0||to<0||to>=list.length)return;list.splice(i,1);list.splice(to,0,key);const hidden=tileOrder.filter(k=>!list.includes(k));tileOrder=[...list,...hidden];saveOrder();closeMenu();arrange();[...$('inverterList').children].find(r=>r.dataset.kind===target.kind&&r.dataset.id===target.id)?.scrollIntoView?.({block:'nearest',inline:'nearest'});}
const tiles=new Map();let dark=!!card.hassData?.themes?.darkMode;
const label=d=>d?.label||('Deye'+(Number(d?.power)>0?' '+Number(d.power)/1000+' кВт':''));
const caption=d=>d.transport==='modbus-tcp'?'Modbus TCP · '+(d.loggerSerial||d.inverterSerial||d.homeHost||d.apHost||'—'):'SN '+d.serial;
const folderTitle=g=>g.members.map(id=>label(devices.find(d=>d.serial===id))).join(' + ');
const mode=()=>model.groups.find(g=>g.id===model.target)?.display||group?.display||'sum';
function icon(){const holder=node('span',null,'inverter-icon');holder.innerHTML='<svg aria-hidden="true" viewBox="0 0 24 28" fill="none"><rect x="3" y="1.5" width="18" height="24" rx="4" stroke="currentColor" stroke-width="1.6"/><rect x="7" y="6" width="10" height="6" rx="1" stroke="currentColor" stroke-width="1.4"/><path d="M7 17h10M8 21h8M8 26v1M16 26v1" stroke="currentColor" stroke-width="1.5"/></svg>';return holder;}
function closeMenu(focus=false){menu.hidden=true;menu.replaceChildren();menuAnchor?.setAttribute('aria-expanded','false');if(focus&&menuAnchor?.isConnected)menuAnchor.focus();menuTarget=null;menuAnchor=null;}
function positionMenu(){if(!menuAnchor)return;const r=menuAnchor.getBoundingClientRect(),w=240,h=menu.offsetHeight||150;menu.style.left=Math.max(8,Math.min(r.right-w,innerWidth-w-8))+'px';menu.style.top=Math.max(8,Math.min(r.bottom+6,innerHeight-h-8))+'px';}
function menuItem(text,action,checked){const b=node('button',text);b.type='button';b.setAttribute('role',checked==null?'menuitem':'menuitemradio');if(checked!=null)b.setAttribute('aria-checked',String(checked));b.onclick=action;menu.append(b);return b;}
function showMenu(target,anchor){
 if(window.isSimpleMode?.()||selecting)return;closeMenu();menuTarget=target;menuAnchor=anchor;menu.append(node('p',target.kind==='folder'?folderTitle(model.groups.find(g=>g.id===target.id)):label(devices.find(d=>d.serial===target.id)),'inverter-menu-title'));anchor.setAttribute('aria-expanded','true');
 if(target.kind==='device')menuItem(window.uiText?.('Сутності')||'Сутності',()=>{const id=target.id;closeMenu();window.controlUI?.openEntities(id);});
 if(target.kind==='device')menuItem('Об’єднати',()=>{const id=target.id;closeMenu();selecting=true;chosen=new Set([id]);listPanel.open=true;renderList();});
 else{
  menuItem('Як відображати',()=>{const id=target.id;menu.replaceChildren();menuItem('← Як відображати',()=>showMenu(target,anchor));const display=model.groups.find(g=>g.id===id)?.display||'sum';for(const [value,text]of [['separate','Окремо'],['sum','Сума']])menuItem(text,()=>{closeMenu(true);send({action:'display',id,display:value});},display===value);positionMenu();menu.querySelectorAll('button')[1]?.focus();});
  menuItem('Роз’єднати',()=>{closeMenu();send({action:'deleteGroup',id:target.id});});
 }
 menuItem('Перемістити',()=>{menu.replaceChildren();menuItem('← Перемістити',()=>showMenu(target,anchor));const visible=[...$('inverterList').querySelectorAll('.inverter-list-row')],at=visible.findIndex(r=>r.dataset.kind===target.kind&&r.dataset.id===target.id);for(const [step,text]of [['first','На початок'],['left','Ліворуч'],['right','Праворуч']]){const b=menuItem(text,()=>moveTile(target,step));b.disabled=(step==='right'?at===visible.length-1:at<=0);}positionMenu();menu.querySelector('button:not(:disabled)')?.focus();});
 menuItem('Видалити інвертор',()=>{
  if(target.kind==='device'){const id=target.id;closeMenu();window.requestDeleteSavedDevice?.(id);return;}
  const folder=model.groups.find(g=>g.id===target.id);if(!folder)return closeMenu();menu.replaceChildren();menuItem('← Видалити інвертор',()=>showMenu(target,anchor));
  for(const id of folder.members){const d=devices.find(d=>d.serial===id);if(!d)continue;const b=menuItem(label(d)+' · '+caption(d),()=>{closeMenu();window.requestDeleteSavedDevice?.(id,{members:folder.members.length});});b.dataset.userContent='true';}
  positionMenu();menu.querySelectorAll('button')[1]?.focus();
 });
 menu.hidden=false;positionMenu();menu.querySelector('button')?.focus();
}
function selectPhysical(id,slot){closeMenu();if(window.isSimpleMode?.())return;pendingPicker=slot?{serial:id,slot}:null;if(picker.open)picker.close();native('selectDevice',id);}
function openFolder(id){closeMenu();if(!window.isSimpleMode?.())send({action:'selectGroup',id});}
function updateSelection(){const n=chosen.size;$('folderSelectionCount').textContent='Обрано: '+n;$('combineSelected').disabled=busy||n<2;}
function row(kind,id,title,description,count){
 const el=node('div',null,'inverter-list-row');el.dataset.kind=kind;el.dataset.id=id;const hit=node('button',null,'inverter-row-main');hit.type='button';const icons=node('span',null,'inverter-icons');icons.setAttribute('aria-label',inverterCount(count));for(let i=0;i<count;i++)icons.append(icon());const text=node('span',null,'inverter-row-text');text.title=title;hit.setAttribute('aria-label',title+' · '+description);text.append(node('strong',title),node('small',description));hit.append(icons,text);hit.onclick=()=>kind==='folder'?openFolder(id):selectPhysical(id);el.append(hit);
 const gesture={suppress:false};hit.setAttribute('aria-haspopup','menu');hit.setAttribute('aria-expanded','false');hit.setAttribute('aria-description','Натисни, щоб відкрити. Утримуй 3 секунди для меню.');
 hit.onclick=e=>{if(gesture.suppress){e.preventDefault();return;}kind==='folder'?openFolder(id):selectPhysical(id);};
 hit.addEventListener('pointerdown',e=>startTileHold(e,hit,{kind,id},gesture));hit.addEventListener('contextmenu',e=>{e.preventDefault();});hit.addEventListener('dragstart',e=>e.preventDefault());
 hit.addEventListener('keydown',e=>{if(e.key==='ContextMenu'||e.key==='F10'&&e.shiftKey){e.preventDefault();cancelTileHold();gesture.suppress=true;showMenu({kind,id},hit);}else if(e.key==='Enter'||e.key===' ')gesture.suppress=false;});
 hit.setAttribute('aria-pressed',String(kind==='folder'?model.target===id:!model.target&&active===id));
 const more=node('button','⋮','inverter-more');more.type='button';more.setAttribute('aria-label','Меню · '+title);more.setAttribute('aria-haspopup','menu');more.setAttribute('aria-expanded','false');more.onclick=e=>{e.stopPropagation();cancelTileHold();showMenu({kind,id},more);};if(!selecting)el.append(more);
 if(selecting&&kind==='device'){
  hit.hidden=true;const choice=node('label',null,'folder-choice'),check=node('input');check.type='checkbox';check.value=id;check.checked=chosen.has(id);check.setAttribute('aria-label','Обрати '+title);check.onchange=()=>{if(check.checked)chosen.add(id);else chosen.delete(id);updateSelection();};choice.append(check,icons,text);el.prepend(choice);
 }
 return el;
}
function renderList(){
 cancelTileInteraction();const list=$('inverterList'),scroll=list.scrollLeft;list.replaceChildren();const covered=new Set(model.groups.flatMap(g=>g.members));const valid=new Set(devices.filter(d=>!covered.has(d.serial)).map(d=>d.serial));chosen=new Set([...chosen].filter(id=>valid.has(id)));
 if(!selecting)for(const g of model.groups)list.append(row('folder',g.id,folderTitle(g),inverterCount(g.members.length)+' · '+(g.display==='separate'?'Окремо':'Сума'),g.members.length));
 for(const d of devices)if(!covered.has(d.serial))list.append(row('device',d.serial,label(d),caption(d),1));
 if(!list.children.length)list.append(node('p',selecting?'Немає вільних інверторів для об’єднання.':'Додай інвертор через «Нові підключення»','helper'));
 arrange();list.scrollLeft=scroll;
 const selected=model.target?'folder:'+model.target:'device:'+active;
 if(selected!==refreshTarget&&refresh.isConnected&&!refresh.hidden){
  const box=list.getBoundingClientRect(),button=refresh.getBoundingClientRect();
  const tile=refresh.previousElementSibling.getBoundingClientRect();
  if(button.right>box.right)list.scrollLeft+=button.right-box.right;
  if(tile.left<box.left)list.scrollLeft+=tile.left-box.left;
  refreshTarget=selected;
 }
 $('folderSelection').hidden=!selecting;$('folderAddDevice').hidden=true;updateSelection();
}
function clearStack(){for(const tile of tiles.values()){tile.cancelHold?.();tile.row.remove();}tiles.clear();stack.hidden=true;document.body.classList.remove('folder-separate');}
function makeTile(member){
 const row=node('section',null,'folder-tile');row.dataset.serial=member.serial;const title=node('button',null,'folder-tile-name');title.type='button';title.onclick=()=>selectPhysical(member.serial);const live=node('div',null,'folder-tile-screen'),age=node('p',null,'helper folder-tile-age'),c=document.createElement('deye-lcd-tehnika');
 const kw=Number(member.power)/1000;const config={...card.sourceConfig,...card.config,inverter_model:String(kw>0?kw:6),inverter_phases:String(member.phases||1),battery_power_x2:false,lcd_ui_key:'direct-6k'};c.directDeviceId=member.serial;c.setConfig(config);c.automaticAppearance=()=>dark?'dark':'light';c.openDetails=()=>{};c.goToSettingsPage=(id,page)=>{if(id==='device')window.openSavedProfile?.(member.serial);else Object.getPrototypeOf(c).goToSettingsPage.call(c,id,page);};c.openAbout=()=>{};
 const style=node('style');style.textContent='ha-card{display:block;box-shadow:none;border:0;border-radius:20px;overflow:hidden} [data-folder-holding]{filter:drop-shadow(0 0 8px #b6ca8b)} :host([data-simple]) [data-open-appearance],:host([data-simple]) [data-gear]{visibility:hidden!important}';c.shadowRoot.append(style);live.append(c);row.append(title,live,age);stack.append(row);
 const cancel=()=>{},cleanup=()=>{};
 for(const event of ['click','pointerdown','keydown'])c.shadowRoot.addEventListener(event,e=>{if(window.isSimpleMode?.()){e.preventDefault();e.stopImmediatePropagation();}},true);
 return {row,title,age,card:c,cancelHold:cleanup,stopHold:cancel};
}
function updateTile(tile,member){
 const d=devices.find(d=>d.serial===member.serial)||member;tile.title.textContent=label(d);tile.title.disabled=!!window.isSimpleMode?.();tile.card.toggleAttribute('data-simple',!!window.isSimpleMode?.());tile.row.dataset.stale=String(!member.fresh);const vals=member.values||{},states={};
 const state=(id,value,unit)=>{states[id]={entity_id:id,state:value==null?'unavailable':String(value),attributes:unit?{unit_of_measurement:unit}:{}};};
 for(const key of ['pv','grid','battery','load','generator'])state('sensor.direct_'+key,vals[key],'W');state('sensor.direct_soc',vals.soc,'%');state('sensor.direct_grid_voltage',vals.gridVoltage,'V');state('sensor.direct_battery_voltage',vals.batteryVoltage,'V');state('binary_sensor.direct_grid',vals.gridConnected==null?null:vals.gridConnected?'on':'off');state('sensor.direct_status',({0:'Wait',1:'Check',2:'ON',3:'Alarm',4:'Fault'})[vals.stateCode]??null);
 tile.card.directStationsProfile=JSON.stringify([member.profile||'',member.inverterSerial||'']);tile.card.measurementAt=member.at||0;tile.card.updateClock();tile.card.hass={states,themes:{darkMode:dark},config:card.hassData?.config||{},user:{id:'local',is_admin:false}};
 const kw=Number(member.power)/1000;if(kw>0&&tile.card.scale!==kw){tile.card.scale=kw;for(const gauge of Object.values(tile.card.gauges))gauge.maximum.textContent=kw.toFixed(1);}
 tile.age.textContent=(member.ageMs==null?'Очікую дані':Math.floor(member.ageMs/1000)+' с тому'+(member.fresh?'':' · дані застаріли'))+(member.error?' · '+member.error:'');
}
function drawDisplay(){
 if(!group||!model.target){clearStack();return;}const separate=mode()==='separate';document.body.classList.toggle('folder-separate',separate);
 if(!separate){clearStack();return;}stack.hidden=false;const members=group.members||[],ids=new Set(members.map(m=>m.serial));
 for(const [id,tile]of tiles)if(!ids.has(id)){tile.cancelHold();tile.row.remove();tiles.delete(id);}
 for(const member of members){let tile=tiles.get(member.serial);if(!tile){tile=makeTile(member);tiles.set(member.serial,tile);}updateTile(tile,member);}
}
function inverterCount(count){
 const last=count%10,teens=count%100;
 return count+' '+(teens>=11&&teens<=14?'інверторів':last===1?'інвертор':last>=2&&last<=4?'інвертори':'інверторів');
}
function groupMemberName(member){
 const device=devices.find(d=>d.serial===member.serial)||member;
 const name=label(device);
 return (group?.members||[]).filter(m=>label(devices.find(d=>d.serial===m.serial)||m)===name).length>1?name+' (SN '+member.serial+')':name;
}
window.groupMemberName=groupMemberName;
function groupHeading(data){const folder=model.groups.find(g=>g.id===data.group);$('deviceHeading').textContent=folder?folderTitle(folder):data.label;$('compactSerial').textContent='Сума · '+data.available+'/'+data.total;$('deviceModel').textContent='Потужності — сума · SOC — середнє';$('loggerSerial').textContent=data.power==null?'Сумарний номінал невідомий':'Сумарний номінал '+data.power/1000+' кВт';$('profileSummary').textContent='Показники учасників';window.updateGroupFreshness();}
window.groupFreshnessMillis=()=>group?.ageLimitMs||15000;window.updateGroupFreshness=()=>{
 if(!group||!model.target)return;const elapsed=Math.max(0,Date.now()-groupReceivedAt),limit=group.ageLimitMs||15000;
 const members=group.members||[],waiting=members.filter(m=>m.ageMs==null||m.ageMs+elapsed>(m.ageLimitMs||limit));
 for(const member of members){const tile=tiles.get(member.serial);if(tile)tile.row.dataset.stale=String(waiting.includes(member));}
 const age=lastSum?(lastSum.maxAgeMs??Math.max(0,groupReceivedAt-lastSum.at))+elapsed:null;
 const stale=!group.complete||waiting.length>0||age==null||age>limit;
 const count=(members.length?members.length-waiting.length:group.available)+'/'+group.total;
 const missing=waiting.map(groupMemberName).join(', ');
 const partial='Неповні дані · '+count+(missing?' · не відповідає: '+missing:'');
 $('screenHost').dataset.stale=String(stale);$('screenHost').dataset.delayed=String(stale&&!!lastSum);
 $('lastUpdated').textContent=stale?partial:Math.floor(age/1000)+' с тому';
 const message=stale?(lastSum?'Остання повна сума':'Очікую інвертори')+' · '+partial:'';
 $('transportNotice').hidden=!message;$('transportNotice').textContent=message;$('statusText').textContent=message||'Група · дані '+group.available+'/'+group.total;$('connectionStatus').dataset.kind=stale?'reconnecting':'connected';
};
window.currentGroup=()=>group&&model.target?group:null;
window.onCollections=data=>{collectionsReady=true;model=data;if(!model.target||group&&group.group!==model.target){group=null;lastSum=null;clearStack();}if(menuTarget?.kind==='folder'&&!model.groups.some(g=>g.id===menuTarget.id))closeMenu();renderList();drawDisplay();};
wrap('onSavedDevices',data=>{devicesReady=true;devices=data.devices||[];if(data.selected&&!model.target)active=String(data.selected);renderList();drawDisplay();});
wrap('onActiveDevice',data=>{active=String(data.serial||'');if(!active.startsWith('group:')){group=null;lastSum=null;clearStack();if(pendingPicker&&pendingPicker.serial!==active)pendingPicker=null;}renderList();});
window.onGroupSelected=data=>{
 const sameGroup=group?.group===data.group;cancelTileInteraction();if(picker.open)picker.close();if(!sameGroup){clearStack();lastSum=null;}group=data;groupReceivedAt=Date.now();model.target=data.group;active=data.serial;pendingPicker=null;
 if(!sameGroup){window.onActiveDevice?.({serial:data.serial,host:'',mode:'home',profile:'group',label:data.label,transport:'v5'});
 window.onDeviceInfo?.({...data,profileLabel:'Сума',choice:'manual',source:'Показники учасників',mod:0,mppts:0,houseName:'Сума учасників'});}
 groupHeading(data);renderList();drawDisplay();
};
window.onGroupTelemetry=data=>{if(data.group!==model.target)return;const received=Date.now();if(lastSum&&!!lastSum.batteryX2!==!!data.batteryX2){if(typeof lastSum.battery==='number')lastSum={...lastSum,battery:lastSum.battery*(data.batteryX2?2:1)/(lastSum.batteryX2?2:1),batteryX2:!!data.batteryX2};}if(lastSum&&!data.complete){lastSum={...lastSum,maxAgeMs:(lastSum.maxAgeMs??Math.max(0,groupReceivedAt-lastSum.at))+Math.max(0,received-groupReceivedAt)};}group=data;groupReceivedAt=received;if(data.complete)lastSum={...data};window.onTelemetry?.(data.complete?data:lastSum?{...lastSum,complete:false}:data);groupHeading(data);drawDisplay();};
window.onGroupClosed=()=>{cancelTileInteraction();group=null;lastSum=null;clearStack();};
window.onCollectionEmpty=()=>{active='';window.onActiveDevice?.({serial:'',mode:'home',label:'Deye'});};
window.onChooseGroupMember=()=>{if(!group||window.isSimpleMode?.())return;const list=$('folderMemberChoices');list.replaceChildren();for(const m of group.members||[]){const b=node('button',label(devices.find(d=>d.serial===m.serial)||m),'secondary full');b.type='button';b.onclick=()=>selectPhysical(m.serial);list.append(b);}if(!picker.open)picker.showModal();};
window.onCollectionResult=result=>{busy=false;if(result.ok){$('folderError').textContent='';if(result.action==='combine'){selecting=false;chosen.clear();}}else{$('folderError').textContent=result.error||'Не вдалося зберегти';window.onNotice?.(result.error);}renderList();};
wrap('onConnectionStatus',info=>{if(info.kind==='connected'&&pendingPicker&&!group&&active===pendingPicker.serial){const pending=pendingPicker;pendingPicker=null;window.openDirectPowerPicker?.(pending.slot);}});
wrap('onSystemTheme',value=>{dark=!!value;drawDisplay();});
matchMedia('(prefers-color-scheme: dark)').addEventListener('change',e=>{if(window.directThemeState().nativeKnown)return;dark=window.directThemeDark();drawDisplay();});
wrap('onSimpleMode',info=>{cancelTileInteraction();listPanel.hidden=!!info.enabled;if(info.enabled){if(picker.open)picker.close();for(const tile of tiles.values())tile.stopHold();}drawDisplay();});
wrap('onAppPaused',()=>{cancelTileInteraction();pendingPicker=null;for(const tile of tiles.values()){tile.stopHold();tile.card.closeAppearance(false);}});
$('combineSelected').onclick=()=>{if(busy||chosen.size<2)return;busy=true;updateSelection();send({action:'combine',members:[...chosen]});};
$('cancelCombine').onclick=()=>{selecting=false;chosen.clear();$('folderError').textContent='';renderList();};
$('folderAddDevice').onclick=()=>{closeMenu();$('addDevice').click();};$('closeFolderMember').onclick=()=>picker.close();
listPanel.addEventListener('toggle',()=>{if(!listPanel.open){cancelTileInteraction();if(selecting){selecting=false;chosen.clear();renderList();}}});
for(const id of ['navMain','navTools','navAbout'])$(id).addEventListener('click',cancelTileInteraction,{capture:true});
document.addEventListener('pointerdown',e=>{if(!menu.hidden&&!e.composedPath().includes(menu)&&!e.composedPath().includes(menuAnchor))closeMenu();},true);
menu.addEventListener('keydown',e=>{if(e.key==='Escape'){e.preventDefault();closeMenu(true);}else if(['ArrowDown','ArrowUp','Home','End'].includes(e.key)){e.preventDefault();const buttons=[...menu.querySelectorAll('button')],at=buttons.indexOf(document.activeElement);buttons[e.key==='Home'?0:e.key==='End'?buttons.length-1:e.key==='ArrowDown'?(at+1)%buttons.length:(at+buttons.length-1)%buttons.length]?.focus();}});
window.addEventListener('scroll',()=>closeMenu(),{passive:true});window.addEventListener('resize',()=>closeMenu());
const originalProfile=$('profileSummary').onclick;$('profileSummary').onclick=()=>group?window.onChooseGroupMember():originalProfile?.();
window.registerDirectBack(()=>{if(holding){cancelTileInteraction();return true;}if(!menu.hidden){closeMenu(true);return true;}if(picker.open){picker.close();return true;}if(document.querySelector('dialog[open]'))return false;for(const tile of tiles.values())if(!tile.card.appearanceDialog.hidden){tile.card.closeAppearance(false);return true;}if(!card.appearanceDialog.hidden||!card.settingsScreen.hidden)return false;if(selecting){selecting=false;chosen.clear();renderList();return true;}return false;});
renderList();native('getCollections');
})();

window.initGroupSources=function(){
const $=id=>document.getElementById(id),native=(name,...args)=>window.Native?.[name]?.(...args),make=(tag,text,cls)=>{const el=document.createElement(tag);if(text!=null)el.textContent=text;if(cls)el.className=cls;return el;};
const wrap=window.listenDirect;
const names={pv:'Сонце',grid:'Мережа',battery:'АКБ',load:'Навантаження'};
function dialog(id,title){const d=make('dialog');d.id=id;const header=make('div',null,'dialog-header'),h=make('h2',title),close=make('button','×','close');h.id=id+'Title';d.setAttribute('aria-labelledby',h.id);close.type='button';close.setAttribute('aria-label','Закрити');header.append(h,close);d.append(header);document.body.append(d);return{d,header,h,close};}
const source=dialog('groupSourcesDialog','Джерела показників'),sourceHint=make('p',null,'helper'),sourceSearch=make('input'),sourceList=make('div',null,'group-source-list'),allButton=make('button','Усі сутності профілів','secondary full'),x2label=make('label',null,'check-line'),x2=make('input');
sourceSearch.type='search';sourceSearch.placeholder='Пошук сутності';sourceSearch.setAttribute('aria-label','Пошук сутності');x2.type='checkbox';x2label.append(x2,make('span','Потужність АКБ ×2'));source.d.append(sourceHint,x2label,sourceSearch,sourceList,allButton);
let sourceState=null,sourceData=null,sourceTicket=0,sourceBusy='',lastSourceRefresh=0;
function closeSources(){if(sourceState)native('closeGroupSources',sourceState.request);sourceState=null;sourceData=null;sourceBusy='';if(source.d.open)source.d.close();for(const c of document.querySelectorAll('deye-lcd-tehnika'))c.removeAttribute('data-group-source');}
source.close.onclick=closeSources;source.d.addEventListener('cancel',e=>{e.preventDefault();closeSources();});
function refreshSources(){if(!sourceState)return;native('groupSources',sourceState.group,sourceState.slot,sourceState.request,sourceState.all);lastSourceRefresh=Date.now();}
window.openGroupPowerPicker=(slot,member)=>{const g=window.currentGroup?.();if(!g||window.isSimpleMode?.()||!names[slot])return;closeSources();sourceState={group:g.group,slot,request:++sourceTicket,all:false,member};sourceSearch.value='';source.h.textContent=names[slot]+' · джерела інверторів';sourceHint.textContent='Вибери джерело окремо для кожного учасника. Непрочитані значення з’являться після вибору та нового опитування.';sourceList.replaceChildren();x2label.hidden=slot!=='battery'||!!member;x2.checked=!!g.batteryX2;source.d.showModal();refreshSources();};
function chooseSource(member,entity){if(!sourceState||sourceBusy)return;sourceBusy=member.id;renderSources();native('selectGroupSource',JSON.stringify({...sourceState,device:member.id,profile:member.profile,entity}));}
function renderSources(){if(!sourceState||!sourceData)return;const scroll=sourceList.scrollTop,q=sourceSearch.value.trim().toLocaleLowerCase('uk');sourceList.replaceChildren();
 for(const m of (sourceData.members||[]).filter(m=>!sourceState.member||m.id===sourceState.member)){const section=make('section',null,'group-source-member');section.dataset.device=m.id;const h=make('h3',(m.label||'Інвертор')+' · '+m.id),p=make('button','Профіль · '+(m.profile||'очікування'),'text-button');p.type='button';p.onclick=()=>window.openSavedProfile(m.id);section.append(h,p);
  const auto=make('button','Автоматичне джерело','secondary full');auto.type='button';auto.disabled=!!sourceBusy||!m.rows?.length;auto.setAttribute('aria-pressed',String(!m.selected));auto.onclick=()=>chooseSource(m,'');section.append(auto);
  const rows=(m.rows||[]).filter(r=>!q||[r.name,r.group,r.id].some(v=>String(v||'').toLocaleLowerCase('uk').includes(q))).sort((a,b)=>(a.recommended??4)-(b.recommended??4));
  for(const row of rows){const b=make('button',null,'house-entity');b.type='button';b.dataset.id=row.id;b.disabled=!!sourceBusy||!row.selectable;b.setAttribute('aria-pressed',String(row.id===m.selected));const value=typeof row.value==='number'?new Intl.NumberFormat('uk-UA',{maximumFractionDigits:2}).format(row.value)+(row.unit?' '+row.unit:''):'—';b.append(make('strong',(row.group?row.group+' · ':'')+row.name),make('span',value),make('small',row.status==='ok'?'Отримано з інвертора':row.selectable?'Буде прочитано після вибору':'Недоступна сутність'));b.onclick=()=>chooseSource(m,row.id);section.append(b);}
  if(!rows.length)section.append(make('p',m.error||'Немає збігів або очікую ідентифікацію інвертора','helper'));sourceList.append(section);
 }sourceList.scrollTop=scroll;x2.checked=!!sourceData.batteryX2;allButton.hidden=!!sourceState.all;
}
sourceSearch.oninput=renderSources;allButton.onclick=()=>{if(sourceState){sourceState.all=true;refreshSources();}};
x2.onchange=()=>{if(!sourceState)return;native('collections',JSON.stringify({action:'batteryX2',id:sourceState.group,enabled:x2.checked}));};
window.onGroupSources=data=>{if(!source.d.open||!sourceState||data.group!==sourceState.group||data.slot!==sourceState.slot||data.request!==sourceState.request)return;sourceData=data;renderSources();};
window.onGroupSourceSelected=data=>{if(!sourceState||data.group!==sourceState.group||data.request!==sourceState.request)return;sourceBusy='';if(!data.ok)window.onNotice?.(data.error||'Не вдалося зберегти');else sourceHint.textContent='Збережено. Очікую нове читання обраного показника.';renderSources();};
wrap('onGroupTelemetry',()=>{if(sourceState&&Date.now()-lastSourceRefresh>1000&&!sourceBusy)refreshSources();});
wrap('onCollections',data=>{if(sourceState&&data.target!==sourceState.group)closeSources();});wrap('onGroupSelected',closeSources);wrap('onGroupClosed',closeSources);wrap('onAppPaused',closeSources);wrap('onActiveDevice',data=>{if(sourceState&&data.serial!=='group:'+sourceState.group)closeSources();});
for(const id of ['navMain','navTools','navAbout'])$(id).addEventListener('click',closeSources);
window.closeGroupSourceDialog=()=>{if(!source.d.open)return false;closeSources();return true;};
};
