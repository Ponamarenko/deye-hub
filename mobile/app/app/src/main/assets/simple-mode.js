/* Installer-configured monitor. Native owns the pinned identity, repair and PIN. */
(()=>{'use strict';
const $=id=>document.getElementById(id),native=(name,...args)=>window.Native?.[name]?.(...args);
const card=$('screenHost').querySelector('deye-lcd-tehnika');
let connectionState='idle';
let enabled=false,busy=false,verified=null,serial='',lastAt=0,hold=null,redTimer,exitTimer,suppressClick=false,authorized=false,authTimer,authRequest=0;
const wrap=window.listenDirect;
const menu=$('tMenu'),repair=$('simpleRepair');
window.isSimpleMode=()=>enabled;
function closeMenu(){menu.hidden=true;$('brandMenu').setAttribute('aria-expanded','false');}
function openMenu(trigger){if(enabled)return;const open=menu.hidden;closeMenu();if(!open)return;menu.hidden=false;const r=trigger.getBoundingClientRect();menu.style.top=Math.min(r.bottom+8,innerHeight-180)+'px';menu.style.left=Math.max(12,Math.min(r.left,innerWidth-260))+'px';$('brandMenu').setAttribute('aria-expanded','true');$('simpleMenuItem').focus();}
$('brandMenu').onclick=()=>openMenu($('brandMenu'));
document.addEventListener('pointerdown',e=>{if(!menu.hidden&&!e.composedPath().some(n=>n===menu||n===$('brandMenu')))closeMenu();},true);
const freshLimit=()=>window.currentGroup?.()?window.groupFreshnessMillis?.()||15000:Math.max(15000,(window.getDevicePollSeconds?.(serial)||6)*1000+9000);
function renderConnection(){if(!enabled)return;const age=lastAt?Date.now()-lastAt:0,fresh=lastAt&&age<=freshLimit()&&connectionState==='connected';$('simpleStatus').hidden=!!fresh;$('simpleAge').hidden=!!fresh||!lastAt;if(!fresh){$('simpleStatus').textContent=document.documentElement.lang==='en'?(lastAt?'Connection lost':'Waiting for data…'):(lastAt?'Зв’язок втрачено':'Очікую дані…');const seconds=Math.max(0,Math.floor(age/1000)),en=document.documentElement.lang==='en';$('simpleAge').textContent=seconds>=86400?(en?'Over a day ago':'Понад добу тому'):seconds>=3600?Math.floor(seconds/3600)+(en?' h ':' год ')+Math.floor(seconds%3600/60)+(en?' min ago':' хв тому'):seconds>=60?Math.floor(seconds/60)+(en?' min ago':' хв тому'):seconds+(en?' s ago':' с тому');}}
function eligible(){return !enabled&&verified&&serial===verified.serial&&lastAt&&Date.now()-lastAt<=freshLimit()&&$('connectionStatus').dataset.kind==='connected';}
function updateEnable(){if(window.updateSimpleEligibility){window.updateSimpleEligibility();return;}$('simpleEnable').disabled=!eligible();$('simpleTarget').textContent=verified?((verified.label||$('deviceHeading').textContent)+' · '+(window.connectionIdentityCaption?.(verified.serial)||'SN '+verified.serial)):'Спочатку підключіть інвертор і дочекайтеся свіжих даних.';}
$('simpleMenuItem').onclick=()=>{closeMenu();updateEnable();$('simpleEnableDialog').showModal();};
$('simpleEnable').onclick=()=>{updateEnable();if(eligible())native('enableSimpleMode',$('simpleEntryPin').value);};
$('simpleEnableCancel').onclick=()=>$('simpleEnableDialog').close();
function clearHold(cancelNative=true){clearTimeout(redTimer);clearTimeout(exitTimer);redTimer=exitTimer=null;hold=null;$('simpleExitProgress').hidden=true;$('simpleExitProgress').value=0;$('simpleRepairLabel').textContent=busy?'Відновлюю зв’язок…':'Відновити зв’язок';repair.classList.remove('exit-warning','outline-holding');if(cancelNative)native('cancelSimpleExit');}
function closeExit(){authRequest++;clearTimeout(authTimer);authorized=false;clearHold();$('simplePin').value='';$('simpleExitConfirm').disabled=true;$('simpleExitMessage').textContent='';if($('simpleExitDialog').open)$('simpleExitDialog').close();}
function apply(info){
 const entering=!!info.enabled&&!enabled;
 enabled=!!info.enabled;busy=!!info.busy;document.body.classList.toggle('simple-mode',enabled);$('simplePanel').hidden=!enabled;$('brandMenu').disabled=enabled;
 if(enabled){if(entering){closeMenu();window.selectMainTab?.('main');for(const d of document.querySelectorAll('dialog[open]'))if(d.id!=='simpleExitDialog')d.close();card.closeAppearance(false);card.closeSettings?.();card.closeDetails?.();}card.setAttribute('data-simple','');card.shadowRoot?.querySelectorAll('[role="button"],input,button,select,[tabindex]').forEach(el=>{if(!el.hasAttribute('data-simple-tab'))el.setAttribute('data-simple-tab',el.getAttribute('tabindex')??'');el.setAttribute('tabindex','-1');});}
 else {card.removeAttribute('data-simple');card.shadowRoot?.querySelectorAll('[data-simple-tab]').forEach(el=>{const old=el.getAttribute('data-simple-tab');if(old)el.setAttribute('tabindex',old);else el.removeAttribute('tabindex');el.removeAttribute('data-simple-tab');});closeExit();}
 repair.setAttribute('aria-busy',String(busy));$('simpleRepairLabel').textContent=busy?'Відновлюю зв’язок…':'Відновити зв’язок';
 if(info.text)$('simpleStatus').textContent=info.text;updateEnable();renderConnection();
}
// Prevent every interactive surface inside the LCD, including its clock and gauges.
for(const type of ['click','pointerdown','keydown'])card.shadowRoot?.addEventListener(type,e=>{if(enabled){e.preventDefault();e.stopImmediatePropagation();}},true);
const blockStyle=document.createElement('style');blockStyle.textContent=':host([data-simple]) [data-open-appearance],:host([data-simple]) [data-gear]{visibility:hidden!important}:host([data-simple]) [role="button"]{cursor:default!important}';card.shadowRoot?.append(blockStyle);
wrap('onAppReady',info=>{serial=String(info.serial||'');if(info.simpleMode){enabled=true;document.body.classList.add('simple-mode');}},true);wrap('onAppReady',info=>{if(info.simpleMode)apply({enabled:true,text:'Підключаюсь до вашого інвертора…'});});
wrap('onActiveDevice',info=>{const next=String(info.serial||'');if(next!==serial)lastAt=0;serial=next;verified=null;updateEnable();});
wrap('onDeviceInfo',info=>{if(String(info.serial)===serial)verified=info;updateEnable();});
wrap('onTelemetry',data=>{if(String(data.serial)!==serial)return;lastAt=data.at;connectionState='connected';updateEnable();renderConnection();});
wrap('onConnectionStatus',info=>{connectionState=info.kind;updateEnable();renderConnection();});
wrap('onGroupSelected',data=>{const next=String(data.serial||'group:'+data.group);if(next!==serial)lastAt=0;serial=next;connectionState='connecting';renderConnection();});wrap('onGroupTelemetry',data=>{if(serial!==String(data.serial||'group:'+data.group))return;if(data.complete&&data.at)lastAt=data.at;connectionState=data.complete?'connected':'reconnecting';renderConnection();});
window.onSimpleMode=apply;
function beginHold(kind,id){if(!enabled||hold)return;suppressClick=false;authorized=false;hold={kind,id,at:Date.now()};repair.classList.add('outline-holding');native('beginSimpleExit');$('simpleExitProgress').hidden=true;$('simpleExitProgress').value=0;redTimer=setTimeout(()=>{repair.classList.add('exit-warning');},5000);exitTimer=setTimeout(()=>{hold=null;$('simpleExitProgress').hidden=true;suppressClick=true;repair.classList.remove('exit-warning','outline-holding');$('simplePin').value='';$('simpleExitConfirm').disabled=true;$('simpleExitMessage').textContent='';$('simpleExitDialog').showModal();$('simplePin').focus();},10000);}
repair.addEventListener('pointerdown',e=>{if(e.button!==0)return;beginHold('pointer',e.pointerId);repair.setPointerCapture?.(e.pointerId);});
repair.addEventListener('pointerup',e=>{if(hold?.kind==='pointer'&&hold.id===e.pointerId){suppressClick=repair.classList.contains('exit-warning')||!!hold.moved||Date.now()-(hold.at||Date.now())>=500;clearHold();}});
// A held press (>=500ms) is never interpreted as a repair tap.
repair.addEventListener('pointerdown',()=>{if(hold)hold.at=Date.now();});
for(const type of ['pointercancel','lostpointercapture'])repair.addEventListener(type,()=>{if(hold){suppressClick=true;clearHold();}});
repair.addEventListener('pointermove',e=>{if(hold&&!(e.buttons&1)){suppressClick=true;clearHold();}});
repair.addEventListener('contextmenu',e=>e.preventDefault());
repair.addEventListener('keydown',e=>{if(![' ','Enter'].includes(e.key))return;e.preventDefault();if(!e.repeat)beginHold('key',e.key);});
repair.addEventListener('keyup',e=>{if(hold?.kind!=='key'||hold.id!==e.key)return;e.preventDefault();suppressClick=true;const short=!repair.classList.contains('exit-warning')&&Date.now()-(hold.at||Date.now())<500;clearHold();if(short&&!busy)native('repairSimpleMode');});
repair.addEventListener('click',e=>{e.preventDefault();if(suppressClick){suppressClick=false;return;}if(!busy&&!$('simpleExitDialog').open)native('repairSimpleMode');});
repair.addEventListener('blur',()=>{if(hold){suppressClick=true;clearHold();}});
$('simpleExitCancel').onclick=closeExit;$('simpleExitDialog').addEventListener('cancel',e=>{e.preventDefault();closeExit();});
$('simplePin').addEventListener('input',()=>{authorized=false;clearTimeout(authTimer);$('simpleExitConfirm').disabled=true;$('simpleExitMessage').textContent='';authRequest++;if($('simplePin').value.length===4)native('unlockSimpleExit',$('simplePin').value,authRequest);});
window.onSimpleExitAuth=result=>{if(!enabled||!$('simpleExitDialog').open||$('simplePin').value.length!==4||result.request!==authRequest)return;authorized=!!result.allowed;$('simpleExitConfirm').disabled=!authorized;$('simpleExitMessage').textContent=authorized?'Натисніть червону кнопку для переходу.':'Неправильний пароль або час очікування. Спробуйте ще раз.';if(authorized)authTimer=setTimeout(()=>{authorized=false;$('simpleExitConfirm').disabled=true;$('simpleExitMessage').textContent='Час підтвердження вичерпано. Введіть пароль ще раз.';},30000);};
$('simpleExitConfirm').onclick=()=>{if(authorized){$('simpleExitConfirm').disabled=true;native('confirmSimpleExit');}};
wrap('onAppPaused',()=>{closeMenu();closeExit();},true);
window.registerDirectBack(()=>{if($('simpleExitDialog').open){closeExit();return true;}if(enabled)return false;if(!menu.hidden){closeMenu();return true;}if($('simpleEnableDialog').open){$('simpleEnableDialog').close();return true;}return false;});
setInterval(()=>{updateEnable();if(!enabled)return;if(hold){const seconds=Math.min(10,(Date.now()-hold.at)/1000);$('simpleExitProgress').value=seconds;$('simpleRepairLabel').textContent=document.documentElement.lang==='en'?'Keep holding: '+Math.ceil(10-seconds)+' s':'Утримуйте ще '+Math.ceil(10-seconds)+' с';}renderConnection();},1000);
})();
