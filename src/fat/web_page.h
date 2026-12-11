// FATbox – Ausbilder-Web-Oberfläche (eingebettet, kein Dateisystem-Upload nötig)
#pragma once
#include <Arduino.h>

static const char INDEX_HTML[] PROGMEM = R"html(<!DOCTYPE html>
<html lang="de"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<meta name="description" content="FATbox Ausbilder-Steuerung für Brandmeldeanlagen-Simulation nach DIN 14662 und DIN 14661">
<title>FATbox – Ausbilder</title>
<style>
:root{--bg:#0f1115;--pn:#181b21;--pn2:#22262f;--pn3:#2c313d;--bd:#323846;--tx:#f1f3f5;--dim:#9aa1ae;--red:#dc2626;--red-bg:#3b1215;--yel:#eab308;--yel-bg:#3a2e0b;--grn:#22c55e;--grn-bg:#10321d;--blu:#3b82f6;--blu-bg:#132744;--haus:#a6211c;--haus-dk:#64110e}
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
body{margin:0;font:15px/1.4 system-ui,-apple-system,Segoe UI,Roboto,sans-serif;background:var(--bg);color:var(--tx);padding-bottom:28px}
button,input,select,textarea{font:inherit;color:inherit}
header{position:sticky;top:0;z-index:20;background:#991515;border-bottom:1px solid rgba(255,255,255,.12);padding:8px 10px;display:flex;align-items:center;gap:6px}
header h1{font-size:16px;font-weight:700;margin:0;flex:1;min-width:0;white-space:nowrap;overflow:hidden;text-overflow:ellipsis;letter-spacing:-.01em}
.chip{display:inline-flex;align-items:center;gap:5px;padding:4px 8px;border-radius:99px;background:rgba(0,0,0,.38);font-size:12px;font-weight:600;color:#e5e7eb;white-space:nowrap;border:1px solid rgba(255,255,255,.1)}
.chip i{width:8px;height:8px;border-radius:50%;background:#6b7280;flex:none}
.chip.r{background:var(--red);color:#fff;border-color:transparent}.chip.r i{background:#fff}
.chip.y{background:var(--yel);color:#111;border-color:transparent}.chip.y i{background:#111}
.chip.g{background:var(--grn);color:#06210e;border-color:transparent}.chip.g i{background:#06210e}
.chip.b{background:var(--blu);color:#fff;border-color:transparent}.chip.b i{background:#fff}
.ibtn{display:inline-flex;align-items:center;gap:4px;background:rgba(0,0,0,.38);color:#fff;border:1px solid rgba(255,255,255,.16);border-radius:99px;padding:4px 9px;font-size:12px;font-weight:600;cursor:pointer;white-space:nowrap}
.ibtn.y{background:var(--yel);color:#111;border-color:transparent}
.sndpop{position:fixed;top:46px;right:10px;z-index:30;width:min(320px,calc(100vw - 20px));background:var(--pn);border:1px solid var(--bd);border-radius:12px;padding:12px;box-shadow:0 14px 34px rgba(0,0,0,.65)}
.lamps{display:flex;flex-wrap:wrap;gap:5px;padding:6px 10px;background:#090a0d;border-bottom:1px solid #1e222b}
.szbar{background:linear-gradient(180deg,#26171a,#1b171c);border-bottom:1px solid #4c2328;padding:8px 10px;position:sticky;top:43px;z-index:18}
.szbar .top{display:flex;align-items:center;gap:6px;flex-wrap:wrap}
.szbar .nm{font-weight:700;font-size:14px;flex:1;min-width:130px}
.szbar .nxt{font-size:12px;color:#cbd5e1;margin-top:4px;display:flex;justify-content:space-between;gap:8px;flex-wrap:wrap}
nav{display:flex;background:var(--pn);border-bottom:1px solid var(--bd);position:sticky;top:43px;z-index:15;padding:0 4px}
body.has-sz nav{top:118px}
nav button{flex:1 0 auto;background:none;border:0;color:var(--dim);padding:10px 4px;font-size:13px;font-weight:600;border-bottom:3px solid transparent;cursor:pointer;display:flex;align-items:center;justify-content:center;gap:4px;white-space:nowrap}
nav button.act{color:#fff;border-color:var(--red);background:rgba(255,255,255,.02)}
.bdg{display:inline-block;min-width:17px;padding:0 5px;border-radius:99px;font-size:11px;line-height:17px;text-align:center;background:var(--red);color:#fff}
.bdg.y{background:var(--yel);color:#111}
main{padding:10px;max-width:920px;margin:auto}
.card{background:var(--pn);border:1px solid #232833;border-radius:12px;padding:11px 12px;margin-bottom:10px}
.card h3{margin:0 0 8px;font-size:15px;display:flex;gap:7px;align-items:center;flex-wrap:wrap}
.sp{flex:1}
.tag{font-size:11px;font-weight:600;padding:2px 7px;border-radius:6px;background:var(--pn2);color:var(--dim);border:1px solid #2d3240;white-space:nowrap}
.tag.r{background:var(--red-bg);color:#fca5a5;border-color:#7f1d1d}
.tag.y{background:var(--yel-bg);color:#fde047;border-color:#713f12}
.tag.g{background:var(--grn-bg);color:#86efac;border-color:#14532d}
.btn{background:var(--pn2);color:var(--tx);border:1px solid var(--bd);border-radius:8px;padding:8px 12px;font-size:14px;font-weight:600;cursor:pointer;transition:transform .06s,filter .12s;display:inline-flex;align-items:center;justify-content:center;gap:6px}
.btn:hover{filter:brightness(1.12)}
.btn:active{transform:translateY(1px);filter:brightness(1.25)}
.btn.r{background:var(--red);border-color:#ef4444;color:#fff}
.btn.y{background:var(--yel);border-color:#facc15;color:#111}
.btn.g{background:var(--grn);border-color:#4ade80;color:#05200d}
.btn.b{background:var(--blu);border-color:#60a5fa;color:#fff}
.btn.sm{padding:5px 9px;font-size:12.5px;border-radius:7px}
.btn:disabled{opacity:.42;pointer-events:none}
.row{display:flex;gap:8px;flex-wrap:wrap;align-items:center;margin:6px 0}
.grid{display:grid;grid-template-columns:repeat(auto-fill,minmax(150px,1fr));gap:7px}
.haus{background:var(--haus);border:1px solid #c5332d;border-radius:10px;padding:10px;color:#fff;box-shadow:inset 0 1px 0 rgba(255,255,255,.15)}
.lcdw{display:flex;gap:7px;align-items:stretch}
.lbl{font-size:10px;line-height:1.2;text-align:center;display:flex;flex-direction:column;justify-content:space-around;width:44px;flex:none;opacity:.92}
.lbl hr{width:100%;border:0;border-top:1px solid rgba(255,255,255,.7);margin:0}
.lcd{margin:0;background:#a2c932;color:#12240d;font:bold 13.5px/1.35 ui-monospace,SFMono-Regular,Menlo,Consolas,monospace;padding:6px 8px;border:4px solid #1e1e1e;border-radius:5px;white-space:pre;overflow-x:auto;flex:1;min-width:0;box-shadow:inset 0 2px 5px rgba(0,0,0,.28)}
.lcd.dunkel{background:#6c7a4e;color:#192314}
.fleds{display:flex;flex-wrap:wrap;gap:6px 13px;margin:9px 0;font-size:12.5px;align-items:center}
.fleds span{display:inline-flex;gap:5px;align-items:center}
.led{display:inline-block;width:13px;height:13px;border-radius:50%;background:#3b2626;border:1px solid rgba(0,0,0,.8);flex:none;vertical-align:middle}
.led.r{background:#ff2e2e;box-shadow:0 0 7px #ff2e2e}.led.y{background:#ffd000;box-shadow:0 0 7px #ffd000}.led.g{background:#35f048;box-shadow:0 0 7px #35f048}
.led.blink{animation:bl 1s steps(1) infinite}@keyframes bl{50%{opacity:.16}}
.led.none{visibility:hidden}
.fatk{display:grid;grid-template-columns:54px 54px 1fr 1fr;gap:7px;margin-top:6px}
.fbfg{display:grid;grid-template-columns:1fr 1fr;gap:8px;margin-top:8px}
.fbfg.locked .fk{opacity:.62}
.fk{display:flex;gap:7px;align-items:center;justify-content:center;background:#cfd2d7;color:#111;border:1px solid #444;border-radius:6px;padding:8px 7px;font-size:12.5px;font-weight:600;text-align:left;box-shadow:0 3px 0 var(--haus-dk);cursor:pointer;hyphens:manual;line-height:1.2}
.fk.left{justify-content:flex-start}
.fk.col{flex-direction:column;gap:3px;padding:6px 4px}
.fk .bar{width:18px;height:5px;border-radius:2px;background:#4a3c10;border:1px solid rgba(0,0,0,.45)}
.fk .bar.y{background:#ffd000;box-shadow:0 0 5px #ffd000}
.fk:active{transform:translateY(2px);box-shadow:0 1px 0 var(--haus-dk);background:#aeb3bb}
.lr{display:flex;gap:8px;align-items:center;margin:4px 0;font-size:13.5px}
.msg{border-left:4px solid var(--red);padding:7px 10px;background:var(--pn2);border-radius:7px;margin:5px 0;font-size:13.5px}
.msg.y{border-color:var(--yel)}
.msg .z{float:right;color:var(--dim);font-size:12px;margin-left:8px}
.sbox{display:flex;gap:6px;align-items:center;background:#0b0d11;border:1px solid var(--bd);border-radius:9px;padding:6px 10px}
.sbox input{background:none;border:0;outline:0;flex:1;min-width:0;font-size:14px;color:var(--tx)}
.sbox button{background:none;border:0;color:var(--dim);font-size:17px;cursor:pointer;padding:0 4px;line-height:1}
.pills{display:flex;flex-wrap:wrap;gap:5px;margin-top:7px}
.pill{background:var(--pn2);color:var(--dim);border:1px solid var(--bd);border-radius:99px;padding:4px 9px;font-size:12px;font-weight:600;cursor:pointer;white-space:nowrap}
.pill.act{background:var(--tx);color:#0f1115;border-color:var(--tx)}
.mel{display:flex;flex-wrap:wrap;gap:6px}
.mbtn{min-width:86px;flex:1 1 calc(50% - 6px);max-width:210px;text-align:left;background:var(--pn2);border:1px solid var(--bd);border-radius:8px;padding:7px 9px;cursor:pointer;display:flex;flex-direction:column;gap:1px}
.mbtn b{font-size:13.5px;display:flex;align-items:center;justify-content:space-between;gap:4px}
.mbtn small{color:var(--dim);font-size:11.5px;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}
.mbtn.bl{background:var(--red);border-color:#f87171;color:#fff}
.mbtn.bl small{color:#fee2e2}
.mbtn.ok{background:var(--red-bg);border-color:#ef4444;color:#fecaca}
.mbtn.ok small{color:#fca5a5}
.aus{opacity:.55}
.dim{color:var(--dim);font-size:12.5px}
.prog{height:6px;background:#2a2e39;border-radius:3px;overflow:hidden;margin-top:6px}
.prog b{display:block;height:100%;background:var(--red);width:0;transition:width .3s}
details summary{cursor:pointer;font-size:13px;font-weight:600;color:#cbd5e1;user-select:none;padding:4px 0}
.tl{margin:6px 0 2px;padding:0;list-style:none;font-size:12.5px;border-left:2px solid var(--bd);margin-left:6px}
.tl li{padding:3px 0 3px 10px;position:relative;color:var(--dim)}
.tl li::before{content:"";position:absolute;left:-5px;top:9px;width:8px;height:8px;border-radius:50%;background:var(--pn3);border:1px solid var(--bd)}
.tl li.done{color:#86efac}.tl li.done::before{background:var(--grn);border-color:var(--grn)}
.tl li.next{color:#fff;font-weight:600}.tl li.next::before{background:var(--yel);border-color:var(--yel)}
.tl code{font-size:11.5px;color:#e2e8f0}
.log{font:12.5px/1.45 ui-monospace,SFMono-Regular,Consolas,monospace}
.lrow{display:flex;gap:7px;align-items:baseline;padding:5px 6px;border-bottom:1px solid #222630;border-radius:4px}
.lrow .zt{color:var(--dim);flex:none;font-size:11.5px}
.lrow .lb{font-size:10px;font-weight:700;padding:1px 5px;border-radius:4px;flex:none;font-family:system-ui,sans-serif;text-transform:uppercase}
.lrow.al{background:rgba(220,38,38,.09)}.lrow.al .lb{background:var(--red);color:#fff}
.lrow.fw{background:rgba(59,130,246,.1)}.lrow.fw .lb{background:var(--blu);color:#fff}
.lrow.st .lb{background:var(--yel);color:#111}
.lrow.sy .lb{background:var(--pn3);color:var(--dim)}
.fgrid{display:grid;grid-template-columns:repeat(auto-fit,minmax(200px,1fr));gap:9px}
.fld{display:flex;flex-direction:column;gap:4px;font-size:12.5px;color:var(--dim)}
.fld input,.fld select,input[type=text]{background:#0b0d11;color:var(--tx);border:1px solid var(--bd);border-radius:8px;padding:8px 10px;font-size:14px;width:100%}
textarea{width:100%;min-height:360px;background:#090b0e;color:#d1d5db;border:1px solid var(--bd);border-radius:8px;font:12px/1.4 ui-monospace,Consolas,monospace;padding:9px}
label.chk{display:flex;gap:8px;align-items:center;cursor:pointer;font-size:13.5px;padding:3px 0}
label.chk input{width:17px;height:17px;accent-color:var(--red);flex:none}
code{background:#090b0e;padding:1px 5px;border-radius:4px;overflow-wrap:anywhere}
.help{overflow-wrap:anywhere;line-height:1.55}
.toast{position:fixed;left:50%;bottom:16px;transform:translateX(-50%);z-index:50;background:#1e222b;color:#fff;border:1px solid #4b5563;border-radius:10px;padding:9px 14px;font-size:13.5px;font-weight:600;box-shadow:0 10px 28px rgba(0,0,0,.6);max-width:calc(100vw - 24px);text-align:center;transition:opacity .2s}
.toast.err{background:#7f1d1d;border-color:#ef4444}
.toast.ok{background:#14532d;border-color:#22c55e}
.hide{display:none!important}
</style></head><body>
<header>
  <h1 id="obj">FATbox</h1><span id="ver" style="font-size:11px;opacity:.75;white-space:nowrap"></span>
  <span class="chip" id="fbf"><i></i>FBF</span>
  <span class="chip" id="clock">--:--:--</span>
  <button class="ibtn" id="sndBtn" onclick="toggleSnd(event)" title="Ton & Lautstärke">🔊 <span id="sndLbl">60%</span></button>
</header>

<div class="sndpop hide" id="sndPop" onclick="event.stopPropagation()">
  <div class="row" style="margin-top:0;justify-content:space-between">
    <b style="font-size:14px">Ton & Lautstärke</b>
    <button class="btn sm" id="muteAllBtn" onclick="muteAll()">Alles stumm</button>
  </div>
  <label class="chk"><input type="checkbox" id="sst" onchange="cmd({c:'summerstumm',an:this.checked?1:0})"> FAT-Summer stumm</label>
  <label class="chk"><input type="checkbox" id="hst" onchange="cmd({c:'hupenstumm',an:this.checked?1:0})"> Hupen am FBF stumm</label>
  <div class="row" style="margin-bottom:0"><span class="dim">Lautstärke</span>
    <input type="range" id="vol" min="0" max="100" step="5" onchange="cmd({c:'vol',v:this.value})" oninput="$('volv').textContent=this.value+' %'" style="flex:1;accent-color:var(--red)">
    <b id="volv" style="font-size:13px;min-width:38px;text-align:right">60 %</b>
  </div>
</div>

<div class="lamps" id="lamps"></div>

<div class="szbar hide" id="szBar">
  <div class="top">
    <span class="nm" id="szBarNm"></span>
    <span class="tag" id="szBarSt"></span>
    <button class="btn sm" id="szPauseBtn" onclick="szPause()"></button>
    <button class="btn sm b" id="szNextBtn" onclick="cmd({c:'szennext'})" title="Nächsten Szenario-Schritt sofort ausführen">⏭ Schritt</button>
    <button class="btn sm y" onclick="cmd({c:'szenstop'})">Stopp</button>
  </div>
  <div class="prog"><b id="szBarProg"></b></div>
  <div class="nxt" id="szBarNxt"></div>
</div>

<nav>
  <button data-t="live" class="act">Live</button>
  <button data-t="melder">Melder <span class="bdg hide" id="mBdg">0</span></button>
  <button data-t="szen">Szenarien</button>
  <button data-t="log">Protokoll</button>
  <button data-t="cfg">Konfig</button>
</nav>

<main>
<section id="t-live">
  <div class="card">
    <h3><span class="sp">FAT – Feuerwehr-Anzeigetableau</span><span class="tag" id="fatEb"></span></h3>
    <div class="haus">
      <div class="lcdw">
        <div class="lbl"><span>erste<br>Meldung</span><hr><span>letzte<br>Meldung</span></div>
        <pre class="lcd" id="lcd"></pre>
      </div>
      <div class="fleds" id="fatLeds"></div>
      <div class="fatk">
        <button class="fk col" onclick="cmd({c:'fat',t:'auf'})" title="Vorherige Meldung"><i class="bar" id="fAuf"></i>▲</button>
        <button class="fk col" onclick="cmd({c:'fat',t:'ab'})" title="Nächste Meldung"><i class="bar" id="fAb"></i>▼</button>
        <button class="fk" onclick="cmd({c:'fat',t:'ebene'})">Anzeige&shy;ebene</button>
        <button class="fk" onclick="cmd({c:'summerab'})">Summer ab</button>
      </div>
    </div>
    <div class="row" style="margin-top:8px;margin-bottom:0;justify-content:space-between">
      <button class="btn sm" onclick="cmd({c:'lampentest'})">Lampentest FAT + FBF</button>
      <label class="chk dim"><input type="checkbox" id="zl" onchange="cmd({c:'zeile',an:this.checked?1:0})"> WLAN/Funk-Zeile am FAT</label>
    </div>
  </div>

  <div class="card">
    <h3><span class="sp">FBF – Feuerwehr-Bedienfeld</span><span class="tag" id="fbfSt"></span></h3>
    <div class="haus">
      <div class="lr"><i class="led" id="lBt"></i>Bedienfeld in Betrieb</div>
      <div class="lr"><i class="led" id="lKey"></i>Feuerwehrschlüssel: <b id="keyT"></b></div>
      <div class="lr"><i class="led" id="lUe"></i>Übertragungseinrichtung ausgelöst</div>
      <div class="lr"><i class="led" id="lLa"></i>Löschanlage ausgelöst</div>
      <div class="fbfg" id="fbfGrid">
        <button class="fk left" onclick="fbf(1)"><i class="led" id="k1"></i>Übertragungs&shy;einrichtung ab</button>
        <button class="fk left" onclick="fbf(2)"><i class="led none"></i>Übertragungs&shy;einrichtung prüfen</button>
        <button class="fk left" onclick="fbf(3)"><i class="led" id="k3"></i>Akustische Signale ab</button>
        <button class="fk left" onclick="fbf(4)"><i class="led" id="k4"></i>Brandfall&shy;steuerungen ab</button>
        <button class="fk left" onclick="fbf(5)"><i class="led" id="k5"></i>BMZ rückstellen</button>
      </div>
    </div>
    <div class="dim" style="margin-top:6px" id="fbfHint">Die Tasten hier wirken wie am FBF (Protokoll: „FBF per Web“).</div>
  </div>

  <div class="card">
    <h3>Brandmelderzentrale (Betreiber & Störungen)</h3>
    <div class="row">
      <button class="btn r" onclick="cmd({c:'reset'})">An der BMZ rückstellen</button>
      <button class="btn y" onclick="kalt()">Kaltstart (Normalzustand)</button>
    </div>
    <div class="dim">Betreiber-Rückstellung: die rote LED „BMZ rückstellen“ am FBF leuchtet 15 min nach.</div>
    <details id="sysDet" style="margin-top:8px">
      <summary>Störungen der Zentrale schalten <span class="tag hide" id="sysCnt"></span></summary>
      <div class="grid" id="sysq" style="margin-top:8px"></div>
      <div class="row"><input type="text" id="systxt" placeholder="Eigene Störungsmeldung (max. 20 Z.) …" onkeydown="if(event.key==='Enter')sysAdd()"><button class="btn sm y" onclick="sysAdd()">Auslösen</button></div>
      <div id="syslist"></div>
    </details>
  </div>
</section>

<section id="t-melder" class="hide">
  <div class="card" id="meld"></div>
  <div class="card">
    <div class="sbox">
      <span>🔍</span>
      <input type="search" id="q" placeholder="Raum, Meldergruppe oder LK suchen …" oninput="renderGruppen()">
      <button id="qClr" class="hide" onclick="$('q').value='';renderGruppen()" title="Suche leeren">×</button>
    </div>
    <div class="pills" id="fPills"></div>
    <label class="chk" style="margin-top:7px"><input type="checkbox" id="bleibt" checked>
      <span><b>Rauch steht weiter an / HFM eingerastet</b> <span class="dim">(löst nach Rückstellung erneut aus)</span></span>
    </label>
  </div>
  <div id="grp"></div>
</section>

<section id="t-szen" class="hide"><div id="szen"></div></section>

<section id="t-log" class="hide">
  <div class="card">
    <h3><span class="sp">Ereignisprotokoll</span><button class="btn sm" onclick="dlLog()">⬇ Textdatei</button></h3>
    <div class="pills" id="logPills" style="margin-top:0;margin-bottom:8px"></div>
    <div class="log" id="log"></div>
  </div>
</section>

<section id="t-cfg" class="hide">
  <div class="card">
    <h3>Schnell-Einstellungen</h3>
    <div class="fgrid">
      <div class="fld">Objektname<input type="text" id="cfObj"></div>
      <div class="fld">Adresse<input type="text" id="cfAdr"></div>
      <div class="fld">2. Zeile am FAT-Display
        <select id="cfFat"><option value="melder">Meldertext / Einbauort (Standard)</option><option value="gruppe">Immer Gruppentext</option></select>
      </div>
      <div class="fld">Start-Lautstärke (%)<input type="number" id="cfVol" min="0" max="100" step="5"></div>
      <div class="fld">WLAN-Name (leer = FATbox-XXXX)<input type="text" id="cfSsid" placeholder="automatisch"></div>
      <div class="fld">WLAN-Passwort (mind. 8 Zeichen)<input type="text" id="cfPass"></div>
      <div class="fld">Ausbilder-PIN für Web-Steuerung<input type="text" id="cfPin" placeholder="leer = kein PIN"></div>
    </div>
    <div class="row" style="margin-top:8px">
      <label class="chk"><input type="checkbox" id="cfKey" checked> Feuerwehrschlüssel am FBF nötig</label>
      <label class="chk"><input type="checkbox" id="cfZl" checked> WLAN-/Funk-Zeile am FAT anzeigen</label>
    </div>
    <div class="row" style="margin-bottom:0">
      <button class="btn g" onclick="cfgQuickSave()">Einstellungen speichern</button>
      <span class="dim">WLAN-Änderungen wirken nach einem Neustart.</span>
    </div>
  </div>

  <div class="card">
    <h3>Objekt-Datei sichern & laden</h3>
    <div class="row" style="margin:0">
      <button class="btn sm" onclick="cfgExport()">⬇ Konfig als .json speichern</button>
      <label class="btn sm" style="cursor:pointer">⬆ .json-Datei laden<input type="file" id="cfFile" accept=".json,application/json" class="hide" onchange="cfgImport(this)"></label>
      <button class="btn sm" onclick="cfgDef()">Werkseinstellung</button>
      <button class="btn sm y" onclick="neustart()">FATbox neu starten</button>
    </div>
  </div>

  <div class="card">
    <h3><span class="sp">Experten-Editor (Gruppen & Szenarien als JSON)</span><span id="cfgmsg" class="dim"></span></h3>
    <textarea id="cfg" spellcheck="false"></textarea>
    <div class="row" style="margin-bottom:0">
      <button class="btn g" onclick="cfgSave()">JSON speichern</button>
      <button class="btn" onclick="cfgLoad()">Neu laden</button>
    </div>
  </div>

  <div class="card dim help">
    <b>FAT-Anzeige:</b> 4 Zeilen à 20 Zeichen – Gruppen-, Melder- und Störungstexte möglichst ≤ 20 Zeichen.<br>
    <b>Meldergruppe:</b> <code>{"mg":5,"text":"EG Küche","typ":"RM","lk":3,"melder":["Herd","Flur"]}</code> (oder Anzahl statt Liste). Typen: <code>RM</code>, <code>WM</code>, <code>FM</code>, <code>HFM</code>, <code>LA</code>, <code>SO</code>.<br>
    <b>Szenario-Schritt:</b> <code>{"t":30,"aktion":"alarm","mg":5,"m":2,"bleibt":true}</code> – Aktionen: <code>alarm</code>, <code>stoerung</code>, <code>stoerung_aus</code>, <code>abschalten</code>, <code>einschalten</code>, <code>systemstoerung</code>, <code>systemstoerung_aus</code>, <code>rueckstellen</code>, <code>melder_aus</code> (ohne <code>m</code> = ganze Gruppe), <code>ue_ab</code>, <code>akustik_ab</code>, <code>bfs_ab</code>.
  </div>
</section>
</main>

<div class="toast hide" id="toast"></div>

<script>
const $=id=>document.getElementById(id);
let S=null,G=null,rev=-1,tab='live',timer=null,PIN=localStorage.getItem('pin')||'',LOG=[],logSeq=0;
let mFilter='all',logFilter='all',openSzen=new Set(),toastTm=null,zeitGesendet=false;
const esc=s=>String(s??'').replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
const fmt=s=>Math.floor(s/60)+':'+String(s%60).padStart(2,'0');
const SYSQ=['Netzausfall Notstrom','Akkustörung','Störung ÜE','Erdschluss','Störung Ringleitung','Störung Hauptmelder'];

function toast(msg,cls='',ms=2800){
  clearTimeout(toastTm);const el=$('toast');
  el.textContent=msg;el.className='toast'+(cls?' '+cls:'');
  toastTm=setTimeout(()=>el.classList.add('hide'),ms);
}
function toggleSnd(e){e.stopPropagation();$('sndPop').classList.toggle('hide');}
document.addEventListener('click',()=>$('sndPop').classList.add('hide'));
async function muteAll(){
  if(!S)return;
  const ziel=(S.summerStumm&&S.hupenStumm)?0:1;
  await cmd({c:'summerstumm',an:ziel});
  await cmd({c:'hupenstumm',an:ziel});
  toast(ziel?'FAT-Summer & FBF-Hupen stummgeschaltet':'Ton an FAT & FBF wieder aktiv');
}

const kalt=()=>{if(confirm('Anlage komplett in den Normalzustand versetzen?'))cmd({c:'kaltstart'});};
const led=(id,on,c)=>$(id).className='led'+(on?' '+c:'');

// Alle Aufrufe mit optionalem PIN (einstellungen.webPin); bei 401 wird danach gefragt
async function api(url,opt={}){
  opt.headers=Object.assign({},opt.headers,PIN?{'X-Pin':PIN}:{});
  let r=await fetch(url,opt);
  if(r.status===401){
    const alt=PIN;PIN='';localStorage.removeItem('pin');
    const p=prompt(alt?'Gespeicherte PIN ungültig – Ausbilder-PIN:':'Ausbilder-PIN:');
    if(p===null)return r;
    opt.headers['X-Pin']=p;r=await fetch(url,opt);
    if(r.status===401)toast('Falsche PIN','err');
    else{PIN=p;localStorage.setItem('pin',p);toast('PIN akzeptiert','ok',1600);}
  }
  return r;
}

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
    else if(r.status!==401)toast(await r.text(),'err',3500);}
  catch(e){toast('Verbindungsfehler zur FATbox','err');}
}
async function poll(){
  clearTimeout(timer);
  try{const r=await fetch('/api/state?log='+logSeq,{cache:'no-store'});await take(await r.json());}
  catch(e){$('clock').textContent='offline';$('clock').className='chip b';}
  timer=setTimeout(poll,1000);
}

const fbf=k=>cmd({c:'fbf',k});
function melderTap(mg,m,istBleibt){
  if(istBleibt){cmd({c:'ruhig',mg,m});toast(`MG ${mg}/${m} beruhigt – jetzt rückstellbar`,'ok',2200);}
  else cmd({c:'alarm',mg,m,bleibt:$('bleibt').checked?1:0});
}
function sysT(el,an){cmd({c:'sys',text:el.dataset.t,an});}
function sysAdd(){const t=$('systxt').value.trim();if(t){cmd({c:'sys',text:t,an:1});$('systxt').value='';}}
function lamp(on,cls,txt){return on?`<span class="chip ${cls}"><i></i>${txt}</span>`:'';}
function mgTxt(x){return x.mg?('MG '+x.mg+(x.m?'/'+x.m:'')):'Zentrale';}
function msg(x,t,c){return `<div class="msg ${c}"><span class="z">${x.zeit}</span><b>${t}</b> · ${mgTxt(x)} · ${esc(x.t1)}${x.t2&&x.t2!==x.t1?' – '+esc(x.t2):''}${x.lk?' · <b>LK '+x.lk+'</b>':''}</div>`;}

function schrittText(st){
  const g=G&&G.gruppen.find(x=>x.mg===st.mg);
  const m=g&&st.m?g.melder.find(x=>x.nr===st.m):null;
  const ort=m&&m.text?m.text:(g?g.text:'');
  const id=st.mg?`MG ${st.mg}${st.m?'/'+st.m:''}`:'';
  const map={alarm:'Alarm',loeschanlage:'Löschanlage',stoerung:'Störung',stoerung_aus:'Störung behoben',
    abschalten:'Abschalten',einschalten:'Einschalten',systemstoerung:'Zentralenstörung',
    systemstoerung_aus:'Störung behoben',rueckstellen:'Betreiber stellt BMZ zurück',
    melder_aus:'Rauch abgezogen',ue_ab:'Betreiber: ÜE ab',akustik_ab:'Betreiber: Akustik ab',bfs_ab:'Betreiber: BFS ab'};
  const lbl=map[st.a]||st.a;
  return `${lbl}${id?' '+id:''}${ort?' – '+ort:''}${st.txt?' – '+st.txt:''}${st.b===0?' (Täuschungsalarm)':''}`;
}

function renderLive(){
  const F=S.fat;if(!F)return;
  $('lcd').textContent=F.lcd.join('\n');$('lcd').className='lcd'+(F.hell?'':' dunkel');
  const nm=['Betrieb','Alarm','Störung','Abschaltung'],cl=['g','r','y','y'];
  $('fatLeds').innerHTML=F.leds.map((v,i)=>`<span><i class="led ${v?cl[i]:''} ${v==2?'blink':''}"></i>${nm[i]}</span>`).join('')+
    (F.summer?'<span class="tag y">🔊 Summer läuft</span>':'');
  $('fAuf').className='bar'+(F.auf?' y':'');
  $('fAb').className='bar'+(F.ab?' y':'');
  $('fatEb').textContent=['Alarmebene','Störungsebene','Abschaltebene','Normalanzeige'][F.ebene];

  const frei=S.fbfVerbunden&&(!S.schluessel||S.fbfAufgeschlossen);
  led('lBt',S.fbfVerbunden,'g');
  led('lKey',S.fbfVerbunden&&(S.schluessel?S.fbfAufgeschlossen:true),S.schluessel&&!S.fbfAufgeschlossen?'y':'g');
  $('keyT').textContent=S.schluessel?(S.fbfAufgeschlossen?'aufgeschlossen':'gesperrt (am FBF 1 s halten)'):'nicht erforderlich';
  led('lUe',S.ueAusgeloest,'r');led('lLa',S.loeschanlage,'r');
  led('k1',S.ueAb,'y');led('k3',S.akustikAb,'y');led('k4',S.bfsAb,'y');led('k5',S.rueckstellLed,'r');
  $('fbfGrid').classList.toggle('locked',!frei);
  $('fbfSt').textContent=S.fbfVerbunden?(S.schluessel?(S.fbfAufgeschlossen?'aufgeschlossen':'verschlossen'):'in Betrieb'):'nicht verbunden';
  $('fbfSt').className='tag '+(S.fbfVerbunden?(frei?'g':'y'):'r');
  $('fbfHint').textContent=!S.fbfVerbunden?'FBF ist offline – Tasten gesperrt.':(!frei?'FBF ist verschlossen – zum Bedienen erst Schlüssel am FBF 1 s halten.':'Tasten wirken wie am echten FBF (Protokoll: „FBF per Web“).');
}

function renderSzBar(){
  const a=S.szenario.index,bar=$('szBar');
  const aktiv=a>=0&&G&&G.szenarien[a];
  bar.classList.toggle('hide',!aktiv);
  document.body.classList.toggle('has-sz',!!aktiv);
  if(!aktiv)return;
  const s=G.szenarien[a],el=S.szenario.laufzeit,idx=S.szenario.schritt,p=S.szenario.pause;
  $('szBarNm').textContent='▶ '+s.name;
  $('szBarSt').textContent=(p?'PAUSIERT · ':'')+`${fmt(el)} / ${fmt(s.dauer)} · Schritt ${idx}/${s.schritte}`;
  $('szBarSt').className='tag '+(p?'y':'r');
  $('szPauseBtn').textContent=p?'▶ Weiter':'⏸ Pause';
  $('szNextBtn').disabled=idx>=s.schritte;
  $('szBarProg').style.width=(s.dauer?Math.min(100,el/s.dauer*100):100)+'%';
  const nxt=s.liste&&s.liste[idx];
  if(nxt){
    const rest=Math.max(0,nxt.t-el);
    $('szBarNxt').innerHTML=`<span>Nächster Schritt ${p?'(pausiert)':'in <b>'+fmt(rest)+'</b>'}:</span><span>${esc(schrittText(nxt))}</span>`;
  }else $('szBarNxt').textContent='Alle Schritte ausgelöst';
}
function szPause(){if(S)cmd({c:'szenpause',an:S.szenario.pause?0:1});}

function render(){
  if(!S||!G)return;
  $('obj').textContent=S.objekt;document.title='FATbox – '+S.objekt;$('obj').title='FATbox v'+(S.version||'');$('ver').textContent=S.version?'v'+S.version:'';
  $('clock').textContent=S.zeit;$('clock').className='chip';
  const f=$('fbf');
  const fCls=!S.fbfVerbunden?'b':(S.schluessel&&!S.fbfAufgeschlossen?'y':'g');
  f.className='chip '+fCls;
  f.innerHTML='<i></i>FBF '+(!S.fbfVerbunden?'offline':(S.schluessel?(S.fbfAufgeschlossen?'frei':'gesperrt'):'bereit'));

  const beideStumm=S.summerStumm&&S.hupenStumm,einStumm=S.summerStumm||S.hupenStumm;
  $('sndBtn').className='ibtn'+(einStumm?' y':'');
  $('sndLbl').textContent=beideStumm?'STUMM':(einStumm?'teilw.':S.lautstaerke+'%');
  $('muteAllBtn').textContent=beideStumm?'Ton freigeben':'Alles stumm';

  const sum=!S.summerAb&&S.feuer.length;
  $('lamps').innerHTML=[
    lamp(S.feuer.length,'r','Brand '+S.feuer.length),
    lamp(S.ueAusgeloest,'r','ÜE ausgelöst'),
    lamp(S.loeschanlage,'r','Löschanlage'),
    lamp(S.hupen,'r','Hupen'+(S.hupenStumm?' (stumm)':'')),
    lamp(S.stoerungen.length,'y','Störung '+S.stoerungen.length),
    lamp(S.abschaltungen.length,'y','Abschaltung '+S.abschaltungen.length),
    lamp(S.ueAb,'y','ÜE ab'),lamp(S.akustikAb,'y','Akustik ab'),lamp(S.bfsAb,'y','BFS ab'),
    lamp(sum,'y','FAT-Summer'+(S.summerStumm?' (stumm)':''))].join('')||'<span class="chip g"><i></i>Normalbetrieb</span>';

  const nMeld=S.feuer.length+S.stoerungen.length+S.abschaltungen.length;
  const mb=$('mBdg');mb.textContent=nMeld;mb.classList.toggle('hide',!nMeld);
  mb.className='bdg'+(nMeld?(S.feuer.length?'':' y'):' hide');

  let m='';
  S.feuer.forEach((x,i)=>m+=msg(x,i?'Folgemeldung':'Erstmeldung',''));
  S.stoerungen.forEach(x=>m+=msg(x,'Störung','y'));
  S.abschaltungen.forEach(x=>m+=msg(x,'Abschaltung','y'));
  const blCnt=(S.bleibt||[]).length;
  $('meld').innerHTML=`<h3><span class="sp">Anstehende Meldungen</span>`+
    (blCnt?`<button class="btn sm g" onclick="alleBeruhigen()">Alle ${blCnt} Melder beruhigen</button>`:'')+
    (S.feuer.length?`<button class="btn sm r" onclick="cmd({c:'reset'})">BMZ rückstellen</button>`:'')+
    `</h3>`+(m||'<div class="dim">Keine Meldungen – Anlage im Normalbetrieb</div>');

  renderLive();
  renderSzBar();
  $('zl').checked=S.ausbilderZeile;$('sst').checked=S.summerStumm;$('hst').checked=S.hupenStumm;
  if(document.activeElement!==$('vol'))$('vol').value=S.lautstaerke;
  $('volv').textContent=S.lautstaerke+' %';

  if(S.rev!==rev){rev=S.rev;renderGruppen();renderSzen();renderSys();}
  else if(S.szenario.index>=0&&tab==='szen')renderSzen();
  if(tab==='log')renderLog();
}

async function alleBeruhigen(){
  const mgs=[...new Set((S.bleibt||[]).map(x=>parseInt(x.split('/')[0],10)))];
  for(const mg of mgs)await cmd({c:'ruhig',mg});
  toast('Alle ausgelösten Melder beruhigt – am FBF rückstellbar','ok');
}

function setMFilter(f){mFilter=f;renderGruppen();}
function gruppePasst(g,q,AB,ST,AK){
  const aktiv=AB.has(g.mg)||ST.has(g.mg)||g.melder.some(m=>AK.has(g.mg+'/'+m.nr));
  if(mFilter==='act'&&!aktiv)return false;
  if(mFilter==='hfm'&&g.typ!=='HFM')return false;
  const txt=(g.text+' '+g.melder.map(m=>m.text).join(' ')).toUpperCase();
  if(mFilter==='eg'&&!/\bEG\b/.test(txt))return false;
  if(mFilter==='og'&&!/\bOG\b/.test(txt))return false;
  if(mFilter==='zd'&&!/\bZD\b/.test(txt))return false;
  if(!q)return true;
  return ('MG '+g.mg).toLowerCase().includes(q)||('LK '+g.lk).toLowerCase().includes(q)||
         String(g.mg)===q||txt.toLowerCase().includes(q);
}

function renderGruppen(){
  if(!S||!G)return;
  const AB=new Set(S.ab),ST=new Set(S.st),AK=new Set(S.aktiv),BL=new Set(S.bleibt||[]);
  const q=($('q').value||'').trim().toLowerCase();
  $('qClr').classList.toggle('hide',!q);
  const nAct=G.gruppen.filter(g=>AB.has(g.mg)||ST.has(g.mg)||g.melder.some(m=>AK.has(g.mg+'/'+m.nr))).length;
  const pills=[['all',`Alle (${G.gruppen.length})`],['act',`Aktiv (${nAct})`],['hfm','HFM'],['eg','EG'],['og','OG'],['zd','ZD']];
  $('fPills').innerHTML=pills.map(([k,l])=>`<button class="pill ${mFilter===k?'act':''}" onclick="setMFilter('${k}')">${l}</button>`).join('');

  const list=G.gruppen.filter(g=>gruppePasst(g,q,AB,ST,AK));
  if(!list.length){$('grp').innerHTML='<div class="card dim">Keine Meldergruppen für diesen Filter gefunden.</div>';return;}
  $('grp').innerHTML=list.map(g=>{
    const ab=AB.has(g.mg),st=ST.has(g.mg);
    const hatBl=g.melder.some(m=>BL.has(g.mg+'/'+m.nr));
    const hatAk=g.melder.some(m=>AK.has(g.mg+'/'+m.nr));
    return `<div class="card ${ab?'aus':''}">
      <h3>MG ${g.mg}<span class="sp">${esc(g.text)}</span><span class="tag">${g.typ}</span>${g.lk?`<span class="tag">LK ${g.lk}</span>`:''}</h3>
      <div class="mel">
        <button class="btn sm ${st?'y':''}" onclick="cmd({c:'st',mg:${g.mg},an:${st?0:1}})">${st?'Störung beheben':'Störung'}</button>
        <button class="btn sm ${ab?'y':''}" onclick="cmd({c:'ab',mg:${g.mg},an:${ab?0:1}})">${ab?'Einschalten':'Abschalten'}</button>
        ${hatBl?`<button class="btn sm g" onclick="cmd({c:'ruhig',mg:${g.mg}});toast('MG ${g.mg} beruhigt – rückstellbar','ok',2000)">Melder vor Ort zurücksetzen</button>`:
          (hatAk?`<span class="tag g">✓ rückstellbar</span>`:'')}
      </div>
      <div class="mel" style="margin-top:8px">${g.melder.map(m=>{
        const id=g.mg+'/'+m.nr,ak=AK.has(id),bl=BL.has(id);
        const cls=bl?'bl':(ak?'ok':'');
        const stTxt=bl?'<span>🔥 steht an</span>':(ak?'<span>✓ ruhig</span>':'');
        return `<button class="mbtn ${cls}" onclick="melderTap(${g.mg},${m.nr},${bl?1:0})" title="${bl?'Tippen zum Beruhigen (Rauch weg / HFM zurückgesetzt)':'Tippen zum Auslösen'}">
          <b><span>${g.mg}/${m.nr}</span>${stTxt}</b><small>${esc(m.text)||esc(g.text)||'&nbsp;'}</small></button>`;
      }).join('')}</div></div>`;
  }).join('');
}

function toggleSzenTl(i,el){if(el.open)openSzen.add(i);else openSzen.delete(i);}
function renderSzen(){
  if(!S||!G)return;
  const a=S.szenario.index,aktStep=S.szenario.schritt;
  $('szen').innerHTML=(G.szenarien.length?'':'<div class="card dim">Keine Szenarien in der Konfiguration.</div>')+
    G.szenarien.map((s,i)=>{
      const run=a===i,op=run||openSzen.has(i);
      const tl=(s.liste||[]).map((st,k)=>{
        const cls=run?(k<aktStep?'done':(k===aktStep?'next':'')):'';
        return `<li class="${cls}"><code>${fmt(st.t)}</code> · ${esc(schrittText(st))}</li>`;
      }).join('');
      return `<div class="card" style="${run?'border-color:var(--red)':''}">
        <h3><span class="sp">${run?'▶ ':''}${esc(s.name)}</span>
          <span class="tag">${s.schritte} Schritt${s.schritte==1?'':'e'} · ${fmt(s.dauer)}</span>
          ${run?`<button class="btn sm y" onclick="cmd({c:'szenstop'})">Stopp</button>`:`<button class="btn sm r" onclick="szStart(${i})">Start</button>`}
        </h3>
        <div class="dim">${esc(s.beschreibung)}</div>
        ${tl?`<details ${op?'open':''} ontoggle="toggleSzenTl(${i},this)" style="margin-top:6px"><summary>Ablauf (${s.schritte} Schritte)</summary><ul class="tl">${tl}</ul></details>`:''}
      </div>`;
    }).join('');
}
function szStart(i){if(confirm('Szenario starten? Die Anlage wird vorher zurückgesetzt (Kaltstart).'))cmd({c:'szen',i});}

function renderSys(){
  const akt=S.stoerungen.filter(x=>!x.mg).map(x=>x.t1);
  const cnt=$('sysCnt');cnt.textContent=akt.length+' aktiv';cnt.classList.toggle('hide',!akt.length);
  cnt.className='tag '+(akt.length?'y':'hide');
  if(akt.length)$('sysDet').open=true;
  $('sysq').innerHTML=SYSQ.map(t=>{const on=akt.includes(t);
    return `<button class="btn sm ${on?'y':''}" data-t="${esc(t)}" onclick="sysT(this,${on?0:1})">${esc(t)}</button>`;}).join('');
  $('syslist').innerHTML=akt.filter(t=>!SYSQ.includes(t)).map(t=>
    `<div class="row"><span class="sp">${esc(t)}</span><button class="btn sm" data-t="${esc(t)}" onclick="sysT(this,0)">beheben</button></div>`).join('');
}

function logKat(t){
  if(/\(FAT\)|\(FBF|\bFBF (auf|ab)geschlossen/.test(t))return ['fw',/\(FAT\)/.test(t)?'FAT':'FBF'];
  if(/ERSTMELDUNG|Folgemeldung|ÜE ausgelöst|Löschanlage ausgelöst/.test(t))return ['al','ALARM'];
  if(/Störung|abgeschaltet|ACHTUNG|Hinweis/.test(t))return ['st','INFO'];
  return ['sy','SYS'];
}
function setLogFilter(f){logFilter=f;renderLog();}
function renderLog(){
  const pills=[['all','Alle'],['al','Alarme'],['fw','Trupp (FAT/FBF)'],['st','Störungen']];
  $('logPills').innerHTML=pills.map(([k,l])=>`<button class="pill ${logFilter===k?'act':''}" onclick="setLogFilter('${k}')">${l}</button>`).join('');
  const items=LOG.slice().reverse().filter(l=>{
    if(logFilter==='all')return true;
    return logKat(l.text)[0]===logFilter;
  });
  $('log').innerHTML=items.length?items.map(l=>{
    const [cls, badge]=logKat(l.text);
    return `<div class="lrow ${cls}"><span class="zt">${l.zeit}</span><span class="lb">${badge}</span><span>${esc(l.text)}</span></div>`;
  }).join(''):'<div class="dim">Keine Einträge für diesen Filter.</div>';
}
function dlLog(){
  const t='FATbox-Protokoll – '+S.objekt+'\n\n'+LOG.slice().reverse().map(l=>l.zeit+'  '+l.text).join('\n');
  const a=document.createElement('a');a.href=URL.createObjectURL(new Blob([t],{type:'text/plain'}));
  a.download='fatbox-protokoll.txt';a.click();
}

function fillQuickForm(o){
  $('cfObj').value=o.objekt||'';
  $('cfAdr').value=o.adresse||'';
  const e=o.einstellungen||{},w=o.wlan||{};
  $('cfFat').value=e.fatText==='gruppe'?'gruppe':'melder';
  $('cfVol').value=e.lautstaerke??60;
  $('cfKey').checked=e.fbfSchluessel!==false;
  $('cfZl').checked=e.ausbilderZeile!==false;
  $('cfPin').value=e.webPin||'';
  $('cfSsid').value=w.ssid||'';
  $('cfPass').value=w.passwort??'feuerwehr112';
}
async function cfgLoad(){
  const r=await api('/api/config',{cache:'no-store'});if(!r.ok)return;const t=await r.text();
  try{const o=JSON.parse(t);$('cfg').value=JSON.stringify(o,null,2);fillQuickForm(o);}
  catch(e){$('cfg').value=t;}
  $('cfgmsg').textContent='';
}
async function saveJsonText(t){
  const r=await api('/api/config',{method:'POST',headers:{'Content-Type':'application/json'},body:t});
  const msg=await r.text();
  $('cfgmsg').textContent=(r.ok?'✔ ':'✘ ')+msg;
  toast(msg,r.ok?'ok':'err');
  if(r.ok){$('cfg').value=t;rev=-1;poll();}
}
async function cfgQuickSave(){
  if(!$('cfg').value)await cfgLoad();
  let o;try{o=JSON.parse($('cfg').value);}catch(e){toast('JSON im Editor ist fehlerhaft: '+e.message,'err');return;}
  o.objekt=$('cfObj').value.trim()||'Übungsobjekt';
  o.adresse=$('cfAdr').value.trim();
  o.wlan={ssid:$('cfSsid').value.trim(),passwort:$('cfPass').value};
  o.einstellungen=Object.assign({},o.einstellungen,{
    lautstaerke:Math.max(0,Math.min(100,parseInt($('cfVol').value,10)||60)),
    fbfSchluessel:$('cfKey').checked,
    fatText:$('cfFat').value,
    ausbilderZeile:$('cfZl').checked,
    webPin:$('cfPin').value.trim()
  });
  if(!confirm('Einstellungen speichern? Die Anlage führt dabei einen Kaltstart aus.'))return;
  await saveJsonText(JSON.stringify(o,null,2));
}
async function cfgSave(){
  const t=$('cfg').value;
  let o;try{o=JSON.parse(t);}catch(e){$('cfgmsg').textContent='JSON-Fehler: '+e.message;toast('JSON-Fehler: '+e.message,'err');return;}
  if(!confirm('Konfiguration speichern? Die Anlage wird zurückgesetzt.'))return;
  fillQuickForm(o);
  await saveJsonText(JSON.stringify(o,null,2));
}
async function cfgExport(){
  if(!$('cfg').value)await cfgLoad();
  if(!$('cfg').value)return;
  const slug=((S&&S.objekt)||'fatbox').toLowerCase().replace(/[^a-z0-9äöüß]+/gi,'-').replace(/^-|-$/g,'');
  const a=document.createElement('a');
  a.href=URL.createObjectURL(new Blob([$('cfg').value],{type:'application/json'}));
  a.download=`fatbox-${slug||'konfig'}.json`;a.click();
}
function cfgImport(inp){
  const f=inp.files&&inp.files[0];if(!f)return;
  const rd=new FileReader();
  rd.onload=()=>{
    try{const o=JSON.parse(rd.result);$('cfg').value=JSON.stringify(o,null,2);fillQuickForm(o);
      toast('Datei geladen – zum Aktivieren auf „JSON speichern“ tippen','ok',3800);}
    catch(e){toast('Ungültige JSON-Datei: '+e.message,'err',4000);}
    inp.value='';
  };
  rd.readAsText(f);
}
async function cfgDef(){
  if(!confirm('Standardkonfiguration (Schule am Lindenhof) wiederherstellen?'))return;
  const r=await api('/api/config/default',{method:'POST'});
  if(r.ok){toast('Standardkonfiguration geladen','ok');await cfgLoad();rev=-1;poll();}
}
function neustart(){if(confirm('FATbox (FAT/Zentrale) neu starten?')){api('/api/restart',{method:'POST'});toast('FATbox startet neu …');}}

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
