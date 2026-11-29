// Exercise the shipped classic-script bootstrap in a headless browser, never the desktop.
import assert from 'node:assert/strict';
import { access, mkdir, writeFile, readFile } from 'node:fs/promises';
import { dirname, resolve } from 'node:path';
import { fileURLToPath, pathToFileURL } from 'node:url';
import { chromium } from 'playwright-core';

const work=dirname(fileURLToPath(import.meta.url)), root=dirname(work);
const artifacts=resolve(work,'internal/offline-qa');
await mkdir(artifacts,{recursive:true});
const candidates=[process.env.SF_HELP_BROWSER,
  'C:/Program Files (x86)/Microsoft/Edge/Application/msedge.exe',
  'C:/Program Files/Google/Chrome/Application/chrome.exe'].filter(Boolean);
let executablePath;
for(const candidate of candidates)try{await access(candidate);executablePath=candidate;break;}catch{}
assert.ok(executablePath,'Install Edge/Chrome or set SF_HELP_BROWSER to a Chromium executable');
const browser=await chromium.launch({executablePath,headless:true,args:['--disable-background-networking','--no-first-run']});
const report={browser:await browser.version(),entry:'Documentation/Documentation.html',offline:true,checks:[],requests:[],errors:[]};
try {
  const context=await browser.newContext({offline:true,viewport:{width:1365,height:900},serviceWorkers:'block'});
  await context.route(/^https?:/,route=>{report.requests.push(route.request().url());return route.abort();});
  const page=await context.newPage();
  page.on('pageerror',error=>report.errors.push(String(error)));
  page.on('requestfailed',request=>{if(request.url().startsWith('file:'))report.errors.push(request.url()+': '+request.failure()?.errorText);});
  const entry=pathToFileURL(resolve(root,'Documentation/Documentation.html')).href;
  const open=async(locale,id,anchor='')=>{
    await page.goto(`${entry}#/${locale}/${id}${anchor?'/'+anchor:''}`);
    await page.locator('main article').waitFor();
    assert.equal(await page.locator('html').getAttribute('lang'),locale);
  };
  const fits=async()=>{
    const overflow=await page.evaluate(()=>document.documentElement.scrollWidth>window.innerWidth+1);
    assert.equal(overflow,false,'Reader must not overflow horizontally');
  };
  for(const locale of ['en','fr']) {
    await open(locale,'welcome');
    await fits();
    await page.screenshot({path:resolve(artifacts,`${locale}-welcome-desktop.png`)});
    const expand=page.locator('.diagram-expand').first();
    await expand.click();
    await page.locator('.diagram-dialog[open]').waitFor();
    await page.keyboard.press('Escape');
    assert.equal(await page.locator('.diagram-dialog[open]').count(),0);
    assert.ok(await expand.evaluate(element=>element===document.activeElement));
    await page.locator(`article a[href="#/${locale}/quickstart/usage"]`).first().click();
    assert.ok(page.url().endsWith(`/${locale}/quickstart/usage`));
    assert.equal(await page.locator('.step-result').count(),5);
    assert.equal(await page.locator('.step-troubleshooting').count(),5);
    await page.locator('.step-troubleshooting summary').first().click();
    assert.equal(await page.locator('.step-troubleshooting[open]').count(),1);
    const image=page.locator('[data-cydoc-id="quickstart-image-1"]');
    await image.scrollIntoViewIfNeeded();
    await image.locator('[data-action="expand"]').waitFor();
    await image.hover();
    await image.locator('img').waitFor();
    assert.ok(await image.locator('img').evaluate(img=>img.complete&&img.naturalWidth>0));
    await image.locator('[data-action="expand"]').click();
    assert.ok(await image.evaluate(element=>element.classList.contains('media-expanded')));
    assert.equal(await page.evaluate(()=>document.fullscreenElement),null);
    await page.keyboard.press('Escape');
    assert.ok(!await image.evaluate(element=>element.classList.contains('media-expanded')));
    assert.ok((await page.locator('[data-print-guide]').getAttribute('href')).endsWith(`print-${locale}.html`));
    assert.equal(await page.locator('.pagination-next').getAttribute('href'),`#/${locale}/workspaces`);
    await page.screenshot({path:resolve(artifacts,`${locale}-tutorial-desktop.png`)});

    const select=page.locator('.locale-control select');
    const other=locale==='en'?'fr':'en';
    await select.selectOption(other);
    await page.waitForURL(`**#/${other}/quickstart/usage`);
    assert.equal(await page.locator('.step-result').count(),5);
    await select.selectOption(locale);
    await page.waitForURL(`**#/${locale}/quickstart/usage`);

    await page.keyboard.press('Control+k');
    await page.locator('.search-dialog[open] input[type="search"]').fill(locale==='fr'?'parallèle':'parallel');
    await page.locator('.search-results .search-result').first().waitFor();
    assert.ok((await page.locator('.search-results').textContent()).length>20);
    await page.keyboard.press('Escape');

    await open(locale,'dsp','parallel-eq');
    const graph=page.locator('[data-cydoc-id="dsp-parallel-eq"]');
    await graph.scrollIntoViewIfNeeded();
    await graph.locator('.graph-node').first().waitFor();
    assert.equal(await graph.locator('.graph-node').count(),5);
    const stage=graph.locator('.media-stage');
    assert.equal(await stage.evaluate(element=>getComputedStyle(element).touchAction),'pan-y');
    await graph.locator('.graph-text-view summary').click();
    await graph.locator('[data-graph-search]').fill(locale==='fr'?'seconde':'second');
    assert.equal(await graph.locator('.graph-node-list>li').count(),1);
    await graph.locator('[data-locate-node="eq-b"]').click();
    assert.equal(await graph.locator('[data-node="eq-b"]').getAttribute('aria-pressed'),'true');
    await graph.locator('[data-graph="explore"]').click();
    assert.equal(await stage.evaluate(element=>getComputedStyle(element).touchAction),'none');
    await page.keyboard.press('Escape');
    assert.equal(await graph.locator('[data-graph="explore"]').getAttribute('aria-pressed'),'false');
    await page.screenshot({path:resolve(artifacts,`${locale}-graph-desktop.png`)});

    await open(locale,'workspaces');
    const gallery=page.locator('[data-cydoc-id="workspaces-gallery"]');
    await gallery.scrollIntoViewIfNeeded();
    await gallery.locator('[role="tab"]').first().waitFor();
    await gallery.locator('[role="tab"]').nth(3).click();
    assert.equal(await gallery.locator('.gallery-counter').textContent(),'4 / 6');
    await fits();

    await page.setViewportSize({width:390,height:844});
    await open(locale,'quickstart','usage');await fits();
    await page.screenshot({path:resolve(artifacts,`${locale}-tutorial-mobile.png`)});
    await open(locale,'dsp','parallel-eq');await graph.scrollIntoViewIfNeeded();await graph.locator('.graph-node').first().waitFor();await fits();
    await page.screenshot({path:resolve(artifacts,`${locale}-graph-mobile.png`)});
    await open(locale,'troubleshooting','preview');await fits();
    await page.screenshot({path:resolve(artifacts,`${locale}-troubleshooting-mobile.png`)});
    await page.setViewportSize({width:1365,height:900});
    await page.goto(pathToFileURL(resolve(root,`Documentation/DocData/print-${locale}.html`)).href);
    assert.equal(await page.locator('section').count(),38);
    assert.equal(await page.locator('img').evaluateAll(images=>images.filter(i=>!i.complete||!i.naturalWidth).length),0);
    assert.equal(await page.locator('[data-cydoc-module="graph"]').count(),0);
    assert.ok((await page.locator('body').textContent()).includes(locale==='fr'?'Somme stéréo':'Stereo sum'));
    assert.equal(await page.locator('.step-troubleshooting:not([open])').count(),0);
    report.checks.push(`${locale}: local bootstrap, links/anchors, language switch, learning paths, search, tutorial outcomes, image, gallery, diagrams, graph keyboard/text mode, 390px layout, print guide`);
  }
  const packaged=resolve(work,'internal/Packagé exemple/Documentation/Documentation.html');
  try {
    await access(packaged);
    const encoded=pathToFileURL(packaged).href;
    assert.ok(encoded.includes('%C3%A9%20'));
    await page.goto(encoded+'#/fr/timeline/usage?media=timeline-image-1&note=navigator');
    await page.locator('[data-cydoc-id="timeline-image-1"] .media-stage').waitFor();
    assert.equal(await page.locator('html').getAttribute('lang'),'fr');
    assert.ok(await page.locator('[data-cydoc-id="timeline-image-1"] img').evaluate(img=>img.complete&&img.naturalWidth>0));
    report.checks.push('Installed export: encoded Unicode/space path, French contextual anchor and image annotation route');
  } catch(error) {if(error.code!=='ENOENT')throw error;}
  assert.deepEqual(report.requests,[],'No network resource should be needed');
  assert.deepEqual(report.errors,[],'No browser errors or missing local resources');
  // Compare every previously exported address, including generated SVG/code/media anchors.
  const baselinePath=resolve(work,'internal/baseline-manifest.json');
  try {
    const before=JSON.parse(await readFile(baselinePath,'utf8'));
    const after=JSON.parse(await readFile(resolve(root,'Documentation/DocData/manifest.json'),'utf8'));
    for(const old of before.pages) {
      const current=after.pages.find(p=>p.id===old.id&&p.locale===old.locale);assert.ok(current,old.id);
      const anchors=new Set([...(current.anchors||[]),...current.headings.map(h=>h.id)]);
      for(const anchor of [...(old.anchors||[]),...old.headings.map(h=>h.id)])assert.ok(anchors.has(anchor),`${old.locale}/${old.id}#${anchor}`);
      const ids=html=>[...html.matchAll(/data-cydoc-id="([^"]+)"/g)].map(m=>m[1]);
      for(const id of ids(old.html))assert.ok(ids(current.html).includes(id),`${old.id}?media=${id}`);
    }
    for(const [id,destination] of Object.entries(before.aliases||{}))assert.equal(after.aliases[id],destination,id);
    report.checks.push('All baseline pages, heading/section anchors, media IDs and aliases preserved');
  } catch(error) {if(error.code!=='ENOENT')throw error;}
  await context.close();
} finally {
  await browser.close();
  await writeFile(resolve(artifacts,'report.json'),JSON.stringify(report,null,2)+'\n');
}
console.log(JSON.stringify(report,null,2));
