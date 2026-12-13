/* Original LCD layouts, supplied only with decoded, profile-backed FC03 values. */
(()=>{'use strict';
const Card=customElements.get('deye-lcd-tehnika'),screens=new WeakMap();
const mapping={battery_capacity:'Battery Capacity',battery_max_charging_current:'Battery Max Charging Current',battery_max_discharging_current:'Battery Max Discharging Current',battery_activate:'Battery Wake Up',battery_disable_float_charge:'Battery Disable Float Charge',battery_lithium_mode:'Lithium Mode',battery_lithium_profile:'Lithium Mode',battery_shutdown:'Battery Shutdown SOC',battery_low:'Battery Low SOC',battery_restart:'Battery Restart SOC',generator_charge_current:'Battery Generator Charging Current',grid_charge_current:'Battery Grid Charging Current',generator_charge:'Battery Generator Charging',grid_charge:'Battery Grid Charging',generator_force:'Gen Force',max_solar_power:'PV Power',solar_sell:'Export Surplus',max_sell_power:'Export Surplus Power',zero_export_power:'Zero Export power',grid_peak_shaving:'Grid Peak shaving',grid_peak_shaving_power:'Grid Peak Shaving Power'};
const lookup=(rows,name)=>rows.find(r=>r.name?.toLowerCase()===name.toLowerCase());
function entry(rows,name){const r=lookup(rows,name);return r&&r.value!=null&&['ok','stale','error'].includes(r.status)?r:null;}
function mapped(rows,name){let key=mapping[name];const m=name.match(/^tou_([1-6])_(start|power|battery|grid_charge|gen_charge)$/);if(m){const part={start:'Time',power:'Power',battery:'SOC',grid_charge:'Charging',gen_charge:'Charging'}[m[2]];key=`Program ${m[1]} ${part}`;}
 let r=key?entry(rows,key):null,value=r?.value??null;
 const control=entry(rows,'Battery Control Mode'),operation=entry(rows,'Battery Operation Mode');
 const mode=control?.value==='Lithium'?'lithium':operation?.value==='No Battery'?'none':operation?.value==='Voltage'?'voltage':operation?.value==='Capacity'?'soc':null;
 if(name==='battery_mode'){r=mode==='lithium'?control:operation;value=mode;}
 if(name==='work_mode'){r=entry(rows,'Work Mode');value=({'Export First':'sell','Selling First':'sell','Zero Export To Load':'load','Zero Export To CT':'ct'})[r?.value]??null;}
 if(name==='energy_pattern'){r=entry(rows,'Energy Pattern');value=({'Battery First':'battery','Load First':'load'})[r?.value]??null;}
 if(['generator_start','grid_start'].includes(name)){const source=name.startsWith('generator')?'Generator':'Grid';r=entry(rows,`Battery ${source} Charging Start${mode==='voltage'?' Voltage':''}`);value=r?.value??null;}
 if(['battery_shutdown','battery_low','battery_restart'].includes(name)&&mode==='voltage'){r=entry(rows,key.replace('SOC','Voltage'));value=r?.value??null;}
 if(m&&m[2]==='battery'&&mode==='voltage'){r=entry(rows,`Program ${m[1]} Voltage`);value=r?.value??null;}
 if(name==='generator_signal'||name==='grid_signal'){r=entry(rows,'Charging Signal');value=r?(['Normal','Grid','Generator','Both'].includes(r.value)?r.value==='Both'||r.value===(name==='grid_signal'?'Grid':'Generator'):null):null;}
 if(m&&/charge$/.test(m[2])){const known=['Disabled','No Charge','Grid','Generator','Both','Grid, Generator'];value=r&&known.includes(r.value)?m[2]==='grid_charge'?['Grid','Both','Grid, Generator'].includes(r.value):['Generator','Both','Grid, Generator'].includes(r.value):null;}
 if(name==='time_of_use'||/^tou_(mon|tue|wed|thu|fri|sat|sun)$/.test(name)){
  r=entry(rows,'Time of Use');const v=r?.value,days=['Monday','Tuesday','Wednesday','Thursday','Friday','Saturday','Sunday'];let enabled=null;
  if(typeof v==='string'&&(v==='Disabled'||v==='Enabled'||v==='Week'||v==='Weekdays'||v==='Weekend'||days.includes(v)||days.some(day=>v==='Week -'+day))){
   if(name==='time_of_use')enabled=v!=='Disabled';else{const day=days[['mon','tue','wed','thu','fri','sat','sun'].indexOf(name.slice(4))];enabled=v==='Week'||v==='Weekdays'&&days.indexOf(day)<5||v==='Weekend'&&days.indexOf(day)>4||v===day||v.startsWith('Week -')&&v!=='Week -'+day;if(v==='Enabled')enabled=null;}
  }value=enabled;
 }
 return {row:r,value};
}
window.directSettingsValue=mapped;window.directSettingsNames=mapping;
window.renderDirectSettings=(container,section,data=[])=>{
 let c=screens.get(container);if(!c||!c.isConnected){c=document.createElement('deye-lcd-tehnika');c.dataset.settingsPreview='true';c.directRows=data;c.directReadOnlyValues=true;c.setConfig({...window.directCard.sourceConfig,...window.directCard.visualConfig(),inverter_count:'1',lcd_ui_key:'direct-settings',lcd_theme:window.directCard.visualConfig().lcd_theme==='3d'?'technika':window.directCard.visualConfig().lcd_theme});
 c.readSetting=function(name){const {row,value}=mapped(this.directRows,name);const choices={battery_mode:['lithium','voltage','soc','none'],work_mode:['sell','load','ct'],energy_pattern:['battery','load']}[name];return{current:value,unit:row?.unit||'',targets:row&&value!==null?[{id:'sensor.direct_setting_'+name,domain:typeof value==='number'?'number':typeof value==='boolean'?'switch':'select',entity:{attributes:{options:[String(value)]}}}]:[],choices,canWrite:false,locked:false};};
 c.settingBound=name=>!!mapped(c.directRows,name).row;c.goToSettingsPage=function(id,page){window.originalLcdSettings.goToSettingsPage.call(this,id,page);stamp(this);};c.backFromSettings=()=>window.handleBack?.();c.closeSettings=()=>{if(c.isConnected)window.handleBack?.();};c.openDetails=()=>{};c.openAbout=()=>{};c.checkForUpdate=()=>{};
 const style=document.createElement('style');style.textContent='ha-card{padding:0;border:0;background:transparent;box-shadow:none;overflow:visible}.screen{display:none!important}.settings{display:block!important}.settings .settings-button[data-settings-button="apply"],.settings [data-settings-button="home"],.settings-home,[data-view-only]{display:none!important}.settings [data-settings-button="back"]{visibility:hidden}.lcd-setting input:disabled,.lcd-setting select:disabled{opacity:1}.lcd-setting input:disabled{cursor:default}.lcd-setting[data-direct-status="stale"],.lcd-setting[data-direct-status="error"]{opacity:.6}.lcd-setting[data-unbound]{pointer-events:none}.settings input::placeholder{color:inherit;opacity:.8}';c.shadowRoot.append(style);
 container.replaceChildren(c);screens.set(container,c);c.hass={states:{},themes:window.directCard.hassData?.themes||{},user:{id:'local',is_admin:false}};c.settingsScreen.hidden=false;c.goToSettingsPage(section,0);
 }else{c.directRows=data;if(c.settingsMenuId!==section)c.goToSettingsPage(section,0);else c.renderSettings();}
 stamp(c);
};
function stamp(c){const states=[];for(const [name,views]of c.settingsPanels.get(`${c.settingsMenuId}:${c.settingsPage}`)?.fields||[]){const {row,value}=mapped(c.directRows,name);for(const view of views){view.element.dataset.directStatus=row?.status||'waiting';view.element.removeAttribute('data-unbound');view.input.placeholder='—';const label=row?(row.at?new Date(row.at).toLocaleTimeString()+' · ':'')+(row.error||row.status):'—';view.element.title=label;view.input.setAttribute('aria-description',label);}if(row&&row.status!=='ok')states.push(row.status);}
 for(const out of c.settingsPanels.get(`${c.settingsMenuId}:${c.settingsPage}`)?.readouts||[]){const {value}=mapped(c.directRows,out.dataset.readout);out.textContent=value==null?'—':String(value);}
 c.settingsScreen.dataset.directStale=String(states.length>0);c.settingsApply.hidden=true;
}
})();
