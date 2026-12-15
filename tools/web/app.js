// FATbox Web-Version: FAT und FBF laufen als WebAssembly (unveränderte Firmware aus src/)
// nebeneinander im Browser. Diese Datei taktet beide Geräte, zeichnet die Displays,
// verbindet sie wie per ESP-NOW-Funk und bindet die Ausbilder-Seite der Zentrale ein.
'use strict';

const TAKT_MS = 5;                 // wie im PC-Simulator: loop() alle 5 ms
const SPEICHER = 'fatbox-web-fs';  // LittleFS-Inhalt (Konfiguration, Profile) im Browser
const FAT_ID = 1, FBF_ID = 2;

let audio = null;
let tonAn = localStorage.getItem('fatbox-web-ton') !== '0';

class Geraet {
  constructor(modul, canvas, id) {
    this.m = modul;
    this.id = id;
    this.canvas = canvas;
    this.ctx = canvas.getContext('2d');
    this.bild = this.ctx.createImageData(320, 240);
    this.hell = -1;
    this.rx = modul._web_rx_buffer();
    this.touchEinrichten();
  }

  start() {
    this.m._web_setup();
    this.basis = this.m._web_millis();
  }

  // Einen Takt ausführen, falls das Gerät hinter der Sollzeit (ms seit Start) liegt
  takt(soll) {
    if (this.m._web_millis() >= this.basis + soll) return false;
    this.m._web_tick(TAKT_MS);
    return true;
  }

  // Gesendete Funkpakete an das andere Gerät weiterreichen
  funkAn(ziel) {
    const n = this.m._web_sent_count();
    for (let i = 0; i < n; i++) {
      const p = this.m._web_sent_data(i), len = this.m._web_sent_len(i);
      ziel.m.HEAPU8.set(this.m.HEAPU8.subarray(p, p + len), ziel.rx);
      ziel.m._web_receive(len, this.id);
    }
    if (n) this.m._web_sent_clear();
  }

  zeichnen() {
    const p = this.m._web_framebuffer() >> 1;
    const fb = this.m.HEAPU16.subarray(p, p + 320 * 240);
    const d = this.bild.data;
    for (let i = 0, j = 0; i < fb.length; i++, j += 4) {
      const v = fb[i];
      d[j] = ((v >> 11) * 527 + 23) >> 6;
      d[j + 1] = (((v >> 5) & 63) * 259 + 33) >> 6;
      d[j + 2] = ((v & 31) * 527 + 23) >> 6;
      d[j + 3] = 255;
    }
    this.ctx.putImageData(this.bild, 0, 0);
    const h = this.m._web_helligkeit();
    if (h !== this.hell) {
      this.hell = h;
      this.canvas.style.filter = h >= 250 ? '' : `brightness(${Math.max(0.12, h / 255).toFixed(2)})`;
    }
  }

  touchEinrichten() {
    const pos = (e) => {
      const r = this.canvas.getBoundingClientRect();
      const x = Math.round((e.clientX - r.left) / r.width * 320);
      const y = Math.round((e.clientY - r.top) / r.height * 240);
      return [Math.min(319, Math.max(0, x)), Math.min(239, Math.max(0, y))];
    };
    // Ein kurzes Antippen mindestens 150 ms halten, damit die Touch-Entprellung
    // der Firmware es wie einen Finger auf dem echten Display erkennt.
    let aktiv = false, seit = 0;
    this.canvas.addEventListener('pointerdown', (e) => {
      aktiv = true;
      seit = performance.now();
      this.canvas.setPointerCapture(e.pointerId);
      this.m._web_touch(1, ...pos(e));
      e.preventDefault();
    });
    this.canvas.addEventListener('pointermove', (e) => { if (aktiv) this.m._web_touch(1, ...pos(e)); });
    const los = (e) => {
      if (!aktiv) return;
      aktiv = false;
      const p = pos(e);
      const rest = 150 - (performance.now() - seit);
      if (rest > 0) setTimeout(() => { if (!aktiv) this.m._web_touch(0, ...p); }, rest);
      else this.m._web_touch(0, ...p);
    };
    this.canvas.addEventListener('pointerup', los);
    this.canvas.addEventListener('pointercancel', los);
    this.canvas.addEventListener('contextmenu', (e) => e.preventDefault());
  }

