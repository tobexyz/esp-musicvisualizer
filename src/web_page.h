// The page of the web UI (one file, no external resources: it must work on the setup network without internet).
#pragma once
#include <Arduino.h>

static const char INDEX_HTML[] PROGMEM = R"HTML(<!doctype html>
<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Music Visualizer</title>
<style>
:root{color-scheme:light dark;--bg:#f4f5f7;--card:#fff;--fg:#1c1e22;--mut:#6a7079;--acc:#2d6cdf;--bd:#d9dce1;--ok:#1a9a5b;--bad:#d2402f}
@media(prefers-color-scheme:dark){:root{--bg:#14161a;--card:#1d2026;--fg:#e6e8ec;--mut:#98a0ab;--acc:#6b9bff;--bd:#2f343c;--ok:#3ccf88;--bad:#ff6b5a}}
*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--fg);font:15px/1.45 system-ui,sans-serif}
header{padding:14px 16px;display:flex;align-items:center;gap:10px;flex-wrap:wrap}header h1{font-size:18px;margin:0;flex:1}
nav{display:flex;gap:4px;padding:0 12px;overflow-x:auto}nav button{border:0;background:none;color:var(--mut);padding:10px 12px;font:inherit;border-bottom:2px solid transparent;cursor:pointer}
nav button.on{color:var(--fg);border-color:var(--acc)}
main{max-width:720px;margin:0 auto;padding:12px 16px 40px}section{display:none}section.on{display:block}
.card{background:var(--card);border:1px solid var(--bd);border-radius:10px;padding:14px 16px;margin:12px 0}
.card h2{font-size:14px;margin:0 0 10px;color:var(--mut);text-transform:uppercase;letter-spacing:.05em}
.row{display:flex;align-items:center;gap:10px;margin:8px 0;flex-wrap:wrap}.row>label{flex:0 0 150px;color:var(--mut)}
.row input[type=text],.row input[type=password],.row input[type=number],.row select{flex:1;min-width:120px;padding:7px 9px;border:1px solid var(--bd);border-radius:6px;background:var(--bg);color:var(--fg);font:inherit}
.row input[type=range]{flex:1;min-width:120px}.row output{min-width:40px;text-align:right;color:var(--mut)}
button.b{background:var(--acc);color:#fff;border:0;border-radius:6px;padding:8px 14px;font:inherit;cursor:pointer}button.b.alt{background:none;color:var(--acc);border:1px solid var(--acc)}button.b.bad{background:var(--bad)}
.k{display:flex;justify-content:space-between;padding:4px 0;border-bottom:1px solid var(--bd)}.k:last-child{border:0}.k span:first-child{color:var(--mut)}.k span:last-child{text-align:right;word-break:break-all}
.dot{display:inline-block;width:9px;height:9px;border-radius:50%;background:var(--mut);margin-right:6px}.dot.ok{background:var(--ok)}
canvas{width:100%;height:34px;border-radius:6px;background:#000;display:block}
.net{display:flex;justify-content:space-between;padding:9px 4px;border-bottom:1px solid var(--bd);cursor:pointer}.net:hover{background:var(--bg)}
.msg{margin:8px 0;color:var(--mut)}.msg.err{color:var(--bad)}.msg.ok{color:var(--ok)}small{color:var(--mut)}
</style></head><body>
<header><h1 id="title">Music Visualizer</h1><span id="conn"><span class="dot" id="dot"></span><span id="connText">…</span></span></header>
<nav id="nav"><button data-t="status" class="on">Status</button><button data-t="strip">Strip &amp; colors</button><button data-t="wifi">Wi-Fi</button><button data-t="system">System</button></nav>
<main>
<section id="status" class="on">
 <div class="card"><h2>Strip</h2><canvas id="prev" width="600" height="34"></canvas></div>
 <div class="card"><h2>Music server</h2><div id="link"></div></div>
 <div class="card"><h2>Device</h2><div id="dev"></div></div>
</section>
<section id="strip">
 <div class="card"><h2>Strip</h2>
  <div class="row"><label for="ledCount">LEDs</label><input id="ledCount" type="number" min="1" max="1000"></div>
  <div class="row"><label></label><small id="amps"></small></div>
  <div class="row"><label for="ledPin">Data pin (GPIO)</label><input id="ledPin" type="number" min="0" max="39"></div>
  <div class="row"><label for="colorOrder">Colour order</label><select id="colorOrder"><option>GRB</option><option>RGB</option><option>RBG</option><option>GBR</option><option>BRG</option><option>BGR</option></select></div>
  <div class="row"><label></label><button class="b alt" id="tr">Test: red</button><button class="b alt" id="tg">green</button><button class="b alt" id="tb">blue</button></div>
  <div class="row"><label for="reverse">Reverse direction</label><input id="reverse" type="checkbox"></div>
  <div class="row"><label for="brightness">Brightness</label><input id="brightness" type="range" min="1" max="255"><output></output></div>
 </div>
 <div class="card"><h2>Picture</h2>
  <div class="row"><label for="mode">Effect</label><select id="mode"><option value="spectrum">Spectrum bars</option><option value="vu">Level meter (VU)</option><option value="pulse">Pulse</option><option value="disco">Disco (colours along the strip)</option></select></div>
  <div class="row"><label for="palette">Colours</label><select id="palette"><option value="rainbow">Rainbow</option><option value="fire">Fire</option><option value="ocean">Ocean</option><option value="forest">Forest</option><option value="vu">Green to red</option><option value="single">One colour</option></select></div>
  <div class="row"><label for="hue">Hue (one colour)</label><input id="hue" type="range" min="0" max="359"><output></output></div>
  <div class="row"><label for="gain">Sensitivity</label><input id="gain" type="range" min="10" max="400"><output></output></div>
  <div class="row"><label for="smoothing">Smoothing</label><input id="smoothing" type="range" min="0" max="100"><output></output></div>
  <div class="row"><label for="peakFlash">Flash on beats</label><input id="peakFlash" type="checkbox"></div>
  <div class="row"><label for="mirror">Bass in the middle</label><input id="mirror" type="checkbox"></div>
  <div class="row"><label for="idle">Without music</label><select id="idle"><option value="dim">Dim glow</option><option value="rainbow">Slow rainbow</option><option value="off">Off</option></select></div>
 </div>
 <div class="card"><h2>Data from the server</h2>
  <div class="row"><label for="rateMax">Updates per second</label><input id="rateMax" type="range" min="10" max="50"><output></output></div>
  <div class="row"><label for="bins">Spectrum bands</label><input id="bins" type="range" min="8" max="64"><output></output></div>
  <small>A change applies the next time a server connects.</small>
 </div>
 <div class="msg" id="smsg"></div>
</section>
<section id="wifi">
 <div class="card"><h2>Network</h2><div id="wnow" class="msg"></div>
  <div class="row"><button class="b alt" id="scan">Scan for networks</button></div><div id="nets"></div>
  <div class="row"><label for="ssid">Network name</label><input id="ssid" type="text" maxlength="32" autocapitalize="off" autocomplete="off"></div>
  <div class="row"><label for="pass">Password</label><input id="pass" type="password" maxlength="63" autocomplete="off"></div>
  <div class="row"><label></label><button class="b" id="wsave">Save and restart</button></div>
  <div class="msg" id="wmsg"></div>
  <small>After the restart the device joins this network; find it at its address or at <b id="hostline"></b>. If it cannot join, it opens its own network again.</small></div>
</section>
<section id="system">
 <div class="card"><h2>Device</h2>
  <div class="row"><label for="deviceName">Name</label><input id="deviceName" type="text" maxlength="32"></div>
  <div class="row"><label for="allowUnpaired">Allow any server</label><input id="allowUnpaired" type="checkbox"></div>
  <div class="row"><label for="webPassword">Web password</label><input id="webPassword" type="password" maxlength="64" placeholder="unchanged" autocomplete="new-password"></div>
  <small>The user name is <b>admin</b>. Leave the field empty to keep the password; type a new one and save to change it; to remove it, save a space-free empty value with the button below.</small>
  <div class="row"><label></label><button class="b" id="dsave">Save</button><button class="b alt" id="dclear">Remove password</button></div>
  <div class="msg" id="dmsg"></div>
  <small>A new name applies after a restart.</small></div>
 <div class="card" id="pairCard"><h2>Pairing</h2>
  <div class="row"><label for="ptoken">Token</label><input id="ptoken" type="text" readonly></div>
  <div class="row"><label></label><button class="b alt" id="pcopy">Copy</button><button class="b alt" id="pnew">New token</button></div>
  <div id="precs"></div>
  <div class="row"><label for="pcodev">Pairing code</label><input id="pcodev" type="text" readonly><button class="b alt" id="pcnew">New code</button></div>
  <div class="row"><label>Pairing window</label><span id="pwin"></span></div>
  <div class="msg" id="pmsg"></div>
  <small>A server that pairs with this device proves who it is, and nobody else can use it (switch off <b>Allow any server</b> to require this). Enter the token at the server to pair.
  The token is a secret: whoever has it can pair a server with this device. A new token does not unpair the servers that are paired.<br>
  To pair with the code instead, hold the BOOT button for two seconds (the window is open for five minutes; hold again to close it), choose the static pairing code at the server and type the code above.
  Anyone who sees the code can pair while the window is open: keep it to yourself, and do not open the window when you do not pair.</small></div>
 <div class="card"><h2>Maintenance</h2>
  <div class="row"><button class="b alt" id="reboot">Restart</button><button class="b bad" id="reset">Factory reset</button></div>
  <div class="row"><label for="fw">Firmware</label><input id="fw" type="file" accept=".bin"><button class="b alt" id="upd">Update</button></div>
  <div class="msg" id="mmsg"></div>
  <small>A factory reset erases the settings and the Wi-Fi network. Holding the BOOT button for 10 seconds does the same.</small></div>
</section>
</main>
<script>
const $=id=>document.getElementById(id);let S={},timer=null,pend={};
async function api(path,opt){const r=await fetch(path,opt);if(r.status===401){location.reload();throw new Error('auth')}return r}
async function jget(p){return (await api(p)).json()}
async function jpost(p,b){const r=await api(p,{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(b||{})});return {ok:r.ok,data:await r.json().catch(()=>({}))}}
function show(t){document.querySelectorAll('nav button').forEach(b=>b.classList.toggle('on',b.dataset.t===t));document.querySelectorAll('section').forEach(s=>s.classList.toggle('on',s.id===t));if(t==='wifi')scan()}
$('nav').onclick=e=>{if(e.target.dataset.t)show(e.target.dataset.t)};
const F=['ledCount','ledPin','colorOrder','brightness','mode','palette','hue','gain','smoothing','peakFlash','mirror','reverse','idle','rateMax','bins','deviceName','allowUnpaired'];
function fill(s){S=s;F.forEach(k=>{const e=$(k);if(!e||document.activeElement===e)return;if(e.type==='checkbox')e.checked=!!s[k];else e.value=s[k];const o=e.nextElementSibling;if(o&&o.tagName==='OUTPUT')o.textContent=s[k]});$('title').textContent=s.deviceName;amps()}
function amps(){const n=+$('ledCount').value||0;$('amps').textContent=n?'Full white would draw about '+(n*0.06).toFixed(1)+' A at 5 V (up to 60 mA per LED).'+(n>500?' Above about 500 LEDs the strip refreshes fewer than 60 times a second.':''):''}
$('ledCount').addEventListener('input',amps)
function msg(id,t,c){const e=$(id);e.textContent=t;e.className='msg '+(c||'')}
F.forEach(k=>{const e=$(k);if(!e||k==='deviceName'||k==='allowUnpaired')return;e.oninput=e.onchange=()=>{const v=e.type==='checkbox'?e.checked:(e.type==='range'||e.type==='number')?+e.value:e.value;const o=e.nextElementSibling;if(o&&o.tagName==='OUTPUT')o.textContent=v;pend[k]=v;clearTimeout(timer);timer=setTimeout(saveStrip,300)}});
async function saveStrip(){const p=pend;pend={};const r=await jpost('/api/settings',p);if(r.ok){msg('smsg','Saved','ok');fill(r.data.settings)}else msg('smsg',r.data.error||'Not saved','err')}
$('dsave').onclick=async()=>{const p={deviceName:$('deviceName').value,allowUnpaired:$('allowUnpaired').checked};if($('webPassword').value)p.webPassword=$('webPassword').value;const r=await jpost('/api/settings',p);if(r.ok){msg('dmsg',r.data.needsRestart?'Saved. Restart for the new name.':'Saved','ok');$('webPassword').value='';fill(r.data.settings);if(p.webPassword)setTimeout(()=>location.reload(),600)}else msg('dmsg',r.data.error||'Not saved','err')};
$('dclear').onclick=async()=>{const r=await jpost('/api/settings',{webPassword:''});msg('dmsg',r.ok?'The web UI is open now':(r.data.error||'Not saved'),r.ok?'ok':'err');if(r.ok)fill(r.data.settings)};
[['tr',255,0,0],['tg',0,255,0],['tb',0,0,255]].forEach(([id,r,g,b])=>$(id).onclick=()=>jpost('/api/test',{r,g,b}));
async function loadPairing(){const r=await jget('/api/pairing');$('ptoken').value=r.token||'';const box=$('precs');box.innerHTML='';(r.records||[]).forEach(x=>{const d=document.createElement('div');d.className='k';d.innerHTML='<span></span><button class="b alt"></button>';d.children[0].textContent=(x.name||'Server')+' ('+x.id.slice(0,8)+')';d.children[1].textContent='Unpair';d.children[1].onclick=async()=>{if(confirm('Remove this pairing?')){await jpost('/api/pairing/remove',{id:x.id});loadPairing()}};box.appendChild(d)});if(!(r.records||[]).length)box.innerHTML='<div class="msg">Not paired with any server.</div>';$('pcodev').value=r.code||'';$('pwin').textContent=r.window==='open'?'open, '+Math.ceil(r.windowLeft/60)+' min left':r.window==='exhausted'?'open, but used up (five wrong codes): hold BOOT for 2 s to start a new one':'closed (hold the BOOT button for 2 s to open it)'}
$('pcopy').onclick=async()=>{try{await navigator.clipboard.writeText($('ptoken').value);msg('pmsg','Copied','ok')}catch(e){$('ptoken').select();msg('pmsg','Select the text and copy it','')}};
$('pnew').onclick=async()=>{if(confirm('Make a new token? The old one stops working.')){await jpost('/api/pairing/regenerate');loadPairing()}};
$('pcnew').onclick=async()=>{if(confirm('Make a new pairing code? The old one stops working.')){await jpost('/api/pairing/newcode');loadPairing()}};
loadPairing();setInterval(()=>{if(document.getElementById('system').classList.contains('on'))loadPairing()},3000);
$('reboot').onclick=async()=>{if(confirm('Restart the device?')){await jpost('/api/reboot');msg('mmsg','Restarting…','ok');setTimeout(()=>location.reload(),6000)}};
$('reset').onclick=async()=>{if(confirm('Erase all settings and the Wi-Fi network?')){await jpost('/api/reset');msg('mmsg','Erased. The device restarts and opens its own network.','ok')}};
$('upd').onclick=async()=>{const f=$('fw').files[0];if(!f){msg('mmsg','Choose a .bin file','err');return}const fd=new FormData();fd.append('firmware',f);msg('mmsg','Uploading…');try{const r=await api('/api/update',{method:'POST',body:fd});msg('mmsg',r.ok?'Updated. Restarting…':'The update failed',r.ok?'ok':'err');if(r.ok)setTimeout(()=>location.reload(),8000)}catch(e){msg('mmsg','The update failed','err')}};
async function scan(){$('nets').innerHTML='<div class="msg">Scanning…</div>';for(let i=0;i<12;i++){const r=await jget('/api/wifi/scan');if(!r.scanning){$('nets').innerHTML='';(r.networks||[]).sort((a,b)=>b.rssi-a.rssi).forEach(n=>{const d=document.createElement('div');d.className='net';d.innerHTML='<span></span><small></small>';d.firstChild.textContent=n.ssid||'(hidden)';d.lastChild.textContent=(n.secured?'🔒 ':'')+n.rssi+' dBm';d.onclick=()=>{$('ssid').value=n.ssid;$('pass').focus()};$('nets').appendChild(d)});if(!(r.networks||[]).length)$('nets').innerHTML='<div class="msg">No networks found.</div>';return}await new Promise(r=>setTimeout(r,1500))}$('nets').innerHTML='<div class="msg err">The scan did not finish.</div>'}
$('scan').onclick=scan;
$('wsave').onclick=async()=>{const ssid=$('ssid').value;if(!ssid){msg('wmsg','Enter the network name','err');return}const r=await jpost('/api/wifi',{ssid,password:$('pass').value});msg('wmsg',r.ok?'Saved. The device restarts and joins the network.':(r.data.error||'Not saved'),r.ok?'ok':'err')};
function kv(id,rows){$(id).innerHTML='';rows.forEach(([k,v])=>{const d=document.createElement('div');d.className='k';d.innerHTML='<span></span><span></span>';d.children[0].textContent=k;d.children[1].textContent=v;$(id).appendChild(d)})}
async function status(){try{const s=await jget('/api/status');const l=s.sendspin;
 $('dot').className='dot'+(l.playback&&l.role?' ok':'');$('connText').textContent=l.playback&&l.role?'receiving music':l.connected?'connected':'waiting for a server';
 kv('link',[['State',l.phase],['Server',l.server||'–'],['Session',l.awaitingGesture?'a server wants to pair: hold the BOOT button for 2 s':l.codeAttempt?'pairing with the code…':l.paired?'paired (long-term key)':'unpaired'],['Visualizer role',l.role?'active':'no'],['Music playing',l.playback?'yes':'no'],['Clock synchronised',l.clock?'yes':'no'],['Frames received',l.frames],['Last connection ended',l.lastClose||'–'],['Device id',l.clientId]]);
 kv('dev',[['Name',s.name],['Firmware',s.fw],['Network',s.wifi.ssid?s.wifi.ssid+' ('+s.wifi.rssi+' dBm)':(s.wifi.ap?'setup network '+s.wifi.ap:'–')],['Access point',s.wifi.bssid||'–'],['Address',s.wifi.ip],['Host name',s.wifi.host+'.local'],['Port',s.sendspin.port],['LEDs',s.leds.count+' on GPIO '+s.leds.pin],['Free memory',s.heap+' bytes'],['Uptime',Math.floor(s.uptime/60)+' min']]);
 $('wnow').textContent=s.wifi.ssid?'Connected to '+s.wifi.ssid:(s.wifi.ap?'Not connected. Setup network: '+s.wifi.ap:'Not connected');$('hostline').textContent=s.wifi.host+'.local'}catch(e){$('connText').textContent='no answer'}}
async function prev(){if(!$('status').classList.contains('on'))return;try{const p=await jget('/api/preview');const c=$('prev'),x=c.getContext('2d'),n=p.n,w=c.width/n;for(let i=0;i<n;i++){x.fillStyle='#'+p.hex.substr(i*6,6);x.fillRect(i*w,0,Math.ceil(w),c.height)}}catch(e){}}
jget('/api/settings').then(fill);status();setInterval(status,2000);setInterval(prev,250);
</script></body></html>)HTML";
