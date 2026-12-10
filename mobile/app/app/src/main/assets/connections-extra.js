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
    var title=$('manualConnectionTitle'); if(title) title.textContent='Ввести параметри сервера MQTT';
    var hostLabel=$('hostLabel'); if(hostLabel) hostLabel.textContent='Хост брокера MQTT';
    if($('host')){$('host').maxLength=253;$('host').inputMode='url';}
    if($('serial')){$('serial').maxLength=128;$('serial').inputMode='text';}
    var ipHint=$('ipSearchHint'); if(ipHint) ipHint.textContent='Наприклад: 192.168.25.10 або mqtt.example.com';
    showHelp('EMQX Cloud: захищене MQTT/TLS-з’єднання. Типовий TLS-порт 8883. Налаштування можна імпортувати QR-кодом із Deye Hub.');
    var port=$('port'); if(port) port.value='8883';
    var serialLabel=$('serialLabel'); if(serialLabel) serialLabel.textContent='Device ID (тема deye/<id>/telemetry)';
    var serial=$('serial'); if(serial){ serial.required=true; }
    if($('scanCloudQr')) $('scanCloudQr').hidden=false;
    window.__deyeFormTransport='mqtt';
  }
  function wire(){
    var b=$('transportBoard'), m=$('transportMqtt');
    if(b) b.onclick=function(){ setBoard(); };
    if(m) m.onclick=function(){ setMqtt(); };
    var scan=$('scanCloudQr');
    if(scan) scan.onclick=function(){ native('scanCloudQr'); };
    window.onCloudQrImported=function(cfg){
      setMqtt();
      $('host').value=cfg.host;
      $('port').value=String(cfg.port);
      $('serial').value=cfg.device;
      $('dialogStatus').textContent='Настройки EMQX импортированы. Подключаюсь по '+(cfg.tls?'TLS':'TCP')+'…';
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
