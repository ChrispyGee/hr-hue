#pragma once
#include <pgmspace.h>

static const char INDEX_HTML[] PROGMEM = R"HTML(<!doctype html>
<html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>HR Hue</title>
<link rel="icon" type="image/svg+xml" href="data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 64 64'%3E%3Crect width='64' height='64' rx='14' fill='%2314161a'/%3E%3Cpath d='M32 53C12 39 8 29 8 22a12 12 0 0 1 24-3 12 12 0 0 1 24 3c0 7-4 17-24 31z' fill='%23ff4d5e'/%3E%3Cpath d='M11 33h13l5-9 7 16 5-7h12' fill='none' stroke='%23fff' stroke-width='3.5' stroke-linecap='round' stroke-linejoin='round'/%3E%3C/svg%3E">
<meta name="theme-color" content="#14161a">
<style>
:root{--bg:#14161a;--card:#1e2127;--fg:#e8eaed;--mut:#9aa0a6;--acc:#4da3ff;--bad:#ff6b6b;--ok:#5bd68a}
*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--fg);font:15px system-ui,sans-serif}
main{max-width:760px;margin:0 auto;padding:12px}
h1{font-size:20px;margin:8px 0}h2{font-size:16px;margin:0 0 10px}
section{background:var(--card);border-radius:10px;padding:14px;margin:12px 0}
label{display:block;margin:8px 0 3px;color:var(--mut);font-size:13px}
input,select,button{font:inherit;padding:7px 9px;border-radius:6px;border:1px solid #3a3f47;background:#111317;color:var(--fg)}
input[type=text],input[type=password],input[type=number],select{width:100%}
input[type=color]{padding:0;width:38px;height:32px}
input[type=checkbox]{width:auto}
button{background:var(--acc);color:#04121f;border:0;cursor:pointer;font-weight:600}
button.sec{background:#2d3138;color:var(--fg)}
.row{display:flex;gap:8px;align-items:end;flex-wrap:wrap}.row>*{flex:1;min-width:90px}
.row>button{flex:0 0 auto}
#bpm{font-size:64px;font-weight:700;line-height:1}
.pill{display:inline-block;padding:2px 9px;border-radius:99px;font-size:12px;background:#2d3138;margin-right:5px}
.pill.ok{background:#1d4a2e;color:var(--ok)}.pill.bad{background:#4a2020;color:var(--bad)}
.zone{border-top:1px solid #2d3138;padding:10px 0}.zone b{display:inline-block;min-width:110px}
.cols{display:inline-flex;gap:4px;vertical-align:middle;margin:0 8px}
.grad{height:10px;border-radius:5px;margin-top:6px}
#msg{position:sticky;bottom:8px;background:#000c;padding:8px 12px;border-radius:8px;display:none}
small{color:var(--mut)}
details>summary{cursor:pointer;list-style:none;display:flex;align-items:baseline;gap:8px}
details>summary::-webkit-details-marker{display:none}
details>summary::before{content:"▸";color:var(--mut);font-size:15px;transition:transform .15s}
details[open]>summary::before{transform:rotate(90deg)}
details>summary h2{margin:0;flex:0 0 auto}
details>summary small{flex:1;min-width:0;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}
details[open]>summary{margin-bottom:10px}
</style></head><body><main>
<h1>HR Hue <small id="ver" style="font-size:13px;font-weight:400"></small></h1>

<section id="live">
  <div class="row" style="align-items:center">
    <div><div id="bpm">--</div><small>bpm</small></div>
    <div id="pills"></div>
  </div>
  <div id="zonebar" class="grad" style="height:14px"></div>
</section>

<section>
<details>
<summary><h2>Heart-rate source</h2><small id="hrState"></small></summary>
  <small>Any Bluetooth LE watch or chest strap. Chest straps just need to be worn. On a Garmin watch enable broadcast heart rate (Settings → Sensors &amp; Accessories → Wrist Heart Rate).</small>
  <div id="devs" style="margin:8px 0"></div>
  <div class="row">
    <div><label>Selected device address</label><input type="text" id="watchAddr" placeholder="blank = first heart-rate device seen"></div>
    <div><label>…or name contains</label><input type="text" id="watchName" placeholder="e.g. fenix, H10, TICKR"></div>
    <button class="sec" onclick="rescan()">Rescan</button>
  </div>
</details>
</section>

<section>
<details>
<summary><h2>Hue Bridge</h2></summary>
  <div class="row">
    <div><label>Bridge IP</label><input type="text" id="hueIp"></div>
    <button class="sec" onclick="discover()">Find</button>
    <button onclick="pair()">Pair</button>
  </div>
  <small>To pair (or pair again), press the round link button on the bridge, then click Pair within 30 s.</small>
  <div class="row"><button class="sec" onclick="loadLights()">Load lights from bridge</button></div>
  <label>Colour transition (ms)</label><input type="number" id="transitionMs" min="0" max="10000" step="100">
</details>
</section>

<section>
<details>
<summary><h2>Lights</h2><small id="lightsSum"></small></summary>
  <small>Choose how each light reacts. Gradient strips show the zone colours as a pattern; colour bulbs show one colour;
  dimmable bulbs change brightness only; any light or plug can simply switch on/off at a BPM.</small>
  <div id="outs"></div>
  <div class="row" style="margin-top:8px"><div><select id="addSel"></select></div><button class="sec" onclick="addOut()">+ Add light</button></div>
</details>
</section>

<section>
<details>
<summary><h2>Zones &amp; colours</h2><small id="zonesSum"></small></summary>
  <div class="row">
    <div><label>Max HR (bpm)</label><input type="number" id="maxHr"></div>
    <div><label>Step-down margin (bpm)</label><input type="number" id="hyst"></div>
    <div><label>Hold before change (s)</label><input type="number" id="dwellSec"></div>
    <div><label>Signal timeout (s)</label><input type="number" id="timeoutSec"></div>
  </div>
  <label>Zone lower bounds: <b>percent</b> of max HR, not bpm (for example 50 to 90)</label>
  <div class="row" id="pcts"></div>
  <div id="zones"></div>
</details>
</section>

<section>
<details>
<summary><h2>Test</h2><small id="testSum">demo sweep, colour and plug tests, simulated heart rate</small></summary>
  <div class="row">
    <div><label>Show colours of</label><select id="testZone"></select></div>
    <button class="sec" onclick="testZone()">Show (15 s)</button>
    <button class="sec" onclick="testPlug(1)">On/off lights: on</button>
    <button class="sec" onclick="testPlug(0)">On/off lights: off</button>
  </div>
  <div class="row">
    <div><label>Demo sweep</label><select id="demoSpeed">
      <option value="5">Quick (about 1 min)</option><option value="8" selected>Normal (about 2 min)</option>
      <option value="15">Slow (about 3½ min)</option></select></div>
    <button id="demoBtn" onclick="demoToggle()">Run demo</button>
    <div id="demoInfo" style="flex:1;min-width:140px"><small>Climbs through every zone and back down using your real zone and on/off settings.</small></div>
  </div>
  <div class="row">
    <div><label><input type="checkbox" id="simOn" onchange="sim()"> Simulate heart rate</label>
      <input type="range" id="simBpm" min="40" max="200" value="120" oninput="sim()"> <span id="simVal">120</span> bpm</div>
  </div>
</details>
</section>

<section>
<details>
<summary><h2>Wi-Fi &amp; access</h2><small id="wifiSum"></small></summary>
  <div class="row">
    <div><label>Wi-Fi network</label><input type="text" id="ssid"></div>
    <div><label>Wi-Fi password</label><input type="password" id="wpass" placeholder="blank = keep"></div>
  </div>
  <div class="row">
    <div><label>UI password (user: admin)</label><input type="password" id="upass" placeholder="blank = keep / none"></div>
    <div><label>Status LED</label><select id="ledLevel"><option value="0">Off</option><option value="1">Dim</option><option value="2">Normal</option><option value="3">Bright</option></select></div>
  </div>
</details>
</section>

<section>
<details>
<summary><h2>Firmware</h2><small id="fwSum"></small></summary>
  <small>Running: <span id="fwVer">…</span></small>
  <div class="row">
    <div><label>Application image (hr-hue-&lt;version&gt;-esp32-s3-…-app.bin)</label><input type="file" id="fwFile" accept=".bin"></div>
    <button class="sec" onclick="fwUpload()">Upload &amp; reboot</button>
  </div>
  <progress id="fwBar" value="0" max="100" style="width:100%;display:none"></progress>
</details>
</section>

<div class="row"><button onclick="save()" style="flex:1 1 auto;padding:12px">Save settings</button><button class="sec" onclick="reboot()" style="padding:12px">Restart</button></div>
<div id="msg"></div>
</main>
<script>
const $=id=>document.getElementById(id);
const esc=s=>String(s??'').replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
const ZN=['Rest (below zone 1)','Zone 1','Zone 2','Zone 3','Zone 4','Zone 5','No signal'];
let cfg=null, lights=[];
const sortLights=a=>a.slice().sort((x,y)=>(x.name||'').localeCompare(y.name||'',undefined,{numeric:true,sensitivity:'base'}));
const PATS=[['gradient','Gradient'],['solid','Solid (first colour)'],['bands','Bands'],['mirror','Mirror (symmetric)'],['reverse','Reverse'],['level','Level bar (fills with HR)']];
const MODES=[['gradient','Gradient strip'],['colour','Single colour'],['brightness','Brightness only'],['onoff','On / off']];
function msg(t){const m=$('msg');m.textContent=t;m.style.display='block';clearTimeout(msg.t);msg.t=setTimeout(()=>m.style.display='none',4000)}
async function api(p,body){const o=body===undefined?{}:{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(body)};
  const r=await fetch(p,o);return r.json()}

// --- pattern preview (mirrors patterns.cpp)
const h2r=h=>{const v=parseInt(h.slice(1),16);return[v>>16&255,v>>8&255,v&255]};
const mix=(a,b,t)=>a.map((x,i)=>x+(b[i]-x)*t);
function samp(p,t){const n=p.length;if(n==1)return p[0];t=Math.max(0,Math.min(1,t));const f=t*(n-1);const i=Math.min(n-2,Math.floor(f));return mix(p[i],p[i+1],f-i)}
function build(pat,cols,N,level){
  const p=cols.map(h2r),out=[],cnt=Math.max(1,Math.round(level*N));
  for(let i=0;i<N;i++){const t=N>1?i/(N-1):0;let c;
    if(pat=='solid')c=p[0];
    else if(pat=='bands')c=p[Math.min(p.length-1,Math.floor((i+.5)/N*p.length))];
    else if(pat=='mirror')c=samp(p,t<.5?t*2:(1-t)*2);
    else if(pat=='reverse')c=samp(p,1-t);
    else if(pat=='level'){c=samp(p,t);if(i>=cnt)c=c.map(x=>x*.08)}
    else c=samp(p,t);
    out.push(c)}
  return out}
function css(pts){const N=pts.length;if(N==1)return `rgb(${pts[0].map(Math.round)})`;
  return `linear-gradient(90deg,${pts.map((c,i)=>`rgb(${c.map(Math.round)}) ${(i/(N-1)*100).toFixed(0)}%`).join(',')})`}
const prev=p=>css(build(p.pattern||'gradient',p.colors,5,.6));

// --- zones
function renderZones(){
  const z=$('zones');z.innerHTML='';
  [...cfg.zones,cfg.noSignal].forEach((p,i)=>{
    const d=document.createElement('div');d.className='zone';
    d.innerHTML=`<b>${ZN[i]}</b><span class="cols" id="cols${i}"></span>
      <button class="sec" onclick="addCol(${i},1)">+</button><button class="sec" onclick="addCol(${i},-1)">−</button>
      <label style="display:inline;margin-left:10px">Brightness</label>
      <input type="number" min="0" max="100" style="width:70px" onchange="zp(${i}).bri=+this.value">
      <select style="width:auto;margin-left:6px" onchange="zp(${i}).pattern=this.value;drawCols(${i})">${PATS.map(([v,n])=>`<option value="${v}" ${v==(p.pattern||'gradient')?'selected':''}>${n}</option>`).join('')}</select>
      <div class="grad" id="g${i}"></div>`;
    d.querySelector('input[type=number]').value=p.bri;
    z.appendChild(d);drawCols(i);
  });
}
function zp(i){return i<6?cfg.zones[i]:cfg.noSignal}
function drawCols(i){
  const p=zp(i),c=$('cols'+i);c.innerHTML='';
  p.colors.forEach((col,k)=>{const x=document.createElement('input');x.type='color';x.value=col;
    x.oninput=()=>{p.colors[k]=x.value;$('g'+i).style.background=prev(p)};c.appendChild(x)});
  $('g'+i).style.background=prev(p);
}
function addCol(i,d){const p=zp(i);
  if(d>0&&p.colors.length<5)p.colors.push(p.colors[p.colors.length-1]);
  if(d<0&&p.colors.length>1)p.colors.pop();drawCols(i)}

// --- lights / outputs
const lightOf=id=>lights.find(l=>l.id==id);
function modesFor(id){const l=lightOf(id);if(!l)return MODES;
  return MODES.filter(([m])=>m=='onoff'||(m=='gradient'&&l.gradient)||(m=='colour'&&l.color)||(m=='brightness'&&l.dimming))}
function defMode(l){return l.gradient?'gradient':l.color?'colour':l.dimming?'brightness':'onoff'}
const opts=(arr,cur)=>arr.map(([v,n])=>`<option value="${v}" ${v==cur?'selected':''}>${n}</option>`).join('');
const num=(i,k,lab,min,max,w)=>`<div><label>${lab}</label><input type="number" min="${min}" max="${max}" value="${cfg.outputs[i][k]}" onchange="cfg.outputs[${i}].${k}=+this.value" ${w?`style="width:${w}"`:''}></div>`;
function renderOuts(){
  const el=$('outs');el.innerHTML='';
  $('lightsSum').textContent=cfg.outputs.length?cfg.outputs.length+(cfg.outputs.length==1?' light: ':' lights: ')+cfg.outputs.map(o=>o.name).join(', '):'none added yet';
  cfg.outputs.forEach((o,i)=>{
    let f='';
    if(o.mode=='gradient')f=num(i,'points','Gradient points (2–5)',2,5)+`<div><small>Colours and pattern come from each zone below.</small></div>`;
    if(o.mode=='colour')f=`<div><label>Colour taken from zone palette</label><select onchange="cfg.outputs[${i}].pick=+this.value">${opts([[0,'First colour'],[1,'Middle colour'],[2,'Last colour']],o.pick)}</select></div>`;
    if(o.mode=='brightness')f=`<div><label>Brightness</label><select onchange="cfg.outputs[${i}].briFollow=+this.value;renderOuts()">${opts([[0,'Set by zone'],[1,'Follow heart rate']],o.briFollow)}</select></div>`+
      (o.briFollow?num(i,'minBpm','At bpm',30,230)+num(i,'minBri','brightness %',0,100)+num(i,'maxBpm','to bpm',30,230)+num(i,'maxBri','brightness %',0,100):'');
    if(o.mode=='onoff')f=num(i,'onBpm','On at ≥ bpm',30,230)+num(i,'offBpm','Off at ≤ bpm',30,230)+num(i,'dwellSec','Hold (s)',0,120)+
      `<div><label>When signal lost</label><select onchange="cfg.outputs[${i}].noSignal=+this.value">${opts([[0,'Leave as is'],[1,'Turn on'],[2,'Turn off']],o.noSignal)}</select></div>`;
    const d=document.createElement('div');d.className='zone';
    d.innerHTML=`<div class="row"><div style="flex:2"><label>Light</label><b style="min-width:0">${esc(o.name||o.id)}</b></div>
      <div><label>Behaviour</label><select onchange="cfg.outputs[${i}].mode=this.value;renderOuts()">${opts(modesFor(o.id),o.mode)}</select></div>
      <button class="sec" onclick="cfg.outputs.splice(${i},1);renderOuts();fillAdd()">Remove</button></div>
      <div class="row">${f}</div>`;
    el.appendChild(d);
  });
  if(!cfg.outputs.length)el.innerHTML='<div style="margin-top:8px"><small>No lights yet. Pair with the bridge, load lights, then add one below.</small></div>';
}
function fillAdd(){
  const used=new Set(cfg.outputs.map(o=>o.id));
  $('addSel').innerHTML=lights.filter(l=>!used.has(l.id)).map(l=>`<option value="${esc(l.id)}">${esc(l.name)}${l.gradient?' (gradient)':l.color?' (colour)':l.dimming?' (dimmable)':' (on/off)'}</option>`).join('')||'<option value="">— load lights first —</option>';
}
function addOut(){
  if(cfg.outputs.length>=6)return msg('Maximum 6 lights');
  const id=$('addSel').value;if(!id)return msg('Load lights from the bridge first');
  const l=lightOf(id);
  cfg.outputs.push({id,name:l.name,mode:defMode(l),points:Math.min(5,Math.max(2,l.points||5)),pick:0,briFollow:0,minBri:10,maxBri:100,minBpm:90,maxBpm:170,onBpm:150,offBpm:140,dwellSec:5,noSignal:2});
  renderOuts();fillAdd()}
async function loadLights(){
  const r=await api('/api/hue/lights');
  if(r.ok===false){msg(r.message);return}
  lights=sortLights(r);fillAdd();renderOuts();msg('Loaded '+lights.length+' lights')}
async function discover(){const r=await api('/api/hue/discover');if(r.ok){$('hueIp').value=r.ip;msg('Found '+r.ip)}else msg(r.message)}
async function pair(){const r=await api('/api/hue/pair',{ip:$('hueIp').value.trim()});msg(r.message);
  if(r.ok){const k=cfg.outputs;cfg=await api('/api/config');cfg.outputs=cfg.outputs.length?cfg.outputs:k;fill();loadLights()}}
async function rescan(){await api('/api/rescan',{});msg('Rescanning…')}
function pickDev(a){$('watchAddr').value=a;$('watchName').value=''}

function fill(){
  $('watchAddr').value=cfg.watch.addr;$('watchName').value=cfg.watch.name;
  $('hueIp').value=cfg.hue.ip;$('transitionMs').value=cfg.hue.transitionMs;
  $('maxHr').value=cfg.hr.max;$('hyst').value=cfg.hr.hyst;$('dwellSec').value=cfg.hr.dwellSec;$('timeoutSec').value=cfg.hr.timeoutSec;
  $('pcts').innerHTML='';
  cfg.hr.pct.forEach((v,i)=>{const d=document.createElement('div');
    d.innerHTML=`<label>Zone ${i+1} (%)</label><input type="number" id="pct${i}" value="${v}" min="10" max="100" step="1" oninput="pctInfo()"><small id="pctbpm${i}"></small>`;$('pcts').appendChild(d)});
  $('maxHr').oninput=pctInfo;pctInfo();
  $('ssid').value=cfg.wifi.ssid;$('ledLevel').value=cfg.led?cfg.led.level:2;
  $('testZone').innerHTML=ZN.map((n,i)=>`<option value="${i==6?-1:i}">${n}</option>`).join('');
  renderOuts();fillAdd();renderZones();
}
function collect(){
  const n=id=>+$(id).value;
  cfg.watch.addr=$('watchAddr').value.trim();cfg.watch.name=$('watchName').value.trim();
  cfg.hue.ip=$('hueIp').value.trim();cfg.hue.transitionMs=n('transitionMs');
  cfg.hr.max=n('maxHr');cfg.hr.hyst=n('hyst');cfg.hr.dwellSec=n('dwellSec');cfg.hr.timeoutSec=n('timeoutSec');
  cfg.hr.pct=[0,1,2,3,4].map(i=>+$('pct'+i).value);
  cfg.led={level:+$('ledLevel').value};cfg.wifi.ssid=$('ssid').value.trim();if($('wpass').value)cfg.wifi.pass=$('wpass').value;
  if($('upass').value)cfg.ui={password:$('upass').value};
  return cfg}
async function save(){const r=await api('/api/config',collect());msg(r.message);
  if(r.ok){$('wpass').value='';$('upass').value=''}}
async function testZone(){await save();await api('/api/test',{zone:+$('testZone').value,seconds:15});msg('Showing on the lights for 15 s')}
async function testPlug(v){await api('/api/test',{plug:v,seconds:15});msg('On/off lights '+(v?'on':'off'))}
let demoOn=false;
function hrState(s,devs){
  const f=cfg&&cfg.watch?cfg.watch:{addr:'',name:''},nm=(f.name||'').toLowerCase();
  const match=x=>(f.addr?x.addr.toLowerCase()==f.addr.toLowerCase():true)&&(nm?(x.name||'').toLowerCase().includes(nm):true);
  const seen=(devs||[]).filter(match);
  let t;
  if(s.demo&&s.demo.on)t=pill('Demo sweep running',null)+' <small>The demo replaces the real heart rate while it runs.</small>';
  else if(s.sim)t=pill('Simulated heart rate',null)+' <small>Untick “Simulate heart rate” under Test to use the real source.</small>';
  else if(s.bleConnected&&s.signal)t=pill('✓ Connected to '+esc(s.watch||'heart-rate source')+' · '+s.bpm+' bpm',true);
  else if(s.bleConnected)t=pill('Connected to '+esc(s.watch||'heart-rate source')+', no heart-rate data',false)+' <small>Check the strap is worn or the watch is broadcasting.</small>';
  else if(seen.length){const x=seen[0];t=pill('Detected '+esc(x.name||x.addr)+' · '+x.rssi+' dBm',null)+' <small>connecting…</small>'}
  else if((devs||[]).length)t=pill('Not found',false)+' <small>'+devs.length+' other device'+(devs.length>1?'s':'')+' seen, none matching your selection.</small>';
  else t=pill('Searching…',null)+' <small>No heart-rate devices seen yet. On a Garmin watch, toggle Broadcast Heart Rate off and on.</small>';
  $('hrState').innerHTML=t;
}
function pctInfo(){
  const mx=+$('maxHr').value;let prev=10;
  $('zonesSum').textContent='max '+mx+' bpm · zones start at '+[0,1,2,3,4].map(i=>Math.round(+$('pct'+i).value*mx/100)).join(', ')+' bpm';
  for(let i=0;i<5;i++){
    const v=+$('pct'+i).value,bad=!(v>=prev&&v<=100);
    $('pctbpm'+i).textContent=bad?'use 10–100 %, rising':'starts at '+Math.round(v*mx/100)+' bpm';
    $('pctbpm'+i).style.color=bad?'#ff6b6b':'';
    if(!bad)prev=v;
  }
}
async function demoToggle(){
  if(demoOn){await api('/api/demo',{action:'stop'});msg('Demo stopped')}
  else{await save();await api('/api/demo',{action:'start',hold:+$('demoSpeed').value});msg('Demo started')}
}
function demoShow(d){
  demoOn=!!(d&&d.on);
  $('demoBtn').textContent=demoOn?'Stop demo':'Run demo';
  $('testSum').textContent=demoOn?'demo running · step '+(d.step+1)+' of '+d.steps+' · '+d.elapsed+' of '+d.total+' s':'demo sweep, colour and plug tests, simulated heart rate';
  $('demoInfo').innerHTML=demoOn?`<small>Step ${d.step+1} of ${d.steps} · ${d.elapsed} of ${d.total} s</small><div style="height:6px;background:#2a2f3a;border-radius:3px;margin-top:4px"><div style="height:6px;width:${Math.min(100,100*d.elapsed/Math.max(1,d.total))}%;background:#4da3ff;border-radius:3px"></div></div>`
    :'<small>Climbs through every zone and back down using your real zone and on/off settings.</small>';
}
async function sim(){$('simVal').textContent=$('simBpm').value;
  await api('/api/sim',{enabled:$('simOn').checked,bpm:+$('simBpm').value})}
function fwUpload(){
  const f=$('fwFile').files[0];if(!f)return msg('Choose the .bin file first');
  if(!confirm('Upload '+f.name+' ('+Math.round(f.size/1024)+' KB) and reboot?'))return;
  const x=new XMLHttpRequest(),fd=new FormData(),bar=$('fwBar');
  fd.append('firmware',f,f.name);bar.style.display='block';bar.value=0;
  x.open('POST','/api/update');
  x.upload.onprogress=e=>{if(e.lengthComputable)bar.value=e.loaded/e.total*100};
  x.onload=()=>{let m='HTTP '+x.status;try{m=JSON.parse(x.responseText).message}catch(e){}
    if(x.status==200){msg(m+'. Reloading in 20 s…');setTimeout(()=>location.reload(),20000)}else{msg(m);bar.style.display='none'}};
  x.onerror=()=>{msg('Upload failed (connection lost)');bar.style.display='none'};
  x.send(fd);
}
async function reboot(){if(!confirm('Restart the board? Unsaved changes on this page are lost.'))return;await api('/api/reboot',{});msg('Rebooting… reload in ~15 s')}

function pill(t,ok){return `<span class="pill ${ok===true?'ok':ok===false?'bad':''}">${t}</span>`}
async function poll(){
  try{
    const s=await api('/api/status');
    $('bpm').textContent=s.signal?s.bpm:'--';
    if(s.version){$('ver').textContent='v'+s.version;$('fwSum').textContent='v'+s.version+(s.git?' ('+s.git+')':'');$('fwVer').textContent='version '+s.version+(s.git?' ('+s.git+')':'')+' · built '+s.fw}else if(s.fw)$('fwVer').textContent=s.fw;
    demoShow(s.demo);
    $('wifiSum').textContent=(s.ap?'setup access point ':'')+s.ip+(cfg&&cfg.wifi&&cfg.wifi.ssid?' · '+cfg.wifi.ssid:'');
    const sw=(s.outOn||[]).map((v,i)=>v<0?'':pill(esc(cfg.outputs[i]?cfg.outputs[i].name:'Light')+': '+(v?'ON':'off'),null)).join('');
    $('pills').innerHTML=pill(s.demo&&s.demo.on?'Demo sweep':s.sim?'Simulated':s.bleConnected?'HR source: '+esc(s.watch||'connected'):'HR source: searching…',s.sim||s.bleConnected||(s.demo&&s.demo.on))+
      pill(s.signal?(s.zone==0?'Rest':'Zone '+s.zone):'No signal',s.signal)+
      pill(!s.hueConfigured?'Hue: not paired':s.hueOk?'Hue OK · '+esc(s.hueIp):'Hue '+esc(s.hueIp)+': '+esc(s.hueError||'waiting'),s.hueConfigured?s.hueOk:false)+
      sw+pill((s.ap?'This device (setup AP) ':'This device ')+esc(s.ip),null);
    if(cfg)$('zonebar').style.background=prev(s.signal?cfg.zones[s.zone]:cfg.noSignal);
    const d=await api('/api/devices');
    hrState(s,d);
    $('devs').innerHTML=d.length?d.map(x=>`<div><button class="sec" data-addr="${esc(x.addr)}">Use</button> ${esc(x.name||'(unnamed)')} <small>${esc(x.addr)} · ${esc(x.rssi)} dBm</small></div>`).join(''):'<small>No heart-rate devices seen yet.</small>';
  }catch(e){}
  setTimeout(poll,1500);
}
$('devs').addEventListener('click',e=>{const b=e.target.closest('button[data-addr]');if(b)pickDev(b.dataset.addr)});
if(location.hash=='#expand')document.querySelectorAll('details').forEach(d=>d.open=true);
(async()=>{cfg=await api('/api/config');fill();
  if(cfg.hue.keySet&&cfg.hue.ip){const r=await api('/api/hue/lights');if(Array.isArray(r)){lights=sortLights(r);fillAdd();renderOuts()}}
  poll()})();
</script></body></html>
)HTML";
