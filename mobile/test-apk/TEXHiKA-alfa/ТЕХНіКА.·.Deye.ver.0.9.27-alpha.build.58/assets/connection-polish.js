/* Presentation only. The accepted actions delegate to the original 0.9.20 handlers. */
window.initConnectionPolish=function(){'use strict';
const $=id=>document.getElementById(id),t=(uk,en)=>document.documentElement.lang==='en'?en:uk,entry=$('directConnection'),originalDirect=entry.onclick;
const d=document.createElement('dialog');d.id='directConfirm';d.setAttribute('aria-labelledby','directConfirmTitle');d.setAttribute('aria-describedby','directConfirmHelp');d.innerHTML='<button type="button" class="confirm-close" id="cancelDirect" aria-label="Закрити">×</button><h2 id="directConfirmTitle"></h2><p id="directConfirmHelp"></p><p id="directConfirmAdvice"></p><div class="confirm-actions"><button type="button" id="tryAutomatic"></button><button type="button" id="confirmDirect"></button></div>';document.body.append(d);
function close(){if(d.open)d.close();}
function labels(){$('transportV5').innerHTML='<span class="v5-name">SolarMan<br>V5</span><span class="recommended">'+t('Рекомендовано','Recommended')+'</span>';$('directConfirmTitle').textContent=t('ПІД’ЄДНАТИСЯ НАПРЯМУ ДО ЛОГЕРА?','CONNECT DIRECTLY TO THE LOGGER?');$('directConfirmHelp').innerHTML=t('Для роботи <strong>без роутера</strong>: телефон підключається до Wi-Fi самого логера.','For use <strong>without a router</strong>: your phone connects to the logger’s own Wi-Fi.');$('directConfirmAdvice').innerHTML=t('У домашній мережі краще почати з <strong>автопошуку SolarMan V5</strong>.','On your home network, start with <strong>SolarMan V5 automatic discovery</strong>.');$('tryAutomatic').textContent=t('Спробувати автопошук','Try automatic discovery');$('confirmDirect').textContent=t('Так, напряму','Yes, connect directly');$('cancelDirect').setAttribute('aria-label',t('Закрити','Close'));}
entry.onclick=()=>{if(window.isSimpleMode?.())return;labels();if(!d.open)d.showModal();};
$('cancelDirect').onclick=close;d.addEventListener('cancel',e=>{e.preventDefault();close();});d.addEventListener('click',e=>{if(e.target===d){const r=d.getBoundingClientRect();if(e.clientX<r.left||e.clientX>r.right||e.clientY<r.top||e.clientY>r.bottom)close();}});
$('tryAutomatic').onclick=()=>{if(!d.open)return;close();$('transportV5').click();};
$('confirmDirect').onclick=()=>{if(!d.open)return;close();originalDirect.call(entry);};
window.registerDirectBack(()=>{if(!d.open)return false;close();return true;});for(const event of ['onAppPaused','onActiveDevice','onGroupSelected','onSimpleMode'])window.listenDirect(event,close);
window.addEventListener('deye-lcd-tehnika-language',()=>{close();labels();});labels();
// The interval page keeps its keyboard-aware geometry independently of connection routing.
function viewport(){const h=window.visualViewport?.height||innerHeight;document.documentElement.style.setProperty('--connection-height',h+'px');$('configurationDialog').style.maxHeight=Math.max(100,h-16)+'px';}
window.visualViewport?.addEventListener('resize',viewport);window.addEventListener('resize',viewport);viewport();
};
