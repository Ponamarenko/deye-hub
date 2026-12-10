/* LCD layout compatibility: no telemetry, configuration or transport side effects. */
(()=>{'use strict';
const legacy=!CSS.supports('width','1cqi'),seen=new WeakSet();
const replaceCqi=text=>text.replace(/(-?(?:\d+\.?\d*|\.\d+))cqi\b/g,(_,n)=>`calc(${n} * var(--lcd-cqi))`);
function attach(card){if(seen.has(card)||!card.shadowRoot)return;seen.add(card);const root=card.shadowRoot;
 const css=document.createElement('style');css.dataset.lcdCompatibility='true';css.textContent=`.settings-controls{min-width:0;min-height:0;overflow:hidden}.settings-nav,.settings-actions{min-width:0;min-height:0;overflow:hidden}.settings-button{min-width:0;min-height:0;max-width:100%;max-height:100%;overflow:hidden;position:relative}.settings-button svg{position:absolute;left:15%;top:15%;display:block;width:70%;height:70%;max-width:70%;max-height:70%;overflow:hidden}.settings-home{position:relative;overflow:hidden}.settings-home svg{position:absolute;left:15%;top:15%;width:70%;height:70%;max-width:70%;max-height:70%}`;root.append(css);
 const size=()=>{const w=card.getBoundingClientRect().width;if(w>0){if(legacy)card.style.setProperty('--lcd-cqi',(w/100)+'px');if(legacy||!CSS.supports('aspect-ratio','400 / 268'))for(const el of root.querySelectorAll('.lcd-surface')){const h=(w*268/400)+'px';if(el.style.height!==h)el.style.height=h;}}};
 const convert=()=>{if(!legacy)return;for(const el of root.querySelectorAll('style,[style]')){if(el.tagName==='STYLE'){const text=replaceCqi(el.textContent);if(text!==el.textContent)el.textContent=text;}else{const s=el.getAttribute('style'),text=replaceCqi(s);if(s!==text)el.setAttribute('style',text);}}};convert();size();if(typeof ResizeObserver==='function')new ResizeObserver(size).observe(card);else window.addEventListener('resize',size);
 if(legacy)new MutationObserver(()=>{convert();size();}).observe(root,{childList:true,subtree:true,attributes:true,attributeFilter:['style']});
}
const scan=()=>document.querySelectorAll('deye-lcd-tehnika').forEach(attach);new MutationObserver(scan).observe(document.documentElement,{childList:true,subtree:true});scan();
})();