  // Ton: Rechteckton wie am Lautsprecher des CYD (PWM), Lautstärke aus dem Tastverhältnis
  tonEinrichten(ctx) {
    this.osc = ctx.createOscillator();
    this.osc.type = 'square';
    this.gain = ctx.createGain();
    this.gain.gain.value = 0;
    this.osc.connect(this.gain).connect(ctx.destination);
    this.osc.start();
    this.letzterTon = -1;
  }

  tonAbtasten(zeit) {
    if (!this.osc) return;
    const hz = tonAn ? this.m._web_ton_hz() : 0;
    const duty = this.m._web_ton_duty();
    const key = hz ? hz * 1024 + duty : 0;
    if (key === this.letzterTon) return;
    this.letzterTon = key;
    if (hz) this.osc.frequency.setValueAtTime(hz, zeit);
    this.gain.gain.setValueAtTime(hz ? Math.min(1, duty / 512) * 0.25 : 0, zeit);
  }
}

let fat, fbf;

// ---- Ausbilder-Seite: fetch() der Seite landet direkt in der Zentrale ----
function http(method, url, opt) {
  const u = new URL(url, 'http://fatbox.local/');
  let body = '', form = 0;
  if (opt && opt.body != null) {
    if (typeof opt.body === 'string') body = opt.body;
    else { body = String(opt.body); form = 1; }
  }
  const pin = (opt && opt.headers && (opt.headers['X-Pin'] || opt.headers['x-pin'])) || '';
  const roh = fat.m.ccall('web_http', 'string',
    ['string', 'string', 'string', 'string', 'number', 'string'],
    [method, u.pathname, u.search.replace(/^\?/, ''), body, form, pin]);
  const a = roh.indexOf('\n'), b = roh.indexOf('\n', a + 1);
  return { status: +roh.slice(0, a), typ: roh.slice(a + 1, b), text: roh.slice(b + 1) };
}

function speichern() {
  try { localStorage.setItem(SPEICHER, fat.m.ccall('web_fs_dump', 'string', [], [])); } catch (e) {}
}

window.fatboxFetch = (url, opt) => {
  const method = ((opt && opt.method) || 'GET').toUpperCase();
  const pfad = new URL(url, 'http://fatbox.local/').pathname;
  if (pfad === '/api/restart') {
    setTimeout(() => location.reload(), 600);
    return Promise.resolve(new Response('Neustart', { status: 200 }));
  }
  const r = http(method, url, opt);
  if (method === 'POST') speichern();
  const leer = r.status === 204 || r.status === 304;
  return Promise.resolve(new Response(leer ? null : r.text,
    { status: r.status, headers: { 'Content-Type': r.typ } }));
};

function ausbilderLaden() {
  const html = http('GET', '/').text;
  const shim = '<script>window.fetch=(u,o)=>parent.fatboxFetch(u,o);</' + 'script>';
  document.getElementById('ausbilder').srcdoc = html.replace(/<head>/i, '<head>' + shim);
}

