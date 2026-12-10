// FATbox – Ausbilder-Web-Oberfläche (eingebettet, kein Dateisystem-Upload nötig)
#pragma once
#include <Arduino.h>

static const char INDEX_HTML[] PROGMEM = R"html(<!DOCTYPE html>
<html lang="de"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>FATbox – Ausbilder</title>
<style>
:root{--bg:#0e0e10;--pn:#1c1c1f;--pn2:#2a2a2e;--tx:#eee;--dim:#9a9aa0;--red:#e0262b;--yel:#f5c400;--grn:#2fb344;--blu:#3a7bd5}
*{box-sizing:border-box}
body{margin:0;font:15px/1.35 system-ui,-apple-system,Segoe UI,Roboto,sans-serif;background:var(--bg);color:var(--tx)}
header{position:sticky;top:0;z-index:5;background:#a50000;padding:8px 12px;display:flex;align-items:center;gap:8px;flex-wrap:wrap}
header h1{font-size:17px;margin:0;flex:1;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.chip{display:inline-flex;align-items:center;gap:5px;padding:3px 8px;border-radius:12px;background:var(--pn2);font-size:12px;color:var(--dim);white-space:nowrap}
.chip i{width:9px;height:9px;border-radius:50%;background:#555}
.chip.r{background:var(--red);color:#fff}.chip.r i{background:#fff}
.chip.y{background:var(--yel);color:#000}.chip.y i{background:#000}
.chip.g{background:var(--grn);color:#000}.chip.g i{background:#000}
.chip.b{background:var(--blu);color:#fff}.chip.b i{background:#fff}
.lamps{display:flex;flex-wrap:wrap;gap:5px;padding:6px 10px;background:#000;position:sticky;top:42px;z-index:4}
nav{display:flex;overflow-x:auto;background:var(--pn);border-bottom:1px solid #333}
nav button{flex:1;background:none;border:0;color:var(--dim);padding:12px 10px;font-size:15px;border-bottom:3px solid transparent;cursor:pointer}
nav button.act{color:#fff;border-color:var(--red)}
main{padding:12px;max-width:960px;margin:auto}
.card{background:var(--pn);border-radius:10px;padding:10px 12px;margin-bottom:10px}
.card h3{margin:0 0 8px;font-size:15px;display:flex;gap:8px;align-items:center;flex-wrap:wrap}
.sp{flex:1}
.tag{font-size:11px;padding:2px 6px;border-radius:4px;background:var(--pn2);color:var(--dim)}
.btn{background:var(--pn2);color:var(--tx);border:1px solid #444;border-radius:8px;padding:9px 12px;font-size:14px;cursor:pointer}
.btn:active{filter:brightness(1.5)}
.btn.r{background:var(--red);border-color:var(--red);color:#fff}
.btn.y{background:var(--yel);border-color:var(--yel);color:#000}
.btn.g{background:var(--grn);border-color:var(--grn);color:#000}
.btn.sm{padding:5px 9px;font-size:13px}
.mel{display:flex;flex-wrap:wrap;gap:6px}
.mel .btn{min-width:72px;text-align:left}
.mel .btn small{display:block;color:var(--dim);font-size:11px;max-width:140px;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}
.mel .btn.r small{color:#fdd}
.row{display:flex;gap:8px;flex-wrap:wrap;align-items:center;margin:6px 0}
.grid{display:grid;grid-template-columns:repeat(auto-fill,minmax(160px,1fr));gap:8px}
.msg{border-left:4px solid var(--red);padding:6px 10px;background:var(--pn2);border-radius:6px;margin:4px 0;font-size:14px}
.msg.y{border-color:var(--yel)}
.msg .z{float:right;color:var(--dim)}
.log{font:13px ui-monospace,Consolas,monospace}
.log div{padding:3px 0;border-bottom:1px solid #26262a}
textarea{width:100%;min-height:440px;background:#000;color:#ddd;border:1px solid #444;border-radius:8px;font:12px ui-monospace,Consolas,monospace;padding:8px}
input[type=text]{background:#000;color:#eee;border:1px solid #444;border-radius:8px;padding:9px;flex:1;min-width:160px}
label{display:flex;gap:8px;align-items:center}
.hide{display:none}
.aus{opacity:.5}
.dim{color:var(--dim);font-size:13px}
.prog{height:6px;background:#333;border-radius:3px;overflow:hidden;margin-top:6px}
.prog b{display:block;height:100%;background:var(--red);width:0}
code{background:#000;padding:1px 4px;border-radius:4px}
.led{display:inline-block;width:14px;height:14px;border-radius:50%;background:#3a2a2a;border:1px solid #000;flex:none;vertical-align:middle}
.led.r{background:#ff3030;box-shadow:0 0 7px #ff3030}.led.y{background:#ffd000;box-shadow:0 0 7px #ffd000}.led.g{background:#3f3;box-shadow:0 0 7px #3f3}
.led.blink{animation:bl 1s steps(1) infinite}@keyframes bl{50%{opacity:.15}}
.led.none{visibility:hidden}
.haus{background:#a8231f;border-radius:8px;padding:10px;color:#fff}
.haus .t{font-size:13px;margin-bottom:6px;opacity:.9}
.lcdw{display:flex;gap:8px;align-items:stretch}
.lbl{font-size:10px;line-height:1.2;text-align:center;display:flex;flex-direction:column;justify-content:space-around;width:46px}
.lbl hr{width:100%;border:0;border-top:1px solid #fff;margin:0}
.lcd{flex:none!important;margin:0;background:#9ec42e;color:#14260f;font:bold 14px/1.35 ui-monospace,Menlo,Consolas,monospace;padding:6px 8px;border:5px solid #222;border-radius:4px;white-space:pre;overflow:hidden;flex:1;min-width:0}
.lcd.dunkel{background:#6e7c4e}
.fleds{display:flex;flex-wrap:wrap;gap:6px 14px;margin:10px 0 4px;font-size:13px;align-items:center}
.fleds span{display:flex;gap:5px;align-items:center}
.fbfg{display:grid;grid-template-columns:1fr 1fr;gap:8px;margin-top:8px}
.fk{display:flex;gap:8px;align-items:center;background:#c8c8c8;color:#000;border:1px solid #444;border-radius:6px;padding:10px 8px;font-size:13px;text-align:left;box-shadow:2px 3px 0 #6a1010;cursor:pointer;hyphens:manual}
.fk:active{background:#888}
.lr{display:flex;gap:8px;align-items:center;margin:4px 0;font-size:14px}
</style></head><body>
<header><h1 id="obj">FATbox</h1><span class="chip" id="clock">--:--:--</span><span class="chip" id="ver" style="font-size:11px;opacity:.7"></span><span class="chip" id="fbf"><i></i>FBF</span></header>
<div class="lamps" id="lamps"></div>
<nav>
<button data-t="live" class="act">Live</button><button data-t="melder">Melder</button><button data-t="szen">Szenarien</button><button data-t="bed">Bedienung</button><button data-t="log">Protokoll</button><button data-t="cfg">Konfig</button>
</nav>
<main>
<section id="t-live">
  <div class="card"><h3><span class="sp">FAT – Feuerwehr-Anzeigetableau</span><span class="tag" id="fatEb"></span></h3>
    <div class="haus">
      <div class="lcdw"><div class="lbl"><span>erste<br>Meldung</span><hr><span>letzte<br>Meldung</span></div><pre class="lcd" id="lcd"></pre></div>
      <div class="fleds" id="fatLeds"></div>
      <div class="row"><button class="btn" onclick="cmd({c:'summerab'})">Summer ab</button><button class="btn" onclick="cmd({c:'lampentest'})">Lampentest FAT + FBF</button></div>
    </div>
  </div>
  <div class="card"><h3><span class="sp">FBF – Feuerwehr-Bedienfeld</span><span class="tag" id="fbfSt"></span></h3>
    <div class="haus">
      <div class="lr"><i class="led" id="lBt"></i>Bedienfeld in Betrieb</div>
      <div class="lr"><i class="led" id="lKey"></i>Feuerwehrschlüssel: <b id="keyT"></b></div>
      <div class="lr"><i class="led" id="lUe"></i>Übertragungseinrichtung ausgelöst</div>
      <div class="lr"><i class="led" id="lLa"></i>Löschanlage ausgelöst</div>
      <div class="fbfg">
        <button class="fk" onclick="fbf(1)"><i class="led" id="k1"></i>Übertragungs&shy;einrichtung ab</button>
        <button class="fk" onclick="fbf(2)"><i class="led none"></i>Übertragungs&shy;einrichtung prüfen</button>
        <button class="fk" onclick="fbf(3)"><i class="led" id="k3"></i>Akustische Signale ab</button>
        <button class="fk" onclick="fbf(4)"><i class="led" id="k4"></i>Brandfall&shy;steuerungen ab</button>
        <button class="fk" onclick="fbf(5)"><i class="led" id="k5"></i>BMZ rückstellen</button>
      </div>
    </div>
    <div class="dim" style="margin-top:6px">Die Tasten hier wirken wie am FBF (Protokoll: „FBF per Web“).</div>
  </div>
  <div class="card"><h3>Brandmelderzentrale (Betreiber)</h3>
    <div class="row"><button class="btn r" onclick="cmd({c:'reset'})">An der BMZ rückstellen</button><button class="btn y" onclick="kalt()">Kaltstart</button></div>
    <div class="dim">Rückstellung durch den Betreiber an der BMZ: die rote LED „BMZ rückstellen“ am FBF leuchtet 15 min nach.</div>
  </div>
</section>

<section id="t-melder" class="hide">
  <div class="card" id="meld"></div>
  <div class="card"><label><input type="checkbox" id="bleibt" checked> Melder bleibt ausgelöst (Rauch steht noch an – nach Rückstellung erneute Auslösung)</label></div>
  <div id="grp"></div>
</section>

<section id="t-szen" class="hide"><div id="szen"></div></section>

<section id="t-bed" class="hide">
  <div class="card"><h3>FAT / Zentrale</h3>
    <div class="grid">
      <button class="btn" onclick="cmd({c:'summerab'})">Summer ab (FAT)</button>
      <button class="btn" onclick="cmd({c:'lampentest'})">Lampentest FAT + FBF</button>
      <button class="btn r" onclick="cmd({c:'reset'})">An der BMZ rückstellen</button>
      <button class="btn y" onclick="kalt()">Kaltstart</button>
    </div>
  </div>
  <div class="card"><h3>Störungen der Zentrale</h3>
    <div class="grid" id="sysq"></div>
    <div class="row"><input type="text" id="systxt" placeholder="Eigene Störungsmeldung …"><button class="btn y" onclick="sysAdd()">Auslösen</button></div>
    <div id="syslist"></div>
  </div>
  <div class="card"><h3>Ton</h3>
    <div class="row"><label><input type="checkbox" id="sst" onchange="cmd({c:'summerstumm',an:this.checked?1:0})"> FAT-Summer stumm</label>
    <label><input type="checkbox" id="hst" onchange="cmd({c:'hupenstumm',an:this.checked?1:0})"> Hupen am FBF stumm</label></div>
    <div class="row"><label><input type="checkbox" id="zl" onchange="cmd({c:'zeile',an:this.checked?1:0})"> Ausbilder-Statuszeile am FAT anzeigen (WLAN, Funk)</label></div>
    <div class="row">Lautstärke <input type="range" id="vol" min="0" max="100" step="5" onchange="cmd({c:'vol',v:this.value})" style="flex:1"> <span id="volv"></span></div>
  </div>
</section>

<section id="t-log" class="hide"><div class="card">
  <h3><span class="sp">Ereignisprotokoll (neueste oben)</span><button class="btn sm" onclick="dlLog()">Als Text herunterladen</button></h3>
  <div class="log" id="log"></div>
</div></section>

<section id="t-cfg" class="hide">
  <div class="card"><h3>Konfiguration (JSON)</h3>
    <div class="dim">Speichern setzt die Anlage zurück. WLAN-Änderungen wirken erst nach einem Neustart.</div>
    <textarea id="cfg" spellcheck="false"></textarea>
    <div class="row"><button class="btn g" onclick="cfgSave()">Speichern</button><button class="btn" onclick="cfgLoad()">Neu laden</button><button class="btn" onclick="cfgDef()">Standard wiederherstellen</button><button class="btn" onclick="neustart()">Neustart</button><span id="cfgmsg" class="dim"></span></div>
  </div>
  <div class="card dim">
    <b>Einstellungen:</b> <code>"einstellungen":{"fatText":"melder"|"gruppe","ausbilderZeile":true,"webPin":"1234","fbfSchluessel":true,"lautstaerke":60}</code> – <code>fatText</code>: 2. LCD-Zeile zeigt den Meldertext (Standard) oder den Gruppentext; <code>webPin</code>: schützt Befehle und Konfiguration.<br>
    <b>FAT-Anzeige:</b> 4 Zeilen à 20 Zeichen – Gruppentexte und Störungstexte daher möglichst ≤ 20 Zeichen.<br>
    <b>Meldergruppe:</b> <code>{"mg":5,"text":"EG Küche","typ":"RM","lk":3,"melder":4}</code> – <code>melder</code> ist eine Anzahl oder eine Liste von Texten, z.&nbsp;B. <code>["Raum 1","Flur"]</code>.<br>
    <b>Typen:</b> RM Rauchmelder, WM Wärmemelder, FM Flammenmelder, HFM Handfeuermelder, LA Löschanlage, SO Sonstige.<br>
    <b>Szenario-Schritt:</b> <code>{"t":30,"aktion":"alarm","mg":5,"m":2,"bleibt":true}</code> – <code>t</code> in Sekunden nach Start.<br>
    <b>Aktionen:</b> alarm (<code>"bleibt":false</code> = nach Rückstellung ruhig), stoerung, stoerung_aus, abschalten, einschalten, systemstoerung (<code>"text"</code>), systemstoerung_aus,
    rueckstellen (Betreiber an der BMZ), melder_aus (Melder sieht keinen Rauch mehr, <code>m</code> weglassen = ganze Gruppe), ue_ab, akustik_ab, bfs_ab (Betreiber schaltet ab).
  </div>
</section>
</main>
<script>
const $=id=>document.getElementById(id);
let S=null,G=null,rev=-1,tab='live',timer=null,PIN=localStorage.getItem('pin')||'',LOG=[],logSeq=0;
const esc=s=>String(s??'').replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
const fmt=s=>Math.floor(s/60)+':'+String(s%60).padStart(2,'0');
const SYSQ=['Netzausfall Notstrom','Akkustörung','Störung ÜE','Erdschluss','Störung Ringleitung','Störung Hauptmelder'];
const kalt=()=>{if(confirm('Anlage komplett in den Normalzustand versetzen?'))cmd({c:'kaltstart'});};
const led=(id,on,c)=>$(id).className='led'+(on?' '+c:'');
function renderLive(){
  const F=S.fat;if(!F)return;
  $('lcd').textContent=F.lcd.join('\n');$('lcd').className='lcd'+(F.hell?'':' dunkel');
  const nm=['Betrieb','Alarm','Störung','Abschaltung'],cl=['g','r','y','y'];
  $('fatLeds').innerHTML=F.leds.map((v,i)=>`<span><i class="led ${v?cl[i]:''} ${v==2?'blink':''}"></i>${nm[i]}</span>`).join('')+
    `<span><i class="led ${F.auf?'y':''}"></i>▲</span><span><i class="led ${F.ab?'y':''}"></i>▼</span>`+(F.summer?'<span><b>Summer läuft</b></span>':'');
  $('fatEb').textContent=['Alarmebene','Störungsebene','Abschaltebene','Normalanzeige'][F.ebene];
  led('lBt',S.fbfVerbunden,'g');led('lKey',S.schluessel?S.fbfAufgeschlossen:S.fbfVerbunden,'g');
  $('keyT').textContent=S.schluessel?(S.fbfAufgeschlossen?'aufgeschlossen':'gesperrt (am FBF 1 s halten)'):'nicht erforderlich';led('lUe',S.ueAusgeloest,'r');led('lLa',S.loeschanlage,'r');
  led('k1',S.ueAb,'y');led('k3',S.akustikAb,'y');led('k4',S.bfsAb,'y');led('k5',S.rueckstellLed,'r');
  $('fbfSt').textContent=S.fbfVerbunden?(S.schluessel?(S.fbfAufgeschlossen?'aufgeschlossen':'verschlossen'):'in Betrieb'):'nicht verbunden';
}

// Alle Aufrufe mit optionalem PIN (einstellungen.webPin); bei 401 wird danach gefragt
async function api(url,opt={}){
  opt.headers=Object.assign({},opt.headers,PIN?{'X-Pin':PIN}:{});
  let r=await fetch(url,opt);
  if(r.status===401){
    const alt=PIN;PIN='';localStorage.removeItem('pin');
    const p=prompt(alt?'Gespeicherte PIN ungültig – Ausbilder-PIN:':'Ausbilder-PIN:');
    if(p===null)return r;
    opt.headers['X-Pin']=p;r=await fetch(url,opt);
    if(r.status===401)alert('Falsche PIN');
    else{PIN=p;localStorage.setItem('pin',p);}
  }
  return r;
}
let zeitGesendet=false;
// Zustand übernehmen: Protokoll nur als echte Ergänzung (duplikatfrei), Stammdaten nur bei neuer Konfiguration
async function take(j){
  if(j.logSeq<logSeq){LOG=j.log.slice(-150);logSeq=j.logSeq;}
  else if(j.logSeq>logSeq){const n=j.logSeq-logSeq;if(j.log.length)LOG=LOG.concat(j.log.slice(-n)).slice(-150);logSeq=j.logSeq;}
  if(!G||G.configRev!==j.configRev){G=await (await fetch('/api/stamm',{cache:'no-store'})).json();rev=-1;}
  S=j;render();
  if(!j.uhrGesetzt&&!zeitGesendet){
    zeitGesendet=true;
    fetch('/api/cmd?log='+logSeq,{method:'POST',body:new URLSearchParams({c:'zeit',t:Math.floor(Date.now()/1000)})})
      .then(r=>r.ok?r.json():null).then(x=>{if(x)take(x);}).catch(()=>{});
  }
}
async function cmd(p){
  try{const r=await api('/api/cmd?log='+logSeq,{method:'POST',body:new URLSearchParams(p)});
    if(r.ok)await take(await r.json());
    else if(r.status!==401)alert(await r.text());}catch(e){}
}
async function poll(){
  clearTimeout(timer);
  try{const r=await fetch('/api/state?log='+logSeq,{cache:'no-store'});await take(await r.json());}
  catch(e){$('clock').textContent='keine Verbindung';$('clock').className='chip b';}
  timer=setTimeout(poll,1000);
}
const fbf=k=>cmd({c:'fbf',k});
const alarm=(mg,m)=>cmd({c:'alarm',mg,m,bleibt:$('bleibt').checked?1:0});
function sysT(el,an){cmd({c:'sys',text:el.dataset.t,an});}
function sysAdd(){const t=$('systxt').value.trim();if(t){cmd({c:'sys',text:t,an:1});$('systxt').value='';}}
function lamp(on,cls,txt){return on?`<span class="chip ${cls}"><i></i>${txt}</span>`:'';}
function mgTxt(x){return x.mg?('MG '+x.mg+(x.m?'/'+x.m:'')):'Zentrale';}
function msg(x,t,c){return `<div class="msg ${c}"><span class="z">${x.zeit}</span><b>${t}</b> · ${mgTxt(x)} · ${esc(x.t1)}${x.t2?' – '+esc(x.t2):''}${x.lk?' · LK '+x.lk:''}</div>`;}

function render(){
  if(!S)return;
  $('obj').textContent=S.objekt;document.title='FATbox – '+S.objekt;$('obj').title='FATbox v'+S.version;$('ver').textContent='v'+S.version;
  $('clock').textContent=S.zeit;$('clock').className='chip';
  const f=$('fbf');f.className='chip '+(S.fbfVerbunden?'g':'b');
  f.innerHTML='<i></i>FBF '+(S.fbfVerbunden?(S.schluessel?(S.fbfAufgeschlossen?'aufgeschlossen':'verschlossen'):'verbunden'):'offline');
  const sum=!S.summerAb&&S.feuer.length;
  $('lamps').innerHTML=[
    lamp(S.feuer.length,'r','Brand '+S.feuer.length),
    lamp(S.ueAusgeloest,'r','ÜE ausgelöst'),
    lamp(S.loeschanlage,'r','Löschanlage'),
    lamp(S.hupen,'r','Hupen'+(S.hupenStumm?' (stumm)':'')),
    lamp(S.stoerungen.length,'y','Störung '+S.stoerungen.length),
    lamp(S.abschaltungen.length,'y','Abschaltung '+S.abschaltungen.length),
    lamp(S.ueAb,'y','ÜE ab'),lamp(S.akustikAb,'y','Akustik ab'),lamp(S.bfsAb,'y','BFS ab'),
    lamp(sum,'y','Summer'+(S.summerStumm?' (stumm)':''))].join('')||'<span class="chip g"><i></i>Normalbetrieb</span>';
  let m='';
  S.feuer.forEach((x,i)=>m+=msg(x,i?'Folgemeldung':'Erstmeldung',''));
  S.stoerungen.forEach(x=>m+=msg(x,'Störung','y'));
  S.abschaltungen.forEach(x=>m+=msg(x,'Abschaltung','y'));
  $('meld').innerHTML='<h3><span class="sp">Anstehende Meldungen</span><button class="btn sm r" onclick="cmd({c:\'reset\'})">An der BMZ rückstellen</button></h3>'+(m||'<div class="dim">Keine – Normalbetrieb</div>');
  renderLive();
  $('zl').checked=S.ausbilderZeile;$('sst').checked=S.summerStumm;$('hst').checked=S.hupenStumm;
  if(document.activeElement!==$('vol'))$('vol').value=S.lautstaerke;
  $('volv').textContent=S.lautstaerke+' %';

  if(S.rev!==rev){rev=S.rev;renderGruppen();renderSzen();renderSys();}
  renderFortschritt();
  if(tab==='log')renderLog();
}

function renderGruppen(){
  const AB=new Set(S.ab),ST=new Set(S.st),AK=new Set(S.aktiv);
  $('grp').innerHTML=G.gruppen.map(g=>{g.ab=AB.has(g.mg);g.st=ST.has(g.mg);g.melder.forEach(m=>m.aktiv=AK.has(g.mg+'/'+m.nr));
    return `<div class="card ${g.ab?'aus':''}">
    <h3>MG ${g.mg}<span class="sp">${esc(g.text)}</span><span class="tag">${g.typ}</span>${g.lk?`<span class="tag">LK ${g.lk}</span>`:''}</h3>
    <div class="mel">
    <button class="btn sm ${g.st?'y':''}" onclick="cmd({c:'st',mg:${g.mg},an:${g.st?0:1}})">${g.st?'Störung beheben':'Störung'}</button>
    <button class="btn sm ${g.ab?'y':''}" onclick="cmd({c:'ab',mg:${g.mg},an:${g.ab?0:1}})">${g.ab?'Einschalten':'Abschalten'}</button>
    ${g.melder.some(m=>m.aktiv)?`<button class="btn sm g" onclick="cmd({c:'ruhig',mg:${g.mg}})" title="Melder sehen keinen Rauch mehr / Handfeuermelder zurückgesetzt">Melder zurücksetzen</button>`:''}</div>
    <div class="mel" style="margin-top:8px">${g.melder.map(m=>`<button class="btn ${m.aktiv?'r':''}" onclick="alarm(${g.mg},${m.nr})">${g.mg}/${m.nr}<small>${esc(m.text)||'&nbsp;'}</small></button>`).join('')}</div></div>`}).join('');
}

function renderSzen(){
  const a=S.szenario.index;
  $('szen').innerHTML=(G.szenarien.length?'':'<div class="card dim">Keine Szenarien in der Konfiguration.</div>')+
    G.szenarien.map((s,i)=>`<div class="card"><h3><span class="sp">${esc(s.name)}</span><span class="tag">${s.schritte} Schritt${s.schritte==1?'':'e'} · ${fmt(s.dauer)} min</span>
    ${a===i?`<button class="btn sm y" onclick="cmd({c:'szenstop'})">Stopp</button>`:`<button class="btn sm r" onclick="szStart(${i})">Start</button>`}</h3>
    <div class="dim">${esc(s.beschreibung)}</div>
    ${a===i?'<div id="szp" class="dim" style="margin-top:6px"></div><div class="prog"><b id="szb"></b></div>':''}</div>`).join('');
}
function renderFortschritt(){
  const a=S.szenario.index;if(a<0||!$('szp'))return;const s=G.szenarien[a];
  $('szp').textContent=`Läuft seit ${fmt(S.szenario.laufzeit)} min – Schritt ${S.szenario.schritt} von ${s.schritte}`;
  $('szb').style.width=(s.dauer?Math.min(100,S.szenario.laufzeit/s.dauer*100):100)+'%';
}
function szStart(i){if(confirm('Szenario starten? Die Anlage wird vorher zurückgesetzt (Kaltstart).'))cmd({c:'szen',i});}

function renderSys(){
  const akt=S.stoerungen.filter(x=>!x.mg).map(x=>x.t1);
  $('sysq').innerHTML=SYSQ.map(t=>{const on=akt.includes(t);
    return `<button class="btn ${on?'y':''}" data-t="${esc(t)}" onclick="sysT(this,${on?0:1})">${esc(t)}</button>`;}).join('');
  $('syslist').innerHTML=akt.filter(t=>!SYSQ.includes(t)).map(t=>
    `<div class="row"><span class="sp">${esc(t)}</span><button class="btn sm" data-t="${esc(t)}" onclick="sysT(this,0)">beheben</button></div>`).join('');
}

function renderLog(){$('log').innerHTML=LOG.slice().reverse().map(l=>`<div>${l.zeit}  ${esc(l.text)}</div>`).join('');}
function dlLog(){
  const t='FATbox-Protokoll – '+S.objekt+'\n\n'+LOG.slice().reverse().map(l=>l.zeit+'  '+l.text).join('\n');
  const a=document.createElement('a');a.href=URL.createObjectURL(new Blob([t],{type:'text/plain'}));
  a.download='fatbox-protokoll.txt';a.click();
}

async function cfgLoad(){
  const r=await api('/api/config',{cache:'no-store'});if(!r.ok)return;const t=await r.text();
  try{$('cfg').value=JSON.stringify(JSON.parse(t),null,2);}catch(e){$('cfg').value=t;}
  $('cfgmsg').textContent='';
}
async function cfgSave(){
  const t=$('cfg').value;
  try{JSON.parse(t);}catch(e){$('cfgmsg').textContent='JSON-Fehler: '+e.message;return;}
  if(!confirm('Konfiguration speichern? Die Anlage wird zurückgesetzt.'))return;
  const r=await api('/api/config',{method:'POST',headers:{'Content-Type':'application/json'},body:t});
  $('cfgmsg').textContent=(r.ok?'✔ ':'✘ ')+await r.text();rev=-1;poll();
}
async function cfgDef(){
  if(!confirm('Standardkonfiguration wiederherstellen? Eigene Konfiguration geht verloren.'))return;
  await api('/api/config/default',{method:'POST'});cfgLoad();rev=-1;poll();
}
function neustart(){if(confirm('FATbox (FAT/Zentrale) neu starten?'))api('/api/restart',{method:'POST'});}

document.querySelectorAll('nav button').forEach(b=>b.onclick=()=>{
  tab=b.dataset.t;
  document.querySelectorAll('nav button').forEach(x=>x.classList.toggle('act',x===b));
  document.querySelectorAll('main section').forEach(s=>s.classList.toggle('hide',s.id!=='t-'+tab));
  if(tab==='cfg'&&!$('cfg').value)cfgLoad();
  if(tab==='log'&&S)renderLog();
});

poll();
</script>
</body></html>)html";
