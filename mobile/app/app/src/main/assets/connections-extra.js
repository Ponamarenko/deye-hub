/* Extra connection kinds: Deye Hub board (ESP32 bridge) and MQTT server.
   Board: data comes from the board HTTP endpoints /api/live and /status.
   MQTT: data comes from topic deye/<device_id>/telemetry on the broker.
   The other kinds (V5 / Modbus TCP / direct to logger) stay in app.js. */
(function(){
  'use strict';
  var $=function(id){return document.getElementById(id);};
  function native(m){ try{ if(window.Native && typeof window.Native[m]==='function') return window.Native[m].apply(null, Array.prototype.slice.call(arguments,1)); }catch(e){} }
  function setPressed(id,val){ var el=$(id); if(el) el.setAttribute('aria-pressed', String(!!val)); }
  function clearAll(){
    setPressed('transportV5',false); setPressed('transportTcp',false);
    setPressed('transportBoard',false); setPressed('transportMqtt',false);
    if($('directConnection')) $('directConnection').setAttribute('aria-pressed','false');
  }
  function showHelp(text){ var h=$('transportHelp'); if(h) h.textContent=text; }
  function setBoard(){
    clearAll(); setPressed('transportBoard',true);
    var sel=$('connectionTransport'); if(sel) sel.value='board';
    var tcpActions=$('tcpActions'); if(tcpActions) tcpActions.hidden=true;
    var logBtn=$('loggerSetupButton'); if(logBtn) logBtn.hidden=true;
    var logInForm=$('loggerSetupInForm'); if(logInForm) logInForm.hidden=true;
    var serialWrap=$('serialLookupActions'); if(serialWrap) serialWrap.hidden=false;
    var title=$('manualConnectionTitle'); if(title) title.textContent='Ввести IP та параметри плати Deye Hub';
    var hostLabel=$('hostLabel'); if(hostLabel) hostLabel.textContent='IP-адреса плати Deye Hub (ESP32)';
    if($('host')){$('host').maxLength=15;$('host').inputMode='decimal';}
    if($('serial')){$('serial').maxLength=64;$('serial').inputMode='text';}
    if($('scanCloudQr')) $('scanCloudQr').hidden=true;
    if($('mqttFields')) $('mqttFields').hidden=true;
    var ipHint=$('ipSearchHint'); if(ipHint) ipHint.textContent='Пошук плат Deye Hub у поточній Wi-Fi-мережі.';
    showHelp('Плата Deye Hub (ESP32-бридж): дані читаються з /api/live та /status на платі. Порт зазвичай 80.');
    var port=$('port'); if(port) port.value='80';
    var serial=$('serial'); if(serial){ serial.required=false; }
    window.__deyeFormTransport='board';
  }
  function setMqtt(){
    clearAll(); setPressed('transportMqtt',true);
    var sel=$('connectionTransport'); if(sel) sel.value='mqtt';
    var tcpActions=$('tcpActions'); if(tcpActions) tcpActions.hidden=true;
    var title=$('manualConnectionTitle'); if(title) title.textContent='Ввести параметри брокера MQTT';
    var hostLabel=$('hostLabel'); if(hostLabel) hostLabel.textContent='Адреса брокера MQTT';
    if($('host')){$('host').maxLength=253;$('host').inputMode='url';}
    if($('serial')){$('serial').maxLength=128;$('serial').inputMode='text';}
    var ipHint=$('ipSearchHint'); if(ipHint) ipHint.textContent='Хост або IP брокера, наприклад broker.example.com';
    showHelp('MQTT 3.1.1: адреса, порт, TLS, логін і пароль брокера. Типовий порт 8883 для TLS і 1883 без TLS. Налаштування можна імпортувати QR-кодом із плати.');
    var serialLabel=$('serialLabel'); if(serialLabel) serialLabel.textContent='Device ID · тема <префікс>/<id>/telemetry';
    var serialHint=$('serialHint'); if(serialHint) serialHint.textContent='Ідентифікатор плати: з QR-коду або введи вручну.';
    var serial=$('serial'); if(serial){ serial.required=true; }
    if($('scanCloudQr')) $('scanCloudQr').hidden=false;
    if($('mqttFields')) $('mqttFields').hidden=false;
    prefillMqtt();
    window.__deyeFormTransport='mqtt';
  }
  // Saved MQTT settings come back into the form, so manual edits start from
  // the last working broker instead of an empty dialog.
  // The form starts empty: no broker address or credentials are built in.
  // Only settings the user saved earlier are put back.
  function prefillMqtt(){
    var raw=native('getMqttConfig'),cfg=null;
    if(raw){ try{ cfg=JSON.parse(raw); }catch(e){ cfg=null; } }
    if(!cfg){ if($('port') && !$('port').value) $('port').value='8883'; return; }
    if(cfg.host && $('host') && !$('host').value.trim()) $('host').value=cfg.host;
    if($('port')) $('port').value=String(cfg.port||8883);
    if(cfg.device && $('serial') && !$('serial').value.trim()) $('serial').value=cfg.device;
    if(cfg.user && $('mqttUser')) $('mqttUser').value=cfg.user;
    if(cfg.topicPrefix && $('mqttTopic')) $('mqttTopic').value=cfg.topicPrefix;
    if($('mqttTls')) $('mqttTls').checked=cfg.tls!==false;
    if(cfg.hasPassword && $('mqttPass')) $('mqttPass').placeholder='Збережено · введи новий, щоб змінити';
  }
  function wire(){
    var b=$('transportBoard'), m=$('transportMqtt');
    if(b) b.onclick=function(){ setBoard(); };
    if(m) m.onclick=function(){ setMqtt(); };
    var scan=$('scanCloudQr');
    if(scan) scan.onclick=function(){ native('scanCloudQr'); };
    // TLS and the port go together: 8883 with TLS, 1883 without.
    var tls=$('mqttTls');
    if(tls) tls.onchange=function(){
      var p=$('port'); if(!p) return;
      if(tls.checked && p.value==='1883') p.value='8883';
      else if(!tls.checked && p.value==='8883') p.value='1883';
      try{ p.dispatchEvent(new Event('input',{bubbles:true})); }catch(e){}
    };
    window.onCloudQrImported=function(cfg){
      setMqtt();
      $('host').value=cfg.host;
      $('port').value=String(cfg.port);
      $('serial').value=cfg.device;
      if($('mqttUser')) $('mqttUser').value=cfg.user||'';
      if($('mqttTopic')) $('mqttTopic').value=cfg.topicPrefix||'deye';
      if($('mqttTls')) $('mqttTls').checked=cfg.tls!==false;
      if($('mqttPass')){ $('mqttPass').value=''; $('mqttPass').placeholder='Імпортовано з QR-коду'; }
      $('dialogStatus').textContent='Налаштування з QR-коду імпортовано. Підключаюсь по '+(cfg.tls?'TLS':'TCP')+'…';
      var form=$('connectionForm');
      if(form) form.requestSubmit();
    };
    window.onCloudQrError=function(err){
      var status=$('dialogStatus');
      if(status) status.textContent='Ошибка QR: '+(err.message||'не удалось прочитать код');
    };
    var sel=$('connectionTransport');
    if(sel){
      var hasBoard=false, hasMqtt=false;
      for(var i=0;i<sel.options.length;i++){
        if(sel.options[i].value==='board')hasBoard=true;
        if(sel.options[i].value==='mqtt')hasMqtt=true;
      }
      if(!hasBoard){ var o1=document.createElement('option'); o1.value='board'; o1.textContent='Плата Deye Hub (ESP32) · HTTP /api/live'; sel.append(o1); }
      if(!hasMqtt){ var o2=document.createElement('option'); o2.value='mqtt'; o2.textContent='Сервер MQTT · deye/<id>/telemetry'; sel.append(o2); }
    }
    // Include the extra kinds in the form submit: app.js readForm() uses
    // formTransport; when board/mqtt is chosen we override before submit.
    var form=$('connectionForm');
    if(form){
      form.addEventListener('submit', function(){
        var t=window.__deyeFormTransport;
        if(t==='board' || t==='mqtt'){
          var hidden=$('connectionTransport'); if(hidden) hidden.value=t;
          // app.js setTransport only knows v5/modbus-tcp; force the value here.
          try {
            var evt=new Event('input',{bubbles:true});
            var serial=$('serial'); if(serial) serial.dispatchEvent(evt);
          } catch(e){}
        }
      }, true);
    }
  }
  if(document.readyState==='loading') document.addEventListener('DOMContentLoaded', wire);
  else wire();
  window.__deyeSetBoard=setBoard;
  window.__deyeSetMqtt=setMqtt;
})();
