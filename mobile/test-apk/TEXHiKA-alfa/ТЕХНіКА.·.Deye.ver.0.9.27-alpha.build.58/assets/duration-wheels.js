/* Two independent scroll-snap time wheels. Changing a value never starts a service. */
(()=>{'use strict';
 const $=id=>document.getElementById(id),native=(name,...args)=>window.Native?.[name]?.(...args);
 const minutes=[0,1,2,3,4,5,10,15,20,25,30,35,40,45,50,55];let hours=0,mins=5,running=false,pending=false,reason='',end=0,pulses=0;
 try{const saved=JSON.parse(localStorage.getItem('direct-background-duration'));if(saved&&Number.isInteger(saved.hours)&&saved.hours>=0&&minutes.includes(saved.minutes)){hours=Math.min(saved.hours,2);mins=hours===2?0:saved.minutes;}}catch{}
 function summary(){const total=(hours*60+mins)*60000;$('durationSummary').textContent=document.documentElement.lang==='en'?'Run in background: '+hours+' h '+mins+' min':'Працювати у фоні: '+hours+' год '+mins+' хв';$('backgroundStart').disabled=running||!total;localStorage.setItem('direct-background-duration',JSON.stringify({hours,minutes:mins}));}
 let limitMinutes=()=>{};
 function wheel(id,values,value,change){
  const el=$(id);let current=values.indexOf(value);const buttons=values.map((n,i)=>{const b=document.createElement('button');b.type='button';b.textContent=n;b.setAttribute('role','option');b.onclick=()=>select(i,true);el.append(b);return b;});
  function select(i,scroll){current=id==='minutesWheel'&&hours===2?0:Math.max(0,Math.min(values.length-1,i));buttons.forEach((b,j)=>{b.setAttribute('aria-selected',String(j===current));b.tabIndex=j===current?0:-1;});el.setAttribute('aria-valuetext',String(values[current]));change(values[current]);if(scroll)el.scrollTop=current*44;summary();}
  el.addEventListener('scroll',()=>select(Math.round(el.scrollTop/44),false),{passive:true});el.addEventListener('keydown',e=>{let i=current;if(e.key==='ArrowUp')i--;else if(e.key==='ArrowDown')i++;else if(e.key==='Home')i=0;else if(e.key==='End')i=values.length-1;else return;e.preventDefault();select(i,true);buttons[current].focus({preventScroll:true});});
  if(id==='minutesWheel')limitMinutes=()=>{buttons.forEach((b,i)=>{b.hidden=hours===2&&i>0;b.disabled=b.hidden;});if(hours===2)select(0,true);};
  select(current,true);return()=>{el.scrollTop=current*44;};
 }
 const restoreH=wheel('hoursWheel',Array.from({length:3},(_,i)=>i),hours,n=>{hours=n;limitMinutes();}),restoreM=wheel('minutesWheel',minutes,mins,n=>mins=n);
 limitMinutes();
 $('screenButton').addEventListener('click',()=>{restoreH();restoreM();});
 $('backgroundStart').onclick=()=>{if(running||hours===0&&mins===0)return;window.getBackgroundCapture?.();native('backgroundStart',hours,mins);};$('backgroundStop').onclick=()=>native('backgroundStop');
 window.listenDirect('onBackgroundState',state=>{pending=!!state.pending;running=!!state.running||pending;reason=state.reason||'';end=state.end||0;$('backgroundStop').hidden=!running;summary();update();});
 function update(){$('backgroundStatus').textContent=pending?'Запускаю фоновий моніторинг…':running?'Моніторинг активний · залишилось '+Math.max(0,Math.ceil((end-Date.now())/60000))+' хв':reason?'Фоновий сеанс зупинено · '+reason:'Фоновий моніторинг вимкнений';}
 setInterval(()=>{if(running){update();if(++pulses%5===0)native('backgroundState');}},1000);
 window.addEventListener('deye-lcd-tehnika-language',summary);summary();
})();
