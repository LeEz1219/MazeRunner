// Run the standalone download via file:// in an offline Chromium context.
const assert = require('node:assert/strict');
const {pathToFileURL} = require('node:url');
const {mkdirSync, readFileSync} = require('node:fs');
const {chromium} = require('playwright-core');
const game = pathToFileURL(process.argv[2] || 'web/MazeRunner.html').href;
const shots = 'build/web/screens';
mkdirSync(shots,{recursive:true});
const errors = [];

// Read the final composited browser screenshots, including any CSS overlays.
// No access to WebGL buffers or private game state is required.
const pngURL = png=>'data:image/png;base64,'+png.toString('base64');
async function compare(page, before, after, regions) {
  return page.evaluate(async ({urls,regions})=>{
    const [a,b] = await Promise.all(urls.map(async url=>{
      const image = new Image();
      image.src = url;
      await image.decode();
      const canvas = document.createElement('canvas');
      canvas.width = image.naturalWidth; canvas.height = image.naturalHeight;
      const ctx = canvas.getContext('2d');
      ctx.drawImage(image,0,0);
      return ctx.getImageData(0,0,canvas.width,canvas.height);
    }));
    if (a.width!==b.width || a.height!==b.height) throw new Error('Screenshot dimensions differ');
    return regions.map(([x0,y0,x1,y1])=>{
      if (x0<0 || x1>a.width || y0<0 || y1>a.height) throw new Error('Region outside screenshot');
      let different = 0;
      for(let y=y0;y<y1;y++) for(let x=x0;x<x1;x++) {
        const i=(y*a.width+x)*4;
        for (let c=0;c<4;c++) {
          if (Math.abs(a.data[i+c]-b.data[i+c])>6) { different++; break; }
        }
      }
      return different/((x1-x0)*(y1-y0));
    });
  },{urls:[before,after].map(pngURL),regions});
}

// Fixed portions of the Ubuntu 1280×960 screenshots. Maze corridors vary
// with seed, but every 31×21 maze has the same raised northern wall.
async function checkUbuntu(page, screenshot, name) {
  const reference = readFileSync('artifacts/screenshots/'+name+'.png');
  const regions = {
    setup:[[0,0,1280,960]],
    hud:[[32,23,200,56],[32,899,1240,940],[60,140,1220,175]],
    pause:[[370,290,915,425]],
    result:[[370,290,915,377],[380,520,910,755]]
  }[name];
  const mismatch = await compare(page,reference,screenshot,regions);
  console.log('Ubuntu '+name+' pixel differences',mismatch.map(v=>(100*v).toFixed(4)+'%'));
  const tolerance = name==='setup' ? .0001 : .01;
  mismatch.forEach((v,i)=>assert(v<=tolerance,name+' region '+regions[i]+' differs from Ubuntu'));
}

// Before the first move, no route is active. Only the sprites and the
// knight's ring may introduce colored pixels. Geometry.cpp uses neutral
// stone values 0.36–0.42 with a 1.18 multiplier on the cap, i.e. 108–126.
async function checkPlayfield(page, screenshot, region) {
  const stats = await page.evaluate(async ({url,region})=>{
    const image = new Image();
    image.src = url;
    await image.decode();
    const canvas = document.createElement('canvas');
    canvas.width = image.naturalWidth; canvas.height = image.naturalHeight;
    const ctx = canvas.getContext('2d');
    ctx.drawImage(image,0,0);
    const [x,y,right,bottom] = region;
    const {data} = ctx.getImageData(x,y,right-x,bottom-y);
    let floor=0, caps=0, colored=0;
    for (let i=0;i<data.length;i+=4) {
      const r=data[i], g=data[i+1], b=data[i+2];
      if (r!==g || g!==b) colored++;
      else if (r===0) floor++;
      else if (r>=107 && r<=127) caps++;
    }
    const pixels = data.length/4;
    return {floor:floor/pixels,caps:caps/pixels,colored:colored/pixels};
  },{url:pngURL(screenshot),region});
  console.log('Playfield pixel fractions',stats);
  assert(stats.floor>.25,'Expected solid black corridors');
  assert(stats.caps>.23,'Expected the neutral gray wall caps from the Ubuntu renderer');
  assert(stats.colored<.015,'Unexpected tint or colored glow over the maze');
}

