// The parts of the web page that are the visualizer's own: the tabs Status and Strip & colors, the Device card of the System tab and the script of them. The rest of the page
// (styles, header, Wi-Fi tab, Maintenance card, the common script) is in esp-device-kit (web_page.h there); the Pairing card is in esp-sendspin-device (pairing_page.h).
#pragma once
#ifdef ARDUINO
#include <Arduino.h>
#endif

#include "pairing_page.h"
#include "web_page.h"

static const char kVizNav[] PROGMEM = R"HTML(<button data-t="status" class="on">Status</button><button data-t="strip">Strip &amp; colors</button>)HTML";
static const char kVizSections[] PROGMEM = R"HTML(<section id="status" class="on">
 <div class="card"><h2>Strip</h2><canvas id="prev" width="600" height="34"></canvas></div>
 <div class="card"><h2>Music server</h2><div id="link"></div></div>
 <div class="card"><h2>Device</h2><div id="dev"></div></div>
 <div class="card"><h2>Log</h2><pre id="log" style="margin:0;white-space:pre-wrap;font-size:12px;color:var(--mut)"></pre></div>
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
)HTML";
static const char kVizDeviceCard[] PROGMEM = R"HTML(<div class="card"><h2>Device</h2>
  <div class="row"><label for="deviceName">Name</label><input id="deviceName" type="text" maxlength="32"></div>
  <div class="row"><label for="allowUnpaired">Allow any server</label><input id="allowUnpaired" type="checkbox"></div>
  <div class="row"><label for="webPassword">Web password</label><input id="webPassword" type="password" maxlength="64" placeholder="unchanged" autocomplete="new-password"></div>
  <small>The user name is <b>admin</b>. Leave the field empty to keep the password; type a new one and save to change it; to remove it, save a space-free empty value with the button below.</small>
  <div class="row"><label></label><button class="b" id="dsave">Save</button><button class="b alt" id="dclear">Remove password</button></div>
  <div class="msg" id="dmsg"></div>
  <small>A new name applies after a restart.</small></div>
 )HTML";
static const char kVizScript[] PROGMEM = R"HTML(let S={},timer=null,pend={};
const F=['ledCount','ledPin','colorOrder','brightness','mode','palette','hue','gain','smoothing','peakFlash','mirror','reverse','idle','rateMax','bins','deviceName','allowUnpaired'];
function fill(s){S=s;F.forEach(k=>{const e=$(k);if(!e||document.activeElement===e)return;if(e.type==='checkbox')e.checked=!!s[k];else e.value=s[k];const o=e.nextElementSibling;if(o&&o.tagName==='OUTPUT')o.textContent=s[k]});$('title').textContent=s.deviceName;amps()}
function amps(){const n=+$('ledCount').value||0;$('amps').textContent=n?'Full white would draw about '+(n*0.06).toFixed(1)+' A at 5 V (up to 60 mA per LED).'+(n>500?' Above about 500 LEDs the strip refreshes fewer than 60 times a second.':''):''}
$('ledCount').addEventListener('input',amps)
F.forEach(k=>{const e=$(k);if(!e||k==='deviceName'||k==='allowUnpaired')return;e.oninput=e.onchange=()=>{const v=e.type==='checkbox'?e.checked:(e.type==='range'||e.type==='number')?+e.value:e.value;const o=e.nextElementSibling;if(o&&o.tagName==='OUTPUT')o.textContent=v;pend[k]=v;clearTimeout(timer);timer=setTimeout(saveStrip,300)}});
async function saveStrip(){const p=pend;pend={};const r=await jpost('/api/settings',p);if(r.ok){msg('smsg','Saved','ok');fill(r.data.settings)}else msg('smsg',r.data.error||'Not saved','err')}
$('dsave').onclick=async()=>{const p={deviceName:$('deviceName').value,allowUnpaired:$('allowUnpaired').checked};if($('webPassword').value)p.webPassword=$('webPassword').value;const r=await jpost('/api/settings',p);if(r.ok){msg('dmsg',r.data.needsRestart?'Saved. Restart for the new name.':'Saved','ok');$('webPassword').value='';fill(r.data.settings);if(p.webPassword)setTimeout(()=>location.reload(),600)}else msg('dmsg',r.data.error||'Not saved','err')};
$('dclear').onclick=async()=>{const r=await jpost('/api/settings',{webPassword:''});msg('dmsg',r.ok?'The web UI is open now':(r.data.error||'Not saved'),r.ok?'ok':'err');if(r.ok)fill(r.data.settings)};
[['tr',255,0,0],['tg',0,255,0],['tb',0,0,255]].forEach(([id,r,g,b])=>$(id).onclick=()=>jpost('/api/test',{r,g,b}));
async function status(){try{const s=await jget('/api/status');const l=s.sendspin;
 $('dot').className='dot'+(l.playback&&l.role?' ok':'');$('connText').textContent=l.playback&&l.role?'receiving music':l.connected?'connected':'waiting for a server';
 kv('link',[['State',l.phase],['Server',l.server||'–'],['Session',l.awaitingGesture?'a server wants to pair: hold the BOOT button for 2 s':l.codeAttempt?'pairing with the code…':l.paired?'paired (long-term key)':'unpaired'],['Visualizer role',l.role?'active':'no'],['Music playing',l.playback?'yes':'no'],['Clock synchronised',l.clock?'yes':'no'],['Frames received',l.frames],['Last connection ended',l.lastClose||'–'],['Device id',l.clientId]]);
 kv('dev',[['Name',s.name],['Firmware',s.fw],['Network',s.wifi.ssid?s.wifi.ssid+' ('+s.wifi.rssi+' dBm)':(s.wifi.ap?'setup network '+s.wifi.ap:'–')],['Access point',s.wifi.bssid||'–'],['Address',s.wifi.ip],['Host name',s.wifi.host+'.local'],['Port',s.sendspin.port],['LEDs',s.leds.count+' on GPIO '+s.leds.pin],['Free memory',s.heap+' bytes'],['Uptime',Math.floor(s.uptime/60)+' min']]);
 $('log').textContent=(s.log||[]).slice().reverse().join('\n');$('wnow').textContent=s.wifi.ssid?'Connected to '+s.wifi.ssid:(s.wifi.ap?'Not connected. Setup network: '+s.wifi.ap:'Not connected');$('hostline').textContent=s.wifi.host+'.local'}catch(e){$('connText').textContent='no answer'}}
async function prev(){if(!$('status').classList.contains('on'))return;try{const p=await jget('/api/preview');const c=$('prev'),x=c.getContext('2d'),n=p.n,w=c.width/n;for(let i=0;i<n;i++){x.fillStyle='#'+p.hex.substr(i*6,6);x.fillRect(i*w,0,Math.ceil(w),c.height)}}catch(e){}}
jget('/api/settings').then(fill);status();setInterval(status,2000);setInterval(prev,250);
)HTML";

static const kit::PageParts kVizPage = {"Music Visualizer", kVizNav, kVizSections, kVizDeviceCard, kVizScript, sendspin_device::pairing_page::kCard,
                                            sendspin_device::pairing_page::kScript};
