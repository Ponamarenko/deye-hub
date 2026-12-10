/* User-initiated diagnostic ZIP. Collection, FC03 policy and file creation live in native code. */
(()=>{'use strict';
 const $=id=>document.getElementById(id),t=(uk,en)=>document.documentElement.lang==='en'?en:uk;
 const call=(name,...args)=>{if(typeof window.Native?.[name]!=='function')throw Error(t('Інструмент доступний в Android-застосунку','This tool requires the Android app'));window.Native[name](...args);};
 const button=document.createElement('button');button.id='diagnosticCollectButton';button.type='button';button.className='neon blue full';
 button.innerHTML='<strong>Діагностичний ZIP · FC03</strong><small>Зібрати регістри для покращення підтримки</small>';
 const _psb=$('publicSupportButton'); if(_psb)_psb.before(button); else document.querySelector('#toolEntry')?.prepend(button);
 const dialog=document.createElement('dialog');dialog.id='diagnosticDialog';dialog.setAttribute('aria-labelledby','diagnosticTitle');
 dialog.innerHTML='<div class="dialog-header"><h2 id="diagnosticTitle">Діагностичний ZIP</h2><button class="close" type="button" aria-label="Закрити">×</button></div><p id="diagnosticHint" class="helper"></p><label for="diagnosticTarget">Інвертор</label><select id="diagnosticTarget"></select><p id="diagnosticIdentity" class="helper"></p><progress id="diagnosticProgress" max="100" value="0" style="width:100%"></progress><p id="diagnosticStatus" role="status" aria-live="polite"></p><p id="diagnosticPrivacy" class="helper"></p><div style="display:grid;gap:10px"><button id="diagnosticStart" type="button" class="primary full">Зібрати ZIP</button><button id="diagnosticCancel" type="button" class="secondary full" hidden>Зупинити та зберегти частковий</button><button id="diagnosticShare" type="button" class="primary full" hidden>Зберегти або надіслати ZIP</button></div>';
 document.body.append(dialog);let session='',running=false,pending=false,active=null,last=null,preflight=null,preflightTimer;
 const fail=e=>{$('diagnosticStatus').textContent=e.message||String(e);pending=false;paint();};
 function targets(){const group=window.currentGroup?.();if(group)return group.members||[];const state=window.getLoggerSearchState?.();const id=state?.active?.serial||active?.serial;const saved=state?.saved?.find(d=>d.serial===id);return id?[{...saved,...active,serial:id}]:[];}
 function refreshTargets(){if(running||pending)return;const select=$('diagnosticTarget'),old=select.value;select.replaceChildren();for(const d of targets()){const o=document.createElement('option');o.value=d.serial;o.textContent=d.label||d.name||d.serial;select.append(o);}if([...select.options].some(o=>o.value===old))select.value=old;paint();}
 function paint(){
  const locked=running||pending;$('diagnosticTarget').disabled=locked;$('diagnosticStart').disabled=locked||!$('diagnosticTarget').value;$('diagnosticStart').hidden=locked;$('diagnosticCancel').hidden=!locked;$('diagnosticShare').hidden=locked||!session||!last?.ready;
  $('diagnosticHint').textContent=t('Лише читання FC03. Відомі діапазони п’яти профілів Deye; команди запису вимкнені. Під час збору моніторинг цього підключення очікує. Залиш застосунок відкритим.','FC03 reads only. Known ranges from five Deye profiles; writes are disabled. Monitoring on this connection waits during collection. Keep the app open.');
  $('diagnosticPrivacy').textContent=t('ZIP містить сирі регістри й серійні номери обладнання. Звіт створюється локально; надсилання обираєш сам.','The ZIP includes raw registers and equipment serial numbers. It is created locally; sharing is your choice.');
  $('diagnosticIdentity').textContent=last?.device&&locked?t('Збір із пристрою: ','Collecting device: ')+last.device:t('Збирається один фізичний інвертор. Порожнє поле не підміняється нулем.','One physical inverter per report. Unknown values are not replaced with zero.');
 }
 button.onclick=()=>{refreshTargets();dialog.showModal();try{call('getDiagnosticState');}catch(e){fail(e);}};
 dialog.querySelector('.close').onclick=()=>dialog.close();
 $('diagnosticStart').onclick=()=>{if(running||pending)return;const id=$('diagnosticTarget').value;if(!id)return;try{
  preflight={device:id,request:-Math.floor(Math.random()*1000000)-927};
  pending=true;session='';last=null;$('diagnosticProgress').value=0;$('diagnosticStatus').textContent=t('Готую сеанс…','Preparing…');paint();
  clearTimeout(preflightTimer);preflightTimer=setTimeout(()=>{if(preflight){preflight=null;fail(Error(t('Не отримано каталог інвертора. Повтори після відновлення зв’язку.','Device catalogue unavailable. Retry after reconnecting.')));}},8000);call('diagnosticCatalog',id,preflight.request);
 }catch(e){fail(e);}};
 $('diagnosticCancel').onclick=()=>{try{if(preflight){preflight=null;clearTimeout(preflightTimer);pending=false;paint();$('diagnosticStatus').textContent=t('Підготовку скасовано','Preparation cancelled');return;}call('cancelDiagnostic');$('diagnosticStatus').textContent=t('Завершую поточний запит і зберігаю частковий ZIP…','Finishing the current request and saving a partial ZIP…');}catch(e){fail(e);}};
 $('diagnosticShare').onclick=()=>{try{call('shareDiagnostic',session);}catch(e){fail(e);}};
 window.listenDirect('onDiagnosticCatalog',data=>{if(!preflight||data.device!==preflight.device||data.request!==preflight.request)return;const id=preflight.device;preflight=null;clearTimeout(preflightTimer);try{if(data.error)throw Error(data.error);const snapshot=window.getControlDiagnosticSnapshot?.(id,data)||{device:id,status:'runtime_snapshot_unavailable',fields:[]};call('startDiagnostic',id,JSON.stringify(snapshot));}catch(e){fail(e);}});
 window.listenDirect('onDiagnosticProgress',data=>{
  pending=false;last=data;session=data.session||session;running=['preparing','running','packing'].includes(data.state)&&!data.ready;
  const labels={preparing:t('Підготовка','Preparing'),running:t('Читаю регістри','Reading registers'),packing:t('Формую ZIP','Creating ZIP'),complete:t('Прохід завершено','Survey finished'),cancelled:t('Збір зупинено · частковий звіт','Stopped · partial report'),limited:t('Досягнуто ліміт · частковий звіт','Limit reached · partial report'),connection_error:t('Проблема зв’язку · частковий звіт','Connection error · partial report'),identity_mismatch:t('Ідентичність змінилася · частковий звіт','Identity changed · partial report'),interrupted:t('Відновлено частковий звіт','Recovered report'),error:t('Помилка','Error')};
  const details=data.planned?`${t('Перевірено','Attempted')} ${data.attempted||0}/${data.planned}; ${t('отримано','received')} ${data.read||0}; ${t('із помилкою','with errors')} ${data.failed||0}; ${t('запитів','requests')} ${data.requests||0}`:'';
  $('diagnosticStatus').textContent=[labels[data.state]||data.state,details,data.reason,data.ready?`${data.filename} · ${Math.ceil(data.bytes/1024)} KB`:null].filter(Boolean).join('\n');$('diagnosticStatus').style.whiteSpace='pre-line';
  $('diagnosticProgress').value=data.ready?100:data.state==='packing'?98:Math.min(97,data.planned?(data.attempted||0)/data.planned*95:0);paint();
 });
 for(const event of ['onAppReady','onActiveDevice','onDeviceInfo'])window.listenDirect(event,d=>{active=d;if(dialog.open)refreshTargets();});
 for(const event of ['onGroupSelected','onGroupClosed','onSavedDevices'])window.listenDirect(event,()=>{if(dialog.open)refreshTargets();});
 window.listenDirect('onAppResumed',()=>{if(dialog.open)try{call('getDiagnosticState');}catch(e){fail(e);}});
 window.listenDirect('onSimpleMode',d=>{button.hidden=!!d.enabled;if(d.enabled)dialog.close();});
 window.registerDirectBack(()=>{if(dialog.open){dialog.close();return true;}return false;});paint();
})();