async function screen(browser, touch) {
  const context = await browser.newContext({
    offline:true, viewport:touch?{width:390,height:844}:{width:1280,height:960},
    hasTouch:touch,isMobile:touch,deviceScaleFactor:1,reducedMotion:'reduce'
  });
  const page = await context.newPage();
  page.setDefaultTimeout(15000);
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
  const started = async ()=>{
    await visible('game'); await wait('hint','right');
    await page.evaluate(()=>new Promise(resolve=>requestAnimationFrame(()=>requestAnimationFrame(()=>resolve()))));
  };
  const quit = async ()=>{
    await click('quit'); await visible('exitDialog'); await click('return'); await visible('setup');
  };
  await page.goto(game);
  await page.evaluate(async()=>{await document.fonts.ready;});
  await visible('setup');
  assert.equal(await page.locator('#titleScreen').count(),0);
  if (!touch) {
    await checkUbuntu(page,await shot('ubuntu'),'setup');
    await key('Enter'); await started();
    const hud = await shot('hud');
    await checkUbuntu(page,hud,'hud');
    await checkPlayfield(page,hud,[0,120,1280,885]);
    await key('Escape'); await wait('outcome','paused');
    await checkUbuntu(page,await shot('ubuntu-pause'),'pause');
    await click('change');
    await page.setViewportSize({width:1440,height:900});
  }
  await shot('setup');
  assert.equal(await page.inputValue('#width'),'31');
  assert.equal(await page.inputValue('#height'),'21');
  assert.equal(await page.inputValue('#count'),'5');
  await click('how');
  await visible('instructions');
  await shot('help');
  await click('gotIt');
  await click('exit'); await visible('exitDialog');
  await click('return'); await visible('setup');
  if (touch) {
    await click('enter'); await started();
    const {x,y,width,height} = await page.locator('#board').boundingBox();
    // Sample the maze center, excluding the empty margins on tall displays.
    const half = Math.min(.2*height,.25*width);
    const center = [x,y+height/2-half,x+width,y+height/2+half].map(Math.round);
    await checkPlayfield(page,await shot('portrait'),center);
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
  await click('enter'); await started();
  const board = await shot('board');
  if (touch) {
    await click('plus'); assert(await page.isEnabled('#minus'));
    await shot('zoom');
    await click('minus'); assert(await page.isDisabled('#minus'));
    await click('plus'); await click('fit'); assert(await page.isDisabled('#minus'));
  } else {
    const field = [[0,120,1440,820]];
    await key('Equal');
    const [zoomed] = await compare(page,board,await shot('zoom'),field);
    assert(zoomed>.2,'Zoom key should magnify the playfield');
    await key('Home');
    const [reset] = await compare(page,board,await page.screenshot(),field);
    assert(reset<.01,'Home should restore the full maze');
  }
  if (touch) await page.tap('[data-dir="Right"]');
  else { await key('ArrowLeft'); await wait('hint','right'); await key('d'); }
  await wait('hint','hunting');
  assert.match(await get('steps'),/^1 STEP/i);
  if (touch) await click('pauseBtn'); else await key('Escape');
  await visible('result'); await wait('outcome','paused');
  await shot('pause');
  assert(await page.isHidden('#again'));
  assert.match(await get('record'),/1 step$/i);
  const paused = await get('record');
  await page.waitForTimeout(300);
  assert.equal(await get('record'),paused);
  if (touch) await click('resume'); else await key('Escape');
  await page.locator('#result').waitFor({state:'hidden'});
  if (touch) await click('auto'); else await key('g');
  assert.equal(await page.getAttribute('#auto','aria-pressed'),'true');
  await shot('auto');
  await click('pauseBtn'); await click('change');
  await set('width',5); await set('height',5); await seed(0);
  await page.locator('#levels button').last().click();
  for(let i=0;i<5;i++) await click('more');
  await click('enter'); await started(); await key('ArrowRight');
  await wait('outcome','caught');
  await click('again'); await started();
  await click('pauseBtn'); await click('change');
  for(let i=0;i<10;i++) await click('less');
  if (!touch) await page.setViewportSize({width:1280,height:960});
  await set('width',11); await set('height',11);
  await click('enter'); await started(); await click('auto');
  await wait('outcome','escaped');
  const win = await shot('win');
  if (!touch) await checkUbuntu(page,win,'result');
  if (touch) await quit(); else await click('change');
  if (!touch) {
    await set('width',33); await set('height',33); await click('enter'); await started();
    await page.evaluate(()=>window.dispatchEvent(new Event('blur')));
    await wait('outcome','paused'); await click('resume');
    await page.keyboard.down('ArrowRight');
    await page.waitForTimeout(300);
    await page.keyboard.up('ArrowRight');
    await click('pauseBtn'); await quit();
  }
  assert.deepEqual(errors,[]);
  await context.close();
  console.log(touch?'Touch':'Keyboard','PASS: offline startup, options, movement, zoom, pause, auto-solve, play again, capture, escape');
}
(async()=>{
  const browser = await chromium.launch({
    executablePath: process.env.CHROME_BIN || '/usr/bin/google-chrome',
    args:['--enable-unsafe-swiftshader']
  });
  try { await screen(browser,false); await screen(browser,true); }
  finally { await browser.close(); }
})().catch(e=>{console.error(e); process.exitCode=1;});
