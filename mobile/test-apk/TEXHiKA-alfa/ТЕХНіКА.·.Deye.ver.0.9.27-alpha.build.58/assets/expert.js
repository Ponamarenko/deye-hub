/* Password-gated read-only profile explorer. Authentication lives in Android. */
(() => {
  'use strict';
  const $=id=>document.getElementById(id);
  const panel=$('expertDialog');if(panel.tagName!=='DIALOG'){panel.showModal=()=>{panel.hidden=false;panel.dataset.inlineOpen='true';};panel.close=()=>{panel.hidden=true;delete panel.dataset.inlineOpen;};Object.defineProperty(panel,'open',{configurable:true,get:()=>panel.dataset.inlineOpen==='true'});}
  const native=(name,...args)=>window.Native?.[name]?.(...args);
  let access=null, rows=[], paused=false, nodes=new Map(), authPending=false;
  const labels={waiting:'Очікування читання',ok:'Прочитано',stale:'Застарілі дані',error:'Помилка читання',invalid:'Не пройшло перевірку профілю',inactive:'Неактивно за налаштуваннями',inapplicable:'Не для цієї конфігурації','pack-unknown':'Кількість батарей не визначено',derived:'Обчислюваний · без правила читання',unsupported:'Функція читання не підтримується'};
  function clearPassword(){ $('expertPassword').value='';$('unlockExpert').disabled=false;authPending=false; }
  function reset(){
    access=null;rows=[];paused=false;nodes.clear();$('expertList').replaceChildren();$('expertSearch').value='';
    $('expertGroup').replaceChildren(new Option('Усі групи',''));$('expertCount').textContent='Очікування профілю…';
    $('expertGroupButton').textContent='Усі групи';$('expertGroupButton').setAttribute('aria-expanded','false');$('expertGroups').hidden=true;$('expertGroups').replaceChildren();
    $('expertProfile').textContent='Підключи інвертор, щоб визначити профіль.';
    $('expertPause').textContent='Пауза';$('expertPause').setAttribute('aria-pressed','false');
  }
  function close(){native('closeExpert');clearPassword();reset();if($('expertDialog').open)$('expertDialog').close();if($('expertPasswordDialog').open)$('expertPasswordDialog').close();}
  $('expertButton').onclick=()=>{clearPassword();$('expertPasswordError').textContent='';if(!$('expertPasswordDialog').open)$('expertPasswordDialog').showModal();$('expertPassword').focus();};
  $('expertPasswordForm').onsubmit=e=>{e.preventDefault();if(authPending || !$('expertPassword').value)return;authPending=true;$('unlockExpert').disabled=true;const password=$('expertPassword').value;$('expertPassword').value='';native('unlockExpert',password);};
  window.onExpertAccess=info=>{
    // A late Android reply must not reopen a dialog the user already dismissed.
    if(!$('expertPasswordDialog').open || !authPending){if(info.unlocked)native('closeExpert');return;}
    clearPassword();
    if(!info.unlocked){$('expertPasswordError').textContent=info.text||'Неправильний пароль';$('expertPassword').focus();return;}
    reset();access=info;$('expertPasswordDialog').close();$('expertDialog').showModal();
    $('expertProfile').textContent=info.profile?info.profile+' · '+(window.connectionIdentityCaption?.(info.serial)||'SN '+info.serial):'Підключи інвертор, щоб визначити профіль.';
  };
  window.onExpertLocked=()=>{clearPassword();reset();for(const id of ['expertDialog','expertPasswordDialog'])if($(id).tagName==='DIALOG'&&$(id).open)$(id).close();};
  window.onExpertSession=info=>{reset();access=info;$('expertProfile').textContent=(info.profile||'Профіль ще не визначено')+' · '+(window.connectionIdentityCaption?.(info.serial)||'SN '+info.serial);};
  function format(row){
    if(row.value===null || row.value===undefined)return '—';
    if(['binary_sensor','switch'].includes(row.platform))return row.value===true||row.value===1?'Увімкнено':row.value===false||row.value===0?'Вимкнено':String(row.value);
    if(typeof row.value==='number')return new Intl.NumberFormat('uk-UA',{maximumFractionDigits:6}).format(row.value);
    if(Array.isArray(row.value))return row.value.join(' · ');
    return String(row.value).replace(/\u0000/g,'').trim()||'Порожнє значення';
  }
  function rowNode(row){
    let node=nodes.get(row.id);
    if(!node){node=document.createElement('article');node.className='expert-row';
      for(const cls of ['expert-name','expert-value','expert-meta','expert-row-status']){const child=document.createElement(cls==='expert-name'?'h3':'p');child.className=cls;node.append(child);}
      nodes.set(row.id,node);
    }
    const [name,value,meta,status]=node.children;
    name.textContent=row.name||'Стан інвертора · без назви у профілі';value.textContent=format(row)+(row.value!==null&&row.value!==undefined&&row.unit?' '+row.unit:'');
    meta.textContent=row.group+' · '+row.platform+' · '+row.interval+' с';
    status.textContent=(labels[row.status]||row.status)+(row.at?' · '+new Date(row.at).toLocaleTimeString('uk-UA'):'')+(row.error?' · '+row.error:'');
    node.dataset.status=row.status;return node;
  }
  function render(){
    const query=$('expertSearch').value.trim().toLocaleLowerCase('uk-UA'),group=$('expertGroup').value;
    const visible=rows.filter(r=>(!group||r.group===group)&&(!query||[r.name,r.group,r.platform,r.id].some(v=>String(v).toLocaleLowerCase('uk-UA').includes(query))));
    const all=rows.length,read=rows.filter(r=>r.value!==null&&r.value!==undefined).length;
    $('expertCount').textContent=`${visible.length} / ${all} показників · зі значенням ${read}`;
    const wanted=visible.map(rowNode),list=$('expertList');
    // Reuse rows: live refresh retains scroll position, focus and selection.
    const old=[...list.children];if(old.length!==wanted.length||old.some((n,i)=>n!==wanted[i]))list.replaceChildren(...wanted);
    if(!visible.length){const empty=document.createElement('p');empty.className='helper';empty.textContent=all?'За цим пошуком нічого не знайдено.':'Очікування визначення профілю та даних інвертора…';list.replaceChildren(empty);}
  }
  let catalogKey='',columns=[];
  window.onExpertData=info=>{
    const key=JSON.stringify([info.epoch,info.profile,info.serial]);
    if(info.definitions){
      columns=(info.rows||[]).map(({name,group,platform,interval,unit})=>({name,group,platform,interval,unit}));
      catalogKey=key;
    }else if(key===catalogKey&&info.rows?.length===columns.length)info.rows=info.rows.map((r,i)=>({...columns[i],...r}));

    if(!access||paused||!$('expertDialog').open||String(info.serial)!==String(access.serial)||info.epoch!==access.epoch)return;
    if(access.profile&&info.profile!==access.profile)return;access.profile=info.profile;rows=info.rows||[];
    $('expertProfile').textContent=info.profile+' · '+(window.connectionIdentityCaption?.(info.serial)||'SN '+info.serial);
    const groups=[...new Set(rows.map(r=>r.group))];
    if(groups.join('\n')!==[...$('expertGroup').options].slice(1).map(o=>o.value).join('\n')){
      const selected=$('expertGroup').value;$('expertGroup').replaceChildren(new Option('Усі групи',''),...groups.map(g=>new Option(g,g)));$('expertGroup').value=groups.includes(selected)?selected:'';
    }
    render();
  };
  $('expertSearch').oninput=render;$('expertGroup').onchange=()=>{$('expertGroupButton').textContent=$('expertGroup').selectedOptions[0]?.textContent||'Усі групи';render();};
  $('expertGroupButton').onclick=()=>{
    const open=$('expertGroups').hidden;$('expertGroups').hidden=!open;$('expertGroupButton').setAttribute('aria-expanded',String(open));
    if(open)$('expertGroups').replaceChildren(...[...$('expertGroup').options].map(option=>{
      const button=document.createElement('button');button.type='button';button.textContent=option.textContent;button.setAttribute('aria-pressed',String(option.value===$('expertGroup').value));
      button.onclick=()=>{$('expertGroup').value=option.value;$('expertGroup').onchange();$('expertGroups').hidden=true;$('expertGroupButton').setAttribute('aria-expanded','false');$('expertGroupButton').focus();};return button;
    }));
  };
  $('expertPause').onclick=()=>{if(!access)return;paused=!paused;$('expertPause').textContent=paused?'Продовжити':'Пауза';$('expertPause').setAttribute('aria-pressed',String(paused));native('pauseExpert',paused);$('expertConnection').textContent=paused?'На паузі':'Оновлення…';};
  window.listenDirect('onConnectionStatus',info=>{if(access&&!paused)$('expertConnection').textContent=info.kind==='connected'?'Онлайн':info.kind==='reconnecting'?'Відновлення зв’язку…':info.text||'Очікування…';});
  for(const id of ['closeExpert','closeExpertPassword'])$(id).onclick=close;
  for(const id of ['expertDialog','expertPasswordDialog'])$(id).addEventListener('cancel',e=>{e.preventDefault();close();});
  window.registerDirectBack(()=>{if($('expertDialog').open||$('expertPasswordDialog').open){close();return true;}return false;});
})();