// ---- Kopf- und Fußzeile aus dem Zustand der Zentrale ----
let stamm = null, configRev = -1;
function statusAktualisieren() {
  let s;
  try { s = JSON.parse(http('GET', '/api/state?log=999999999').text); } catch (e) { return; }
  if (s.configRev !== configRev) {
    configRev = s.configRev;
    try { stamm = JSON.parse(http('GET', '/api/stamm').text); } catch (e) { stamm = null; }
  }
  document.getElementById('objekt').textContent = s.objekt || '';
  const p = [];
  if (s.feuer && s.feuer.length) p.push(['r', 'Brand ' + s.feuer.length]);
  if (s.ueAusgeloest) p.push(['r', 'ÜE ausgelöst']);
  if (s.hupen) p.push(['r', 'Hupen']);
  if (s.st && s.st.length) p.push(['y', 'Störung ' + s.st.length]);
  if (s.feuer && s.feuer.length && !s.summerAb) p.push(['y', 'FAT-Summer']);
  if (!p.length) p.push(['g', 'Normalbetrieb']);
  document.getElementById('pills').innerHTML =
    p.map(([c, t]) => `<span class="pill ${c}">● ${t}</span>`).join('');

  const sz = s.szenario || {};
  const liste = (stamm && stamm.szenarien) || [];
  const txt = document.getElementById('szText'), bar = document.getElementById('szBar');
  const zeit = document.getElementById('szZeit');
  if (sz.index >= 0 && liste[sz.index]) {
    const z = liste[sz.index];
    const mmss = (t) => Math.floor(t / 60) + ':' + String(t % 60).padStart(2, '0');
    txt.textContent = (sz.pause ? '⏸ ' : '▶ ') + 'Szenario „' + z.name + '“ · Schritt ' +
      Math.min(sz.schritt, z.schritte) + ' von ' + z.schritte;
    bar.style.width = (z.dauer ? Math.min(100, sz.laufzeit / z.dauer * 100) : 100) + '%';
    zeit.textContent = mmss(sz.laufzeit) + ' / ' + mmss(z.dauer);
  } else {
    txt.textContent = 'Kein Szenario aktiv';
    bar.style.width = '0';
    zeit.textContent = '';
  }
}

// ---- Hauptschleife: beide Geräte im 5-ms-Takt, dazwischen Funk und Ton ----
let t0 = 0, soll = 0;
function schleife(jetzt) {
  // höchstens 250 ms nachholen (z. B. nach Wechsel in einen anderen Tab)
  soll = Math.min(jetzt - t0, soll + 250);
  const audioBasis = audio ? audio.currentTime + 0.05 : 0;
  let schritt = 0;
  for (;;) {
    const a = fat.takt(soll), b = fbf.takt(soll);
    if (!a && !b) break;
    fat.funkAn(fbf);
    fbf.funkAn(fat);
    if (audio) {
      const z = audioBasis + (schritt++ * TAKT_MS) / 1000;
      fat.tonAbtasten(z);
      fbf.tonAbtasten(z);
    }
  }
  fat.zeichnen();
  fbf.zeichnen();
  requestAnimationFrame(schleife);
}

async function init() {
  const [mFat, mFbf] = await Promise.all([FatModul(), FbfModul()]);
  fat = new Geraet(mFat, document.getElementById('fat'), FAT_ID);
  fbf = new Geraet(mFbf, document.getElementById('fbf'), FBF_ID);
  const gespeichert = localStorage.getItem(SPEICHER);
  if (gespeichert) fat.m.ccall('web_fs_load', null, ['string'], [gespeichert]);
  fat.start();
  fbf.start();
  ausbilderLaden();
  t0 = performance.now();
  requestAnimationFrame(schleife);
  statusAktualisieren();
  setInterval(statusAktualisieren, 1000);

  const btn = document.getElementById('startBtn');
  btn.disabled = false;
  btn.textContent = 'Übung starten';
  btn.onclick = () => {
    try {
      audio = new (window.AudioContext || window.webkitAudioContext)();
      fat.tonEinrichten(audio);
      fbf.tonEinrichten(audio);
    } catch (e) { audio = null; }
    document.getElementById('start').remove();
  };
}

document.getElementById('ausbilderBtn').onclick = () => {
  const d = document.getElementById('drawer');
  d.classList.toggle('offen');
  document.getElementById('ausbilderBtn').textContent = d.classList.contains('offen') ? 'Ausbilder ◂' : 'Ausbilder ▸';
};
const tonBtn = document.getElementById('tonBtn');
tonBtn.textContent = tonAn ? '🔊' : '🔇';
tonBtn.onclick = () => {
  tonAn = !tonAn;
  localStorage.setItem('fatbox-web-ton', tonAn ? '1' : '0');
  tonBtn.textContent = tonAn ? '🔊' : '🔇';
};
document.getElementById('vollBtn').onclick = () => {
  if (document.fullscreenElement) document.exitFullscreen();
  else if (document.documentElement.requestFullscreen) document.documentElement.requestFullscreen().catch(() => {});
};

init();
