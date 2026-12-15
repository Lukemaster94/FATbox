// FATbox Web-Version: Rauchtest im Browser (Playwright/Chromium).
//
//   node tools/web/test.js [Ordner mit gebauter Web-Version] [Ordner für Screenshots]
//
// Startet ein Szenario über die Ausbilder-Schnittstelle, schließt das FBF per
// Feuerwehrschlüssel auf, tippt "Akustische Signale ab" und prüft den Zustand der Zentrale.
'use strict';
const http = require('http');
const fs = require('fs');
const path = require('path');
const { chromium } = require('playwright');

const root = path.resolve(process.argv[2] || 'build/web');
const shots = process.argv[3] ? path.resolve(process.argv[3]) : null;
const TYP = { '.html': 'text/html', '.js': 'text/javascript', '.wasm': 'application/wasm' };

let fehler = 0;
const check = (ok, text) => { console.log(`  ${ok ? 'OK  ' : 'FAIL'}  ${text}`); if (!ok) fehler++; };

(async () => {
  const srv = http.createServer((req, res) => {
    let p = decodeURIComponent(req.url.split('?')[0]);
    if (p.endsWith('/')) p += 'index.html';
    const f = path.join(root, p);
    if (!f.startsWith(root)) { res.writeHead(403); res.end(); return; }
    fs.readFile(f, (e, d) => {
      if (e) { res.writeHead(404); res.end(); return; }
      res.writeHead(200, { 'Content-Type': TYP[path.extname(f)] || 'application/octet-stream' });
      res.end(d);
    });
  }).listen(0);
  const url = `http://127.0.0.1:${srv.address().port}/`;

  const browser = await chromium.launch();
  const page = await browser.newPage({ viewport: { width: 1280, height: 800 } });
  const jsFehler = [];
  page.on('pageerror', (e) => jsFehler.push(e.message));

  const zustand = () => page.evaluate(() => JSON.parse(http('GET', '/api/state').text));
  const tippe = async (x, y, haltenMs = 0) => {
    const bb = await (await page.$('#fbf')).boundingBox();
    await page.mouse.move(bb.x + x / 320 * bb.width, bb.y + y / 240 * bb.height);
    await page.mouse.down();
    await page.waitForTimeout(haltenMs);
    await page.mouse.up();
    await page.waitForTimeout(800);
  };

  console.log('== Web-Version: Start');
  await page.goto(url);
  await page.waitForSelector('#startBtn:not([disabled])', { timeout: 15000 });
  await page.click('#startBtn');
  await page.waitForTimeout(1500);
  let s = await zustand();
  check(s.fbfVerbunden, 'FBF über die Funkbrücke mit der Zentrale verbunden');
  check(s.feuer.length === 0, 'Normalbetrieb nach dem Start');
  if (shots) await page.screenshot({ path: path.join(shots, 'web_tablet_1_normal.png') });

  console.log('== Szenario über die Ausbilder-Schnittstelle');
  await page.evaluate(() => fatboxFetch('/api/cmd', { method: 'POST', body: new URLSearchParams({ c: 'szen', i: '0' }) }));
  await page.waitForTimeout(1500);
  s = await zustand();
  check(s.feuer.length === 1, 'Erstmeldung nach Szenariostart');
  check(s.ueAusgeloest, 'ÜE ausgelöst');
  check(s.szenario.index === 0, 'Szenario läuft');

  console.log('== Bedienung am FBF (Touch)');
  await tippe(240, 215, 1500);   // Feuerwehrschlüssel 1,5 s halten
  s = await zustand();
  check(s.fbfAufgeschlossen, 'FBF mit Feuerwehrschlüssel aufgeschlossen');
  await tippe(80, 160);          // kurz antippen: Akustische Signale ab
  s = await zustand();
  check(s.akustikAb, "'Akustische Signale ab' über kurzes Antippen");

  console.log('== Ausbilder-Leiste');
  await page.click('#ausbilderBtn');
  await page.waitForTimeout(1500);
  const titel = await page.frameLocator('#ausbilder').locator('body').innerText();
  check(/Szenarien/.test(titel) && /Protokoll/.test(titel), 'Ausbilder-Seite der Zentrale geladen');
  if (shots) await page.screenshot({ path: path.join(shots, 'web_tablet_2_ausbilder.png') });

  console.log('== Speichern im Browser');
  await page.evaluate(() => fatboxFetch('/api/profiles', { method: 'POST', body: new URLSearchParams({ a: 'save', name: 'Rauchtest' }) }));
  await page.reload();
  await page.waitForSelector('#startBtn:not([disabled])', { timeout: 15000 });
  const profile = await page.evaluate(() => http('GET', '/api/profiles').text);
  check(/Rauchtest/.test(profile), 'Profil bleibt nach dem Neuladen erhalten');

  check(jsFehler.length === 0, 'keine JS-Fehler' + (jsFehler.length ? ': ' + jsFehler.join(' | ') : ''));
  await browser.close();
  srv.close();
  console.log(fehler ? `${fehler} PRÜFUNG(EN) FEHLGESCHLAGEN` : 'ALLE PRÜFUNGEN BESTANDEN (0 Fehler)');
  process.exit(fehler ? 1 : 0);
})().catch((e) => { console.error(e); process.exit(1); });
