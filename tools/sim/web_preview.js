#!/usr/bin/env node
// FATbox-Simulator: Vorschau der Ausbilder-Web-Oberfläche.
//
// Liefert die eingebettete Seite aus src/fat/web_page.h zusammen mit dem vom
// Simulator gespeicherten Zustand (build/sim/state.json) über einen lokalen
// HTTP-Server aus und macht mit Playwright Screenshots in Handygröße.
//
//   node tools/sim/web_preview.js [Ausgabeordner]
const http = require('http');
const fs = require('fs');
const path = require('path');
const { chromium } = require('playwright');

const ROOT = path.resolve(__dirname, '../..');
const SIM = path.join(ROOT, 'build', 'sim');
const OUT = process.argv[2] ? path.resolve(process.argv[2]) : path.join(ROOT, 'docs', 'img');

const src = fs.readFileSync(path.join(ROOT, 'src', 'fat', 'web_page.h'), 'utf8');
const PAGE = src.split('R"html(')[1].split(')html"')[0];
const hdr = fs.readFileSync(path.join(ROOT, 'src', 'common', 'fatbox.h'), 'utf8');
const verMatch = hdr.match(/#define\s+FATBOX_VERSION\s+"([^"]+)"/);
const VERSION = verMatch ? verMatch[1] : '1.3.0';
const FLASHER = fs.readFileSync(path.join(ROOT, 'tools', 'flasher', 'index.html'));
const INFO = JSON.stringify({
  version: VERSION,
  envs: ['fat', 'fat_rot', 'fbf', 'fbf_norm', 'fat_st7789', 'fat_st7789_rot', 'fbf_st7789', 'fbf_st7789_norm'],
});
const STATE = fs.readFileSync(path.join(SIM, 'state.json'));
const CONFIG = fs.readFileSync(path.join(SIM, 'config.json'));
const STAMM = fs.readFileSync(path.join(SIM, 'stamm.json'));
const PROFILES = fs.existsSync(path.join(SIM, 'profiles.json'))
  ? fs.readFileSync(path.join(SIM, 'profiles.json'))
  : '{"vorlagen":[],"profile":[]}';

const server = http.createServer((req, res) => {
  req.resume();
  let body = PAGE, type = 'text/html; charset=utf-8';
  if (req.url.startsWith('/flasher')) {
    body = FLASHER;
    type = 'text/html; charset=utf-8';
  } else if (req.url.startsWith('/manifests/info.json')) {
    body = INFO;
    type = 'application/json';
  } else if (req.url.startsWith('/api/stamm')) {
    body = STAMM;
    type = 'application/json';
  } else if (req.url.startsWith('/api/profiles')) {
    body = PROFILES;
    type = 'application/json';
  } else if (req.url.startsWith('/api/state') || req.url.startsWith('/api/cmd')) {
    body = STATE;
    type = 'application/json';
  } else if (req.url.startsWith('/api/config')) {
    body = CONFIG;
    type = 'application/json';
  }
  res.writeHead(200, { 'Content-Type': type });
  res.end(body);
});

server.listen(0, '127.0.0.1', async () => {
  const url = `http://127.0.0.1:${server.address().port}/`;
  fs.mkdirSync(OUT, { recursive: true });
  const browser = await chromium.launch();
  const page = await browser.newPage({ viewport: { width: 390, height: 920 }, deviceScaleFactor: 2 });
  const errors = [];
  page.on('pageerror', (e) => errors.push(String(e)));
  await page.goto(url);
  await page.waitForSelector('#grp .card', { state: 'attached' });
  await page.waitForFunction(() => document.getElementById('lcd').textContent.length > 0);
  await page.screenshot({ path: path.join(OUT, 'web_0_live.png') });

  // Ton-Popover + Zentralenstörungen aufgeklappt (web_3_bedienung.png)
  await page.evaluate(() => { document.getElementById('sysDet').open = true; });
  await page.click('#sndBtn');
  await page.waitForTimeout(150);
  await page.screenshot({ path: path.join(OUT, 'web_3_bedienung.png') });
  await page.click('header h1');

  await page.click('nav button[data-t=melder]');
  await page.evaluate(() => setMFilter('act'));
  await page.waitForTimeout(150);
  await page.screenshot({ path: path.join(OUT, 'web_1_melder.png') });

  await page.click('nav button[data-t=szen]');
  await page.evaluate(() => { const d = document.querySelector('#szen details'); if (d) d.open = true; });
  await page.waitForTimeout(150);
  await page.screenshot({ path: path.join(OUT, 'web_2_szenarien.png') });

  // Szenarien-Editor kurz durchklicken (auf Fehlerfreiheit prüfen) + Baukasten-Screenshot
  await page.click('#szen .card button[title="Szenario bearbeiten"]');
  await page.click('#szEd button:has-text("+ Schritt")');
  await page.selectOption('#szSteps .stepbox:last-child select', 'systemstoerung');
  await page.evaluate(() => window.scrollTo(0, 0));
  await page.waitForTimeout(100);
  await page.screenshot({ path: path.join(OUT, 'web_6_baukasten.png') });
  await page.click('#szEd button:has-text("Abbrechen")');

  await page.click('nav button[data-t=log]');
  await page.waitForTimeout(200);
  await page.screenshot({ path: path.join(OUT, 'web_4_protokoll.png') });

  await page.click('nav button[data-t=cfg]');
  await page.waitForSelector('#vorlagen .vbtn');
  await page.waitForTimeout(200);
  await page.screenshot({ path: path.join(OUT, 'web_5_konfig.png') });

  // Gruppen-Editor & Experten-Prüfung durchklicken
  await page.click('#mgEdDet summary');
  await page.click('#mgEdDet button:has-text("+ Neue Meldergruppe")');
  await page.click('#mgForm button:has-text("Abbrechen")');
  await page.click('#cfgExpDet summary');
  await page.click('#cfgExpDet button:has-text("Formatieren")');

  // Browser-Web-Flasher (web_flasher.png)
  const p2 = await browser.newPage({ viewport: { width: 760, height: 700 }, deviceScaleFactor: 2 });
  p2.on('pageerror', (e) => errors.push('flasher: ' + String(e)));
  await p2.route('https://**', (r) => r.abort());
  await p2.addInitScript(() => {
    if (!('serial' in navigator)) Object.defineProperty(navigator, 'serial', { value: {} });
  });
  await p2.goto(url + 'flasher');
  await p2.waitForFunction((v) => document.getElementById('ver')?.textContent === 'v' + v, VERSION);
  await p2.waitForTimeout(100);
  await p2.screenshot({ path: path.join(OUT, 'web_flasher.png'), fullPage: true });

  await browser.close();
  server.close();
  console.log('Web-Vorschau gespeichert in', OUT, '| JS-Fehler:', errors.length ? errors : 'keine');
  if (errors.length) process.exitCode = 1;
});
