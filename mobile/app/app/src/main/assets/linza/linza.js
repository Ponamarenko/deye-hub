/* ТЕХНіКА · Скло. Design 13. Local rendering only. */
(()=>{
'use strict';
const shadowStyles=`:host([data-lab][data-theme="technika"][data-frame="on"][data-palette="ice"]) ha-card{
  padding:6px!important;border:0!important;border-radius:0!important;
  background:none!important;box-shadow:none!important;outline:0!important;
  -webkit-backdrop-filter:none!important;backdrop-filter:none!important
}
:host([data-lab]) ha-card:before,:host([data-lab]) ha-card:after{content:none!important;display:none!important}
:host([data-lab][data-theme="technika"][data-frame="on"][data-palette="ice"]) .screen{
  position:relative;background:transparent!important;box-shadow:none!important;border-radius:0!important;border:0!important;outline:0!important;z-index:1
}
:host([data-lab]) .screen .gauge .track{stroke:var(--rail)!important}
:host([data-lab]) .screen .gauge>path.technika-only:not(.fill-gloss){stroke:var(--railRim)!important;opacity:.38}
:host([data-lab]) .screen .gauge>circle.technika-only{stroke:var(--dialEdge)!important;stroke-opacity:.55!important}
:host([data-lab]) #tehnika-technika-face stop:nth-child(1){stop-color:var(--face1)!important;stop-opacity:.78}
:host([data-lab]) #tehnika-technika-face stop:nth-child(2){stop-color:var(--face2)!important;stop-opacity:.64}
:host([data-lab]) #tehnika-technika-face stop:nth-child(3){stop-color:var(--face3)!important;stop-opacity:.38}
:host([data-lab]) .screen .gauge .fill{filter:drop-shadow(0 0 2px var(--arcAura))!important}
:host([data-lab]) .screen .gauge .value,:host([data-lab]) .screen .top{fill:var(--labInk)!important;text-shadow:0 1px 4px var(--textShade)}
:host([data-lab]) .screen .gauge .unit,:host([data-lab]) .screen .gauge .scale{fill:var(--labSoft)!important}
:host([data-lab]) .screen [data-soc][data-level=ok]{fill:var(--positive)!important}
:host([data-lab]) .screen[data-battery-flow=charge] [data-gauge=battery_power] .value{fill:var(--charge)!important}
:host([data-lab]) .screen[data-battery-flow=discharge] [data-gauge=battery_power] .value{fill:var(--discharge)!important}
:host([data-lab]) .screen[data-grid-flow=export] [data-gauge=grid_power] .value{fill:var(--export)!important}
:host([data-lab]) .outage-legacy path:first-of-type{fill:transparent!important}
:host([data-lab]) .outage-legacy,:host([data-lab]) .outage-legacy text{color:var(--alert)!important;fill:var(--alert)!important}
:host([data-lab]) .outage-legacy path:last-of-type{stroke:var(--alert)!important}
:host([data-lab]) .wire[data-disconnected] .wire-track{opacity:.52}
:host([data-lab]) .screen .status{stroke:var(--dialEdge)!important;stroke-opacity:.72}
:host([data-lab]) .screen .status-ring{stroke:var(--dialEdge)!important}
:host([data-lab]) .screen #tehnika-technika-status stop:nth-child(1){stop-color:var(--center1)!important}
:host([data-lab]) .screen #tehnika-technika-status stop:nth-child(2){stop-color:var(--center2)!important}
:host([data-lab]) .screen #tehnika-technika-status stop:nth-child(3){stop-color:var(--center3)!important}
:host([data-lab]) .screen .wire[data-flow="off"] .wire-track{stroke:var(--labSoft)!important;opacity:.55}
:host([data-lab]) .screen .wire[data-flow="off"] .technika-arrow{opacity:.5}
:host([data-lab]) .screen .gauge:focus-visible .track{stroke:var(--labSoft)!important}
:host([data-lab][data-appearance=light]) .screen[data-status=normal] text.status-text[data-status-label]{fill:#1e3852!important}
:host([data-lab]) .screen[data-status=normal] .status{filter:drop-shadow(0 4px 5px #05132c56)}
:host([data-lab]) .screen .gauge .symbol{filter:drop-shadow(0 2px 2.5px #04122345)}
:host([data-lab]) .screen .gauge .track{filter:drop-shadow(0 2px 2px #101b2f28)}
:host([data-lab]) .screen .wire .wire-track{stroke-width:1.4!important}
:host([data-lab][data-appearance=dark]) .screen .wire[data-flow=off] .wire-track{opacity:.8}
:host([data-lab][data-appearance=light]) .screen .wire[data-flow=off] .wire-track{opacity:.72}
:host([data-lab]) .dialBody>path{stroke:none!important}
:host([data-lab]) .screen .gauge:has([data-soc][data-level="ok"]) .symbol .iceMark .bat-fill{fill:url(#tehnika-v2-green)!important}
:host([data-lab]) .screen .gauge .symbol{filter:drop-shadow(0 1.35px 1.45px #0b2d4c48)}
:host([data-lab][data-appearance=light]) .screen .wire-track{stroke:#275177!important}
:host([data-lab][data-appearance=light]) .screen .technika-arrow{fill:#285578!important}
:host([data-lab]) .screen .gauge .track{filter:none!important}
:host([data-lab]) .screen .gauge>path.technika-only:not(.fill-gloss){stroke:none!important}
:host([data-olive][data-appearance=light]) .screen .wire-track{stroke:#395e36!important}
:host([data-olive][data-appearance=light]) .screen .technika-arrow{fill:#395e36!important}
:host([data-olive][data-appearance=light]) .screen .status-text{fill:#294427!important}
:host([data-olive]) #tehnika-technika-power-light stop:nth-child(1){stop-color:#5aa43e!important}
:host([data-olive]) #tehnika-technika-power-light stop:nth-child(2){stop-color:#b0c438!important}
:host([data-olive]) #tehnika-technika-power-dark stop:nth-child(1){stop-color:#92ce55!important}
:host([data-olive]) #tehnika-technika-power-dark stop:nth-child(2){stop-color:#c4dc59!important}

@keyframes travel9{from{stroke-dashoffset:var(--lag9)}to{stroke-dashoffset:calc(var(--lag9) - 100px)}}
.moving9{animation:travel9 var(--dur9) linear var(--delay9) infinite;animation-play-state:var(--run9,running)}
:host([data-lab]) .screen text{font-family:Lab,Arial,sans-serif!important;font-variant-numeric:tabular-nums}
:host([data-lab][data-direct-stale]) .moving9{visibility:hidden}
:host([data-lab][data-direct-stale]) .wire{opacity:.45}
:host([data-lab]) .screen .wire {pointer-events:none}
:host([data-lab]) ha-card{overflow:visible!important}
:host([data-lab]) [data-weekday]{font-size:12.5px!important;letter-spacing:-.4px}
:host([data-lab]) #appearance-dialog {font-family:Lab,Arial,sans-serif}
/* T menu. A recessed strip, with one convex selection in each group. */
#appearance-dialog.t-window {
 --choice-tint:var(--ap-active);
 --choice-well:color-mix(in srgb,var(--ap-bg) 79%,#283d51);
 --choice-edge:color-mix(in srgb,var(--choice-tint) 35%,var(--ap-bg));
 --choice-face:color-mix(in srgb,var(--choice-tint) 68%,#102538);
 --choice-label:#fff;
 --choice-ink:color-mix(in srgb,var(--ap-ink) 76%,#102232);
 --choice-rim:#ffffff61;
 --choice-shade:#142c4638;
}
:host([data-lab]) #appearance-dialog.t-window {--choice-tint:var(--lz-accent)}
:host([data-appearance=dark]) #appearance-dialog.t-window {
 --choice-well:color-mix(in srgb,var(--ap-bg) 38%,#030b14);
 --choice-edge:color-mix(in srgb,var(--choice-tint) 38%,var(--ap-bg));
 --choice-face:color-mix(in srgb,var(--choice-tint) 66%,#f3f8fc);
 --choice-ink:color-mix(in srgb,var(--ap-ink) 82%,#8298af);
 --choice-label:#0b1c2a;--choice-rim:#ffffffa8;--choice-shade:#020710ac;
}
#appearance-dialog.t-window :is(.t-tabs,.ap-seg){
 padding:4px;gap:3px;border-radius:16px;border:1px solid var(--choice-edge);
 background:var(--choice-well)!important;
 box-shadow:inset 0 2px 4px #00152528,0 1px 0 #ffffff1a;
}
#appearance-dialog.t-window :is(.t-tabs,.ap-seg) button{
 position:relative;box-sizing:border-box;border:1px solid transparent;border-radius:12px;
 color:var(--choice-ink)!important;background:transparent!important;box-shadow:none;
 font-weight:550;min-width:0;transition:box-shadow .16s ease;
}
#appearance-dialog.t-window :is(.t-tabs,.ap-seg) button:is([aria-pressed=true],[aria-selected=true]){
 color:var(--choice-label)!important;font-weight:750;
 background:radial-gradient(100% 68% at 50% 0%,#ffffff38,transparent 96%),
 linear-gradient(180deg,#ffffff12 0%,#ffffff03 48%,#0a254710 73%,#ffffff15 100%),var(--choice-face)!important;
 border-color:var(--choice-rim);
 box-shadow:inset 0 1px 1px #ffffff75,inset 0 -1px 3px #0e294432,0 2px 5px var(--choice-shade),0 0 0 1px #12283d2b;
}
#appearance-dialog.t-window .ap-seg .ap-theme-3d{font-size:16px;text-shadow:none;letter-spacing:-.02em}
#appearance-dialog.t-window :is(.t-tabs,.ap-seg) button:focus-visible{outline:2px solid var(--choice-tint);outline-offset:1px}
@media(max-width:350px){
 #appearance-dialog.t-window .ap-seg.lz-theme button{font-size:10.5px;padding-inline:0}
 #appearance-dialog.t-window .ap-seg .ap-theme-technika{letter-spacing:0}
}
#appearance-dialog .ap-grid .ap-seg.lz-theme{display:grid;grid-template-columns:1.12fr 1.36fr 1fr .66fr;gap:3px}
#appearance-dialog .ap-grid .ap-seg.lz-theme button{min-width:0;padding-inline:2px;font-size:11.5px;line-height:1.2;min-height:36px}
#appearance-dialog .lz-picks,#appearance-dialog .lz-gallery{
 --lz-key:var(--lz-accent,#7bcffa);font-family:Lab,Arial,sans-serif;
 min-width:0;grid-column:1/-1;color:var(--ap-ink);font-size:13px;
}
#appearance-dialog .lz-picks{display:grid;grid-template-columns:minmax(0,.93fr) minmax(0,1.07fr);gap:16px;margin:4px 0 0}
.lz-field{min-width:0}
#appearance-dialog .lz-caption{display:flex;align-items:baseline;justify-content:space-between;gap:3px;min-height:19px;font-weight:650;line-height:1.24}
#appearance-dialog .lz-current{font-weight:500;color:var(--lz-key);font-size:12px}
#appearance-dialog .lz-colors,#appearance-dialog .lz-materials{display:flex;align-items:center;justify-content:space-between;gap:6px;min-height:58px}
#appearance-dialog :is(.lz-colors,.lz-materials,.lz-track) button{
 position:relative;box-sizing:border-box;display:flex;align-items:center;justify-content:center;
 color:inherit;background:none!important;font:inherit;box-shadow:none!important;margin:0!important;
 min-width:0;min-height:0;outline-offset:1px;padding:0!important;border:0!important;
 border-radius:11px;user-select:none;-webkit-tap-highlight-color:transparent;cursor:pointer;
}
#appearance-dialog .lz-colors button{flex:1;height:52px;border-radius:50%;max-width:48px}
#appearance-dialog :is(.lz-colors,.lz-track) button>span{position:absolute;width:1px;height:1px;overflow:hidden;clip-path:inset(100%)}
.lz-orb,.lz-sample{display:block;position:relative;box-shadow:inset 0 0 0 1px #ffffff52,0 2px 5px #04101f40}
.lz-orb{
 width:clamp(30px,9.5vw,38px);aspect-ratio:1;border-radius:50%;box-sizing:border-box;
 border:3px solid var(--ap-bg);background:var(--swatch);box-shadow:0 0 0 1px var(--ap-edge);
}
[data-value=ice]>.lz-orb{--swatch:#617e95}
[data-value=olive]>.lz-orb{--swatch:#73865d}
[data-value=dawn]>.lz-orb{--swatch:#b27968}
#appearance-dialog [aria-pressed=true]>.lz-orb{box-shadow:0 0 0 2px var(--lz-key)}
#appearance-dialog .lz-materials{gap:10px;padding-inline:2px}
#appearance-dialog .lz-materials button{flex:1;flex-direction:column;gap:5px;color:var(--ap-muted);min-height:59px}
#appearance-dialog .lz-materials button span{font-size:11px;line-height:1.1;font-weight:500}
#appearance-dialog .lz-materials [aria-pressed=true] span{font-weight:700;color:var(--lz-key)}
.lz-sample{height:34px;width:100%;border-radius:9px;overflow:hidden;background:var(--lz-photo-sample) 50% 82%/cover;isolation:isolate}
.lz-sample:before{content:'';position:absolute;inset:0;background:rgba(var(--lz-tint),.24);backdrop-filter:blur(.65px);-webkit-backdrop-filter:blur(.65px)}
[data-value=matte]>.lz-sample:before{background:rgba(var(--lz-tint),.52);backdrop-filter:blur(3px);-webkit-backdrop-filter:blur(3px)}
.lz-sample:after{content:'';position:absolute;inset:0;border-radius:inherit;box-shadow:inset 0 0 0 1px #ffffff7a,inset 0 1px 4px #fff3}
#appearance-dialog [aria-pressed=true]>.lz-sample{box-shadow:0 0 0 2px var(--ap-bg),0 0 0 3.5px var(--lz-key)}
#appearance-dialog .lz-gallery{margin-top:4px}
#appearance-dialog .lz-track{position:relative;height:94px;overflow:hidden;cursor:grab;touch-action:pan-y pinch-zoom;user-select:none;-webkit-user-select:none;-webkit-mask-image:linear-gradient(90deg,transparent,#000 9%,#000 91%,transparent);mask-image:linear-gradient(90deg,transparent,#000 9%,#000 91%,transparent)}
#appearance-dialog .lz-track button{position:absolute;top:50%;left:50%;width:26.5%;height:78px;overflow:visible;display:block;transform:translate(-50%,-50%) translateX(calc(var(--pos)*108.5% + var(--drag,0px))) scale(.91);opacity:.73;touch-action:pan-y pinch-zoom;transition:transform .18s,opacity .18s}
#appearance-dialog .lz-track[data-moving] button{transition:none;cursor:grabbing}
#appearance-dialog .lz-track button:before{content:'';position:absolute;inset:0;border-radius:12px;background:var(--lz-image) center 86%/cover no-repeat;box-shadow:inset 0 0 0 1px #ffffff52}
#appearance-dialog .lz-track button[aria-pressed=true]{opacity:1;transform:translate(-50%,-50%) translateX(var(--drag,0px))}
#appearance-dialog .lz-track button[aria-pressed=true]:before{box-shadow:inset 0 0 0 1px #fff5,0 0 0 2px var(--ap-bg),0 0 0 4px var(--lz-key),0 2px 11px #081d3444}
#appearance-dialog .lz-steps{display:flex;align-items:center;justify-content:center;gap:5px;height:10px}
.lz-steps i{width:5px;height:5px;border-radius:4px;background:var(--ap-muted);opacity:.5}
.lz-steps i.here{width:15px;background:var(--lz-key);opacity:1}
@media(max-width:350px){
 #appearance-dialog .lz-picks{gap:10px}
 #appearance-dialog .lz-colors{gap:3px}
 #appearance-dialog .lz-caption,#appearance-dialog .lz-current{font-size:11px}
 #appearance-dialog .lz-materials{gap:7px}
 #appearance-dialog .lz-materials button span{font-size:10px}
 #appearance-dialog .lz-track{height:85px}
 #appearance-dialog .lz-track button{height:68px}
}
@media(prefers-reduced-motion:reduce){#appearance-dialog .lz-track button{transition:none}}

`;
// Paths follow the Classic mast (lcd-art.js, icons.grid), including all four tiers.
function gridArt(p){
 const steel='url(#'+p+'galv)',rim='var(--pylonEdge,#23384a)';
 const path=(d,c,w)=>'<path d="'+d+'" fill="none" stroke="'+c+'" stroke-width="'+w+'"/>';
 const mirror=v=>v+'<g transform="scale(-1 1)">'+v+'</g>';
 const member=(d,w)=>path(d,rim,w)+path(d,steel,w*.61)+path(d,'#ebfbff',w*.18);
 const spine='M-9.9 21.7-4.55 1.6V-16.9Q-4.55-18.65-2.8-18.65h5.6q1.75 0 1.75 1.75V1.6L9.9 21.7';
 const lattice='M-4.15-17.5 4.15-8.95M4.15-17.5-4.15-8.95M-4.15-8.95 4.15 1.6M4.15-8.95-4.15 1.6 M-4.15 1.6 7.05 11.7M4.15 1.6-7.05 11.7M-7.05 11.7 9.9 21.7M7.05 11.7-9.9 21.7 M-4.35-8.95h8.7M-4.35 1.6h8.7M-7.05 11.7h14.1';
 const arms='M4.5-16 11.5-9v3.8m-7-3.8h7M4.5-5.1l7 7v3.8m-7-3.8h7';
 const wires='M12.2-9.5Q17.9-5.1 24 .2M12.2-4.2Q18.6-.8 24 1.7M12.2 2.4Q18.3 3.2 24 3.3';
 const isolator=y=>'<g transform="translate(11.5 '+y+')"><rect x="-.97" y=".03" width="1.94" height="3.52" fill="url(#'+p+'ceramic)" stroke="#115573" stroke-width=".65" rx=".49"/>'+path('M-1.23 .7H1.23M-1.23 2.16H1.23','#75e4f3',.68)+'<circle cy="3.87" r=".69" fill="#ffc465" stroke="#74512f" stroke-width=".42"/></g>';
 const foot='<rect x="-13.7" y="21" width="27.4" height="3.2" rx=".51" stroke="'+rim+'" stroke-width=".88" fill="url(#'+p+'concrete)"/>'+path('M-12.6 21.73H12.6','#ebf6fa',.68);
 return '<g class="tower5" transform="translate(0 -1.05) scale(.968)" fill="none">'+mirror(path(wires,'var(--wireCore,#2c3b45)',.92)+member(arms,1.87)+isolator(-8.5)+isolator(2.4))+path(lattice,rim,1.56)+path(lattice,'var(--truss,#94b8d2)',.63)+member(spine,2.55)+foot+'</g>'
}

// One closed, stroke-free surface under the stationary 41-unit track.
const glassDial='M-30.36 20.45 A36.60 36.60 0 1 1 30.36 20.45 C26.84 25.68 24.28 28.5 18.6 28.5 H-18.6 C-24.28 28.5-26.84 25.68-30.36 20.45Z';
const artKeys=['solar','grid','battery','house'];
function colors(prefix){
 const fill=(k,stops,angle='x1="0" y1="0" x2=".22" y2="1"')=>'<linearGradient id="'+prefix+k+'" '+angle+'>'+stops.map(([at,color,alpha])=>'<stop offset="'+at+'" stop-color="'+color+'" stop-opacity="'+(alpha||1)+'"/>').join('')+'</linearGradient>';
 const h='x1="0" y1=".25" x2="1" y2=".33"';
 const vertical='x1="0" y1="0" x2="0" y2="1"';
 return fill('loftGlass',[[0,'#224871'],[.25,'#428ebd'],[.51,'#99deee'],[.57,'#daeefa'],[.61,'#fff0c4'],[.83,'#ffc26d'],[1,'#cf642f']],vertical)+
 fill('lamplit',[[0,'#845233'],[.17,'#e9a651'],[.47,'#ffe6a4'],[1,'#e78539']],vertical)+
 fill('blueGlass',[[0,'#2a5173'],[.48,'#4599c6'],[1,'#a7eaf5']],vertical)+
 fill('entry',[[0,'#223750'],[.43,'#426981'],[1,'#182e42']])+
 fill('sidewall',[[0,'#f4f8fa'],[.49,'#bfd8e3'],[1,'#778fa3']],h)+
 fill('panel6',[[0,'#406f9e'],[.46,'#1c538d'],[1,'#102d54']],h)+
 fill('balcony',[[0,'#a7dbea'],[.45,'#c3f3ff'],[1,'#4885a3']],vertical)+
 fill('galv',[[0,'#7590ad'],[.28,'#f2f7fd'],[.47,'#608097'],[.68,'#b7d5ed'],[1,'#405969']],h)+
 fill('concrete',[[0,'#c4d1d7'],[.35,'#9eaeb9'],[1,'#4a6278']])+
 fill('ceramic',[[0,'#cfedef'],[.47,'#12bdd5'],[1,'#126794']])+
 fill('slate',[[0,'#223c56'],[.28,'#6084a3'],[.65,'#385c76'],[1,'#152b42']],h)+
 fill('facade',[[0,'#fffdf2'],[.34,'#f6f2e6'],[.71,'#d5dfe2'],[1,'#a3b9c5']])+
 fill('atrium',[[0,'#234974'],[.29,'#3b90c3'],[.54,'#87cbe6'],[.64,'#ffdfa1'],[.84,'#ffb053'],[1,'#c96225']],'x1="0" y1="0" x2="0" y2="1"')+
 fill('patio',[[0,'#377494'],[.5,'#72b8d3'],[1,'#213e59']])+
 fill('ice',[[0,'#ffffff'],[.4,'#d7f4ff',.94],[1,'#69a6d0',.95]])+
 fill('pane',[[0,'#7ee0ff'],[.42,'#3f9fd5'],[.95,'#184d89']])+
 fill('edge',[[0,'#efffff'],[1,'#6ec7fa']])+
 fill('roof',[[0,'#e3fcff'],[.44,'#69caec'],[1,'#147ab3']],'x1="0" y1=".4" x2="1" y2=".35"')+
 fill('warm',[[0,'#fff9d2'],[.58,'#ffcf56'],[1,'#f79532']])+
 fill('green',[[0,'#b2ffd8'],[.45,'#46e990'],[1,'#0aaf7b']])+
 fill('wave',[[0,'#fff',.79],[1,'#d7f8ff',.08]],'x1=".2" y1="0" x2=".7" y2="1"')+
 '<clipPath id="'+prefix+'pv"><path d="M-12.5-2.6h28l5.5 15.4h-39z"/></clipPath>'+
 '<clipPath id="'+prefix+'bat"><rect x="-18.4" y="-7.4" width="34.8" height="15.8" rx="2.2"/></clipPath>'
}
function homeArt(url){
 const rim='var(--houseRim,#233e56)', frame='#1a3749';
 const draw=(d,f='none',s='none',w=1,a=1)=>'<path d="'+d+'" fill="'+f+'" stroke="'+s+'" stroke-width="'+w+'" opacity="'+a+'"/>';
 const line=(d,s,w=1,a=1)=>draw(d,'none',s,w,a);
 const fill=(d,f,a=1)=>draw(d,f,'none',0,a);
 const slate=url('slate'),base=url('concrete'),wall=url('facade'),glass=url('loftGlass'),light=url('lamplit');
 const plinth=draw('M-20.8 15.62H20.8V18.24H-20.8Z',base,rim,1.08)+line('M-20 16.23H20','#effaff',.66);
 const sash='#173850',edge='#eefaff';
 // Symmetric, double-height glazing with a recessed, illuminated entrance.
 const a1=[
 draw('M9.9-6.77V-14.72H14.46V-3.93Z',wall,rim,1.13),
 draw('M9.38-14.14H15V-15.99H9.38Z',slate,rim,.86),
 draw('M-18.08-2.76L0-17.9 18.08-2.76V15.8H-18.08Z',wall,rim,1.25),
 draw('M-14.5-1.9 0-13.9 14.5-1.9V15.64H-14.5Z',glass,sash,1.24),
 fill('M-13.85-1.57 0-13.03 4.32-9.46-7.21 2.13H-13.85Z','#fff',.28),
 fill('M-13.85 2.86H-6.9L-13.85 10Z','#fcf7ef',.25),
 fill('M8.12 14.97 13.88 8.84V12.33L11.33 14.97Z','#ffedcc',.46),
 line('M0-13.67V2.35M-7.32-7.72V15.51M7.32-7.72V15.51M-14.32 2.35H14.32',sash,1.13),
 draw('M-3.97 3.3H3.97V15.61H-3.97Z',url('entry'),sash,1.13),
 line('M1.85 8.27V11.68',edge,.88),
 draw('M-6.08 1.79H6.08V3.72H-6.08Z',slate,frame,.76),
 line('M-4.75 4.38H4.75','#ffda78',.74),
 draw('M-21.6-2.08 0-20.25 21.6-2.08 19.21.64 0-15.41-19.21.64Z',slate,rim,1.28),
 line('M-20.1-2.03 0-18.78 20.1-2.03','#b4d7ec',.77),
 plinth,draw('M-6.36 15.53H6.36L7.87 18.29H-7.87Z',wall,frame,.8)
 ].join('');
 return '<g class="panorama8">'+a1+'</g>'
}
function art(k,p,soc=0){
 const url=x=>'url(#'+p+x+')';
 const ink='var(--iconInk,#244b72)',edge='var(--iconLine,#d6f6ff)';
 let a='';
 if(k==='solar'){
 const rays=[-155,-110,-65,-20,25,70,115].map(d=>'<path transform="rotate('+d+')" d="M0-8.3v-2.45"/>').join('');
 a=`<g transform="translate(-11 -10.85)" stroke="#eba040" stroke-width="1.5" fill="none">${rays}
 <circle r="5.95" fill="${url('warm')}" stroke="#efa942" stroke-width=".85"/><path d="M-4.1-1.8A4.55 4.55 0 0 1 .7-4.5" stroke="#fffbdc" stroke-width=".95"/></g>
 <path d="M1.5 12.6v6.35M-6 19.2H9" stroke="${ink}" stroke-width="2.75"/>
 <path d="M1.1 13v5.4m-6.8.4H8.7" stroke="${edge}" stroke-width="1.05"/>
 <path d="M-12.5-2.6h28l5.5 15.4h-39z" fill="${url('pane')}" stroke="${ink}" stroke-width="1.52"/>
 <g clip-path="${url('pv')}" fill="none">
 <path d="M-20 5.1H22 M-3.17-2.6-5 12.8M6.17-2.6 8 12.8" stroke="#e0f9ff" stroke-width=".88"/>
 <path d="M-20-5H10L-1 15H-20Z" fill="${url('wave')}" opacity=".54"/>
 <path d="M-12.5-2.6h28l5.5 15.4h-39z" stroke="#e9fdff" stroke-width="1.4"/></g>`;
 }else if(k==='grid'){
 a=gridArt(p);
 }else if(k==='battery'){
 a=`<rect x="16" y="-3.65" width="6" height="8.3" rx="1.45" fill="${url('ice')}" stroke="${ink}" stroke-width="1.2"/>
 <rect x="-20.4" y="-9.4" width="38.8" height="19.8" rx="4.3" fill="${url('ice')}" stroke="${ink}" stroke-width="1.25"/>
 <rect x="-18.4" y="-7.4" width="34.8" height="15.8" rx="2.2" fill="#3a657f" fill-opacity=".62" stroke="#295f84" stroke-width=".55"/>
 <g clip-path="${url('bat')}">
 <rect class="bat-fill" x="-18.4" y="-7.4" width="${34.8*soc/100}" height="15.8" fill="${url(soc<50?'warm':'green')}"/>
 <path d="M-19-8h36V-4Q1 2-19-.2Z" fill="${url('wave')}" opacity=".87"/>
 </g>
 <path d="M-19.12-4.2Q-19.12-8.3-15.5-8.3h29.9" fill="none" stroke="#fff" stroke-width=".9"/>
 <path class="flash" transform="translate(-.18 .09) scale(.82)" d="M1.45-7-6.15 1.7h5.07l-1.68 6.65L5.45-.59H.12Z" stroke="#f1ffff" stroke-width="1.38" fill="#15436b" paint-order="stroke"/>`;
 }else{
 a=homeArt(url);
 }
 return '<g class="iceMark" stroke-linecap="round" stroke-linejoin="round">'+a+'</g>'
}
function decorate(lcd,baseline){
 const root=lcd.shadowRoot,svg=root.querySelector('.screen');
 if(!baseline)installHeader(svg);
 if(!svg.querySelector('#tehnika-v2-ice'))svg.querySelector('defs').insertAdjacentHTML('beforeend',colors('tehnika-v2-'));
 for(const [i,key] of artKeys.entries()){
  const g=svg.querySelectorAll('.gauge')[i],mark=g.querySelector('.symbol>.technika-only');
  if(!g.prevFace){g.prevFace=g.querySelector(':scope > circle.technika-only').outerHTML;g.prevMark=mark.innerHTML}
  if(g.legacy===baseline)continue;
  const panel=g.querySelector(':scope > circle.technika-only,:scope > .dialBody');
  panel.outerHTML=baseline?g.prevFace:'<g class="technika-only dialBody" aria-hidden="true"><path d="'+glassDial+'" fill="url(#tehnika-technika-face)" stroke="none"/></g>';
  mark.innerHTML=baseline?g.prevMark:art(key,'tehnika-v2-');
  g.legacy=baseline;
 }
}

const dark=[
 {name:'Крига',desc:'Холодне скло',tone:'#274564',depth:'#0b1f36',shine:'#d8eeff',rim:'#e0f6ff',reflection:'#86c7ff',swatch:'linear-gradient(135deg,#b6d9fa80,#1c3356bc)',rail:'#58799a',face:['#7b9ebf','#36597f','#1e3755'],center:['#5a819f','#344e6b','#1b334f'],lcd:[54,13,23,36],tile:[54,13,23,36]},
 {name:'Олива',desc:'Димчаста олива',tone:'#47512e',depth:'#202e1f',shine:'#eff3bf',rim:'#d4dfae',reflection:'#98ac69',swatch:'linear-gradient(142deg,#aebc7fad,#344325e0)',rail:'#83925f',face:['#b6c797','#637455','#2d412e'],center:['#a2b480','#52613d','#243425']},
 {name:'Заграва',desc:'Димчасте скло',tone:'#1e1933',depth:'#110f21',shine:'#d2bbfd',rim:'#ffcbcf',reflection:'#f48973',swatch:'linear-gradient(145deg,#242144dc,#2e1732cd 60%,#ec98878a)',rail:'#716384',face:['#816888','#453655','#211b36'],center:['#8c6483','#443553','#21182f'],lcd:[78,11,26,42],tile:[78,11,26,42]}
];
const bright=[
{name:'Крига',desc:'Блакитне скло',light:true,tone:'#d9f4ff',depth:'#ace2f9',shine:'#ffffff',rim:'#f8ffff',reflection:'#83ebff',swatch:'linear-gradient(155deg,#effeffe0,#8ccdf19b)',rail:'#6a98b5',face:['#ffffff','#bfe9ff','#82b0ce'],center:['#f6ffff','#c5e7fa','#6092b0']},
{name:'Олива',desc:'Оливкове скло',light:true,tone:'#ecf2c9',depth:'#ccdea5',shine:'#fffdeb',rim:'#ffffe9',reflection:'#d1e995',swatch:'linear-gradient(140deg,#fafce2e3,#b8d180bc)',rail:'#859758',face:['#fffef3','#dce8bd','#a7b984'],center:['#ffffef','#e7edc9','#879a65']},
{name:'Заграва',desc:'Перлинне скло',light:true,tone:'#fff0e9',depth:'#ecbdca',shine:'#fff7ed',rim:'#fff5e6',reflection:'#ffba86',swatch:'linear-gradient(140deg,#fff4eadb,#f9b6959e)',rail:'#a18c9c',face:['#fffcf5','#fce5df','#c8a8b7'],center:['#fff7ee','#f0d6d8','#bd95a5']}
];
const presets=[dark,bright];
const set=(el,key,value)=>el.style.setProperty('--'+key,value);
const rgb=h=>[1,3,5].map(i=>parseInt(h.slice(i,i+2),16));
const trip=h=>rgb(h).join(' ');
function material(el,i){

 const l=presets[el.dataset.appearance==='light'?1:0][i],light=l.light;
 const olive=i===1;
 const ink=olive?(light?'#1b2d1a':'#f7fbe9'):light?'#0e2238':'#f8fbff',soft=olive?(light?'#32462b':'#ecefd8'):light?'#293e56':i===2?'#eadef6':'#e2eeff';
 const vars={iconInk:light?'#204d6b':'#d6f3ff',iconLine:light?'#ebfbff':'#3476a3',ink,soft,labInk:ink,labSoft:soft,accentTile:light?'#164769':i===2?'#ffcbad':'#c7ecff',rim:trip(l.rim),shine:trip(l.shine),reflection:trip(l.reflection),rail:l.rail,railRim:light?'#f1ffff':'#051635',face1:l.face[0],face2:l.face[1],face3:l.face[2],center1:l.center[0],center2:l.center[1],center3:l.center[2],dialEdge:light?'#526981':i===2?'#ffc5cb':'#d2ecff',textShade:light?'#ffffff33':'#0c162d52',positive:light?'#237037':'#a5fa6e',charge:light?'#146933':'#97f9b3',discharge:light?'#9c4704':'#ffca82',export:light?'#035582':'#98e6ff',alert:light?'#a5363c':'#ffb1af',arcAura:light?'#8ac24c24':'#94ff665e'};
 Object.assign(vars,{
  pylonEdge:light?'#223a53':'#c7ddee',truss:light?'#a3c4d7':'#485f78',
  wireCore:light?'#263d50':'#bfdef9',houseRim:light?'#163955':'#bcdaea'
 });
 if(olive)Object.assign(vars,{dialEdge:light?'#526438':'#e0ecbb',positive:light?'#1d5d2c':'#c7f890',charge:light?'#175929':'#b0f6a4',accentTile:light?'#485d28':'#dae9ae',arcAura:light?'#84a43340':'#b9e85c65',textShade:light?'#f5ffea44':'#0d160b5e'});
 el.toggleAttribute('data-olive',olive);
 originals.get(el).vars=Object.keys(vars);
 Object.keys(vars).forEach(k=>set(el,k,vars[k]));
}
function installHeader(svg){
 if(svg.querySelector('.glassTime8'))return;
 const gear=svg.querySelector('[data-gear]'),bar=svg.querySelector('[data-clock-tap]');
 const v=svg.querySelector('[data-weekday]');if(v)v.remove();
 if(!svg.querySelector('#tehnika-time-glass'))svg.querySelector('defs').insertAdjacentHTML('beforeend',[
 '<linearGradient id="tehnika-time-glass" x1="0" y1="0" x2=".08" y2="1"><stop stop-color="var(--face1)" stop-opacity=".48"/><stop offset=".47" stop-color="var(--face2)" stop-opacity=".26"/><stop offset="1" stop-color="var(--face3)" stop-opacity=".28"/></linearGradient>',
 '<linearGradient id="tehnika-cog-metal" x1=".25" y1="0" x2=".63" y2="1"><stop stop-color="var(--ink)"/><stop offset=".48" stop-color="var(--accentTile)"/><stop offset=".54" stop-color="var(--soft)"/><stop offset="1" stop-color="var(--ink)"/></linearGradient>',
 '<radialGradient id="tehnika-time-lens" cx=".35" cy=".12" r=".93"><stop stop-color="var(--face1)" stop-opacity=".95"/><stop offset=".54" stop-color="var(--face2)" stop-opacity=".78"/><stop offset="1" stop-color="var(--face3)" stop-opacity=".66"/></radialGradient>'
 ].join(''));
 const txt='font-family:Lab,Arial,sans-serif;font-weight:700;font-variant-numeric:tabular-nums';
 bar.innerHTML=[
 '<g class="glassTime8" fill="var(--ink)" text-anchor="middle" style="'+txt+'">',
 '<rect x="52" y="5.8" width="294" height="30.6" rx="15.3" fill="url(#tehnika-time-glass)" stroke="var(--ink)" stroke-opacity=".26" stroke-width=".84"/>',
 '<rect x="55.4" y="9.05" width="78.6" height="24.1" rx="12.05" fill="var(--ink)" fill-opacity=".105" stroke="var(--ink)" stroke-opacity=".13" stroke-width=".7"/>',
 '<text x="94.7" y="25.95" data-weekday="" style="font-size:13.6px;letter-spacing:-.2px"></text>',
 '<text x="178.7" y="26.1" data-date8="" style="font-size:14px;letter-spacing:-.34px"></text>',
 '<path d="M224.4 13.2V29" stroke="var(--ink)" stroke-opacity=".35" stroke-width=".94"/>',
 '<g transform="translate(242.4 21.1)" stroke="var(--ink)" stroke-linecap="round" stroke-linejoin="round">',
 '<circle r="9.6" stroke-width="1.35" fill="url(#tehnika-time-lens)"/>',
 '<path d="M0-7.75v.9M7.75 0h-.9M0 7.75v-.9M-7.75 0h.9" stroke-width="1" opacity=".68"/>',
 '<path data-hour8="" d="M0 .58V-4.15" stroke-width="1.9"/><path data-minute8="" d="M0 .58V-6.45" stroke-width="1.35"/>',
 '<circle r="1.13" fill="var(--ink)" stroke="none"/></g>',
 '<text x="284.1" y="27.2" data-clock="" style="font-size:17.9px;letter-spacing:-.54px">—</text>',
 '<text x="319.8" y="26.2" data-sec8="" style="font-size:13.4px;letter-spacing:-.4px" fill="var(--soft)"></text>',
 '</g>'
 ].join('');
 // Eight identical involute-like lobes, drawn as one path so the rim never has seams.
 function pt(x,y,i){let a=Math.PI*i/4;return (x*Math.cos(a)-y*Math.sin(a)).toFixed(3)+' '+(y*Math.cos(a)+x*Math.sin(a)).toFixed(3)}
 let tooth='M'+pt(-3.1,-7.68,0);
 for(let i=0;i<8;i++){
  const xy=(x,y)=>pt(x,y,i);
  tooth+='Q'+xy(-2.45,-7.95)+' '+xy(-2.33,-8.57)+'L'+xy(-2.04,-10.13)+'Q'+xy(-1.9,-10.86)+' '+xy(-1.15,-10.86)+'L'+xy(1.15,-10.86)+'Q'+xy(1.9,-10.86)+' '+xy(2.04,-10.13)+'L'+xy(2.33,-8.57)+'Q'+xy(2.45,-7.95)+' '+xy(3.1,-7.68)+'L'+pt(-3.1,-7.68,i+1)
 }
 tooth+='ZM4.18 0A4.18 4.18 0 1 1-4.18 0A4.18 4.18 0 1 1 4.18 0Z';

 gear.innerHTML=[
 '<title>'+text('Налаштування інвертора','Inverter settings')+'</title><rect class="hit" x="-22" y="-22" width="44" height="44" rx="7" fill="transparent"/>',
 '<g class="cog8" aria-hidden="true"><circle r="15.2" fill="url(#tehnika-time-lens)" stroke="var(--ink)" stroke-opacity=".68" stroke-width="1.05"/>',
 '<path d="M-12.4-4.1A13.1 13.1 0 0 1 9.2-9.3" fill="none" stroke="white" stroke-opacity=".53" stroke-width=".82" stroke-linecap="round"/>',
 '<path d="'+tooth+'" transform="translate(0 .72)" fill="var(--face3)" fill-rule="evenodd" stroke="var(--face3)" stroke-width=".45"/>',
 '<path d="'+tooth+'" fill="url(#tehnika-cog-metal)" fill-rule="evenodd" stroke="var(--ink)" stroke-width=".52" stroke-linejoin="round"/>',
 '<circle r="3.5" stroke="var(--ink)" stroke-width=".48" stroke-opacity=".56" fill="url(#tehnika-time-glass)"/></g>'
 ].join('');
}
// The original card rounds 1 + 3 × |Pline| / Pnom. Use exact comparisons at
// each boundary and quantise the old 3.4 - 2.2 × share timing to four points.
const periods10=Object.freeze([0,3.29,2.667,1.933,1.2]);
function level10(powerW,nominalW,available=true){
 if(!available||!Number.isFinite(powerW)||!Number.isFinite(nominalW)||nominalW<=0)return 0;
 const w=Math.abs(powerW);
 if(w<5)return 0;
 return 6*w<nominalW?1:2*w<nominalW?2:6*w<5*nominalW?3:4;
}
function powerLines10(lcd,day,look){
 const root=lcd.shadowRoot;
 // Only the gauge end moves. Extend both horizontal runs equally, preserving
 // the original corner radii, cap and arrow sizes in either flow direction.
 const dx=Number.isFinite(lcd.wideOffset)&&lcd.wideOffset>0?lcd.wideOffset:0,half=dx/2;
 const endpoints={solar:[118-dx,83,168,133],grid:[285+dx,83,235,133],
  battery:[168,150,118-dx,200],load:[235,150,285+dx,200]};
 const labels=text({solar:'Сонце',grid:'Мережа',battery:'АКБ',load:'Будинок'},{solar:'PV',grid:'Grid',battery:'Battery',load:'Load'});
 const nominal=lcd.scale*1000;
 const tint=day?['#0b628f','#4b681f','#a33e2c']:['#82d9ff','#c4e783','#ffb08c'];
 lcd.style.setProperty('--tint10',tint[look]);
 lcd.style.setProperty('--aura11',day?['#9ae9ff','#e8ff9b','#ffdac2'][look]:tint[look]);
 lcd.style.setProperty('--shade10',day?'#173550':'#040e22');
 lcd.style.setProperty('--edge10',day?'#fff':'#040e22');
 for(const [i,key] of Object.keys(endpoints).entries()){
  const g=root.querySelector('.wire[data-wire="'+key+'"]'),rev=g.dataset.flow==='backward',lost=g.hasAttribute('data-disconnected');
  const n=level10((lcd.flowPower||{})[key],nominal,!lost&&g.dataset.flow!=='off'),off=n===0;
  const identity=[n,rev,lost,I18n.language,dx].join('_');
  if(g.dataset.drawn===identity)continue;
  g.dataset.drawn=identity;
  g.dataset.level=String(n);
  const [x0,y0,x1,y1]=endpoints[key],dir=Math.sign(x1-x0);
  const [x,y,h,k]=rev?[x1,y1,-dir,-1]:[x0,y0,dir,1];
  const c='var(--tint10)',rim='var(--shade10)',edge='var(--edge10)';
  const label=text(lost?'Мережу від’єднано':off?labels[key]+' · немає потоку':((key==='load'||key==='battery')!==rev?'Інвертор → '+labels[key]:labels[key]+' → інвертор')+' · рівень '+n,
   lost?'Off grid':off?labels[key]+' · no flow':((key==='load'||key==='battery')!==rev?'Inverter → '+labels[key]:labels[key]+' → inverter')+' · level '+n);
  g.setAttribute('aria-label',label);g.setAttribute('role','img');
  const line=(d,ink,w,a=1,attr='')=>'<path fill="none" d="'+d+'" stroke="'+ink+'" stroke-width="'+w+'" opacity="'+a+'" '+attr+'/>';
  const dot=(x,y,r,fill,s,w)=>'<circle cx="'+x+'" cy="'+y+'" r="'+r+'" fill="'+fill+'" stroke="'+s+'" stroke-width="'+w+'"/>';
  const cap=dot(1,0,2.28,'var(--face3)',off?'var(--labSoft)':c,1.14);
  const tip=`M${43.9+dx} 46.25L${48.35+dx} 50 ${43.9+dx} 53.75`;
  const arrow=line(tip,edge,3.5,.4)+line(tip,c,2.28);
  const local=str=>'<g transform="translate('+x+' '+y+') scale('+h+' '+k+')" stroke-linejoin="round" stroke-linecap="round">'+str+'</g>';
  const mid=25+half;
  const bends=`H${12+half}C${20+half} 0 ${mid} 5 ${mid} 13V37C${mid} 45 ${30+half} 50 ${38+half} 50H`;
  const rail='M1 0'+bends+(46+dx);
  const route='M4.6 0'+bends+(42.5+dx);
  if(lost){
   const warn='var(--alert)';
   const broken=`M1 0H${13+half}Q${mid} 0 ${mid} 12V16M${mid} 34V38Q${mid} 50 ${37+half} 50H${49+dx}`;
   g.innerHTML=local(line(broken,'var(--labSoft)',1.65,.46)+
    line(`M${mid} 33L${16.5+half} 20.5`,warn,2.45)+dot(mid,16,2.68,'var(--face3)',warn,1.6)+dot(mid,34,2.68,'var(--face3)',warn,1.6))+
    '<text x="'+(255+half)+'" y="74" text-anchor="middle" style="font:700 10px Lab,Arial,sans-serif;fill:'+warn+'">'+text('Без мережі','Off grid')+'</text>';
   continue
  }
  if(off){g.innerHTML=local('<g opacity=".36">'+line(rail+'H'+(49+dx),'var(--labSoft)',1.6)+cap+dot(49+dx,50,2.1,'var(--face3)','var(--labSoft)',1.14)+'</g>');continue}
  const pace=periods10[n],phase=[.49,.55,.42,.6][i]/n;
  g.style.setProperty('--dur9',pace+'s');g.style.setProperty('--delay9',(-pace*phase).toFixed(5)+'s');
  // The overlaid reflections use the same pitch. N complete beads occupy a 100-unit path.
  const pitch=100/n;
  const moving=(ink,w,a,span,x=0,y=0)=>line(route,ink,w,a,'class="moving9" pathLength="100" stroke-dasharray="'+span+' '+(pitch-span)+'" transform="translate('+x+' '+y+')" style="--lag9:'+span+'px"');
  const tail=n===4?7.4:n===3?8.5:10;
  // Each reflection shares the bead's phase. Small, feathered halos keep
  // moving without blur-filter clipping at the four bends and endpoints.
  const aura='var(--aura11)';
  const light='<g class="aura11" aria-hidden="true">'+
    moving(aura,14,.033,.12)+moving(aura,11.9,.055,.12)+moving(aura,10,.086,.12)+
    moving(aura,8.35,.128,.12)+moving(aura,6.85,.182,.12)+'</g>';
  const lens=line(rail,edge,5.1,.32)+line(rail,c,3.9,.29)+line(rail,c,1.12,.88)+
    moving(c,1.95,.54,tail)+moving(c,2.8,.76,tail*.5)+moving(c,4.05,.88,1.62)+light+
    moving(rim,5.48,.27,.12)+moving(c,4.86,1,.12)+moving('#f4fbff',3.24,.9,.12)+
    moving(c,2.46,.87,.12,.27*h,.29*k)+moving('#fff',1.54,1,.12,-.69*h,-.73*k);
  g.innerHTML=local(lens+cap+arrow);
 }
}

const places=['01','02','03','04','07','08'];
const shades=['ice','olive','dawn'];
const text=(uk,en)=>window.I18n && I18n.language==='en'?en:uk;
const originals=new WeakMap();
function options(lcd){
 const d=lcd.popup,p=lcd.prefs,row=d.querySelector('[aria-labelledby="ap-theme"]');
 if(!row || row.querySelector('[data-value="linza"]'))return;
 const button=(key,val,label)=>{
   const el=document.createElement('button');
   el.type='button';el.dataset.key=key;el.dataset.value=val;
   el.setAttribute('aria-pressed',String(p[key]===val));el.setAttribute('aria-label',label);
   const span=document.createElement('span');span.textContent=label;el.append(span);
   return el;
 };
 row.classList.add('lz-theme');
 row.insertBefore(button('theme','linza',text('Скло','Glass')),row.querySelector('[data-value="3d"]'));
 if(p.theme!=='linza')return;
 const label=d.querySelector('#ap-palette');
 if(!label)return;
 const parent=label.parentNode;
 const controls=document.createDocumentFragment();
 const node=(tag,cls,s)=>{const el=document.createElement(tag);el.className=cls;if(s)el.textContent=s;return el};
 const tints=text(['Крига','Олива','Заграва'],['Ice','Olive','Afterglow']);
 const glass=text(['Прозоре','Матове'],['Clear','Frosted']);
 const scenes=text(['Місто','Елеватор','Дім на воді','Шале','СЕС','Віадук'],['City','Grain silos','Lake house','Chalet','Solar farm','Viaduct']);
 const picks=node('div','lz-picks');
 function field(wrap,cls,title,sub){
  const area=node('div','lz-field'),header=node('div','lz-caption',title),group=node('div',cls);
  if(sub){const current=node('b','lz-current',sub);current.setAttribute('aria-live','polite');header.append(current)}
  group.setAttribute('role','group');group.setAttribute('aria-label',title);area.append(header,group);wrap.append(area);
  return group;
 }
 const tint=field(picks,'lz-colors',text('Палітра','Tint'),tints[shades.indexOf(p.linzaTint)]);
 for(const [i,key] of shades.entries()){
   const item=button('linzaTint',key,tints[i]);item.title=tints[i];
   item.prepend(node('i','lz-orb'));tint.append(item);
 }
 const glassPick=field(picks,'lz-materials',text('Поверхня','Finish'));
 for(const [i,key] of ['clear','matte'].entries()){
   const item=button('linzaGlass',key,glass[i]);
   item.prepend(node('i','lz-sample'));glassPick.append(item);
 }
 const pos=places.indexOf(p.linzaScene);
 picks.style.setProperty("--lz-photo-sample","var(--lz-scene-"+places[pos]+")");
 const gallery=node('div','lz-gallery');
 const track=field(gallery,'lz-track',text('Тло','Scene'),scenes[pos]);
 const dots=node('div','lz-steps');
 dots.setAttribute('aria-hidden','true');
 const mod=x=>(x%places.length+places.length)%places.length;
 const delta=i=>mod(i-pos+3)-3;
 for(const [i,key] of places.entries()){
  const item=button('linzaScene',key,scenes[i]);item.title=scenes[i];
  item.style.setProperty('--lz-image','var(--lz-scene-'+key+')');
  item.style.setProperty('--pos',delta(i));
  item.tabIndex=i===pos?0:-1;
  item.draggable=false;
  const dot=node('i',i===pos?'here':'');
  dots.append(dot);track.append(item);
 }
 track.setAttribute('aria-roledescription',text('Карусель','Carousel'));
 gallery.append(dots);controls.append(picks,gallery);
 parent.insertBefore(controls,label);
 const palette=d.querySelector('[aria-labelledby="ap-palette"]');
 if(palette)palette.remove();
 label.remove();
 // Only commit on release. One discrete change uses the same preference and
 // demo-mode persistence rules as the rest of the LCD.
 const step=()=>track.clientWidth*.265*1.085;
 let drag=null,lastMove=0;
 function choose(by,initial=0,keyboard=false){
  if(!by){track.style.removeProperty('--drag');return}
  const index=mod(pos+by);
  const scroll=d.scrollTop;
  lcd.setPreference('linzaScene',places[index]);
  d.scrollTop=scroll;
  const active=d.querySelector('.lz-track');
  if(!active)return;
  const current=active.querySelector('[aria-pressed="true"]');
  if(keyboard&&current)current.focus({preventScroll:true});
  if(!matchMedia('(prefers-reduced-motion:reduce)').matches && active.animate){
   const distance=by*active.clientWidth*.265*1.085+initial;
   for(const item of active.children){
    item.animate([{translate:distance+'px 0'},{translate:'0px 0'}],{duration:220,easing:'cubic-bezier(.2,.72,.15,1)'});
   }
  }
 }
 const reset=()=>{drag=null;track.removeAttribute('data-moving');track.style.removeProperty('--drag')};
 track.addEventListener('pointerdown',e=>{
   if(!e.isPrimary||e.button!==0)return;
   drag={id:e.pointerId,x:e.clientX,y:e.clientY,at:performance.now(),dx:0};
 });
 track.addEventListener('pointermove',e=>{
   if(!drag||e.pointerId!==drag.id)return;
   const dx=e.clientX-drag.x,dy=e.clientY-drag.y;
   if(!drag.moving){
    if(Math.abs(dy)>7&&Math.abs(dy)>Math.abs(dx)){reset();return}
    if(Math.abs(dx)<6)return;
    drag.moving=true;track.dataset.moving='';
    if(track.hasPointerCapture && !track.hasPointerCapture(e.pointerId))track.setPointerCapture(e.pointerId);
   }
   const max=step()*1.75;drag.dx=Math.max(-max,Math.min(max,dx));
   track.style.setProperty('--drag',drag.dx+'px');
 });
 track.addEventListener('pointerup',e=>{
  if(!drag||e.pointerId!==drag.id)return;
  const {moving,dx,at}=drag;
  reset();
  if(!moving)return;
  lastMove=performance.now();
  const amount=Math.abs(dx),threshold=Math.max(12,step()*.28);
  const jumped=amount>threshold||amount>10&&amount/Math.max(lastMove-at,1)>.35;
  if(jumped)choose(-Math.sign(dx)*(amount>step()*1.46?2:1),dx);
 });
 track.addEventListener('pointercancel',reset);
 track.addEventListener('lostpointercapture',e=>{if(e.target===track)reset()});
 track.addEventListener('click',e=>{
  const item=e.target.closest('[data-key="linzaScene"]');
  e.stopPropagation();e.preventDefault();
  if(item&&(!lastMove||performance.now()-lastMove>270))choose(delta(places.indexOf(item.dataset.value)),0,e.detail===0);
 });
 track.addEventListener('keydown',e=>{
  if(!['ArrowLeft','ArrowRight','Home','End'].includes(e.key))return;
  e.preventDefault();e.stopPropagation();
  choose(e.key==='Home'?delta(0):e.key==='End'?delta(5):e.key==='ArrowLeft'?-1:1,0,true);
 });
}
function clock(lcd){
 const svg=lcd.screen,dt=new Date(lcd.lastAt||0),valid=!!lcd.lastAt&&Number.isFinite(dt.getTime());
 const pad=n=>String(n).padStart(2,'0'),hr=dt.getHours(),min=dt.getMinutes(),sec=dt.getSeconds();
 const put=(sel,val)=>{const n=svg.querySelector(sel);if(n&&n.textContent!==val)n.textContent=val};
 put('[data-clock]',valid?pad(hr)+':'+pad(min):'—');
 put('[data-sec8]',valid?':'+pad(sec):'');
 put('[data-weekday]',valid?text(['Неділя','Понеділок','Вівторок','Середа','Четвер','П’ятниця','Субота'],['Sunday','Monday','Tuesday','Wednesday','Thursday','Friday','Saturday'])[dt.getDay()]:'');
 put('[data-date8]',valid?pad(dt.getDate())+'.'+pad(dt.getMonth()+1)+'.'+dt.getFullYear():'—');
 for(const [key,angle] of [['minute',min*6+sec*.1],['hour',30*(hr%12)+.5*min]]){
   const hand=svg.querySelector('[data-'+key+'8]');
   hand.setAttribute('transform','rotate('+(valid?angle:0)+')');
   hand.style.visibility=valid?'visible':'hidden';
 }
}
function enter(lcd){
 const svg=lcd.screen,bar=svg.querySelector('[data-clock-tap]'),weekday=svg.querySelector('[data-weekday]');
 const wires=['solar','battery','grid','load'].map(k=>lcd.wires[k]);
 const old={units:Array.from(svg.querySelectorAll('.gauge .unit'),n=>[n,n.textContent]),clock:bar.innerHTML,day:weekday,gear:lcd.gear.innerHTML,wires:wires.map(w=>[w,w.innerHTML])};
 originals.set(lcd,old);
 decorate(lcd,false);
 lcd.renderBatteryDisplay();
}
function exit(lcd){
 const old=originals.get(lcd);if(!old)return;
 const svg=lcd.screen,bar=svg.querySelector('[data-clock-tap]');
 decorate(lcd,true);
 for(const [n,u] of old.units)n.textContent=u;
 bar.innerHTML=old.clock;bar.after(old.day);
 lcd.gear.innerHTML=old.gear;
 for(const [w,body] of old.wires){
  w.innerHTML=body;
  for(const attr of ['role','aria-label','data-drawn','data-level'])w.removeAttribute(attr);
  for(const name of ['--dur9','--delay9'])w.style.removeProperty(name);
 }
 lcd.removeAttribute('data-olive');
 for(const k of old.vars||[])lcd.style.removeProperty('--'+k);
 for(const k of ['--tint10','--aura11','--shade10','--edge10'])lcd.style.removeProperty(k);
 svg.style.removeProperty('--run9');
 originals.delete(lcd);
 lcd.setTelemetry(lcd.data,lcd.scale?lcd.scale*1000:null,lcd.lastAt||0,lcd.microSample);
}
function appearance(lcd){
 if(!lcd.shadowRoot.querySelector('[data-linza-style]')){
   const style=document.createElement('style');
   style.setAttribute('data-linza-style','');style.textContent=shadowStyles;
   lcd.shadowRoot.append(style);
 }
 const root=document.documentElement,p=lcd.prefs,active=p.theme==='linza',primary=lcd.id==='lcd';
 const dark=lcd.dataset.appearance==='dark',i=Math.max(0,shades.indexOf(p.linzaTint)),scene=Math.max(0,places.indexOf(p.linzaScene));
 lcd.toggleAttribute('data-lab',active);
 if(primary){
  if(active){
   root.dataset.linza=shades[i];
   root.dataset.lzMode=dark?'night':'day';
   const color=presets[dark?0:1][i];
   set(root,'lz-photo','url("'+(dark?'night':'new')+places[scene]+'.webp")');
   set(root,'lz-crop',[87,87,84,88,92,91][scene]+'%');
   set(root,'lz-tint',rgb(color.tone).join(','));
   set(root,'lz-rim',rgb(color.rim).join(','));
   set(root,'lz-density',p.linzaGlass==='matte'?'.52':'.24');
   set(root,'lz-ink',i===1?(dark?'#f7fbe9':'#1b2d1a'):dark?'#f8fbff':'#0e2238');
   set(root,'lz-soft',i===1?(dark?'#ecefd8':'#32462b'):dark?'#e2eeff':'#293e56');
  }else if(root.hasAttribute('data-linza')){
   delete root.dataset.linza;delete root.dataset.lzMode;
   for(const key of ['photo','crop','tint','rim','density','ink','soft'])root.style.removeProperty('--lz-'+key);
  }
 }
 if(!active){exit(lcd);return}
 lcd.dataset.palette='ice';
 if(!originals.has(lcd))enter(lcd);
 material(lcd,i);
}
function sync(lcd,active){
 if(lcd.flowFrame){cancelAnimationFrame(lcd.flowFrame);lcd.flowFrame=0}
 lcd.screen.style.setProperty('--run9',active?'running':'paused');
 for(const [n] of originals.get(lcd).units){
   const unit=text('кВт','kW');if(n.textContent!==unit)n.textContent=unit;
 }
 clock(lcd);
 powerLines10(lcd,lcd.dataset.appearance==='light',Math.max(0,shades.indexOf(lcd.prefs.linzaTint)));
}
// Preserve the original tile controls and their event listeners. A comment marks
// their precise location, including changes to the order in the settings page.
function tileLayout(){
 const main=document.getElementById('mainPanel'),wide=document.getElementById('wide');
 if(!main||!wide)return;
 const rail=document.getElementById('tileBlocks'),lcd=document.getElementById('lcd');
 const query=matchMedia('(orientation:landscape) and (min-width:680px) and (max-height:600px)');
 const side=document.createElement('div');
 side.id='lzSide';side.hidden=true;
 const anchor=document.createComment('large tiles');
 const group=document.getElementById('groupSecond'),stats=document.getElementById('statisticsTab');
 const cache=new Map();
 function paint(){
  const root=document.documentElement;
  const on=!!root.dataset.linza;
  const show=on&&query.matches&&!wide.hidden&&!document.body.classList.contains('simple-mode')&&
     !(group&&!group.hidden)&&!(stats&&!stats.hidden);
  if(show){
   if(wide.parentElement!==side){
    wide.before(anchor);lcd.after(side);side.append(wide);
   }
   side.hidden=false;main.setAttribute('data-side-tiles','');
  }else{
   main.removeAttribute('data-side-tiles');
   if(wide.parentElement===side&&anchor.parentNode)anchor.replaceWith(wide);
   anchor.remove(); side.remove();
  }
  for(const button of wide.children){
   const tile=button.querySelector('.wt'),normal=tile&&tile.querySelector('.wi:not(.lz-icon)');
   if(!normal)continue;
   const previous=tile.querySelector('.lz-icon');
   if(!on){if(previous)previous.remove();continue}
   const j=artKeys.findIndex((key,index)=>button.classList.contains('tone'+index));
   if(j<0)continue;
   const value=button.querySelector('.miniReading.soc');
   const soc=j===2&&value?Math.min(100,Math.max(0,parseInt(value.textContent,10)||0)):0;
   if(previous&&previous.dataset.lzKey===j+'-'+soc)continue;
   if(previous)previous.remove();
   const id='lz-tile-'+j+'-';
   if(!cache.has(j))cache.set(j,colors(id));
   normal.insertAdjacentHTML('afterend','<svg class="wi lz-icon" aria-hidden="true" data-lz-key="'+j+'-'+soc+'" viewBox="-24 -24 48 48"><defs>'+cache.get(j)+'</defs>'+art(artKeys[j],id,soc)+'</svg>');
  }
 }
 const obs=new MutationObserver(records=>{
   if(records.some(r=>r.type==='attributes'||r.target===rail||r.target===wide||r.target.parentElement===wide))paint();
 });
 obs.observe(rail,{childList:true});
 obs.observe(wide,{childList:true,subtree:true,attributes:true,attributeFilter:['hidden']});
 for(const n of [stats,group])if(n)obs.observe(n,{attributes:true,attributeFilter:['hidden']});
 obs.observe(document.body,{attributes:true,attributeFilter:['class']});
 obs.observe(document.documentElement,{attributes:true,attributeFilter:['data-linza']});
 if(query.addEventListener)query.addEventListener('change',paint);else query.addListener(paint);
 paint();
}
document.addEventListener('DOMContentLoaded',tileLayout,{once:true});
window.TehnikaLinza=Object.freeze({appearance,options,sync,level:level10});
})();
