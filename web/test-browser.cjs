// Run the standalone download via file:// in an offline Chromium context.
const assert = require('node:assert/strict');
const {pathToFileURL} = require('node:url');
const {mkdirSync} = require('node:fs');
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

// Validate the rendered maze in the center, excluding the HUD and outer margins.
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
    let dark=0, light=0, colored=0;
    for (let i=0;i<data.length;i+=4) {
      const rgb=[data[i],data[i+1],data[i+2]], value=Math.max(...rgb);
      if (value-Math.min(...rgb)>15) colored++;
      if (value<90) dark++;
      if (value>=100) light++;
    }
    const pixels=data.length/4;
    return [dark/pixels,light/pixels,colored/pixels];
  },{url:pngURL(screenshot),region});
  assert(stats[0]>.12 && stats[1]>.12 && stats[2]>.5,'Missing themed walls or floor, fractions '+stats);
}

async function screen(browser, touch) {
  const context = await browser.newContext({
    offline:true, viewport:touch?{width:390,height:844}:{width:1280,height:960},
    hasTouch:touch,isMobile:touch,deviceScaleFactor:1,reducedMotion:'reduce'
  });
  const page = await context.newPage();
  page.setDefaultTimeout(24000);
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
  const themes=['moonkeep','neon-eclipse','sakura-moon','frostwatch','ember-crown','sunken-keep'];
  const selectTheme=async i=>{
    if (touch) await page.selectOption('#theme',themes[i]);
    else await page.locator('#themeList button').nth(i).click();
    assert.equal(await page.getAttribute('body','data-theme'),themes[i]);
    await page.locator('#menu').evaluate(el=>el.decode());
  };
  assert.equal(await page.getAttribute('body','data-theme'),'moonkeep');
  assert.equal(await page.inputValue('#width'),'33');
  assert.equal(await page.inputValue('#height'),'33');
  assert.equal(await page.inputValue('#count'),'6');
  assert.equal(await page.getAttribute('#medium','aria-pressed'),'true');
  await shot('setup');
  if (!touch) {
    await key('Enter');await started();
    await key('Escape');await wait('outcome','paused');
    await click('change');
  }
  await click('how'); await visible('instructions'); await shot('help'); await click('gotIt');
  await click('exit'); await visible('exitDialog'); await click('return'); await visible('setup');
  await set('count',5); await click('more');
  assert.equal(await page.inputValue('#count'),'6');
  await click('less');assert.equal(await page.inputValue('#count'),'5');
  await set('count',11);assert(await page.isDisabled('#enter'));
  await set('count',5);assert(await page.isEnabled('#enter'));
  for (const [i,size] of ['33','63','101'].entries()) {
    const preset = page.locator('#sizes button').nth(i);
    if (touch) await preset.tap(); else await preset.click();
    assert.equal(await page.inputValue('#width'),size);
    assert.equal(await page.inputValue('#height'),size);
  }
  await click('custom');
  for (const field of ['width','height']) {
    await click(field+'Minus');assert.equal(await page.inputValue('#'+field),'99');
    await click(field+'Plus');assert.equal(await page.inputValue('#'+field),'101');
  }
  await set('width',502);assert(await page.isDisabled('#applySize'));
  await set('width',30);await set('height',30);
  await click('applySize');
  assert.equal(await page.inputValue('#width'),'31');
  assert.equal(await page.inputValue('#height'),'31');
  if (!touch) {
    await click('custom');
    for (const id of ['width','height','count']) {
      if(id==='count') await key('Escape');
      const value = await page.inputValue('#'+id);
      await click(id);await key('q');
      assert(await page.isHidden('#exitDialog'), 'Q must not quit while editing '+id);
      assert.equal(await page.inputValue('#'+id), value, 'Q must preserve '+id);
      assert(await page.isEnabled('#enter'));
    }
    await key('Escape');await key('q');await visible('exitDialog');await click('return');
  }
  await seed(42);
  let previousBoard,field;
  for(let i=0;i<themes.length;i++) {
    await selectTheme(i);
    assert.equal(await page.inputValue('#count'),'5');
    assert.equal(await page.inputValue('#width'),'31');
    assert.equal(await page.inputValue('#height'),'31');
    assert.equal(await page.getAttribute('#medium','aria-pressed'),'true');
    assert.equal(await page.locator('#roster canvas').count(),5);
    if (i===1 || i===3) {
      await click('prevLevel');assert.equal(await get('levelLabel'),'LOW');
      await click('nextLevel');
    }
    await shot('menu-'+themes[i]);
    await click('enter');await started();
    const {x,y,width,height}=await page.locator('#board').boundingBox();
    const half=Math.min(width,height)*.28;
    field=[x+width/2-half,y+height/2-half,x+width/2+half,y+height/2+half].map(Math.round);
    const image=await shot('board-'+themes[i]);
    await checkPlayfield(page,image,field);
    if(previousBoard) {
      const regions=await compare(page,previousBoard,image,[field]);
      assert(regions[0]>.3,'Changing themes must update the maze pixels');
    }
    previousBoard=image;
    await click('pauseBtn');await click('change');
  }
  await page.reload();
  assert.equal(await page.getAttribute('body','data-theme'),'sunken-keep','theme survives reload');
  await selectTheme(0);
  await seed(42);await click('enter');await started();
  const board=await shot('board');
  if (touch) {
    await click('plus'); assert(await page.isEnabled('#minus'));
    await shot('zoom');
    await click('minus'); assert(await page.isDisabled('#minus'));
    await click('plus'); await click('fit'); assert(await page.isDisabled('#minus'));
  } else {
    await key('Equal');
    const [zoomed]=await compare(page,board,await shot('zoom'),[field]);
    assert(zoomed>.2,'Zoom key should magnify the playfield');
    await key('Home');
    const [reset]=await compare(page,board,await page.screenshot(),[field]);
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
  // A moving hunter causes capture on this seed. No spawn overlaps the first step.
  await click('custom');await set('width',31);await set('height',31);await click('applySize');
  await seed(2);await click('high');await set('count',10);
  await click('enter');await started();await key('ArrowRight');
  await wait('outcome','caught');
  await click('again');await started();
  await click('pauseBtn');await click('change');
  await set('count',0);
  await click('enter');await started();await click('auto');await wait('outcome','escaped');
  await shot('win');
  if (touch) await quit(); else await click('change');
  if (!touch) {
    await seed(42);await click('enter');await started();
    await page.evaluate(()=>window.dispatchEvent(new Event('blur')));
    await wait('outcome','paused');await click('resume');
    await page.keyboard.down('d');await page.keyboard.down('w');await key('a');
    await wait('steps','^[3-9]'); // D resumes after A is lifted, even with W blocked.
    await page.keyboard.up('w');await page.keyboard.up('d');
    await click('pauseBtn');await quit();
    // Storage may be disabled for local files. Switching themes must still work.
    await page.addInitScript(()=>{
      Object.defineProperty(window,'localStorage',{get(){throw new Error('Storage disabled');}});
    });
    await page.reload();
    assert.equal(await page.getAttribute('body','data-theme'),'moonkeep');
    await selectTheme(5);
    assert(await page.isEnabled('#enter'));
  }
  assert.deepEqual(errors,[]);
  await context.close();
  console.log(touch?'Touch':'Keyboard','PASS: six offline themes, settings, movement, zoom, pause, auto-solve, play again, capture, escape');
}
(async()=>{
  const browser = await chromium.launch({
    executablePath: process.env.CHROME_BIN || '/usr/bin/google-chrome',
    args:['--enable-unsafe-swiftshader']
  });
  try { await screen(browser,false); await screen(browser,true); }
  finally { await browser.close(); }
})().catch(e=>{console.error(e); process.exitCode=1;});
