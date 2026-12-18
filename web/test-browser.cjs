// Run the standalone download via file:// in an offline Chromium context.
const assert = require('node:assert/strict');
const {pathToFileURL} = require('node:url');
const {mkdirSync, readFileSync} = require('node:fs');
const {chromium} = require('playwright-core');
const game = pathToFileURL(process.argv[2] || 'web/MazeRunner.html').href;
const shots = 'build/web/screens';
mkdirSync(shots,{recursive:true});
const errors = [];

// Compare actual pixels against the Ubuntu OpenGL setup screenshot at native
// size. Allow slight color rounding and a few rasterized glyph-edge differences.
async function checkUbuntuMenu(page, screenshot) {
  const reference = readFileSync('artifacts/screenshots/setup.png');
  const images = [reference,screenshot].map(png=>'data:image/png;base64,'+png.toString('base64'));
  const mismatch = await page.evaluate(async urls=>{
    const [native,web] = await Promise.all(urls.map(async url=>{
      const image = new Image();
      image.src = url;
      await image.decode();
      if (image.naturalWidth!==1280 || image.naturalHeight!==960)
        throw new Error('Menu comparison requires 1280 × 960 images');
      const canvas = document.createElement('canvas');
      canvas.width = 1280; canvas.height = 960;
      const ctx = canvas.getContext('2d');
      ctx.drawImage(image,0,0);
      return ctx.getImageData(0,0,canvas.width,canvas.height).data;
    }));
    let different = 0;
    for (let i=0; i<native.length; i+=4) {
      for (let c=0; c<4; c++) {
        if (Math.abs(native[i+c]-web[i+c])>6) { different++; break; }
      }
    }
    return different / (native.length/4);
  },images);
  console.log('Ubuntu setup pixel difference', (100*mismatch).toFixed(4)+'%');
  assert(mismatch<=.0001,'More than 0.01% of setup pixels differ from the Ubuntu menu');
}

async function screen(browser, touch) {
  const context = await browser.newContext({
    offline:true, viewport:touch?{width:390,height:844}:{width:1280,height:960},
    hasTouch:touch,isMobile:touch,deviceScaleFactor:1,reducedMotion:'reduce'
  });
  const page = await context.newPage();
  page.setDefaultTimeout(6000);
  page.on('pageerror', e=>{console.error(e); errors.push(e.message);});
  page.on('request', r=>{if (/^https?:/.test(r.url())) errors.push(r.url());});
  const shot = name=>page.screenshot({path:shots+'/'+(touch?'mobile':'desktop')+'-'+name+'.png'});
  const click = id=>touch?page.tap('#'+id):page.click('#'+id);
  const visible = id=>page.locator('#'+id).waitFor({state:'visible'});
  const key = code=>page.keyboard.press(code);
  const get = id=>page.locator('#'+id).innerText();
  const set = (id,value)=>page.fill('#'+id,String(value));
  const seed = async value=>{
    await click('how'); await set('seed',value); await click('gotIt');
  };
  const wait = async (id,re)=>page.waitForFunction(([id,re])=>new RegExp(re,'i').test(document.getElementById(id).innerText),[id,re]);
  await page.goto(game);
  await page.evaluate(async()=>{await document.fonts.ready;});
  await visible('setup');
  assert.equal(await page.locator('#titleScreen').count(),0);
  if (!touch) {
    await checkUbuntuMenu(page,await shot('ubuntu'));
    await key('Enter');
    await visible('game'); await wait('hint','right');
    await key('Escape'); await click('change');
    await page.setViewportSize({width:1440,height:900});
  }
  await shot('setup');
  assert.equal(await page.inputValue('#width'),touch?'21':'31');
  assert.equal(await page.inputValue('#height'),touch?'31':'21');
  assert.equal(await page.inputValue('#count'),'5');
  await click('how');
  await visible('instructions');
  await shot('help');
  await click('volume');
  assert.equal(await page.getAttribute('#volume','aria-label'),'Enable sound');
  await click('volume');
  await click('gotIt');
  await click('exit'); await visible('exitDialog');
  await click('return'); await visible('setup');
  if (touch) {
    await click('enter');
    await wait('hint','right');
    await shot('portrait');
    await click('pauseBtn'); await click('change');
  }
  await set('width',4);
  assert(await page.isDisabled('#enter'));
  await set('width',31);
  assert(await page.isEnabled('#enter'));
  await set('count',5);
  await click('more');
  assert.equal(await page.inputValue('#count'),'6');
  await click('less');
  assert.equal(await page.inputValue('#count'),'5');
  for (const [i,size] of ['33','63','101'].entries()) {
    const preset = page.locator('#sizes button').nth(i);
    if (touch) await preset.tap(); else await preset.click();
    assert.equal(await page.inputValue('#width'),size);
    assert.equal(await page.inputValue('#height'),size);
  }
  for (const field of ['width','height']) {
    await click(field+'Minus');
    assert.equal(await page.inputValue('#'+field),'99');
    await click(field+'Plus');
    assert.equal(await page.inputValue('#'+field),'101');
  }
  await set('width',30); await set('height',20); await seed(42);
  await click('enter');
  await visible('game');
  await wait('hint','right');
  await shot('board');
  if (touch) await page.tap('[data-dir="Right"]');
  else { await key('ArrowLeft'); await wait('hint','right'); await key('d'); }
  await wait('hint','hunting');
  assert.match(await get('steps'),/^1 STEP/i);
  await click('plus');
  assert(await page.isEnabled('#minus'));
  await shot('zoom');
  await click('fit');
  assert(await page.isDisabled('#minus'));
  if (touch) await click('pauseBtn'); else await key('Escape');
  await visible('result'); await wait('outcome','paused');
  await shot('pause');
  assert.match(await get('record'),/1 step$/);
  const paused = await get('record');
  await page.waitForTimeout(300);
  assert.equal(await get('record'),paused);
  if (touch) await click('resume'); else await key('Escape');
  await page.locator('#result').waitFor({state:'hidden'});
  if (touch) await click('auto'); else await key('g');
  assert.equal(await page.getAttribute('#auto','aria-pressed'),'true');
  await shot('auto');
  await click('pauseBtn');
  await click('again');
  await wait('hint','right');
  await click('pauseBtn'); await click('change');
  await set('width',5); await set('height',5); await seed(0);
  await page.locator('#levels button').last().click();
  for(let i=0;i<5;i++) await click('more');
  await click('enter'); await key('ArrowRight');
  await wait('outcome','caught');
  await click('change');
  for(let i=0;i<10;i++) await click('less');
  await set('width',11); await set('height',11);
  await click('enter'); await click('auto');
  await wait('outcome','escaped'); await shot('win');
  await click('quit'); await visible('setup');
  if (!touch) {
    await set('width',33); await set('height',33); await click('enter');
    await page.evaluate(()=>window.dispatchEvent(new Event('blur')));
    await wait('outcome','paused'); await click('resume');
    await page.keyboard.down('ArrowRight');
    await page.waitForTimeout(300);
    await page.keyboard.up('ArrowRight');
    await click('pauseBtn'); await click('quit');
    await visible('setup');
  }
  assert.deepEqual(errors,[]);
  await context.close();
  console.log(touch?'Touch':'Keyboard','PASS: offline startup, options, movement, zoom, pause, auto-solve, retry, capture, escape');
}
(async()=>{
  const browser = await chromium.launch({executablePath: process.env.CHROME_BIN || '/usr/bin/google-chrome'});
  try { await screen(browser,false); await screen(browser,true); }
  finally { await browser.close(); }
})().catch(e=>{console.error(e); process.exitCode=1;});
