/* Pure transformations shared by tools; no device access. */
(function(root){'use strict';
 const serialOK=s=>/^\d{1,10}$/.test(String(s))&&Number(s)>0&&Number(s)<=4294967295;
 const csv=rows=>rows.map(r=>r.map(v=>{let s=v==null?'':String(v);if(/^[=+@]/.test(s))s="'"+s;return '"'+s.replace(/"/g,'""')+'"';}).join(',')).join('\r\n');
 function serialCandidates(text){const out=new Set();const add=s=>{if(serialOK(s))out.add(String(Number(s)));};
  for(const m of String(text).matchAll(/AP[_ -]?(\d{8,10})/gi))add(m[1]);
  for(const line of String(text).split(/[\n\r;&]/)){
   if(/\b(?:PWD|PASSWORD|PASS)\s*[:=]/i.test(line))continue;
   const named=line.match(/(?:\bSN\b|SERIAL(?:\s+NUMBER)?)[\s:=_-]*(\d{8,10})/i);if(named){add(named[1]);continue;}
   if(/^\s*\d{8,10}\s*$/.test(line))add(line.trim());
  }return [...out];
 }
 function diff(a,b){if(!a||!b||a.serial!==b.serial||a.profile!==b.profile||a.address!==b.address||a.count!==b.count)throw Error('Для порівняння потрібні один SN, профіль і однаковий діапазон');
  if(a.error||b.error)throw Error('Знімок містить помилку читання');const before=new Map(a.words.map(w=>[w.address,w.value]));return b.words.filter(w=>before.has(w.address)&&before.get(w.address)!==w.value).map(w=>({...w,before:before.get(w.address),delta:w.value-before.get(w.address),bits:(w.value^before.get(w.address)).toString(2).padStart(16,'0')}));
 }
 function convert(a,b,order='low-high'){if(!Number.isInteger(a)||a<0||a>65535||!Number.isInteger(b)||b<0||b>65535)throw Error('Обидва слова мають бути 0–65535');const low=order==='low-high'?a:b,high=order==='low-high'?b:a;const u=high*65536+low;return{u16:a,s16:a>=32768?a-65536:a,hex16:'0x'+a.toString(16).padStart(4,'0').toUpperCase(),bits:a.toString(2).padStart(16,'0'),u32:u,s32:u>=2147483648?u-4294967296:u,hex32:'0x'+u.toString(16).padStart(8,'0').toUpperCase()};}
 function subnet(ip,prefix){const text=String(ip);if(!/^(?:[0-9]{1,3}\.){3}[0-9]{1,3}$/.test(text))throw Error('Перевір IPv4');const oct=text.split('.').map(Number);if(oct.length!==4||oct.some(n=>!Number.isInteger(n)||n<0||n>255)||!Number.isInteger(prefix)||prefix<0||prefix>32)throw Error('Перевір IPv4 та префікс 0–32');const n=oct.reduce((a,b)=>a*256+b,0),size=2**(32-prefix),first=Math.floor(n/size)*size,last=first+size-1;const fmt=v=>[24,16,8,0].map(s=>Math.floor(v/2**s)%256).join('.');return{network:fmt(first)+'/'+prefix,mask:fmt(4294967296-size),broadcast:fmt(last),first:fmt(prefix<31?first+1:first),last:fmt(prefix<31?last-1:last),hosts:prefix<31?Math.max(0,size-2):size};}
 function scanDiff(before,after){const key=r=>r.serial?'sn:'+r.serial:'ip:'+r.ip;const old=new Map(before.map(r=>[key(r),r])),next=new Map(after.map(r=>[key(r),r]));return{added:after.filter(r=>!old.has(key(r))),removed:before.filter(r=>!next.has(key(r))),moved:after.filter(r=>old.has(key(r))&&old.get(key(r)).ip!==r.ip).map(r=>({serial:r.serial,before:old.get(key(r)).ip,after:r.ip}))};}
 function stats(rows){const valid=rows.filter(r=>['reply','open','connected-session'].includes(r.state)),times=valid.map(r=>r.ms).filter(Number.isFinite);return{total:rows.length,success:valid.length,percent:rows.length?100*valid.length/rows.length:0,min:times.length?Math.min(...times):null,mean:times.length?times.reduce((a,b)=>a+b,0)/times.length:null,max:times.length?Math.max(...times):null};}
 root.ToolCore={serialOK,csv,serialCandidates,diff,convert,subnet,scanDiff,stats};
})(typeof window==='undefined'?globalThis:window);
