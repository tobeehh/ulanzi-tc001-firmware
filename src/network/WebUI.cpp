#include "WebUI.h"
#include "WifiManager.h"
#include "../config/Config.h"
#include "../apps/AppManager.h"
#include "../hal/Panel.h"
#include "../hal/Sensors.h"
#include "../hal/Board.h"
#include <ESPAsyncWebServer.h>
#include <ArduinoJson.h>
#include <WiFi.h>

namespace WebUI {

static AsyncWebServer s_server(80);

// Die Seite liegt als Literal im Flash und ist UTF-8 wie die Quelldatei.
static const char PAGE[] PROGMEM = R"HTML(<!doctype html>
<meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Ulanzi TC001</title>
<style>
:root{--bg:#0c0e12;--card:#14171d;--line:#232833;--fg:#e6e9ef;--mut:#7d8697;--acc:#4c8dff;--ok:#31c48d;--warn:#f0a020;--bad:#f04b4b}
*{box-sizing:border-box}
body{margin:0;background:var(--bg);color:var(--fg);font:14px/1.45 -apple-system,BlinkMacSystemFont,"Segoe UI",system-ui,sans-serif}
.wrap{max-width:760px;margin:0 auto;padding:20px 16px 60px}
header{display:flex;align-items:baseline;gap:10px;margin-bottom:18px}
h1{font-size:17px;font-weight:650;margin:0;letter-spacing:-.01em}
.sub{color:var(--mut);font-size:12px;font-variant-numeric:tabular-nums}
.pill{margin-left:auto;font-size:11px;padding:3px 9px;border-radius:99px;background:#1a2f22;color:var(--ok);border:1px solid #24503a}
.pill.off{background:#2f1a1a;color:var(--bad);border-color:#502424}
.card{background:var(--card);border:1px solid var(--line);border-radius:12px;padding:16px;margin-bottom:14px}
.card h2{font-size:12px;font-weight:600;text-transform:uppercase;letter-spacing:.07em;color:var(--mut);margin:0 0 12px}
#panel{display:block;width:100%;max-width:640px;margin:0 auto;image-rendering:pixelated;border-radius:8px;background:#000}
.keys{display:grid;grid-template-columns:repeat(32,1fr);max-width:640px;margin:10px auto 0}
.keys button{grid-row:1;height:30px;border:1px solid var(--line);background:#1b1f27;color:var(--fg);
  font-size:12px;cursor:pointer;border-radius:6px;padding:0;transition:background .12s,transform .06s}
.keys button:hover{background:#252b36}.keys button:active{transform:translateY(1px);background:var(--acc)}
.keys .k0{grid-column:10/15}.keys .k1{grid-column:16/19}.keys .k2{grid-column:19/24}
.keys button.hold{border-color:var(--warn);color:var(--warn)}
.hint{text-align:center;color:var(--mut);font-size:11px;margin-top:7px}
.chips{display:flex;gap:6px;justify-content:center;margin:0 0 12px;flex-wrap:wrap}
.chips button{padding:4px 12px;border-radius:99px;border:1px solid var(--line);background:#10131a;
  color:var(--mut);font:inherit;font-size:12px;cursor:pointer}
.chips button:hover{color:var(--fg)}
.chips button.on{background:#16263f;border-color:var(--acc);color:#cfe0ff}
.chips button.off{opacity:.4;text-decoration:line-through}
.applist{display:flex;flex-direction:column;gap:2px}
.applist .r{display:flex;align-items:center;gap:10px;padding:7px 2px;border-bottom:1px solid #1b1f27}
.applist .r:last-child{border-bottom:0}
.applist .n{flex:1;font-size:13px}
.applist .st{font-size:11px;color:var(--mut);text-align:right;max-width:58%}
.stations{display:flex;flex-direction:column;gap:8px}
.stations .r{display:grid;grid-template-columns:1fr 1fr auto;gap:8px;align-items:end}
.stations .x{padding:8px 11px;border:1px solid var(--line);background:#1b1f27;color:var(--bad);
  border-radius:7px;cursor:pointer;font:inherit;line-height:1}
.tiles{display:grid;grid-template-columns:repeat(auto-fit,minmax(112px,1fr));gap:10px}
.tile{background:#10131a;border:1px solid var(--line);border-radius:9px;padding:10px 11px}
.tile .l{color:var(--mut);font-size:10px;text-transform:uppercase;letter-spacing:.06em}
.tile .v{font-size:19px;font-weight:600;font-variant-numeric:tabular-nums;margin-top:3px}
.tile .v small{font-size:11px;font-weight:400;color:var(--mut);margin-left:2px}
.bar{height:4px;border-radius:2px;background:#232833;margin-top:7px;overflow:hidden}
.bar i{display:block;height:100%;background:var(--ok);transition:width .4s}
.grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(190px,1fr));gap:12px}
label{display:block;font-size:11px;color:var(--mut);margin:0 0 4px}
input,select{width:100%;padding:8px 9px;background:#0e1116;color:var(--fg);border:1px solid var(--line);
  border-radius:7px;font:inherit;font-size:13px}
input:focus,select:focus{outline:none;border-color:var(--acc)}
code{font-size:11px;background:#0e1116;padding:1px 4px;border-radius:3px}
input[type=range]{padding:0;height:24px;background:none;border:0}
.row{display:flex;align-items:center;gap:9px}
.row .val{min-width:46px;text-align:right;font-variant-numeric:tabular-nums;color:var(--mut);font-size:12px}
.sw{display:flex;align-items:center;gap:8px;margin:2px 0 10px}
.sw input{width:36px;height:20px;appearance:none;background:#232833;border-radius:99px;position:relative;cursor:pointer;border:0;flex:none}
.sw input:checked{background:var(--acc)}
.sw input::after{content:"";position:absolute;top:2px;left:2px;width:16px;height:16px;border-radius:50%;background:#fff;transition:left .15s}
.sw input:checked::after{left:18px}
.sw span{font-size:13px;color:var(--fg)}
.acts{display:flex;gap:9px;flex-wrap:wrap;margin-top:6px}
button.b{padding:9px 15px;border:1px solid var(--line);background:#1b1f27;color:var(--fg);border-radius:8px;cursor:pointer;font:inherit;font-size:13px}
button.b:hover{background:#252b36}
button.b.pri{background:var(--acc);border-color:var(--acc);color:#fff}
button.b.dan{color:var(--bad)}
.note{color:var(--mut);font-size:11px;margin-top:9px;line-height:1.5}
#toast{position:fixed;left:50%;bottom:22px;transform:translate(-50%,60px);background:#1b1f27;border:1px solid var(--line);
  padding:9px 16px;border-radius:9px;font-size:13px;transition:transform .25s;pointer-events:none}
#toast.on{transform:translate(-50%,0)}
</style>
<div class=wrap>
<header><h1>Ulanzi TC001</h1><span class=sub id=hdr>&ndash;</span><span class=pill id=pill>verbinde&hellip;</span></header>

<div class=card>
  <h2>Panel</h2>
  <div class=chips id=chips></div>
  <canvas id=panel width=320 height=80></canvas>
  <div class=keys>
    <button class=k0 data-k=left>&#9664;</button>
    <button class=k1 data-k=mid>&#9679;</button>
    <button class=k2 data-k=right>&#9654;</button>
  </div>
  <div class=hint>Tasten sitzen auf Spalte 11 / 16 / 20 &ndash; wie am Ger&auml;t. Lange dr&uuml;cken: Mitte h&auml;lt die Rotation an.</div>
</div>

<div class=card>
  <h2>Zustand</h2>
  <div class=tiles>
    <div class=tile><div class=l>Akku</div><div class=v id=bat>&ndash;</div><div class=bar><i id=batb style=width:0></i></div></div>
    <div class=tile><div class=l>Helligkeit</div><div class=v id=bri>&ndash;</div><div class=bar><i id=brib style="width:0;background:var(--warn)"></i></div></div>
    <div class=tile><div class=l>Lichtsensor</div><div class=v id=ldr>&ndash;</div><div class=bar><i id=ldrb style="width:0;background:var(--acc)"></i></div></div>
    <div class=tile><div class=l>Temperatur</div><div class=v id=tmp>&ndash;</div></div>
    <div class=tile><div class=l>Feuchte</div><div class=v id=hum>&ndash;</div></div>
    <div class=tile><div class=l>WLAN</div><div class=v id=rssi>&ndash;</div></div>
    <div class=tile><div class=l>Speicher</div><div class=v id=heap>&ndash;</div></div>
    <div class=tile><div class=l>Laufzeit</div><div class=v id=up>&ndash;</div></div>
  </div>
</div>

<form id=f>
<div class=card>
  <h2>Helligkeit</h2>
  <div class=sw><input type=checkbox id=auto_brightness><span>Automatisch nach Umgebungslicht</span></div>
  <div class=grid>
    <div><label>Maximum</label><div class=row><input type=range id=brightness min=1 max=255><span class=val id=brightness_v></span></div></div>
    <div><label>Minimum im Dunkeln</label><div class=row><input type=range id=min_brightness min=1 max=120><span class=val id=min_brightness_v></span></div></div>
    <div><label>Kennlinie (Gamma)</label><div class=row><input type=range id=ldr_gamma min=20 max=250><span class=val id=ldr_gamma_v></span></div></div>
    <div><label>Sensorwert f&uuml;r &bdquo;voll hell&ldquo;</label><input type=number id=ldr_scale min=200 max=4095></div>
  </div>
  <div class=note>Gamma unter 1 hellt schon bei wenig Licht auf, &uuml;ber 1 h&auml;lt l&auml;nger dunkel.
  Der Sensorwert oben in der Kachel zeigt, was gerade ankommt &ndash; danach die Skala setzen.</div>
</div>

<div class=card>
  <h2>Apps</h2>
  <div id=applist class=applist></div>
  <div class=note>Abgeschaltete Apps werden &uuml;bersprungen und fragen auch keine
  Daten mehr ab.</div>
</div>

<div class=card>
  <h2>Rotation</h2>
  <div class=sw><input type=checkbox id=auto_rotate><span>Apps automatisch weiterschalten</span></div>
  <div class=grid><div><label>Sekunden je App</label><input type=number id=app_seconds min=2 max=120></div></div>
</div>

<div class=card>
  <h2>Messf&uuml;hler abgleichen</h2>
  <div class=grid>
    <div><label>Temperaturversatz (K)</label><input type=number id=temp_offset step=0.5></div>
    <div><label>Feuchteversatz (%)</label><input type=number id=hum_offset step=1></div>
    <div><label>Spannungsteiler Akku</label><input type=number id=battery_ratio step=0.01></div>
  </div>
  <div class=note>Der SHT3x sitzt neben den LEDs und misst zu warm; AWTRIX fuhr hier &minus;12&nbsp;K.</div>
</div>

<div class=card>
  <h2>Datenquellen</h2>
  <div class=grid>
    <div><label>Cowboy E-Mail</label><input id=cowboy_email autocomplete=off></div>
    <div><label>Cowboy Passwort</label><input id=cowboy_password type=password autocomplete=off></div>
    <div><label>Reichweite bei 100&nbsp;% (km)</label><input type=number id=cowboy_range></div>
    <div><label>Wetter Breite</label><input id=w_lat></div>
    <div><label>Wetter L&auml;nge</label><input id=w_lon></div>
    <div><label>HVV GTI-Benutzer</label><input id=hvv_user autocomplete=off></div>
    <div><label>HVV GTI-Passwort</label><input id=hvv_pass type=password autocomplete=off></div>
  </div>
  <label style="margin-top:14px">HVV-Haltestellen</label>
  <div class=stations id=stations></div>
  <div class=acts><button class=b type=button id=addst>Haltestelle hinzuf&uuml;gen</button></div>
  <div class=note>Die erste Haltestelle wird zuerst gezeigt; mit einem langen Druck auf
  die Mitteltaste schaltet das Ger&auml;t zur n&auml;chsten weiter.</div>
</div>

<div class=card>
  <h2>Hamburg</h2>
  <div class=grid>
    <div><label>M&uuml;ll: Hausnummern-ID</label><input id=waste_id placeholder="z. B. 12345"></div>
    <div><label>M&uuml;ll: Adresse (nur Beschriftung)</label><input id=waste_addr></div>
    <div><label>Tankerk&ouml;nig-Schl&uuml;ssel</label><input id=fuel_key type=password autocomplete=off></div>
    <div><label>Kraftstoff</label><select id=fuel_type>
      <option value=e5>Super E5</option><option value=e10>Super E10</option>
      <option value=diesel>Diesel</option></select></div>
    <div><label>Umkreis (km)</label><input type=number id=fuel_radius step=0.5 min=1 max=25></div>
    <div><label>DWD-Teilregion</label><input type=number id=pollen_region></div>
    <div><label>Pegel-Station (UUID)</label><input id=pegel_uuid></div>
    <div><label>Pegel-Name</label><input id=pegel_name></div>
  </div>
  <div class=note>Die Hausnummern-ID steht im Abfuhrkalender der Stadtreinigung in der
  Adresszeile (<code>tx_srh_pickups[housenumber]</code>). Teilregion 12 ist Geest,
  Schleswig-Holstein und Hamburg.</div>
</div>

<div class=card>
  <h2>WLAN</h2>
  <div class=grid>
    <div><label>SSID</label><input id=wifi_ssid autocomplete=off></div>
    <div><label>Passwort</label><input id=wifi_password type=password autocomplete=off></div>
  </div>
</div>

<div class=acts>
  <button class="b pri" type=submit>Speichern</button>
  <button class=b type=button id=refresh>Daten neu holen</button>
  <button class="b dan" type=button id=reboot>Neustart</button>
</div>
</form>
</div>
<div id=toast></div>
<script>
const $=i=>document.getElementById(i);
const toast=m=>{const t=$('toast');t.textContent=m;t.classList.add('on');
  clearTimeout(t._h);t._h=setTimeout(()=>t.classList.remove('on'),1900)};
const post=(u,b)=>fetch(u,{method:'POST',headers:{'Content-Type':'application/json'},
  body:JSON.stringify(b||{})});

/* --- Live-Panel ------------------------------------------------------- */
const cv=$('panel'),cx=cv.getContext('2d'),S=10;
function paint(px){
  cx.fillStyle='#000';cx.fillRect(0,0,320,80);
  for(let y=0;y<8;y++)for(let x=0;x<32;x++){
    const v=px[y*32+x];
    const c='#'+v.toString(16).padStart(6,'0');
    cx.beginPath();cx.arc(x*S+S/2,y*S+S/2,v?S*0.42:S*0.2,0,6.284);
    cx.fillStyle=v?c:'#12151b';cx.fill();
    if(v){cx.globalAlpha=.28;cx.beginPath();cx.arc(x*S+S/2,y*S+S/2,S*0.62,0,6.284);cx.fill();cx.globalAlpha=1;}
  }
}
let appsOff=[],applistDirty=false,stations=[];
const saveApps=()=>{post('/api/config',{apps_off:appsOff}).then(()=>toast('Apps gespeichert'))};
let busy=false;
async function tickPanel(){
  if(busy||document.hidden)return;busy=true;
  try{paint((await(await fetch('/api/screen')).json()).pixels);}catch(e){}
  busy=false;
}
setInterval(tickPanel,180);

/* --- Zustand ---------------------------------------------------------- */
const fmtUp=s=>{const d=s/86400|0,h=s/3600%24|0,m=s/60%60|0;
  return d?`${d}d ${h}h`:h?`${h}h ${m}m`:`${m}m ${s%60|0}s`};
async function tickState(){
  if(document.hidden)return;
  let s;try{s=await(await fetch('/api/state')).json()}catch(e){$('pill').className='pill off';
    $('pill').textContent='offline';return}
  $('pill').className='pill';$('pill').textContent=s.rotating?'Rotation läuft':'angehalten';
  if(!s.rotating)$('pill').classList.add('off');
  $('hdr').textContent=s.ip;
  $('chips').replaceChildren(...s.apps.map((a,i)=>{const b=document.createElement('button');
    b.textContent=a.name;
    if(a.name===s.app)b.classList.add('on');
    if(!a.on)b.classList.add('off');
    b.onclick=()=>{post('/api/app',{index:i});setTimeout(()=>{tickState();tickPanel()},80)};return b}));
  if($('applist').childElementCount!==s.apps.length||applistDirty){applistDirty=false;
    $('applist').replaceChildren(...s.apps.map(a=>{
      const r=document.createElement('div');r.className='r';
      const sw=document.createElement('label');sw.className='sw';sw.style.margin='0';
      const cb=document.createElement('input');cb.type='checkbox';cb.checked=a.on;
      cb.onchange=()=>{appsOff=appsOff.filter(n=>n!==a.name);
        if(!cb.checked)appsOff.push(a.name);applistDirty=true;saveApps()};
      sw.append(cb);
      const n=document.createElement('div');n.className='n';n.textContent=a.name;
      const st=document.createElement('div');st.className='st';
      st.textContent=!a.on?'aus':a.status||(a.ready?'bereit':'keine Daten');
      r.append(sw,n,st);return r}));}
  else s.apps.forEach((a,i)=>{const r=$('applist').children[i];
    r.querySelector('input').checked=a.on;
    r.querySelector('.st').textContent=!a.on?'aus':a.status||(a.ready?'bereit':'keine Daten');});
  document.querySelector('.k1').classList.toggle('hold',!s.rotating);
  $('bat').innerHTML=s.bat_pct+'<small>% · '+s.bat_v.toFixed(2)+'V</small>';
  $('batb').style.width=s.bat_pct+'%';
  $('batb').style.background=s.bat_pct>40?'var(--ok)':s.bat_pct>15?'var(--warn)':'var(--bad)';
  $('bri').innerHTML=s.brightness+'<small>/255</small>';
  $('brib').style.width=(s.brightness/255*100)+'%';
  $('ldr').textContent=s.ldr;
  $('ldrb').style.width=Math.min(100,s.ldr/4095*100)+'%';
  $('tmp').innerHTML=s.temp==null?'&ndash;':s.temp.toFixed(1)+'<small>°C</small>';
  $('hum').innerHTML=s.hum==null?'&ndash;':Math.round(s.hum)+'<small>%</small>';
  $('rssi').innerHTML=s.rssi+'<small>dBm</small>';
  $('heap').innerHTML=(s.heap/1024|0)+'<small>kB</small>';
  $('up').textContent=fmtUp(s.uptime_s);
}
setInterval(tickState,1500);tickState();tickPanel();

/* --- Tasten ----------------------------------------------------------- */
document.querySelectorAll('.keys button').forEach(b=>{
  let t=null,long=false;
  const down=()=>{long=false;t=setTimeout(()=>{long=true;
    post('/api/button',{id:b.dataset.k,long:true});setTimeout(tickPanel,60)},650)};
  const up=e=>{e.preventDefault();clearTimeout(t);
    if(!long){post('/api/button',{id:b.dataset.k,long:false});setTimeout(tickPanel,60)}};
  b.addEventListener('pointerdown',down);b.addEventListener('pointerup',up);
  b.addEventListener('pointerleave',()=>clearTimeout(t));
});

/* --- Konfiguration ---------------------------------------------------- */
const RANGE={brightness:1,min_brightness:1,ldr_gamma:100};
function syncRange(id){const e=$(id);if(!e)return;
  const d=RANGE[id];$(id+'_v').textContent=d==100?(e.value/100).toFixed(2):e.value}
['brightness','min_brightness','ldr_gamma'].forEach(id=>{
  $(id).addEventListener('input',()=>syncRange(id))});
function renderStations(){
  $('stations').replaceChildren(...stations.map((st,i)=>{
    const r=document.createElement('div');r.className='r';
    const a=document.createElement('div');
    a.innerHTML='<label>Station-ID</label>';
    const ai=document.createElement('input');ai.value=st.station_id||'';
    ai.placeholder='Master:9910910';ai.oninput=()=>st.station_id=ai.value;a.append(ai);
    const b=document.createElement('div');
    b.innerHTML='<label>Anzeigename</label>';
    const bi=document.createElement('input');bi.value=st.display_name||'';
    bi.oninput=()=>st.display_name=bi.value;b.append(bi);
    const x=document.createElement('button');x.type='button';x.className='x';x.textContent='\u00d7';
    x.onclick=()=>{stations.splice(i,1);renderStations()};
    r.append(a,b,x);return r}));
}
$('addst').onclick=()=>{stations.push({station_id:'',display_name:'',max_departures:5});
  renderStations()};
let cfg={};
fetch('/api/config').then(r=>r.json()).then(c=>{cfg=c;
  const p=c.panel,sn=c.sensors;
  $('auto_brightness').checked=p.auto_brightness;$('auto_rotate').checked=p.auto_rotate;
  $('brightness').value=p.brightness;$('min_brightness').value=p.min_brightness;
  $('ldr_gamma').value=Math.round(p.ldr_gamma*100);$('ldr_scale').value=p.ldr_scale;
  $('app_seconds').value=p.app_seconds;
  $('temp_offset').value=sn.temp_offset;$('hum_offset').value=sn.hum_offset;
  $('battery_ratio').value=sn.battery_ratio;
  $('cowboy_email').value=c.cowboy.email;$('cowboy_password').value=c.cowboy.password;
  $('cowboy_range').value=c.cowboy.range_at_100_km;
  $('w_lat').value=c.weather.lat;$('w_lon').value=c.weather.lon;
  $('hvv_user').value=c.hvv.gti_user;$('hvv_pass').value=c.hvv.gti_password;
  stations=c.hvv.stations.map(s=>({...s}));renderStations();
  appsOff=c.apps_off||[];applistDirty=true;
  $('wifi_ssid').value=c.wifi_ssid;$('wifi_password').value=c.wifi_password;
  $('waste_id').value=c.waste.hn_id;$('waste_addr').value=c.waste.address_hint;
  $('fuel_key').value=c.fuel.api_key;$('fuel_type').value=c.fuel.fuel_type;
  $('fuel_radius').value=c.fuel.radius_km;
  $('pollen_region').value=c.pollen.partregion_id;
  $('pegel_uuid').value=(c.pegel.station_uuids||[])[0]||'';
  $('pegel_name').value=(c.pegel.station_names||[])[0]||'';
  ['brightness','min_brightness','ldr_gamma'].forEach(syncRange);
});
$('f').onsubmit=async e=>{e.preventDefault();
  const b={wifi_ssid:$('wifi_ssid').value,wifi_password:$('wifi_password').value,
    cowboy:{email:$('cowboy_email').value,password:$('cowboy_password').value,
      range_at_100_km:+$('cowboy_range').value},
    weather:{lat:+$('w_lat').value,lon:+$('w_lon').value},
    hvv:{gti_user:$('hvv_user').value,gti_password:$('hvv_pass').value,
      stations:stations.filter(s=>s.station_id).map(s=>({station_id:s.station_id,
        display_name:s.display_name,max_departures:s.max_departures||5}))},
    apps_off:appsOff,
    waste:{hn_id:$('waste_id').value,address_hint:$('waste_addr').value},
    fuel:{api_key:$('fuel_key').value,fuel_type:$('fuel_type').value,
      radius_km:+$('fuel_radius').value},
    pollen:{partregion_id:+$('pollen_region').value},
    pegel:{station_uuids:[$('pegel_uuid').value],station_names:[$('pegel_name').value]},
    panel:{brightness:+$('brightness').value,min_brightness:+$('min_brightness').value,
      auto_brightness:$('auto_brightness').checked,ldr_gamma:+$('ldr_gamma').value/100,
      ldr_scale:+$('ldr_scale').value,app_seconds:+$('app_seconds').value,
      auto_rotate:$('auto_rotate').checked},
    sensors:{temp_offset:+$('temp_offset').value,hum_offset:+$('hum_offset').value,
      battery_ratio:+$('battery_ratio').value}};
  const j=await(await post('/api/config',b)).json();
  toast(j.reboot?'Gespeichert – Gerät startet neu':'Gespeichert');
};
$('refresh').onclick=()=>{post('/api/refresh');toast('Daten werden geholt')};
$('reboot').onclick=()=>{if(confirm('Gerät neu starten?')){post('/api/reboot');toast('Neustart')}};
</script>)HTML";

static void sendJson(AsyncWebServerRequest* r, JsonDocument& d) {
    String out; serializeJson(d, out);
    r->send(200, "application/json", out);
}

void begin() {
    s_server.on("/", HTTP_GET, [](AsyncWebServerRequest* r) {
        r->send(200, "text/html; charset=utf-8", PAGE);
    });

    s_server.on("/api/state", HTTP_GET, [](AsyncWebServerRequest* r) {
        JsonDocument d;
        d["ip"]         = WifiManager::currentIp();
        d["rssi"]       = WiFi.RSSI();
        d["heap"]       = ESP.getFreeHeap();
        d["uptime_s"]   = millis() / 1000;
        d["ldr"]        = Sensors::ldrRaw();
        d["brightness"] = Panel::brightness();
        d["bat_pct"]    = Sensors::batteryPercent();
        d["bat_v"]      = Sensors::batteryVolts();
        if (Sensors::hasSht() && !isnan(Sensors::temperature())) {
            d["temp"] = Sensors::temperature();
            d["hum"]  = Sensors::humidity();
        } else { d["temp"] = nullptr; d["hum"] = nullptr; }
        d["rotating"]   = AppManager::rotating();
        App* a = AppManager::current();
        d["app"]        = a ? a->name() : "-";
        JsonArray apps = d["apps"].to<JsonArray>();
        for (uint8_t i = 0; i < AppManager::count(); i++) {
            JsonObject o = apps.add<JsonObject>();
            const char* n = AppManager::nameAt(i);
            o["name"]    = n;
            o["on"]      = g_config.appEnabled(n);
            o["ready"]   = AppManager::readyAt(i);
            o["status"]  = AppManager::statusAt(i);
        }
        sendJson(r, d);
    });

    s_server.on("/api/screen", HTTP_GET, [](AsyncWebServerRequest* r) {
        String out; out.reserve(2600);
        out = "{\"width\":32,\"height\":8,\"pixels\":[";
        for (uint8_t y = 0; y < Board::HEIGHT; y++)
            for (uint8_t x = 0; x < Board::WIDTH; x++) {
                if (x || y) out += ',';
                out += String(Panel::pixelAt(x, y));
            }
        out += "]}";
        r->send(200, "application/json", out);
    });

    // Die Web-Tasten laufen durch dieselbe Behandlung wie die echten - also
    // inklusive Ringwelle an der jeweiligen Spalte, sichtbar in der Vorschau.
    s_server.on("/api/button", HTTP_POST, [](AsyncWebServerRequest*) {}, nullptr,
        [](AsyncWebServerRequest* r, uint8_t* data, size_t len, size_t, size_t) {
            JsonDocument d;
            if (deserializeJson(d, data, len)) { r->send(400, "text/plain", "bad json"); return; }
            const char* id = d["id"] | "mid";
            const bool lng = d["long"] | false;
            Buttons::Id b = Buttons::Id::Mid;
            if (!strcmp(id, "left"))  b = Buttons::Id::Left;
            if (!strcmp(id, "right")) b = Buttons::Id::Right;
            AppManager::handleButton(b, lng);
            r->send(200, "application/json", "{\"ok\":true}");
        });

    s_server.on("/api/app", HTTP_POST, [](AsyncWebServerRequest*) {}, nullptr,
        [](AsyncWebServerRequest* r, uint8_t* data, size_t len, size_t, size_t) {
            JsonDocument d;
            if (deserializeJson(d, data, len)) { r->send(400, "text/plain", "bad json"); return; }
            AppManager::show((uint8_t)(d["index"] | 0));
            r->send(200, "application/json", "{\"ok\":true}");
        });

    s_server.on("/api/config", HTTP_GET, [](AsyncWebServerRequest* r) {
        JsonDocument d;
        JsonObject o = d.to<JsonObject>();
        g_config.toJson(o);
        sendJson(r, d);
    });

    s_server.on("/api/config", HTTP_POST, [](AsyncWebServerRequest*) {}, nullptr,
        [](AsyncWebServerRequest* r, uint8_t* data, size_t len, size_t, size_t) {
            JsonDocument d;
            if (deserializeJson(d, data, len)) { r->send(400, "text/plain", "bad json"); return; }
            JsonObject o = d.as<JsonObject>();
            const String ssid_before = g_config.wifi_ssid;
            g_config.fromJson(o);
            g_config.save();
            // Im AP-Modus ist ein neu eingetragenes WLAN der Grund, warum die
            // Seite ueberhaupt aufgerufen wurde - also gleich neu verbinden.
            const bool reconnect = WifiManager::state() == WifiManager::State::AP &&
                                   g_config.wifi_ssid.length() &&
                                   g_config.wifi_ssid != ssid_before;
            r->send(200, "application/json",
                    reconnect ? "{\"ok\":true,\"reboot\":true}" : "{\"ok\":true}");
            if (reconnect) { delay(400); ESP.restart(); }
        });

    s_server.on("/api/refresh", HTTP_POST, [](AsyncWebServerRequest* r) {
        AppManager::requestRefresh();
        r->send(200, "application/json", "{\"ok\":true}");
    });

    s_server.on("/api/reboot", HTTP_POST, [](AsyncWebServerRequest* r) {
        r->send(200, "application/json", "{\"ok\":true}");
        delay(200);
        ESP.restart();
    });

    s_server.begin();
    Serial.println(F("[Web] listening on :80"));
}

}  // namespace WebUI
