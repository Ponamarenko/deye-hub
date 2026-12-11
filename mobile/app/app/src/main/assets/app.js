/* One resolved system theme for every LCD instance. Manual choices remain local preferences. */
(()=>{'use strict';
 const media=window.matchMedia?.('(prefers-color-scheme: dark)');let known=false,night=!!media?.matches;
 window.directThemeState=()=>({nativeKnown:known,nativeDark:night,webviewDark:!!media?.matches,source:known?'android':'webview'});
 window.directThemeDark=()=>night;
 window.acceptDirectAndroidTheme=value=>{known=true;night=!!value;};
 window.acceptDirectWebTheme=value=>{if(known)return false;night=!!value;return true;};
 const Card=customElements.get('deye-lcd-tehnika');Card.prototype.automaticAppearance=function(){return night?'dark':'light';};
})();

// Dispatch each native callback once. Features subscribe in their startup order.
window.directBackHandlers=[];
window.registerDirectBack=handler=>{
 if(!window.directBackHandlers.length){const base=window.handleBack;window.handleBack=()=>{for(const fn of window.directBackHandlers)if(fn())return true;return base?.()||false;};}
 window.directBackHandlers.unshift(handler);
};
window.listenDirect = (()=>{
 const events=new Map();
 return function listen(name,listener,before=false){
  let entry=events.get(name);
  if(!entry){
   entry={primary:window[name],before:[],after:[]};events.set(name,entry);
   const dispatch=(...args)=>{
    for(const fn of entry.before)fn(...args);
    const value=entry.primary?.(...args);
    for(const fn of entry.after)fn(...args);
    return value;
   };
   Object.defineProperty(window,name,{configurable:true,get:()=>dispatch,set:fn=>{entry.primary=fn;}});
  }
  (before?entry.before:entry.after).push(listener);
 };
})();
/* Android shell around Deye LCD ТЕХНіКА. The renderer receives local telemetry only. */
(() => {
  'use strict';
  const $=id=>document.getElementById(id);
  const native=(method,...args)=>{if(window.Native && typeof Native[method]==='function')Native[method](...args);else notice('Ця дія доступна у встановленому застосунку');};
  const Card=customElements.get('deye-lcd-tehnika');
  window.originalLcdSettings={goToSettingsPage:Card.prototype.goToSettingsPage,openSettings:Card.prototype.openSettings,backFromSettings:Card.prototype.backFromSettings,closeSettings:Card.prototype.closeSettings,renderSettings:Card.prototype.renderSettings};
  const inDevelopment=()=>{if(!$('developmentDialog').open)$('developmentDialog').showModal();};
  Card.prototype.checkForUpdate=function(){};
  Card.prototype.openDetails=inDevelopment;
  Card.prototype.goToSettingsPage=inDevelopment;
  Card.prototype.openAbout=inDevelopment;
  Card.prototype.canEditSettings=()=>false;
  Card.prototype.applySettings=inDevelopment;
  Card.prototype.cycleAutoAppearance=function(){this.visualPreferences={...this.visualPreferences,lcd_appearance:'auto',lcd_auto_source:'device'};this.saveVisualPreferences();};
  const originalRenderAppearance=Card.prototype.renderAppearance;
  Card.prototype.renderAppearance=function(){
    originalRenderAppearance.call(this);
    const hint=this.appearanceDialog.querySelector('[data-auto-hint]');if(hint)hint.textContent=this.visualConfig().lcd_appearance==='auto'?this.t('by phone theme','за темою телефона'):'';
    const auto=this.appearanceDialog.querySelector('[data-visual-value="auto"]');if(auto){auto.setAttribute('aria-label','Авто · за темою телефона');auto.setAttribute('title','За темою телефона');}
    this.appearanceDialog.querySelector('.ap-dots')?.remove();
    const version=this.appearanceDialog.querySelector('.ap-version');if(version)version.textContent='Alpha 0.9.26';
  };
  Card.prototype.updateClock=function(){
    if(!this.clock)return;const at=Number(this.measurementAt);if(!(at>0)){this.clock.textContent='—';if(this.weekday)this.weekday.textContent='';return;}
    const zone=this.hassData?.config?.time_zone||Intl.DateTimeFormat().resolvedOptions().timeZone;
    const parts=Object.fromEntries(new Intl.DateTimeFormat('en-US',{timeZone:zone,month:'2-digit',day:'2-digit',year:'numeric',hour:'2-digit',minute:'2-digit',second:'2-digit',hourCycle:'h23'}).formatToParts(new Date(at)).map(p=>[p.type,p.value]));
    this.clock.textContent=parts.month+'/'+parts.day+'/'+parts.year+'  '+parts.hour+':'+parts.minute+':'+parts.second;
    if(this.weekday){const day=new Intl.DateTimeFormat(this.config?.language==='en'?'en-US':'uk-UA',{timeZone:zone,weekday:'short'}).format(new Date(at));this.weekday.textContent=day[0].toUpperCase()+day.slice(1);}this.clockZone=zone;
  };
  const originalSaveVisual=Card.prototype.saveVisualPreferences;
  Card.prototype.saveVisualPreferences=function(){originalSaveVisual.call(this);window.onAppVisualChanged?.(this);};
  const originalReset=Card.prototype.resetVisualPreferences;
  Card.prototype.resetVisualPreferences=function(){originalReset.call(this);this.setVisualPreference('lcd_auto_source','device');};
  const config={...Card.getStubConfig(),inverter_model:'6',inverter_phases:'1',lcd_ui_key:'direct-6k',lcd_auto_source:'device',battery_power_x2:false,
    pv_power:'sensor.direct_pv',grid_power:'sensor.direct_grid',battery_power:'sensor.direct_battery',load_power:'sensor.direct_load',
    battery_soc:'sensor.direct_soc',grid_connected:'binary_sensor.direct_grid',inverter_status:'sensor.direct_status',
    grid_voltage:'sensor.direct_grid_voltage',battery_voltage:'sensor.direct_battery_voltage',generator_power:'sensor.direct_generator'};
  const card=document.createElement('deye-lcd-tehnika');
  window.directCard=card;
  let dark=window.directThemeDark();
  let lastAt=0,connection='idle';
  const freshness=()=>Math.max(15000,(window.getDevicePollSeconds?.(activeSerial)||6)*1000+9000);
  let mode='home',homeHost='',apHost='10.10.100.254',formTransport='v5',activeTransport='v5',activeLoggerSerial='',formDeviceId='';
  let savedDevices=[],activeSerial='',deviceInfo=null,awaitingTelemetry=false,pendingConnectSerial='',connectNavigate=false;
  let savedDevicesLoaded=false;
  let pendingDeleteSerial='',serialHost='',activeHost='',serialCorrection=null;
  let lanItems=[],wifiItems=[],search=null,choice=null,searchSequence=0,pendingAp=null;
  let userConnectAt=0,userConnectHost='';
  const directResults=document.createElement('section');directResults.id='directResults';directResults.hidden=true;directResults.setAttribute('aria-label','Напряму до логера');$('modeHelp').before(directResults);
  function presentChoice(inline){
    const dialog=$('choiceDialog');if(inline&&dialog.open)dialog.close();
    const from=inline?dialog:directResults,to=inline?directResults:dialog;while(from.firstChild)to.append(from.firstChild);
    directResults.hidden=!inline;if($('directOptions')){$('directOptions').hidden=!inline;$('directProtocol').value=formTransport;}$('connectionDialog').dataset.direct=String(inline);
    $('closeChoice').textContent=inline?'‹':'×';$('closeChoice').setAttribute('aria-label',inline?'Назад':'Закрити вибір');
    if(inline){if(!$('connectionDialog').open)$('connectionDialog').showModal();}else if(choice&&!dialog.open)dialog.showModal();
    $('directConnection').setAttribute('aria-pressed',String(inline));
    if(inline){$('transportV5').setAttribute('aria-pressed','false');$('transportTcp').setAttribute('aria-pressed','false');}
  }
  function searchVisible(){return $('choiceDialog').open||!directResults.hidden;}
  const directOptions=document.createElement('details');directOptions.id='directOptions';directOptions.hidden=true;
  directOptions.innerHTML='<summary>Параметри прямого підключення</summary><div class="direct-protocol" role="group" aria-label="Протокол"><button id="directV5" class="secondary" type="button" aria-pressed="true">SolarMan V5</button><button id="directTcp" class="secondary" type="button" aria-pressed="false">Modbus TCP</button></div><label hidden>Протокол<select id="directProtocol" hidden><option value="v5">SolarMan V5</option><option value="modbus-tcp">Modbus TCP</option></select></label><button id="directManual" class="secondary full" type="button">Ввести IP та параметри вручну</button>';
  directResults.after(directOptions);
  for(const [id,value]of [['directV5','v5'],['directTcp','modbus-tcp']])$(id).onclick=()=>{$('directProtocol').value=value;$('directProtocol').onchange();};
  $('directProtocol').onchange=()=>{const next=$('directProtocol').value;$('directV5').setAttribute('aria-pressed',String(next==='v5'));$('directTcp').setAttribute('aria-pressed',String(next==='modbus-tcp'));setTransport(next);$('port').value=next==='v5'?8899:502;switchMode('ap');$('directConnection').setAttribute('aria-pressed','true');$('transportV5').setAttribute('aria-pressed','false');$('transportTcp').setAttribute('aria-pressed','false');if(search?.stage==='ip')startSearch('ip');};
  $('directManual').onclick=()=>{rememberSearch();if(choice)closeChoice(false);$('host').value=apHost;switchMode('ap');updateConnectButton();window.openConnectionParameters?.(true);};

  const revision={host:0,serial:0};
  const profiles=window.SOLARMAN_PROFILES||[];
  for(const p of profiles){const option=document.createElement('option');option.value=p.id;option.textContent=p.label;$('profileSelect').append(option);}
  function profileOptions(recommended=''){
    for(const option of $('profileSelect').options){if(option.value==='auto')continue;const p=profiles.find(p=>p.id===option.value);if(p)option.textContent=(option.value===recommended?'★ Рекомендовано · ':'')+p.label;}
    syncPickers();
  }
  function savedCaption(d){return d.transport==='modbus-tcp'?'Modbus TCP · '+(d.loggerSerial?'SN '+d.loggerSerial:(d.mode==='ap'?d.apHost:d.homeHost)||d.host||'—'):'SN '+d.serial;}
  function compactCaption(){return activeTransport==='modbus-tcp'?(activeLoggerSerial?'SN '+activeLoggerSerial:'Modbus TCP'):'SN '+(activeSerial||'—');}
  function setTransport(value,defaults=false){
    formTransport=value==='modbus-tcp'?'modbus-tcp':value==='board'?'board':value==='mqtt'?'mqtt':value==='inverter-direct'?'inverter-direct':'v5';$('connectionTransport').value=formTransport;const tcp=formTransport==='modbus-tcp';const extra=formTransport==='board'||formTransport==='mqtt'||formTransport==='inverter-direct';$('transportV5').setAttribute('aria-pressed',String(!tcp&&!extra));$('transportTcp').setAttribute('aria-pressed',String(tcp));const tb=$('transportBoard');if(tb)tb.setAttribute('aria-pressed',String(formTransport==='board'));const tm=$('transportMqtt');if(tm)tm.setAttribute('aria-pressed',String(formTransport==='mqtt'));$('tcpActions').hidden=!tcp;$('findInverter').hidden=tcp;$('connectionSaved').hidden=tcp;
    const mqtt=formTransport==='mqtt';
    $('serial').required=!tcp;$('serial').inputMode=(tcp||mqtt)?'text':'numeric';$('serial').maxLength=mqtt?128:tcp?64:10;$('serial').placeholder=mqtt?'Client ID плати, наприклад deyehub-1a2b':tcp?'Необов’язково, наприклад D123456789AB':'Введи SN або натисни лупу';
    $('serialLabel').textContent=mqtt?'Device ID · тема <префікс>/<id>/telemetry':tcp?'SN логера · необов’язково':'Серійний номер логера · SN';$('serialHint').textContent=mqtt?'Ідентифікатор плати: з QR-коду або введи вручну.':tcp?'Для назви збереженого пристрою. Для обміну Modbus TCP не потрібний.':'З наклейки або назви AP_…';$('serialLookupActions').hidden=tcp;$('snSearchButton').hidden=tcp;$('snSearchButton').disabled=tcp;$('loggerSetupButton').hidden=!tcp;$('loggerSetupInForm').hidden=!tcp;
    $('manualConnectionTitle').textContent=tcp?'Ввести IP та параметри Modbus TCP':'Ввести IP та SN вручну';$('transportHelp').textContent=tcp?'IP, порт і Unit ID — як у робочому підключенні HA. Типовий порт 502; у вашому логері може бути 8899.':'Для логерів SolarMan V5 потрібен числовий серійний номер.';
    if(defaults){$('port').value=tcp?502:8899;formDeviceId='';resetSearch();}updateConnectButton();
  }
  $('connectionTransport').onchange=()=>setTransport($('connectionTransport').value,true);$('transportV5').onclick=()=>{switchMode('home');setTransport('v5',true);};$('transportTcp').onclick=()=>{switchMode('home');setTransport('modbus-tcp',true);};
  window.connectionIdentityCaption=id=>String(id)===activeSerial?compactCaption():String(id).startsWith('tcp:')?'Modbus TCP':'SN '+id;
  function clearTelemetry(){lastAt=0;card.measurementAt=0;card.updateClock();for(const key of Object.keys(states))state(key,null);refreshCard();$('screenHost').dataset.stale='true';updateFreshness();}
  function profileForSerial(){
    if(formTransport==='modbus-tcp')return;
    const device=savedDevices.find(d=>d.serial===(formTransport==='modbus-tcp'?formDeviceId:$('serial').value.trim()));
    $('profileSelect').value=device?.profile||'auto';$('deviceLabel').value=device?.label||'';
    if(deviceInfo?.serial!==$('serial').value.trim()){$('detectedInfo').hidden=true;profileOptions();$('profileHint').textContent='Рекомендація з’явиться після з’єднання. Можна обрати профіль вручну.';}
  }
  function applyConnection(info){
    closeSerialCorrection();resetSearch();connection='idle';activeHost=info.host||'';serialHost=info.host||'';
    activeSerial=String(info.serial||'');card.directStationsContext=JSON.stringify([activeSerial,info.profile||'',info.inverterSerial||'']);activeTransport=info.transport||'v5';activeLoggerSerial=info.loggerSerial??(activeTransport==='v5'?activeSerial:'');formDeviceId=activeTransport==='modbus-tcp'?activeSerial:'';setTransport(activeTransport);$('compactSerial').textContent=compactCaption();deviceInfo=null;if(awaitingTelemetry)pendingConnectSerial=activeSerial;
    $('serial').value=activeLoggerSerial;$('port').value=info.port||8899;$('slave').value=info.slave??1;
    homeHost=info.homeHost??(info.mode==='ap'?'':info.host)??'';apHost=info.apHost||(info.mode==='ap'?info.host:'10.10.100.254');
    $('host').value=homeHost;mode='home';switchMode(info.mode==='ap'?'ap':'home');
    $('profileSelect').value=info.profile||'auto';$('deviceLabel').value=info.label||'';$('detectedInfo').hidden=true;profileOptions();$('profileHint').textContent='Рекомендація з’явиться після з’єднання. Можна обрати профіль вручну.';
    $('deviceSelect').value=activeSerial;syncPickers();
    $('deviceHeading').textContent=info.label||'Deye';$('deviceModel').textContent=activeSerial?compactCaption():'Лише читання · локально';
    $('profileSummary').textContent='Профіль інвертора · '+(profiles.find(p=>p.id===info.profile)?.label||'Автоматично');
    clearTelemetry();
  }
  window.onActiveDevice=applyConnection;
  function renderSavedDevices(){
    const list=$('savedDeviceList');list.replaceChildren();
    if(!savedDevices.length){const empty=document.createElement('p');empty.className='helper';empty.textContent='Додай інвертор через «Нові підключення»';list.append(empty);return;}
    for(const device of savedDevices){
      const row=document.createElement('div');row.className='saved-device-row';
      const name=document.createElement('strong');const kw=Number(device.power)/1000;
      name.textContent=device.label||('Deye'+(kw>0?' '+kw+' кВт':''));
      const description=document.createElement('small');description.textContent=savedCaption(device)+' · '+(device.mode==='ap'?device.apHost:device.homeHost)+(device.serial===activeSerial?' · активний':'');
      const remove=document.createElement('button');remove.type='button';remove.textContent='Видалити';remove.dataset.serial=device.serial;
      remove.setAttribute('aria-label','Видалити '+name.textContent+' · '+savedCaption(device));
      remove.onclick=()=>requestDeleteSavedDevice(device.serial);
      row.append(name,description,remove);list.append(row);
    }
  }
  function requestDeleteSavedDevice(id,context={}){
    if(window.isSimpleMode?.())return false;
    const device=savedDevices.find(d=>d.serial===id);if(!device){notice('Цього інвертора вже немає у списку');return false;}
    pendingDeleteSerial=id;$('confirmDeleteDevice').disabled=false;
    const name=device.label||('Deye'+(Number(device.power)>0?' '+Number(device.power)/1000+' кВт':''));
    const en=document.documentElement.lang==='en';let detail=name+'\n'+savedCaption(device);
    if(context.members===2)detail+='\n'+(en?'The group will be ungrouped. The other inverter stays saved.':'Групу буде роз’єднано. Другий інвертор залишиться у списку.');
    else if(context.members>2)detail+='\n'+(en?'Only this inverter will be removed from the group.':'З групи буде вилучено лише цей інвертор.');
    $('deleteDeviceText').textContent=detail;window.recordUiEvent?.('device.delete_prompt',{device:id,phase:'confirmation'});
    if(!$('deleteDeviceDialog').open)$('deleteDeviceDialog').showModal();return true;
  }
  window.requestDeleteSavedDevice=requestDeleteSavedDevice;
  window.onSavedDevices=info=>{
    savedDevices=info.devices||[];savedDevicesLoaded=true;updateMonitorView();$('deviceSelect').replaceChildren();
    const selected=info.selected??activeSerial;
    if(!savedDevices.some(d=>d.serial===selected)){const o=document.createElement('option');o.value='';o.textContent=savedDevices.length?'Обери інвертор':'Додай перший інвертор';$('deviceSelect').append(o);}
    for(const d of savedDevices){const o=document.createElement('option');o.value=d.serial;const kw=Number(d.power)/1000;o.textContent=(d.label||('Deye'+(kw>0?' '+kw+' кВт':'')))+' · '+savedCaption(d);$('deviceSelect').append(o);}
    $('deviceSelect').value=selected;renderSavedDevices();syncPickers();if(['ip','all'].includes(choice?.kind))renderChoice();
  };
  window.onDeviceRemoved=result=>{
    $('confirmDeleteDevice').disabled=false;
    if(!result.removed){notice(result.error||'Не вдалося видалити інвертор');return;}
    savedDevices=savedDevices.filter(d=>d.serial!==result.serial);pendingDeleteSerial='';
    if($('deleteDeviceDialog').open)$('deleteDeviceDialog').close();
    if(result.active){
      awaitingTelemetry=false;pendingConnectSerial='';
      applyConnection({serial:'',host:'',homeHost:'',apHost:'10.10.100.254',mode:'home',profile:'auto',label:'',port:8899,slave:1});
      resetSearch();
      if($('devicesDialog').open)$('devicesDialog').close();
      if(!savedDevices.length&&$('connectionDialog').open)$('connectionDialog').close();
      if(savedDevices.length&&!$('connectionDialog').open)$('connectionDialog').showModal();
    }
    window.onSavedDevices({devices:savedDevices,selected:activeSerial});notice('Інвертор видалено зі збережених');
  };
  window.onDeviceInfo=info=>{
    if(activeSerial && info.serial!==activeSerial)return;
    if(deviceInfo && ((deviceInfo.profile && info.profile && deviceInfo.profile!==info.profile) || (deviceInfo.inverterSerial && info.inverterSerial && deviceInfo.inverterSerial!==info.inverterSerial)))clearTelemetry();
    deviceInfo=info;card.directStationsContext=JSON.stringify([info.serial,info.profile||'',info.inverterSerial||'']);activeSerial=info.serial;activeTransport=info.transport||'v5';activeLoggerSerial=info.loggerSerial??(activeTransport==='v5'?activeSerial:'');$('compactSerial').textContent=compactCaption();if(info.host)activeHost=info.host;
    const kw=Number(info.power)/1000;
    config.inverter_model=String(kw>0?kw:6);config.inverter_phases=String(info.phases);config.lcd_ui_key='direct-6k';
    card.setConfig(config);
    // The gauge maximum represents this one inverter's profile nominal power.
    if(kw>0){card.scale=kw;for(const gauge of Object.values(card.gauges))gauge.maximum.textContent=kw.toFixed(1);}
    const title=info.label||'Deye';$('deviceHeading').textContent=title;
    if(kw>0){const span=document.createElement('span');span.textContent=kw+' кВт';$('deviceHeading').append(' ',span);}
    $('loggerSerial').textContent=activeTransport==='modbus-tcp'?'Modbus TCP · SN логера '+(activeLoggerSerial||'не вказаний'):'Логер SN '+(activeSerial||'—');
    $('deviceModel').textContent=(info.inverterSerial?'Інвертор SN '+info.inverterSerial:'Логер SN '+info.serial);
    $('profileSummary').textContent=info.profileLabel+' · '+(info.choice==='auto'?'автоматично':'вручну');
    if(formTransport==='v5'&&$('serial').value.trim()!==info.serial)return;
    profileOptions(info.recommended);
    const detected='Тип '+info.deviceType+' · '+info.phases+' ф. · '+info.mppts+' MPPT'+(kw>0?' · номінал профілю '+kw+' кВт':'');
    $('detectedInfo').textContent=detected+'\n'+info.source+' · mod '+info.mod;$('detectedInfo').hidden=false;
    $('profileHint').textContent=info.recommended?'★ Рекомендація за типом: '+(profiles.find(p=>p.id===info.recommended)?.label||info.recommended)+'. Можна обрати інший профіль вручну.':'Автоматичної рекомендації немає. Застосовано твій ручний вибір.';
  };
  function updateApHint(){
    const sn=$('serial').value.trim();
    $('apNetworkHint').textContent='У налаштуваннях телефона обери '+(sn?'AP_'+sn:'AP_… свого логера')+' та введи пароль з наклейки. Потім повернись у застосунок.';
  }
  function formValid(){
    const mqtt=window.__deyeFormTransport==='mqtt'||formTransport==='mqtt';
    const tcp=formTransport==='modbus-tcp';
    const rawHost=$('host').value.trim();
    const ip=mqtt?rawHost.replace(/^(?:mqtts?|tcp|ssl):\/\//i,''):rawHost,sn=$('serial').value.trim();
    if(mqtt){
      if(!/^(?=.{1,253}$)[A-Za-z0-9](?:[A-Za-z0-9.-]*[A-Za-z0-9])?$/.test(ip))return false;
      if(!/^[A-Za-z0-9._-]{1,128}$/.test(sn))return false;
      return /^\d+$/.test($('port').value) && Number($('port').value)>=1 && Number($('port').value)<=65535;
    }
    if(!/^(?:\d{1,3}\.){3}\d{1,3}$/.test(ip))return false;
    if(tcp?!/^[A-Za-z0-9_-]{0,64}$/.test(sn):!/^\d{1,10}$/.test(sn))return false;
    const octets=ip.split('.').map(Number);
    return octets.every(n=>n<=255) && (tcp || Number(sn)>0 && Number(sn)<=4294967295) &&
      /^\d+$/.test($('port').value) && Number($('port').value)>=1 && Number($('port').value)<=65535 &&
      /^\d+$/.test($('slave').value) && Number($('slave').value)>=1 && Number($('slave').value)<=247;
  }
  function updateConnectButton(){$('loggerSetupButton').disabled=$('loggerSetupButton').getAttribute('aria-busy')==='true';$('loggerSetupInForm').disabled=$('loggerSetupButton').disabled;const valid=formValid();$('connectButton').disabled=!valid;$('connectButton').title=valid?'':'Введи коректні IP та SN логера';}
  function switchMode(next){
    if(next==='ap')$('host').value=apHost;else if(mode==='ap'||!$('host').value)$('host').value=homeHost;
    mode=next==='ap'?'ap':'home';$('ipSearchButton').hidden=false;$('apTools').hidden=true;
    $('homeMode').setAttribute('aria-pressed',String(mode==='home'));$('apMode').setAttribute('aria-pressed',String(mode==='ap'));
    $('modeHelp').hidden=true;$('modeHelp').textContent=mode==='ap'?'Резервний спосіб: підключіть телефон до Wi-Fi логера. Для щоденного використання оберіть домашню мережу.':'Підключіть телефон до Wi-Fi роутера. Пошук перевіряє лише поточну локальну мережу.';
    $('hostLabel').textContent='IP-адреса логера';$('host').placeholder='Введи IP або знайди інвертор';
    $('ipSearchHint').textContent='Пошук у поточній Wi-Fi-мережі.';updateApHint();updateConnectButton();
  }
  const states={};
  const state=(key,value,unit)=>{states[key]={entity_id:key,state:value===null || value===undefined?'unavailable':String(value),attributes:unit?{unit_of_measurement:unit}:{}};};
  const refreshCard=()=>{card.hass={states:{...states},themes:{darkMode:dark},config:{time_zone:Intl.DateTimeFormat().resolvedOptions().timeZone},user:{id:'local',is_admin:false}};};
  card.setConfig(config);
  for(const value of Object.values(config))if(typeof value==='string' && /^(sensor|binary_sensor)\./.test(value))state(value,null);
  refreshCard();
  // Set the phone theme for every automatic source, including stored preferences.
  card.automaticAppearance=()=>dark?'dark':'light';
  $('screenHost').append(card);
  const lcdStyle='ha-card{display:block;box-shadow:none;border:0;border-radius:20px;overflow:hidden} .appearance-dialog{max-width:calc(100% - 16px)}';
  function styleLcd(lcd,css=lcdStyle){
    const style=document.createElement('style');style.textContent=css;lcd.shadowRoot.append(style);
  }
  styleLcd(card);

  // Demo only: seconds, solar, load and signed battery power (positive = discharge).
  // Equal charging and discharging areas make SOC continuous across the loop.
  const demoSteps=[
    [0,200,1100,0],[4,2900,3800,0],[8,8000,3900,-3200],[12,7600,1600,-6000],
    [16,0,8000,0],[20,0,4800,3200],[24,200,6300,6000],[28,350,2200,0],[32,200,1100,0]
  ];
  let demoCard=null,demoStarted=0,demoTimer=0;
  function renderDemo(){
    const time=((performance.now()-demoStarted)/1000)%demoSteps.at(-1)[0];
    let precedingEnergy=0;
    const end=demoSteps.findIndex((step,i)=>{
      if(step[0]>time)return true;
      if(i>0)precedingEnergy+=(step[0]-demoSteps[i-1][0])*(step[3]+demoSteps[i-1][3])/2;
      return false;
    });
    const [start,pv0,load0,battery0]=demoSteps[end-1];
    const [next,pv1,load1,battery1]=demoSteps[end];
    const elapsed=time-start, fraction=elapsed/(next-start);
    const interpolate=(a,b)=>a+(b-a)*fraction;
    const roundWatts=(a,b)=>Math.round(interpolate(a,b)/10)*10;
    const pv=roundWatts(pv0,pv1),load=roundWatts(load0,load1),battery=roundWatts(battery0,battery1);
    const soc=Math.round(71-(precedingEnergy+elapsed*(battery0+interpolate(battery0,battery1))/2)/2500);
    const fields={
      'sensor.direct_pv':[pv,'W'],'sensor.direct_load':[load,'W'],'sensor.direct_battery':[battery,'W'],
      'sensor.direct_grid':[load-pv-battery,'W'],'sensor.direct_soc':[soc,'%'],
      'binary_sensor.direct_grid':['on'],'sensor.direct_status':['ON']
    };
    const demoStates=Object.fromEntries(Object.entries(fields).map(([id,[value,unit]])=>[
      id,{entity_id:id,state:String(value),attributes:unit?{unit_of_measurement:unit}:{}}
    ]));
    demoCard.measurementAt=Date.now();
    demoCard.hass={...card.hassData,states:demoStates};
    demoCard.updateClock();
  }
  const reducedDemoMotion=matchMedia('(prefers-reduced-motion: reduce)');
  function syncDemoTimer(){
    if(demoTimer)clearInterval(demoTimer);
    demoTimer=0;
    if(!demoCard||$('mainTab').hidden||document.hidden)return;
    renderDemo();
    if(!reducedDemoMotion.matches)demoTimer=setInterval(renderDemo,500);
  }
  function updateMonitorView(){
    if(!savedDevicesLoaded)return;
    const demo=!savedDevices.length&&!window.isSimpleMode?.();
    $('demoMonitor').hidden=!demo;
    $('connectionButton').hidden=!demo;
    $('refreshButton').hidden=!savedDevices.length;
    $('mainTab').toggleAttribute('data-demo',demo);
    if(demo&&!demoCard){
      demoCard=document.createElement('deye-lcd-tehnika');
      demoCard.visualPreferences={...card.visualPreferences};
      demoCard.setConfig({...Card.getStubConfig(),lcd_ui_key:'direct-demo',inverter_model:'8',inverter_phases:'1',
        lcd_auto_source:'device',battery_power_x2:false,
        pv_power:config.pv_power,grid_power:config.grid_power,battery_power:config.battery_power,
        load_power:config.load_power,battery_soc:config.battery_soc,grid_connected:config.grid_connected,
        inverter_status:config.inverter_status});
      demoCard.automaticAppearance=()=>dark?'dark':'light';
      styleLcd(demoCard,lcdStyle+' [data-gear]{visibility:hidden}');
      $('demoScreen').append(demoCard);
      demoStarted=performance.now();
    }else if(!demo&&demoCard){
      demoCard.remove();demoCard=null;
    }
    syncDemoTimer();
  }
  new MutationObserver(syncDemoTimer).observe($('mainTab'),{attributes:true,attributeFilter:['hidden']});
  document.addEventListener('visibilitychange',syncDemoTimer);
  reducedDemoMotion.addEventListener('change',syncDemoTimer);
  window.listenDirect('onSimpleMode',updateMonitorView);
  const notifyDark=()=>{document.documentElement.dataset.systemTheme=dark?'dark':'light';refreshCard();if(demoCard)syncDemoTimer();};
  window.onSystemTheme=value=>{window.acceptDirectAndroidTheme(value);dark=window.directThemeDark();notifyDark();for(const c of document.querySelectorAll('deye-lcd-tehnika'))c.updateAppearance(true);};notifyDark();
  matchMedia('(prefers-color-scheme: dark)').addEventListener('change',e=>{if(!window.acceptDirectWebTheme(e.matches))return;dark=window.directThemeDark();notifyDark();});
  window.onAppReady=info=>{
    applyConnection(info);
    if(info.serial&&!info.host&&!String(info.serial).startsWith('group:'))window.onOpenConnection();
  };
  window.onOpenConnection=()=>{if(!$('connectionDialog').open)$('connectionDialog').showModal();};
  window.onConnectionStatus=info=>{
    if(search?.kind==='all'&&search.stage==='ip'&&!search.stopped&&['error','permission-denied'].includes(info.kind)){search.lanError=info.text;search.lanDone=false;nextWifi();}
    connection=info.kind;if(['error','idle','permission-denied','identity-mismatch','ap-required'].includes(info.kind)){awaitingTelemetry=false;connectNavigate=false;}
    const text=String(info.text??'');
    const shown=text.includes('android.permission.')?'Android не надав доступ до підключення мережі. Скопіюй діагностику':text;
    $('transportNotice').hidden=info.kind==='connected';$('transportNotice').textContent=shown;
    $('connectionStatus').dataset.kind=info.kind;$('statusText').textContent=shown;$('dialogStatus').textContent=shown;
    $('connectionDialog').scrollLeft=0;document.documentElement.scrollLeft=0;document.body.scrollLeft=0;
    if(['error','permission-denied'].includes(info.kind) && search&&search.kind!=='all'){search.running=false;search.phase='error';search.text=shown;renderChoice();}
    if(info.kind==='identity-mismatch')clearTelemetry();
    // A transport retry is not a new measurement. Keep this logger's last values
    // at full contrast for 10 seconds; device switches clear them separately.
    updateFreshness();if(['ip','all'].includes(choice?.kind))renderChoice();
  };
  window.onTelemetry=data=>{
    if(data.serial && data.serial!==activeSerial)return;if(data.profile && deviceInfo && data.profile!==deviceInfo.profile)return;if(data.inverterSerial && deviceInfo?.inverterSerial && data.inverterSerial!==deviceInfo.inverterSerial)return;
    for(const [key,field] of [['pv','pv'],['grid','grid'],['load','load'],['battery','battery'],['generator','generator']])state('sensor.direct_'+key,data[field],'W');
    state('sensor.direct_soc',data.soc,'%');state('binary_sensor.direct_grid',data.gridConnected==null?null:data.gridConnected?'on':'off');
    state('sensor.direct_status',({0:'Wait',1:'Check',2:'ON',3:'Alarm',4:'Fault'})[data.stateCode]??null);
    state('sensor.direct_grid_voltage',data.gridVoltage,'V');state('sensor.direct_battery_voltage',data.batteryVoltage,'V');
    lastAt=data.at;card.measurementAt=data.updatedAt||data.at||0;card.updateClock();refreshCard();$('screenHost').dataset.stale='false';
    if(awaitingTelemetry && connectNavigate && data.serial===pendingConnectSerial && data.at>=userConnectAt && activeHost===userConnectHost){window.lastCompletedUserConnection=data;if($('connectionDialog').open)$('connectionDialog').close();awaitingTelemetry=false;if(connectNavigate){connectNavigate=false;window.selectMainTab?.('main');}}updateFreshness();
  };
  window.onHousePending=info=>{if(String(info.serial)!==activeSerial)return;state('sensor.direct_'+(info.slot||'load'),null,'W');refreshCard();};
  function syncPickers(){
    for(const [selectId,buttonId]of [['deviceSelect','devicePickerButton'],['profileSelect','profilePickerButton']]){
      const option=$(selectId).selectedOptions[0];$(buttonId).querySelector('span').textContent=option?.textContent||'Обери інвертор';
    }
    if(choice && ['device','profile'].includes(choice.kind))renderChoice();
  }
  function stopSearch(){if(search?.running){search.running=false;search.stopped=true;native('stopDiscovery',search.id);}}
  function resetSearch(){if(pendingAp)native('cancelWifiHandoff');stopSearch();search=null;pendingAp=null;lanItems=[];wifiItems=[];if(choice && ['ip','sn','wifi','all'].includes(choice.kind))closeChoice(false);}
  function closeChoice(resume=true){
    const trigger=choice?.trigger;
    const wasSearch=choice && ['ip','sn','wifi','all'].includes(choice.kind);
    if(wasSearch){stopSearch();search=null;}
    const inline=choice?.inline;choice=null;if(pendingAp)native('cancelWifiHandoff');pendingAp=null;if($('choiceDialog').open)$('choiceDialog').close();presentChoice(false);if(inline&&resume){switchMode('home');setTransport('v5');}trigger?.focus();
    if(wasSearch&&resume)native('resumeMonitoring');
  }
  function openChoice(kind,trigger){
    if(choice)closeChoice(false);choice={kind,trigger};renderChoice();
    presentChoice(false);
  }
  window.getLoggerSearchState=()=>({saved:savedDevices.map(d=>({...d})),active:{serial:activeSerial,host:activeHost,connected:connection==='connected'}});
  function closeSerialCorrection(notify=true){const previous=serialCorrection;serialCorrection=null;if($('serialCorrectionDialog').open)$('serialCorrectionDialog').close();if(notify&&previous)native('dismissSerialCorrection',previous.request);}
  window.onSerialCorrectionClosed=info=>{if(serialCorrection&&serialCorrection.request===info.request)closeSerialCorrection(false);};
  window.onSerialMismatch=info=>{
    if(!Number.isInteger(info.request)||!/^\d{1,10}$/.test(info.observed)||Number(info.observed)<1||Number(info.observed)>4294967295)return;
    if(String(info.expected)!==activeSerial||info.host!==activeHost||info.host!==$('host').value.trim()||String(info.expected)!==$('serial').value.trim()){native('dismissSerialCorrection',info.request);return;}
    closeSerialCorrection(false);serialCorrection=info;awaitingTelemetry=false;
    $('serialCorrectionText').textContent='IP: '+info.host+'\nВведений SN: '+info.expected+'\nЛогер повідомляє SN: '+info.observed;
    $('acceptSerialCorrection').disabled=false;if(!$('serialCorrectionDialog').open)$('serialCorrectionDialog').showModal();
  };
  $('acceptSerialCorrection').onclick=()=>{if(!serialCorrection)return;const request=serialCorrection.request;$('acceptSerialCorrection').disabled=true;closeSerialCorrection(false);native('acceptSerialCorrection',request);};
  for(const id of ['closeSerialCorrection','cancelSerialCorrection'])$(id).onclick=()=>{closeSerialCorrection();$('manualConnection').open=true;window.onOpenConnection();};
  $('serialCorrectionDialog').addEventListener('cancel',e=>{e.preventDefault();closeSerialCorrection();});
  function itemDescription(item){
    if(item.kind==='logger')return (item.name&&item.name!==item.serial?item.name+' · ':'')+'Логер SN '+item.serial+(item.source==='tcp'?' · із пакета логера':'');
    const type=item.kind==='possible'?'Можливий логер':'Пристрій';
    return type+(item.name?' · '+item.name:'')+(item.source==='dns' && item.serial?' · SN із назви':'');
  }
  function renderChoice(){
    if(!choice)return;const kind=choice.kind,selectingSearch=['ip','sn','wifi','all'].includes(kind),running=!!search?.running;
    $('choiceTitle').textContent=({ip:'Інвертори в мережі',sn:'SN із Wi-Fi логера',wifi:'Напряму до логера',all:'Знайти інвертор',device:'Обери інвертор',profile:'Профіль інвертора'})[kind];
    $('choiceHelp').textContent=selectingSearch?(search?.text||'Натисни «Повторити пошук»'):(kind==='profile'?'Рекомендований профіль позначено ★.':'Збережені інвертори показані окремо.');if(kind==='wifi'&&!search?.wifiOff&&!pendingAp)$('choiceHelp').textContent+=' · Оберіть AP логера, підключіться в Android і поверніться сюди.';
    $('choiceRefresh').hidden=!selectingSearch;$('choiceRefresh').textContent=running?'Зупинити пошук':'Повторити пошук';$('searchProgress').hidden=!running;$('choiceList').setAttribute('aria-busy',String(running));
    const wifiOff=/Wi-Fi вимкнено/.test(search?.text||'');$('choiceWifiSettings').classList.toggle('wifi-attention',wifiOff);$('choicePermissionHelp').hidden=!wifiOff&&(!['sn','wifi','all'].includes(kind)||!search?.wifiError&&search?.phase!=='error');$('choiceWifiSettings').hidden=!wifiOff;for(const id of ['choiceLocationSettings','choiceAppSettings'])$(id).hidden=wifiOff;
    const list=$('choiceList');list.replaceChildren();if(wifiOff){search.wifiOff=true;search.running=false;$('choiceHelp').textContent='Wi-Fi вимкнено';$('choiceRefresh').hidden=true;$('searchProgress').hidden=true;list.setAttribute('aria-busy','false');return;}if(search)search.wifiOff=false;
    function append(item,parent,ready){const button=document.createElement('button');button.type='button';button.className='choice-row';button.dataset.value=item.value;button.setAttribute('role','option');button.setAttribute('aria-selected',String(item.selected));button.disabled=!ready;
      const text=document.createElement('span'),title=document.createElement('strong');title.textContent=item.title;text.append(title);if(item.detail){const d=document.createElement('small');d.textContent=item.detail;text.append(d);}if(item.badge){const d=document.createElement('small');d.className='logger-badge '+item.badgeKey;d.textContent=item.badge;text.append(d);button.dataset.loggerState=item.badgeKey;}
      const icon=document.createElement('i');icon.setAttribute('aria-hidden','true');if(!ready&&running)icon.className='scan-spinner';button.append(text,icon);button.onclick=()=>{if(!button.disabled)item.action();};parent.append(button);
      if(item.connect){const go=document.createElement('button');go.type='button';go.className='secondary result-connect';go.textContent='Підключитися';go.disabled=!ready;go.onclick=()=>{if(go.disabled)return;item.action();if(!$('connectButton').disabled)$('connectionForm').requestSubmit();};parent.append(go);}}
    function bucket(parent,label){let d=parent.querySelector('details');if(!d){d=document.createElement('details');d.className='other-devices';const sm=document.createElement('summary');sm.textContent=label;d.append(sm);parent.append(d);}return d;}
    if(['ip','all'].includes(kind)){const area=document.createElement('section');if(kind==='all'){const h=document.createElement('h3');h.textContent='У поточній мережі';area.append(h);}list.append(area);
      const ready=!running&&!search?.stopped&&search?.lanDone;
      for(const e of LoggerSearch.order(lanItems,savedDevices,{serial:activeSerial,connected:connection==='connected'})){const item=e.item;append({value:item.host,title:(e.savedName?e.savedName+' · ':'')+item.host,detail:itemDescription(item),badge:e.label,badgeKey:e.key,selected:$('host').value.trim()===item.host,connect:item.kind==='logger'&&connectionIntent!=='web',action:()=>chooseIp(item)},item.kind==='device'?bucket(area,'Інші пристрої'):area,ready);}
      if(!lanItems.length){const p=document.createElement('p');p.className='helper';p.textContent=search?.lanError||(!running?'Логерів у поточній мережі не знайдено.':'Перевірка поточної мережі…');area.append(p);}}
    if(['sn','wifi','all'].includes(kind)){const area=document.createElement('section');if(kind!=='sn'){const h=document.createElement('h3');h.textContent='Точки доступу логерів';area.append(h);const hint=document.createElement('p');hint.className='helper';hint.textContent='Видимі точки доступу. Клієнти інших мереж тут не відображаються.';area.append(hint);}list.append(area);
      const ready=!running&&!pendingAp&&search?.wifiDone;
      const shown=wifiItems.filter(x=>kind!=='sn'||x.serial);for(const item of shown){const freq=item.frequency?((item.frequency<3000?'2,4':item.frequency<5925?'5':'6')+' ГГц · '):'';append({value:item.ssid,title:item.ssid,detail:(item.cached?'Не видно в останньому пошуку · ':'')+(item.serial?'SN '+item.serial+' із назви · не перевірено · ':'')+freq+(Number.isFinite(item.signal)?item.signal+' dBm':''),selected:pendingAp?.ssid===item.ssid,action:()=>kind==='sn'?chooseSn(item):chooseWifi(item)},!item.serial&&kind!=='sn'?bucket(area,'Інші Wi-Fi-мережі'):area,ready&&!item.cached);}
      if(!shown.length){const p=document.createElement('p');p.className='helper';p.textContent=search?.wifiError||(!running?(kind==='sn'?'Назви AP_… не знайдено. Введи SN вручну.':'Видимих Wi-Fi-мереж не знайдено.'):'Очікування сканування Wi-Fi…');area.append(p);}}
    if(!selectingSearch){const select=$(kind==='device'?'deviceSelect':'profileSelect');for(const o of [...select.options].filter(x=>x.value))append({value:o.value,title:o.textContent,selected:o.value===select.value,action:()=>{select.value=o.value;syncPickers();select.dispatchEvent(new Event('change',{bubbles:true}));closeChoice();}},list,true);}
  }
  function startSearch(kind){
    const inline=mode==='ap'&&['wifi','ip'].includes(kind),cached=wifiItems.slice();
    if(choice)closeChoice(false);else stopSearch();if(inline)switchMode('ap');pendingAp=null;
    const id=String(++searchSequence);search={id,kind,stage:['ip','all'].includes(kind)?'ip':'wifi',running:true,phase:'scanning',text:kind==='all'?'Етап 1/2 · Перевіряю поточну мережу…':kind==='ip'?'Перевіряю поточну мережу…':'Шукаю Wi-Fi поруч…',hostRevision:revision.host,serialRevision:revision.serial,mode};
    if(['ip','all'].includes(kind))lanItems=[];if(['sn','wifi','all'].includes(kind))wifiItems=cached;
    if(cached.length&&search.stage==='wifi')search.text+=' · Попередні результати, оновлюю…';
    choice={kind,inline,trigger:$(inline?'directConnection':kind==='ip'?'ipSearchButton':kind==='sn'?'snSearchButton':'findInverter')};renderChoice();presentChoice(inline);
    if(search.stage==='ip')native('discover',String($('port').value),id);else native('scanWifi',id);
  }
  function nextWifi(){if(!search||search.stopped||search.stage==='wifi')return;search.stage='wifi';search.running=true;search.text='Етап 2/2 · Шукаю Wi-Fi поруч…';renderChoice();native('scanWifi',search.id);}
  function chooseWifi(item){
    if(choice?.inline){pendingAp={...item};search.running=false;search.phase='handoff';search.text=document.documentElement.lang==='en'?'Select '+item.ssid+' in Android and return here.':'В Android оберіть '+item.ssid+' і поверніться сюди.';renderChoice();native('chooseWifi',item.ssid);return;}
    closeChoice(false);pendingAp={...item};native('chooseWifi',item.ssid);
  }
  window.openWifiSearch=()=>{connectionIntent='connect';resetSearch();setTransport('v5',true);switchMode('ap');startSearch('wifi');};window.cancelActiveSearch=resetSearch;window.cancelPendingConnection=()=>{awaitingTelemetry=false;connectNavigate=false;};
  window.pauseActiveSearch=()=>{if(!search)return;stopSearch();search.paused=true;if(!pendingAp){search.text='Пошук призупинено. Натисніть «Повторити пошук».';renderChoice();}};
  window.onWifiHandoff=info=>{
    if(!pendingAp||info.ssid!==pendingAp.ssid)return;
    const selected=pendingAp||{ssid:info.ssid,serial:info.serial};pendingAp=null;switchMode('ap');fillSerial(info.serial||selected.serial||'');serialHost='';
    if(info.connected){$('host').value=apHost;startSearch('ip');return;}
    $('host').value='';revision.host++;updateConnectButton();
    if(!choice||!search){search={id:String(++searchSequence),kind:'wifi',stage:'wifi',running:false,wifiDone:true,mode:'ap'};choice={kind:'wifi',inline:true,trigger:$('directConnection')};}
    search.running=false;search.stopped=false;search.phase='waiting-wifi';search.text=document.documentElement.lang==='en'?'Connection to '+selected.ssid+' is not confirmed yet. Select this network in Android or search again.':'Підключення до '+selected.ssid+' ще не підтверджено. Оберіть цю мережу в Android або повторіть пошук.';renderChoice();presentChoice(true);
  };
  function fillSerial(serial){serialHost=serial?$('host').value.trim():'';$('serial').value=serial;revision.serial++;profileForSerial();updateApHint();syncPickers();updateConnectButton();}

  let serialLookup=null,serialLookupCounter=0,serialLookupTimer;
  function serialLookupBusy(busy){for(const id of ['serialLookupButton','serialWebButton']){$(id).disabled=busy;$(id).setAttribute('aria-busy',String(busy));}}
  function cancelSerialLookup(clear=true){if(serialLookup)native('cancelLoggerSerial',serialLookup.id);serialLookup=null;clearTimeout(serialLookupTimer);serialLookupBusy(false);if(clear)$('serialLookupStatus').textContent='';}
  function lookupTarget(){const ip=$('host').value.trim(),parts=ip.split('.').map(Number);return /^(?:[0-9]{1,3}\.){3}[0-9]{1,3}$/.test(ip)&&parts.every(n=>n>=0&&n<=255)&&ip.split('.').every(n=>String(Number(n))===n)&&(parts[0]===10||parts[0]===192&&parts[1]===168||parts[0]===172&&parts[1]>=16&&parts[1]<=31)?ip:'';}
  function startSerialLookup(web=false,credentials=null){
    if(formTransport!=='v5'||window.isSimpleMode?.())return;
    const ip=lookupTarget();if(!ip){$('serialLookupStatus').textContent='Для отримання SN введіть локальну IP-адресу логера.';return;}
    cancelSerialLookup();const id=String(++serialLookupCounter);serialLookup={id,host:ip,serial:$('serial').value,web};serialLookupBusy(true);
    $('serialLookupStatus').textContent=web?'Читаю статус веб-панелі…':'Отримую SN за IP…';
    const request={host:ip,port:Number($('port').value),mode,request:id,web};
    if(credentials){request.username=credentials.username;request.password=credentials.password;}
    native('lookupLoggerSerial',JSON.stringify(request));
    serialLookupTimer=setTimeout(()=>{if(serialLookup?.id===id){cancelSerialLookup(false);$('serialLookupStatus').textContent='Логер не надав SN. Спробуйте веб-панель або введіть SN з наклейки.';}},12000);
  }
  window.startLoggerSerialLookup=()=>startSerialLookup();
  $('serialLookupButton').onclick=()=>startSerialLookup();
  function closeWebAuth(){if($('loggerWebAuth').open)$('loggerWebAuth').close();$('loggerWebPassword').value='';}
  $('serialWebButton').onclick=()=>{if(!lookupTarget()){$('serialLookupStatus').textContent='Для отримання SN введіть локальну IP-адресу логера.';return;}$('loggerWebHost').textContent=lookupTarget();$('loggerWebUser').value='admin';$('loggerWebPassword').value='';$('loggerWebAuth').showModal();};
  $('loggerWebDefault').onclick=()=>{$('loggerWebUser').value='admin';$('loggerWebPassword').value='admin';};
  $('loggerWebCancel').onclick=closeWebAuth;$('loggerWebAuth').addEventListener('cancel',e=>{e.preventDefault();closeWebAuth();});
  $('loggerWebRead').onclick=()=>{if($('loggerWebHost').textContent!==lookupTarget()){closeWebAuth();return;}const credentials={username:$('loggerWebUser').value,password:$('loggerWebPassword').value};closeWebAuth();startSerialLookup(true,credentials);};
  window.onLoggerSerial=result=>{
    const current=serialLookup;if(!current||String(result.request)!==current.id||result.host!==current.host||$('host').value.trim()!==current.host||$('serial').value!==current.serial)return;
    cancelSerialLookup(false);
    if(result.kind==='ok'&&/^[0-9]{1,10}$/.test(result.serial)&&Number(result.serial)>0&&Number(result.serial)<=4294967295){
      fillSerial(result.serial);serialHost=current.host;$('serial').dispatchEvent(new Event('input',{bubbles:true}));
      $('serialLookupStatus').textContent='SN отримано. Його буде перевірено під час підключення.';
    }else $('serialLookupStatus').textContent=result.kind==='auth'?'Веб-панель потребує правильного логіна та пароля.':result.kind==='redirect'?'Веб-панель перенаправляє запит. Введіть SN вручну.':result.kind==='unsupported'?'Формат веб-панелі не підтримується. Введіть SN з наклейки.':'Логер не надав SN. Спробуйте веб-панель або введіть SN з наклейки.';
  };
  for(const id of ['host','serial','port','connectionTransport'])$(id).addEventListener('input',()=>cancelSerialLookup());
  for(const id of ['transportV5','transportTcp'])$(id).addEventListener('click',()=>{cancelSerialLookup();closeWebAuth();});
  window.listenDirect('onAppPaused',()=>{cancelSerialLookup();closeWebAuth();});window.listenDirect('onActiveDevice',()=>{cancelSerialLookup();closeWebAuth();});
  // Closing the parameter form cancels only its bounded identity request.
  document.addEventListener('close',e=>{if(e.target.id==='connectionParametersDialog')cancelSerialLookup();},true);

  let connectionIntent='connect';
  function rememberSearch(){
    const previousTransport=formTransport,previousSearch=search?{...search,running:false,stopped:false}:null,previousLan=[...lanItems],previousWifi=[...wifiItems];
    window.restoreConnectionResults=previousSearch?()=>{setTransport(previousTransport);switchMode(previousSearch.mode);search={...previousSearch};lanItems=previousLan;wifiItems=previousWifi;choice={kind:previousSearch.kind,inline:previousSearch.mode==='ap',trigger:$(previousSearch.mode==='ap'?'directConnection':'findInverter')};renderChoice();presentChoice(!!choice.inline);}:null;
  }
  function chooseIp(item){
    rememberSearch();
    const changed=$('host').value.trim()!==item.host;
    $('host').value=item.host;revision.host++;$('manualConnection').open=true;
    if(formTransport==='modbus-tcp'){formDeviceId='';fillSerial('');serialHost='';}else if(item.serial){fillSerial(item.serial);serialHost=item.host;}else{fillSerial('');serialHost='';}
    updateConnectButton();
    $('dialogStatus').textContent=formTransport==='modbus-tcp'?'IP заповнено. Перевір порт і адресу Modbus; SN не обов’язковий.':item.source==='dns' && item.serial?'IP заповнено. SN визначено з назви пристрою; перевір підключення.':item.source==='tcp' && item.serial?'IP та SN із пакета логера заповнено. Натисни «Підключитися».':item.serial?'IP та SN готові. Натисни «Підключитися».':changed || !$('serial').value.trim()?'SN цього пристрою не визначено. Введи з наклейки або знайди лупою.':'IP обрано. Перевір введений вручну SN.';
    closeChoice(false);if(connectionIntent==='web'&&formTransport==='modbus-tcp'){requestLoggerSetup();return;}window.openConnectionParameters?.(true);if(formTransport==='v5'&&!item.serial)startSerialLookup();
  }
  function chooseSn(item){fillSerial(item.serial);serialHost='';$('dialogStatus').textContent='SN заповнено з '+item.ssid+'. IP залишено без змін.';closeChoice(false);}
  window.onLanScan=info=>{
    if(!search||search.stopped||!['ip','all'].includes(search.kind)||search.stage!=='ip'||String(info.requestId)!==search.id||mode!==search.mode)return;
    if(info.phase==='cancelled'&&search.kind==='all')return;
    lanItems=info.items||[];search.phase=info.phase;search.running=info.phase==='scanning';search.lanDone=info.phase==='done'&&!info.timeLimited;
    search.text=(search.kind==='all'?'Етап 1/2 · ':'')+(info.network?info.network+' · ':'')+(info.text||'');
    if(info.phase==='done'&&search.kind==='ip'&&!info.timeLimited){
      const candidates=lanItems.filter(item=>formTransport==='v5'&&item.serial && (item.kind==='logger'||item.kind==='possible'));
      let item=candidates.find(item=>item.host===$('host').value.trim());
      if(!item && !$('host').value.trim() && revision.host===search.hostRevision && candidates.length===1)item=candidates[0];
      if(item){
        if(!$('host').value.trim() && revision.host===search.hostRevision && (!$('serial').value.trim() || $('serial').value.trim()===item.serial)){$('host').value=item.host;if(mode==='ap')apHost=item.host;else homeHost=item.host;}
        if($('host').value.trim()===item.host && !$('serial').value.trim() && revision.serial===search.serialRevision){
          fillSerial(item.serial);$('dialogStatus').textContent=formTransport==='modbus-tcp'?'IP заповнено. Перевір порт і адресу Modbus; SN не обов’язковий.':item.source==='dns'?'IP та SN із назви заповнено. Перевір підключення.':'IP та SN заповнено. Натисни «Підключитися».';
        }
      }
    }

    if(info.phase==='done'){if(info.timeLimited){search.lanError='Пошук обмежено часом. Результати неповні.';search.text=search.lanError;}else search.text='Пошук завершено · '+lanItems.filter(x=>x.kind==='logger').length+' підтверджених · '+lanItems.filter(x=>x.kind==='possible').length+' можливих логерів';if(search.kind==='all'){nextWifi();return;}}
    updateConnectButton();renderChoice();
  };
  window.onWifiScan=info=>{if(!search||search.stopped||!['sn','wifi','all'].includes(search.kind)||search.stage!=='wifi'||String(info.requestId)!==search.id)return;if(info.phase==='cancelled')return;search.phase=info.phase;search.running=info.phase==='scanning';search.wifiDone=info.phase==='done';if(Array.isArray(info.items)){const fresh=info.items.map(x=>({...x,cached:false})),seen=new Set(fresh.map(x=>x.ssid));wifiItems=[...fresh,...wifiItems.filter(x=>!seen.has(x.ssid)).map(x=>({...x,cached:true}))];}search.stopped=false;
    if(info.phase==='error')search.wifiError=info.text||'Wi-Fi-пошук недоступний';
    search.text=search.running?'Етап Wi-Fi · '+(info.text||'Пошук…'):info.phase==='done'?'Пошук завершено'+(search.lanError?' · LAN недоступний/неповний':'')+' · '+(info.updated?'свіжий список Wi-Fi':'останній доступний список Android')+' · '+(info.text||''):'Пошук недоступний · '+search.wifiError;renderChoice();};
  $('ipSearchButton').onclick=()=>startSearch('ip');$('snSearchButton').onclick=()=>startSearch('sn');
  $('choiceRefresh').onclick=()=>{if(search?.running){stopSearch();search.phase='cancelled';search.text='Пошук зупинено. Результати неповні — повтори пошук або введи дані вручну.';renderChoice();}else if(choice)startSearch(choice.kind);};
  $('closeChoice').onclick=()=>closeChoice();$('choiceDialog').addEventListener('cancel',e=>{e.preventDefault();closeChoice();});
  $('choiceList').addEventListener('keydown',e=>{
    const keys=['ArrowDown','ArrowUp','Home','End'];if(!keys.includes(e.key))return;const rows=[...$('choiceList').querySelectorAll('button:not(:disabled)')];if(!rows.length)return;
    e.preventDefault();const at=rows.indexOf(document.activeElement);const next=e.key==='Home'?0:e.key==='End'?rows.length-1:e.key==='ArrowDown'?(at+1)%rows.length:(at+rows.length-1)%rows.length;rows[next].focus();
  });
  $('devicePickerButton').onclick=()=>openChoice('device',$('devicePickerButton'));$('profilePickerButton').onclick=()=>openChoice('profile',$('profilePickerButton'));
  $('profileSelect').addEventListener('change',syncPickers);
  $('host').addEventListener('input',()=>{closeSerialCorrection();revision.host++;if(formTransport==='v5'&&serialHost&&$('host').value.trim()!==serialHost){serialHost='';fillSerial('');}updateConnectButton();});
  for(const id of ['port','slave'])$(id).addEventListener('input',updateConnectButton);
  for(const id of ['choiceLocationSettings','locationSettingsButton'])$(id).onclick=()=>native('locationSettings');
  $('choiceAppSettings').onclick=()=>native('permissionSettings');$('choiceWifiSettings').onclick=()=>{native('wifiSettings');};
  let wifiResumeTimer;function resumeWifiSearch(){if(!search?.wifiOff||!searchVisible()||window.Native?.wifiEnabled?.()!==true)return;clearTimeout(wifiResumeTimer);wifiResumeTimer=setTimeout(()=>{if(search?.wifiOff&&searchVisible())startSearch(choice.kind);},500);}
  window.listenDirect('onAppResumed',resumeWifiSearch);window.listenDirect('onNetworkChanged',resumeWifiSearch);
  function readForm(){
    const extraT=window.__deyeFormTransport;const effectiveTransport=(extraT==='board'||extraT==='mqtt')?extraT:formTransport;
    const mqtt=effectiveTransport==='mqtt';
    const mqttPass=mqtt?($('mqttPass')?.value||''):'';
    return {transport:effectiveTransport,deviceId:mqtt?$('serial').value.trim():formTransport==='modbus-tcp'?formDeviceId:'',mode,profile:$('profileSelect').value,label:$('deviceLabel').value.trim(),homeHost,apHost,host:mqtt?$('host').value.trim().replace(/^(?:mqtts?|tcp|ssl):\/\//i,''):$('host').value.trim(),serial:$('serial').value.trim(),port:Number($('port').value),slave:Number($('slave').value),...(mqtt?{mqttUsername:($('mqttUser')?.value||'').trim(),mqttTls:!!$('mqttTls')?.checked,mqttTopicPrefix:(($('mqttTopic')?.value||'').trim()||'deye'),...(mqttPass?{mqttPassword:mqttPass}:{})}:{}),...(mode==='ap'?{ssid:'AP_'+$('serial').value.trim(),manual:true}:{})};
  }
  function connectForm(){if(search?.running)return;closeSerialCorrection();updateConnectButton();if(!formValid())return;const form=readForm();awaitingTelemetry=true;connectNavigate=true;pendingConnectSerial=form.serial;userConnectAt=Date.now();userConnectHost=form.host;native('connect',JSON.stringify(form));}
  function notice(text){$('toast').textContent=text;$('toast').hidden=false;clearTimeout(notice.timer);notice.timer=setTimeout(()=>$('toast').hidden=true,3000);}
  window.onNotice=notice;
  function updateFreshness(){
    if(window.currentGroup?.()){window.updateGroupFreshness?.();return;}
    if(!lastAt){$('lastUpdated').textContent='Дані ще не отримано';$('screenHost').dataset.stale='true';return;}
    const age=Math.max(0,Math.floor((Date.now()-lastAt)/1000));
    $('lastUpdated').textContent=age+' с тому';
    $('screenHost').dataset.stale=String(Date.now()-lastAt>freshness());
    if(Date.now()-lastAt<=freshness()&&connection==='connected'&&$('connectionStatus').dataset.kind==='error'){
      $('transportNotice').hidden=true;$('statusText').textContent=window.uiText?.('Підключено')||'Підключено';$('connectionStatus').dataset.kind='connected';
    }
    if(Date.now()-lastAt>freshness()){if(connection==='connected'){$('transportNotice').hidden=false;$('transportNotice').textContent='Дані застаріли · очікування логера';$('statusText').textContent='Дані застаріли · очікування логера';$('connectionStatus').dataset.kind='error';}}
  }
  setInterval(updateFreshness,1000);
  $('findInverter').onclick=()=>{connectionIntent='connect';switchMode('home');startSearch('ip');};
  $('tcpOpenPort').onclick=()=>{connectionIntent='web';switchMode('home');setTransport('modbus-tcp');$('port').value='8899';startSearch('ip');};
  $('tcpConnect').onclick=()=>{connectionIntent='connect';switchMode('home');setTransport('modbus-tcp');startSearch('ip');};$('directConnection').onclick=()=>{connectionIntent='connect';resetSearch();setTransport('v5',true);switchMode('ap');startSearch('wifi');};
  $('connectionSaved').onclick=()=>openChoice('device',$('connectionSaved'));
  $('loggerWifiHelp').onclick=()=>native('wifiSettings');
  function closeConnection(){awaitingTelemetry=false;connectNavigate=false;resetSearch();$('connectionDialog').close();native('resumeMonitoring');}
  $('closeConnection').onclick=closeConnection;
  $('connectionDialog').addEventListener('cancel',()=>{awaitingTelemetry=false;connectNavigate=false;resetSearch();native('resumeMonitoring');});
  $('homeMode').onclick=()=>switchMode('home');$('apMode').onclick=()=>switchMode('ap');
  $('serial').addEventListener('input',()=>{closeSerialCorrection();serialHost='';if(formTransport==='modbus-tcp')formDeviceId='';revision.serial++;profileForSerial();updateApHint();syncPickers();updateConnectButton();});
  function requestLoggerSetup(event){
    if($('loggerSetupButton').getAttribute('aria-busy')==='true')return;
    const form=readForm();if(form.transport!=='modbus-tcp')return;
    if(!lookupTarget()||form.host.split('.').some(n=>String(Number(n))!==n)){
      window.openConnectionParameters?.(false);$('dialogStatus').textContent='Введіть локальну IP-адресу логера, щоб відкрити вебпанель.';$('host').focus();return;
    }
    const actionId=window.beginUiAction?.(event?.currentTarget?.id||'loggerSetupButton')||'';window.setLoggerSetupPending?.(actionId);
    try{if(typeof window.Native?.openLoggerSetup!=='function')throw new Error('bridge_unavailable');native('openLoggerSetup',JSON.stringify({...form,actionId}));}catch{window.onLoggerSetupState?.({action:actionId,phase:'error',message:window.uiText?.('Не вдалося відкрити браузер логера')||'Не вдалося відкрити браузер логера'});}
  }
  $('loggerSetupButton').onclick=requestLoggerSetup;$('loggerSetupInForm').onclick=requestLoggerSetup;
  window.onLoggerSetupReady=data=>{resetSearch();connectionIntent='connect';switchMode('home');setTransport('modbus-tcp');formDeviceId='';$('host').value=data.host;$('port').value=String(data.port);$('slave').value=String(data.slave||1);fillSerial(data.serial||'');window.openConnectionParameters(false);$('host').dispatchEvent(new Event('input',{bubbles:true}));};
  window.listenDirect('onLoggerSetupState',data=>{if(data.phase==='shown')for(const id of ['connectionDialog','connectionParametersDialog'])if($(id)?.open)$(id).close();if(data.phase==='closed'&&data.reason==='back'){if(connectionIntent==='web'&&window.restoreConnectionResults){if(!$('connectionDialog').open)$('connectionDialog').showModal();window.restoreConnectionResults();}else window.openConnectionParameters?.(false);}});
  $('connectionForm').onsubmit=e=>{e.preventDefault();connectForm();};
  $('wifiSettingsButton').onclick=()=>native('wifiSettings');
  $('vpnSettingsButton').onclick=()=>native('vpnSettings');
  $('permissionSettingsButton').onclick=()=>native('permissionSettings');
  $('disconnectButton').onclick=()=>native('disconnect');
  function openJournal(){if(!$('journalDialog').open)$('journalDialog').showModal();$('journalText').textContent='Завантажую журнал…';native('getDiagnostics');}
  window.onDiagnostics=text=>{$('journalText').textContent=text;$('journalText').scrollTop=$('journalText').scrollHeight;};
  $('diagnosticsButton').onclick=openJournal;$('dialogJournal').onclick=openJournal;
  $('closeJournal').onclick=()=>$('journalDialog').close();$('shareJournal').onclick=()=>native('shareDiagnostics');$('copyJournal').onclick=()=>native('copyDiagnostics');
  $('deviceSelect').onchange=()=>{if($('deviceSelect').value)native('selectDevice',$('deviceSelect').value);};
  function openDevices(){renderSavedDevices();if(!$('devicesDialog').open)$('devicesDialog').showModal();}
  $('manageDevices').onclick=openDevices;
  $('closeDevices').onclick=()=>$('devicesDialog').close();
  $('confirmDeleteDevice').onclick=()=>{if(pendingDeleteSerial){$('confirmDeleteDevice').disabled=true;native('deleteDevice',pendingDeleteSerial);}};
  $('cancelDeleteDevice').onclick=()=>{pendingDeleteSerial='';$('deleteDeviceDialog').close();};
  $('deleteDeviceDialog').addEventListener('cancel',()=>{pendingDeleteSerial='';});
  function openNewConnection(){
    awaitingTelemetry=false;connectNavigate=false;connectionIntent='connect';resetSearch();formDeviceId='';$('serial').value='';revision.host++;revision.serial++;$('host').value='';$('deviceLabel').value='';$('profileSelect').value='auto';$('detectedInfo').hidden=true;profileOptions();
    homeHost='';apHost='10.10.100.254';mode='home';switchMode('home');
    resetSearch();window.onOpenConnection();
  }
  for(const id of ['addDevice','connectionButton','toolsConnectionButton'])$(id).onclick=openNewConnection;
  $('profileSummary').onclick=()=>{$('connectionOptions').open=true;if(!$('connectionDialog').open)$('connectionDialog').showModal();};
  $('closeDevelopment').onclick=()=>$('developmentDialog').close();
  window.handleBack=()=>{
    if($('loggerWebAuth').open){closeWebAuth();return true;}
    if($('serialCorrectionDialog').open){closeSerialCorrection();return true;}
    if(searchVisible()){closeChoice();return true;}
    for(const id of ['deleteDeviceDialog','devicesDialog','journalDialog','developmentDialog','connectionDialog'])if($(id).open){if(id==='connectionDialog'){closeConnection();return true;}if(id==='deleteDeviceDialog')pendingDeleteSerial='';$(id).close();return true;}
    if(!card.appearanceDialog.hidden){card.closeAppearance(false);return true;}
    if(!card.settingsScreen.hidden){card.closeSettings();return true;}
    return false;
  };
})();

window.initConnectionPages=function(){
const $=id=>document.getElementById(id),native=(name,...args)=>window.Native?.[name]?.(...args),make=(tag,text,cls)=>{const el=document.createElement(tag);if(text!=null)el.textContent=text;if(cls)el.className=cls;return el;};
const wrap=window.listenDirect;
const names={pv:'Сонце',grid:'Мережа',battery:'АКБ',load:'Навантаження'};
function dialog(id,title){const d=make('dialog');d.id=id;const header=make('div',null,'dialog-header'),h=make('h2',title),close=make('button','×','close');h.id=id+'Title';d.setAttribute('aria-labelledby',h.id);close.type='button';close.setAttribute('aria-label','Закрити');header.append(h,close);d.append(header);document.body.append(d);return{d,header,h,close};}
// The settings menu of a member keeps the group selected. Profile changes are scoped by ID.
const profile=dialog('savedProfileDialog','Профіль інвертора'),profileList=make('div');profile.d.append(profileList);profile.close.onclick=()=>profile.d.close();
window.openSavedProfile=id=>{if(window.isSimpleMode?.())return;const saved=window.getLoggerSearchState?.().saved?.find(d=>d.serial===id);profile.h.textContent='Профіль · '+(saved?.label||id);profileList.replaceChildren();const note=make('p','Вибір зберігається лише для цього інвертора. Для SUN-10K/12K-SG02LP1-EU-AM3 з показниками мережі та будинку у 10 разів меншими оберіть однофазний профіль mod 1. Автовибір використовує дані ідентифікації, а не лише потужність моделі.','helper');profileList.append(note);
 for(const p of [{id:'auto',label:'Автоматично'},...(window.SOLARMAN_PROFILES||[])]){const b=make('button',p.label,'profile-option secondary full');b.type='button';b.setAttribute('aria-pressed',String((saved?.profile||'auto')===p.id));b.onclick=()=>{native('setDeviceProfile',id,p.id);profile.d.close();};profileList.append(b);}if(!profile.d.open)profile.d.showModal();};
// Installer selection and simple-mode buttons share the same native-validated allowlist.
const targetList=make('div',null,'simple-target-choices');targetList.id='simpleTargetChoices';$('simpleTarget').after(targetList);const targetGrid=make('div',null,'simple-target-grid');targetGrid.id='simpleTargetGrid';targetGrid.setAttribute('aria-label','Доступні інвертори');$('simpleRepair').before(targetGrid);
let simpleInfo={options:[],targets:[]},chosen=new Set(),gridSignature='';
function currentTarget(){return window.currentGroup?.()? 'group:'+window.currentGroup().group:window.getLoggerSearchState?.().active?.serial||'';}
function simpleEligible(){const ids=new Set((simpleInfo.options||[]).map(o=>o.id));return chosen.size>0&&[...chosen].every(id=>ids.has(id));}
window.updateSimpleEligibility=()=>{$('simpleEnable').disabled=!simpleEligible();const options=simpleInfo.options||[];$('simpleTarget').textContent=options.length===1?options[0].label:window.uiText?.(options.length?'Обери інвертори або групи для простого режиму':'Спочатку додай інвертори')||(options.length?'Обери інвертори або групи для простого режиму':'Спочатку додай інвертори');};
function configureSimple(){const options=simpleInfo.options||[];targetList.hidden=options.length===1;$('simpleEntryPin').value='';$('simpleEntryError').textContent='';
 targetList.replaceChildren();chosen=new Set((simpleInfo.targets||[]).map(t=>t.id));chosen=new Set([...chosen].filter(id=>options.some(o=>o.id===id)));if(!chosen.size&&options.length)chosen.add(options.some(o=>o.id===currentTarget())?currentTarget():options[0].id);for(const target of options){const label=make('label',null,'check-line'),input=make('input');input.type='checkbox';input.value=target.id;input.checked=chosen.has(target.id);input.onchange=()=>{if(input.checked)chosen.add(target.id);else chosen.delete(target.id);$('simpleEnable').disabled=!chosen.size||!simpleEligible();};label.append(input,make('span',target.label));targetList.append(label);}if(!options.length)targetList.append(make('p','Спочатку додай інвертори','helper'));$('simpleEnableDialog').showModal();$('simpleEnable').disabled=!chosen.size||!simpleEligible();}
window.configureSimpleMode=()=>{$('tMenu').hidden=true;$('brandMenu').setAttribute('aria-expanded','false');configureSimple();};$('simpleMenuItem').onclick=window.configureSimpleMode;
$('simpleEnable').onclick=()=>{if(chosen.size&&simpleEligible())native('enableSimpleTargets',JSON.stringify([...chosen]),$('simpleEntryPin').value);};
function renderSimpleGrid(){const targets=simpleInfo.targets||[],active=simpleInfo.serial;const signature=JSON.stringify([!!simpleInfo.enabled,targets,active]);if(signature===gridSignature)return;gridSignature=signature;targetGrid.replaceChildren();targetGrid.hidden=!simpleInfo.enabled||targets.length<=1;
 for(const target of targets){const b=make('button',target.label,'simple-target');b.type='button';b.dataset.target=target.id;b.setAttribute('aria-pressed',String(target.id===active));b.disabled=target.id===active;b.onclick=()=>native('selectSimpleTarget',target.id);targetGrid.append(b);}}
wrap('onSimpleMode',info=>{simpleInfo={...simpleInfo,...info};if(info.enabled)window.closeGroupSourceDialog();renderSimpleGrid();window.updateSimpleEligibility();});native('simpleTargetOptions');
window.addEventListener('deye-lcd-tehnika-language',()=>window.updateSimpleEligibility());
window.onSimpleEntryError=()=>{$('simpleEntryError').textContent='Неправильний пароль або забагато спроб. Введіть 5555; після п’яти помилок зачекайте 30 с.';};
// A second dialog contains only the selected endpoint, with optional profile/name fields.
const params=dialog('connectionParametersDialog','Параметри підключення');params.d.classList.add('connection-parameters');params.close.textContent='←';params.close.setAttribute('aria-label','Назад');params.d.append($('connectionForm'));let parametersFromSearch=false,parameterConnecting=false,submitAt=0;
window.openConnectionParameters=fromSearch=>{if(window.isSimpleMode?.())return;parametersFromSearch=!!fromSearch;parameterConnecting=false;if($('connectionDialog').open)$('connectionDialog').close();if(!params.d.open)params.d.showModal();params.d.scrollTop=0;};
function backParameters(){params.d.close();parameterConnecting=false;window.cancelPendingConnection?.();if(!$('connectionDialog').open)$('connectionDialog').showModal();if(parametersFromSearch&&window.restoreConnectionResults)window.restoreConnectionResults();else native('resumeMonitoring');}
params.close.onclick=backParameters;params.d.addEventListener('cancel',e=>{e.preventDefault();backParameters();});$('manualConnectionTitle').addEventListener('click',e=>{e.preventDefault();window.openConnectionParameters(false);});
$('connectionForm').addEventListener('submit',()=>{parameterConnecting=true;submitAt=Date.now();},true);
wrap('onTelemetry',data=>{if(parameterConnecting&&params.d.open&&window.lastCompletedUserConnection===data&&data.serial===window.getLoggerSearchState?.().active?.serial&&data.at>=submitAt){params.d.close();parameterConnecting=false;}});
$('profileSummary').onclick=()=>{const g=window.currentGroup?.();if(g)window.openGroupPowerPicker('load');else window.openSavedProfile(window.getLoggerSearchState?.().active?.serial);};
// Whole-application colours follow the visual choice made on any LCD.
let syncing=false;function applyAppVisual(sourceCard){if(syncing)return;syncing=true;try{
 const config=sourceCard.visualConfig(),appearance=config.lcd_theme==='stations02b'?'dark':sourceCard.dataset.appearance||'light';try{localStorage.setItem('direct-app-visual',JSON.stringify({lcd_theme:config.lcd_theme,lcd_palette:config.lcd_palette,lcd_appearance:config.lcd_appearance,lcd_auto_source:'device',lcd_scene3d:config.lcd_scene3d,lcd_motion:config.lcd_motion}));}catch{}
 document.documentElement.dataset.appTheme=config.lcd_theme||'classic';document.documentElement.dataset.appAppearance=appearance;document.documentElement.dataset.appPalette=(config.lcd_theme==='technika'||config.lcd_theme==='3d')&&config.lcd_palette==='olive'?'olive':'graphite';
 for(const c of document.querySelectorAll('deye-lcd-tehnika'))if(c!==sourceCard){c.visualPreferences={...c.visualPreferences,lcd_theme:config.lcd_theme,lcd_palette:config.lcd_palette,lcd_appearance:config.lcd_appearance,lcd_auto_source:'device',lcd_scene3d:config.lcd_scene3d,lcd_motion:config.lcd_motion};c.setConfig(c.sourceConfig||c.config);}
 native('appTheme',config.lcd_theme);native('appColors',appearance,document.documentElement.dataset.appPalette);native('themeState',JSON.stringify({...window.directThemeState(),choice:config.lcd_appearance,resolved:appearance}));
 }finally{syncing=false;}}
window.onAppVisualChanged=applyAppVisual;
const card=window.directCard;try{const saved=JSON.parse(localStorage.getItem('direct-app-visual')||'null');if(saved){card.visualPreferences={...card.visualPreferences,...saved};card.updateAppearance(true);card.setConfig(card.sourceConfig||card.config);}}catch{}
applyAppVisual(card);wrap('onSystemTheme',()=>applyAppVisual(card));const observer=new MutationObserver(()=>{if(!syncing)applyAppVisual(card);});observer.observe(card,{attributes:true,attributeFilter:['data-appearance','data-palette','data-theme','data-look']});
// Brand assets are local, so About remains complete without Internet.
const youtube='<svg viewBox="0 0 32 24" aria-hidden="true"><rect x="0" y="1" width="32" height="22" rx="7" fill="#ff0033"/><path d="m13 6 9 6-9 6z" fill="#fff"/></svg>';
const telegram='<svg viewBox="0 0 32 32" aria-hidden="true"><circle cx="16" cy="16" r="16" fill="#229ed9"/><path d="m7 15 18-7-3 17-6-5-3 3 1-6 8-7-10 6z" fill="#fff"/></svg>';
for(const [id,art]of [['aboutYoutube',youtube],['aboutTelegram',telegram],['aboutMono','<img src="monobank.png" alt=""/>']]){const b=$(id),text=b.textContent;b.replaceChildren();const logo=make('span',null,'service-logo');logo.innerHTML=art;b.append(logo,make('span',text),make('span','↗','service-arrow'));b.classList.add('service-button');}
window.registerDirectBack(()=>{if($('loggerWebAuth').open){$('loggerWebCancel').click();return true;}if(profile.d.open){profile.d.close();return true;}if(window.closeGroupSourceDialog())return true;if(params.d.open){backParameters();return true;}return false;});

};

window.initCardControls=function(){
const $=id=>document.getElementById(id),native=(name,...args)=>window.Native?.[name]?.(...args),Card=customElements.get('deye-lcd-tehnika');
const make=(tag,text,cls)=>{const e=document.createElement(tag);if(text!=null)e.textContent=text;if(cls)e.className=cls;return e;};
const wrap=window.listenDirect;
const icons={navMain:'<rect x="2" y="2" width="20" height="20" rx="5"/><path d="M6 15a6 6 0 1 1 12 0M12 9v1M7.5 10.5l1 1M16.5 10.5l-1 1M12 15l3-3M7 18h10"/>',navTools:'<path d="M6 3v5m0 4v9M12 3v10m0 4v4M18 3v3m0 4v11"/><rect x="3.5" y="8" width="5" height="4" rx="1.5"/><rect x="9.5" y="13" width="5" height="4" rx="1.5"/><rect x="15.5" y="6" width="5" height="4" rx="1.5"/>',navAbout:'<rect x="2" y="2" width="20" height="20" rx="5"/><path d="M12 11v6M10 11h2M10 17h4"/><circle cx="12" cy="7" r=".8" fill="currentColor" stroke="none"/>'};
for(const [id,paths]of Object.entries(icons)){const svg=($(id)?.querySelector('svg')||document.createElementNS('http://www.w3.org/2000/svg','svg'));svg.setAttribute('viewBox','0 0 24 24');svg.innerHTML=paths;}
// Native already consumes systemBars and IME. CSS adds no second safe-area reservation.
const validation=$('connectionValidation');
function validate(){const ip=$('host').value.trim(),octets=ip.split('.'),tcp=$('connectionTransport').value==='modbus-tcp',sn=$('serial').value.trim(),port=$('port').value,unit=$('slave').value;let error='';
 if(!/^(\d{1,3}\.){3}\d{1,3}$/.test(ip)||octets.some(v=>Number(v)>255))error='Введи коректну IPv4-адресу логера';
 else if(Number(octets[0])===0||Number(octets[0])===127||Number(octets[0])>=224)error='Введи адресу конкретного логера';
 else if(tcp?!/^[A-Za-z0-9_-]{0,64}$/.test(sn):!/^\d{1,10}$/.test(sn)||Number(sn)<=0||Number(sn)>4294967295)error=tcp?'Перевір позначку SN логера':'Введи числовий SN логера з наклейки';
 else if(!/^\d+$/.test(port)||Number(port)<1||Number(port)>65535)error='Порт має бути від 1 до 65535';
 else if(!/^\d+$/.test(unit)||Number(unit)<1||Number(unit)>247)error=tcp?'Виправ Unit ID: введи число від 1 до 247':'Адреса Modbus має бути від 1 до 247';
 validation.textContent=error;validation.dataset.error=String(!!error);$('connectButton').disabled=!!error;$('connectButton').title=error;return !error;
}
for(const id of ['host','serial','port','slave','connectionTransport'])for(const event of ['input','change'])$(id).addEventListener(event,validate);
$('connectionForm').addEventListener('submit',e=>{if(!validate()){e.preventDefault();e.stopImmediatePropagation();}},true);
for(const id of ['transportV5','transportTcp'])$(id).addEventListener('click',validate);wrap('openConnectionParameters',validate);wrap('onAppReady',validate);wrap('onActiveDevice',validate);validate();
// Stop all visual motion in hidden/stale cards; no second RAF scheduler is introduced.
let paused=false;
function visualState(){for(const c of document.querySelectorAll('deye-lcd-tehnika')){
 const wrapper=c.closest('.folder-tile')||c.closest('.screen-host');const at=Number(c.measurementAt||0),limit=15000;
 c.directPaused=paused||document.hidden||!!c.closest('[hidden]')||!!(c===window.directCard&&document.body.classList.contains('folder-separate'));
 c.toggleAttribute('data-direct-paused',c.directPaused);
 c.toggleAttribute('data-direct-stale',!at||Date.now()-at>limit||wrapper?.dataset.stale==='true');
 if(c.dataset.look==='3d')for(const g of Object.values(c.gauges))g.maximum.textContent=String(Math.round(c.scale));
 c.syncFlowEngine();
}}
wrap('onAppPaused',()=>{paused=true;visualState();});wrap('onAppResumed',()=>{paused=false;visualState();});document.addEventListener('visibilitychange',()=>{paused=document.hidden;visualState();});
wrap('onTelemetry',()=>{paused=false;visualState();});wrap('onGroupTelemetry',visualState);wrap('onSystemTheme',visualState);
const sceneVisibility=new MutationObserver(visualState);sceneVisibility.observe($('mainTab'),{attributes:true,attributeFilter:['hidden']});sceneVisibility.observe(document.body,{attributes:true,attributeFilter:['class']});const observedCards=new WeakSet();const observeScenes=()=>{for(const c of document.querySelectorAll('deye-lcd-tehnika'))if(!observedCards.has(c)){observedCards.add(c);sceneVisibility.observe(c,{attributes:true,attributeFilter:['data-look','data-control-details','data-direct-stale']});}};new MutationObserver(observeScenes).observe($('mainTab'),{childList:true,subtree:true});observeScenes();
setInterval(visualState,1000);
// The settings window never selects a physical member or changes the displayed group.
const d=make('dialog');d.id='settingsReadDialog';d.setAttribute('aria-labelledby','settingsReadTitle');const header=make('div',null,'dialog-header'),title=make('h2');title.id='settingsReadTitle';const close=make('button','×','close');close.type='button';close.setAttribute('aria-label','Закрити');header.append(title,close);
const members=make('div');members.id='settingsMembers';const roleLabel=make('label','Паралель · майстер');roleLabel.id='settingsMasterLabel';const master=make('select');master.id='settingsMaster';roleLabel.append(master);const note=make('p',null,'helper'),status=make('p',null,'helper'),rows=make('div');status.id='settingsReadStatus';status.setAttribute('role','status');rows.id='settingsRows';d.append(header,members,roleLabel,note,status,rows);document.body.append(d);
let context=null,ticket=0,pollTimer=0,timeout=0,lastSettings=null;
const lang=()=>document.documentElement.lang==='en';const t=(en,uk)=>lang()?en:uk;
function memberLabel(m){const saved=window.getLoggerSearchState?.().saved?.find(s=>s.serial===(m.serial||m.id));return saved?.label||m.label||'Deye'+(m.power?' '+m.power/1000+' '+t('kW','кВт'):'');}
function masterKey(){return 'direct-group-master:'+context?.group;}
function configuredMaster(){try{return localStorage.getItem(masterKey())||'';}catch{return '';}}
function currentMembers(){const g=window.currentGroup?.();if(g)return (g.members||[]).map(m=>({...m,id:m.serial}));const id=window.getLoggerSearchState?.().active?.serial;return id?[{id,label:$('deviceHeading').textContent}]:[];}
function stopSettings(){clearTimeout(pollTimer);clearTimeout(timeout);if(context)native('settingsClose',context.request);context=null;lastSettings=null;if(d.open)d.close();}
function requestSettings(){if(!context||!d.open||document.hidden)return;context.request=++ticket;native('settingsRead',context.device,context.section,context.request);clearTimeout(timeout);timeout=setTimeout(()=>{if(!context)return;status.textContent=t('No response. Waiting for connection…','Немає відповіді. Очікую підключення…');pollTimer=setTimeout(requestSettings,3000);},12000);}
function renderMembers(){if(!context)return;const list=currentMembers(),isGroup=!!context.group,saved=configuredMaster(),validMaster=list.some(m=>m.id===saved)?saved:'';
 members.replaceChildren();members.hidden=list.length<2;roleLabel.hidden=!isGroup||list.length<2;master.replaceChildren();let option=make('option',t('Independent inverters / role not assigned','Незалежні інвертори / роль не задано'));option.value='';master.append(option);
 for(const m of list){const o=make('option',t('Master: ','Майстер: ')+memberLabel(m));o.value=m.id;master.append(o);}master.value=validMaster;
 for(const m of list){const slave=validMaster&&m.id!==validMaster,b=make('button',memberLabel(m)+(m.id===validMaster?' · Master':slave?' · Slave':''));b.type='button';b.dataset.device=m.id;b.setAttribute('aria-pressed',String(m.id===context.device));b.setAttribute('aria-disabled',String(!!slave));b.onclick=()=>{if(slave){note.textContent=t('To change parallel settings, open the master settings.','Для зміни налаштувань паралелі відкрийте налаштування мастера');return;}if(context.device!==m.id){native('settingsClose',context.request);context.device=m.id;rows.replaceChildren();status.textContent=t('Reading…','Читаю…');renderMembers();requestSettings();}};members.append(b);}
 note.textContent=validMaster?t('Read only · master assigned by installer','Лише перегляд · майстра вказав налаштувальник'):t('Read only. Assign a master only for a physical parallel system.','Лише перегляд. Вкажіть майстра лише для фізично паралельної системи.');
}
master.onchange=()=>{if(!context)return;try{localStorage.setItem(masterKey(),master.value);}catch{}if(master.value)context.device=master.value;native('settingsClose',context.request);rows.replaceChildren();renderMembers();requestSettings();};
window.openReadOnlySettings=(section,device)=>{if(window.isSimpleMode?.())return;stopSettings();const list=currentMembers(),g=window.currentGroup?.();context={section,group:g?.group||'',device:device||list[0]?.id||'',request:0};const saved=configuredMaster();if(list.some(m=>m.id===saved))context.device=saved;
 title.textContent=section==='battery'?t('Battery Settings','Налаштування АКБ'):t('Work Mode','Режим роботи');rows.replaceChildren();status.textContent=t('Reading…','Читаю…');renderMembers();if(window.renderDirectSettings)window.renderDirectSettings(rows,section,[]);d.showModal();requestSettings();};
const previousSettings=Card.prototype.goToSettingsPage;Card.prototype.goToSettingsPage=function(id,page){if(id==='battery'||id==='work'||id==='system')window.openReadOnlySettings(id==='battery'?'battery':'work',this.directDeviceId);else previousSettings.call(this,id,page);};
// HA menu calls the work-mode tile "system" in some versions.
close.onclick=stopSettings;d.addEventListener('cancel',e=>{e.preventDefault();stopSettings();});
window.onSettingsRead=data=>{if(!context||!d.open||data.request!==context.request||data.device!==context.device||data.section!==context.section)return;clearTimeout(timeout);clearTimeout(pollTimer);lastSettings=data;
 const position=rows.scrollTop;const list=data.rows||[];
 if(window.renderDirectSettings)window.renderDirectSettings(rows,context.section,list);
 rows.scrollTop=position;status.textContent=data.error||(!list.length?t('No supported fields for this profile','Для цього профілю немає підтримуваних полів'):t('Read only · ','Лише перегляд · ')+(data.profile||''));pollTimer=setTimeout(requestSettings,2000);
};
window.addEventListener('deye-lcd-tehnika-language',()=>{if(context){title.textContent=context.section==='battery'?t('Battery Settings','Налаштування АКБ'):t('Work Mode','Режим роботи');renderMembers();if(lastSettings)window.onSettingsRead(lastSettings);}});
window.registerDirectBack(()=>{if(d.open){stopSettings();return true;}return false;});
wrap('onActiveDevice',stopSettings);wrap('onGroupClosed',stopSettings);wrap('onAppPaused',stopSettings);wrap('onSimpleMode',info=>{if(info.enabled)stopSettings();});
};

window.initMainControls=function(){
const $=id=>document.getElementById(id),native=(name,...args)=>window.Native?.[name]?.(...args),make=(tag,text,cls)=>{const n=document.createElement(tag);if(text!=null)n.textContent=text;if(cls)n.className=cls;return n;},wrap=window.listenDirect;
const en=()=>document.documentElement.lang==='en',t=(uk,english)=>en()?english:uk;
const svg=paths=>'<svg viewBox="0 0 32 32" aria-hidden="true" fill="none" stroke="currentColor" stroke-width="1.7" stroke-linecap="round" stroke-linejoin="round">'+paths+'</svg>';
const art={connection:'<path d="m13 21-3 3a5 5 0 0 1-7-7l6-6a5 5 0 0 1 7 0m3 0 2-2a5 5 0 0 1 7 7l-6 6a5 5 0 0 1-7 0m-5-1 9-9M25 2v7m-3.5-3.5h7"/>',expert:'<rect x="3" y="5" width="26" height="22" rx="4"/><path d="m6 17 4-3 3 6 4-11 4 8 5-1"/><circle cx="23" cy="23" r="1"/>',developer:'<rect x="7" y="7" width="18" height="18" rx="4"/><path d="m14 12-4 4 4 4m4-8 4 4-4 4M11 3v4m5-4v4m5-4v4M11 25v4m5-4v4m5-4v4M3 11h4m-4 5h4m-4 5h4m18-10h4m-4 5h4m-4 5h4"/>',screen:'<rect x="3" y="4" width="26" height="20" rx="4"/><path d="M16 24v5m-5 0h10"/><circle cx="16" cy="14" r="4"/><path d="M16 7v1m0 12v1M9 14h1m12 0h1m-12-5 1 1m8 8 1 1m-10 0 1-1m8-8 1-1"/>',simple:'<rect x="2" y="6" width="28" height="20" rx="5"/><path d="M6 21a8 8 0 0 1 16 0m-8 0 5-5M25 12h2m-2 6h2"/>',report:'<path d="M8 2h12l7 7v19a2 2 0 0 1-2 2H8a2 2 0 0 1-2-2V4a2 2 0 0 1 2-2Zm12 0v8h7M11 15h9m-9 5h6m1 6 3 2 5-5"/>',refresh:'<path d="M25.5 12a10 10 0 1 0 .1 7M25.5 5.5V12H19"/>',help:'<circle cx="16" cy="16" r="12"/><path d="M12 12a4 4 0 0 1 8 0c0 3-4 3-4 6m0 5v.1"/>'};
const simple=make('button',null,'neon green full');simple.id='simpleToolsButton';simple.type='button';simple.append(make('strong','Спрощений режим'),make('small','Великі картки · мінімум кнопок'));$('publicSupportButton').before(simple);simple.onclick=()=>window.configureSimpleMode?.();
for(const [id,name]of [['toolsConnectionButton','connection'],['expertButton','expert'],['developerButton','developer'],['screenButton','screen'],['simpleToolsButton','simple']]){const b=$(id);if(!b)continue;icon=make('span',null,'tool-main-icon');icon.innerHTML=svg(art[name]);const text=make('span',null,'tool-main-text');while(b.firstChild)text.append(b.firstChild);b.append(icon,text);}
$('simpleRepair').insertAdjacentHTML('afterbegin',svg(art.refresh));for(const id of ['loggerSetupButton','loggerSetupInForm'])$(id).insertAdjacentHTML('afterbegin',svg(art.help));
const setupHint=make('p',null,'helper');setupHint.id='loggerSetupHint';$('loggerSetupButton').after(setupHint);
function setupState(){const b=$('loggerSetupButton');setupHint.hidden=b.hidden||!!$('host').value.trim()||b.getAttribute('aria-busy')==='true';setupHint.textContent=t('Спочатку знайдіть або введіть IP логера','Find or enter the logger IP first');}
new MutationObserver(setupState).observe($('loggerSetupButton'),{attributes:true,attributeFilter:['disabled','hidden','aria-busy']});setupState();
// Root Tools page shows a single heading; breadcrumb consumes no space until inside a menu.
const toolsTitle=make('h2','Інструменти','tools-home-title');toolsTitle.id='toolsHomeTitle';$('toolEntry').before(toolsTitle);
function toolsState(){toolsTitle.hidden=$('toolEntry').hidden;$('toolBreadcrumb').hidden=!$('toolEntry').hidden;$('houseSource').hidden=true;}
new MutationObserver(toolsState).observe($('toolEntry'),{attributes:true,attributeFilter:['hidden']});toolsState();
// Full existing device information in a dismissible window anchored by the SN button.
const details=$('deviceDetails');details.open=true;details.querySelector('summary').hidden=true;
const info=make('dialog');info.id='deviceInfoPopup';info.setAttribute('aria-labelledby','deviceInfoTitle');const ih=make('div',null,'dialog-header'),it=make('h2','Додаткова інформація');it.id='deviceInfoTitle';const ic=make('button','×','close');ic.type='button';ic.setAttribute('aria-label','Закрити');ih.append(it,ic);const groupInfo=make('div');groupInfo.id='groupDeviceInfo';info.append(ih,details,groupInfo);document.body.append(info);
const oldSN=$('compactSerial'),sn=make('button',oldSN.textContent,'serial-info');sn.id='compactSerial';sn.type='button';sn.setAttribute('aria-haspopup','dialog');sn.setAttribute('aria-controls',info.id);sn.setAttribute('aria-expanded','false');oldSN.replaceWith(sn);
function closeInfo(){if(info.open)info.close();sn.setAttribute('aria-expanded','false');sn.focus({preventScroll:true});}
window.renderDeviceInformation=renderInfo;sn.onclick=()=>{renderInfo();info.showModal();sn.setAttribute('aria-expanded','true');};ic.onclick=closeInfo;info.addEventListener('cancel',e=>{e.preventDefault();closeInfo();});info.addEventListener('click',e=>{if(e.target!==info)return;const r=info.getBoundingClientRect();if(e.clientX<r.left||e.clientX>r.right||e.clientY<r.top||e.clientY>r.bottom)closeInfo();});
function renderInfo(){const g=window.currentGroup?.();if(!g){groupInfo.replaceChildren();return;}const pos=info.scrollTop;groupInfo.replaceChildren();for(const m of g.members||[]){const section=make('section',null,'device-info-member');section.append(make('strong',m.label||'Deye'),make('p',(m.transport==='modbus-tcp'?'Modbus TCP · ':'SolarMan V5 · ')+(m.host||'—')),make('p','SN '+m.serial),make('p',t('Інвертор SN ','Inverter SN ')+(m.inverterSerial||'—')),make('p',t('Профіль · ','Profile · ')+(m.profile||'—')));groupInfo.append(section);}info.scrollTop=pos;}
wrap('onGroupTelemetry',()=>{const g=window.currentGroup?.();if(g?.display==='separate')sn.textContent=t('Група · ','Group · ')+g.total;if(info.open)renderInfo();});
info.addEventListener('click',e=>{if(e.target.closest('#deviceDetails button'))closeInfo();},true);
// Information windows retain their own dismissal; no page-wide gesture handlers.
wrap('onAppPaused',()=>{if(info.open)info.close();});
for(const id of ['navMain','navTools'])$(id)?.addEventListener('click',()=>{if(info.open)closeInfo();});
window.registerDirectBack(()=>{if(info.open){closeInfo();return true;}return false;});
window.addEventListener('deye-lcd-tehnika-language',()=>{toolsTitle.textContent=t('Інструменти','Tools');setupState();});
};

window.initRefreshControl=function(){
const $=id=>document.getElementById(id),en=()=>document.documentElement.lang==='en',t=(uk,english)=>en()?english:uk;
const log=(event,fields)=>window.recordUiEvent?.(event,fields),wrap=window.listenDirect;
const b=$('refreshButton'),entry=$('connectionButton');
let pending=null,timer=0;
const target=()=>{const g=window.currentGroup?.();return g?'group:'+g.group:String(window.getLoggerSearchState?.().active?.serial||'');};
function labels(){entry.textContent=t('Нові підключення','New connections');entry.setAttribute('aria-label',entry.textContent);entry.title=entry.textContent;entry.setAttribute('aria-haspopup','dialog');const text=pending?t('Оновлення…','Refreshing…'):t('Оновити дані','Refresh data');b.setAttribute('aria-label',text);b.title=text;}
function finish(phase,reason='',notice=''){if(!pending)return;log('refresh.result',{action:pending.action,target:pending.target,phase,reason,durationMs:Date.now()-pending.started});pending=null;clearTimeout(timer);b.disabled=false;b.classList.remove('refreshing');b.setAttribute('aria-busy','false');labels();if(notice)window.onNotice?.(notice);}
function timeout(){
 if(!pending)return;
 const {members,updated}=pending;
 if(members&&updated.size){
  const missing=members.filter(m=>!updated.has(String(m.serial))).map(window.groupMemberName);
  finish('partial','missing_members',t('Оновлено ','Updated ')+updated.size+'/'+members.length+t(' · не відповів: ',' · no response: ')+missing.join(', '));
 }else finish('timeout','no_new_data',t('Немає нових даних','No new data'));
}
function start(){if(pending||window.isSimpleMode?.())return false;const id=target();if(!id){window.onNotice?.(t('Спочатку підключи інвертор','Connect an inverter first'));return false;}const g=window.currentGroup?.();pending={members:g?.members,updated:new Set(),target:id,started:Date.now(),action:window.beginUiAction?.('refreshButton')||'',baseline:g?new Map((g.members||[]).map(m=>[String(m.serial),Number(m.at)||0])):Number(window.directCard?.measurementAt)||0};b.disabled=true;b.classList.add('refreshing');b.setAttribute('aria-busy','true');labels();log('refresh.request',{action:pending.action,target:id,phase:'start'});timer=setTimeout(timeout,15000);try{if(typeof window.Native?.refresh!=='function')throw new Error('bridge_unavailable');window.Native.refresh();}catch{finish('error','bridge_unavailable',t('Не вдалося запустити оновлення','Could not start refresh'));}return true;}
window.directRefreshController={start,cancel:()=>finish('cancelled','explicit')};b.onclick=start;b.disabled=false;b.setAttribute('aria-busy','false');labels();
wrap('onTelemetry',d=>{if(!pending)return;if(target()!==pending.target){finish('cancelled','target_changed');return;}if(!window.currentGroup?.()&&String(d.serial)===pending.target&&Number(d.at)>pending.baseline)finish('success');});
wrap('onGroupTelemetry',d=>{if(!pending)return;if(target()!==pending.target){finish('cancelled','target_changed');return;}if('group:'+d.group!==pending.target||!Array.isArray(d.members)||!d.members.length)return;for(const m of d.members){const key=String(m.serial);if(pending.baseline.has(key)&&Number(m.at)>pending.baseline.get(key))pending.updated.add(key);}if(pending.updated.size===pending.members.length)finish('success','',''+t('Оновлено ','Updated ')+pending.members.length+'/'+pending.members.length);});
wrap('onConnectionStatus',d=>{if(pending&&['error','permission','permission-denied','identity-mismatch'].includes(d.kind))finish('error',d.kind);});
for(const name of ['onActiveDevice','onGroupClosed','onCollections'])wrap(name,()=>{if(pending&&target()!==pending.target)finish('cancelled','target_changed');});
wrap('onAppPaused',()=>finish('cancelled','paused'));wrap('onSimpleMode',d=>{if(d.enabled)finish('cancelled','simple_mode');});
window.addEventListener('deye-lcd-tehnika-language',labels);
};
