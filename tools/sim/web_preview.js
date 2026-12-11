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
const STATE = fs.readFileSync(path.join(SIM, 'state.json'));
const CONFIG = fs.readFileSync(path.join(SIM, 'config.json'));
const STAMM = fs.readFileSync(path.join(SIM, 'stamm.json'));

const server = http.createServer((req, res) => {
  req.resume();
  let body = PAGE, type = 'text/html; charset=utf-8';
  if (req.url.startsWith('/api/stamm')) {
    body = STAMM;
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
  const page = await browser.newPage({ viewport: { width: 390, height: 844 }, deviceScaleFactor: 2 });
  const errors = [];
  page.on('pageerror', (e) => errors.push(String(e)));
  await page.goto(url);
  await page.waitForSelector('#grp .card', { state: 'attached' });
  await page.waitForFunction(() => document.getElementById('lcd').textContent.length > 0);
  await page.screenshot({ path: path.join(OUT, 'web_0_live.png'), fullPage: true });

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

  for (const [tab, name] of [['log', 'web_4_protokoll'], ['cfg', 'web_5_konfig']]) {
    await page.click(`nav button[data-t=${tab}]`);
    await page.waitForTimeout(200);
    await page.screenshot({ path: path.join(OUT, `${name}.png`) });
  }
  await browser.close();
  server.close();
  console.log('Web-Vorschau gespeichert in', OUT, '| JS-Fehler:', errors.length ? errors : 'keine');
  if (errors.length) process.exitCode = 1;
});
