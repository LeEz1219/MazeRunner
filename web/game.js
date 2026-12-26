// All mechanics are owned by the C++ Maze instance. This layer translates
// browser events, tracks time spent in the foreground, and presents snapshots.
(() => {
  const $ = id => document.getElementById(id);
  const list = selector => Array.from(document.querySelectorAll(selector));
  const directions = {Up:[-1,0], Down:[1,0], Left:[0,-1], Right:[0,1]};
  const moves = {KeyW:'Up', KeyS:'Down', KeyA:'Left', KeyD:'Right',
    ArrowUp:'Up', ArrowDown:'Down', ArrowLeft:'Left', ArrowRight:'Right'};
  const board = gameView($('board'));
  let mode = 'setup', core, config;
  // Every key or finger that is down, by token. The C++ session picks the direction.
  const held = new Map();
  let last = 0, remainder = 0, raf = 0;
  const text = (id, value) => { if ($(id).textContent !== value) $(id).textContent = value; };

  function icon(id, symbol, name) {
    $(id).querySelector('use').setAttribute('href','#' + symbol);
    $(id).title = name;
    $(id).setAttribute('aria-label',name);
  }
  $('full').hidden = !document.fullscreenEnabled;
  $('full').onclick = async () => {
    try {
      if (document.fullscreenElement) await document.exitFullscreen();
      else await document.documentElement.requestFullscreen();
    } catch { $('full').hidden = true; }
  };
  document.addEventListener('fullscreenchange', () => {
    const full = !!document.fullscreenElement;
    icon('full',full?'shrink':'expand',full?'Exit fullscreen':'Enter fullscreen');
  });
  function portrait(id,index,state=0) {
    const copy = document.createElement('canvas');
    copy.width = copy.height = 20;
    copy.getContext('2d').drawImage(spriteCanvas(index,state),0,0);
    $(id).replaceChildren(copy);
  }
  portrait('hero',0); portrait('door',11); portrait('villain',1,1);portrait('avatar',0);
  const setup = setupMenu($, (w,h,count,level,theme) => {
    config = {w,h,count,level,theme};
    text('world',THEMES[theme].name);
    text('runMeta',['Low','Medium','High'][level]+' · '+w+' × '+h);
    $('board').setAttribute('aria-label',THEMES[theme].name+' maze with knight, monsters and green exit');
    start();
  });

  function leave() {
    release();
    cancelAnimationFrame(raf);
    mode = 'setup';
    $('result').close();
    core?._mr_discard();
    $('game').hidden = true;
    $('setup').hidden = false;
    $('setup').scrollTop = 0;
    setup.refresh();
    $('enter').focus({preventScroll:true});
  }
  $('quit').onclick = () => { leave(); $('exitDialog').showModal(); };
  $('change').onclick = leave;
  $('reload').onclick = () => location.reload();
  function failure(message) {
    leave();
    text('failure',message);
    $('error').showModal();
  }
  $('board').addEventListener('webglcontextlost',()=>{
    failure('The browser lost the graphics context. Reloading reopens the setup menu.');
  });

  async function start() {
    if (mode!=='setup' && mode!=='finished') return;
    mode = 'loading';
    $('result').close();
    $('setup').hidden = true;
    $('game').hidden = false;
    $('game').classList.add('loading');
    text('hint','');
    text('outcome','');
    try {
      core ||= MazeCore({canvas:$('board')});
      if (!core._mr_init()) {
        failure('The maze requires WebGL 2. A current browser with graphics acceleration enabled can run the game.');
        return;
      }
      core._mr_discard();
      if (!core._mr_set_theme(config.theme)) throw new Error('Unknown theme');
      board.render(core,mode,true);
      // Present the native loading screen before synchronous maze generation.
      await new Promise(resolve=>requestAnimationFrame(()=>requestAnimationFrame(resolve)));
      if (mode!=='loading') return;
      const {w,h,count,level} = config;
      const seed = $('seed').value === '' ? crypto.getRandomValues(new Uint32Array(1))[0] : +$('seed').value;
      if (!core._mr_start(w,h,count,level,seed)) throw new Error('Maze generation failed');
      $('game').classList.remove('loading');
      mode = 'game';
      remainder = 0;
      last = performance.now();
      zoom(0);
      draw(false);
      if (document.hidden) stop();
      if (mode==='game') raf = requestAnimationFrame(step);
    } catch (err) {
      console.error(err);
      failure('The file needs JavaScript, WebAssembly and WebGL 2 enabled. A smaller maze uses less memory.');
    }
  }
  function step(now) {
    if (mode!=='game') return;
    // Never simulate a long background tab or sleep interval as a burst.
    const ms = Math.min(250, Math.max(0,now-last)) + remainder;
    last = now; remainder = ms - Math.floor(ms);
    core._mr_tick(Math.floor(ms));
    draw(false);
    if (mode==='game') raf = requestAnimationFrame(step);
  }
  function time(ms) {
    return [Math.floor(ms/60000),Math.floor(ms/1000)%60].map(n=>String(n).padStart(2,'0')).join(':');
  }

  // Text equivalents also supply the compact controls on a touch screen.
  function draw(force=true) {
    const f = core.snapshot();
    const n = f[6]+f[7], auto = !!f[9];
    text('steps',n+(n===1?' step':' steps'));
    text('clockText',time(f[5]));
    if ($('meter').value !== f[10]) $('meter').value = f[10];
    if ($('auto').getAttribute('aria-pressed')!==String(auto)) {
      $('auto').setAttribute('aria-pressed',String(auto));
      text('auto',auto?'Auto-solve: On':'Auto-solve: Off');
    }
    let hunt = 0, search = 0;
    for (let i=0,p=17; i<f[13]; i++,p+=5) {
      if (f[p]===1) hunt++;
      if (f[p]===2) search++;
    }
    text('hint',!f[8] ? 'Move right to start' :
      auto ? (f[12]?'Auto-solve · '+f[11]+'% progress':'Auto-solve · Route blocked') :
      f[13] ? hunt+' hunting · '+search+' searching' : 'Reach the green gate');
    if (f[4]) stop(f[4]);
    else board.render(core,mode,force || !!f[8]);
  }
  function stop(result=0) {
    if (mode!=='game') return;
    mode = result?'finished':'paused';
    release();
    cancelAnimationFrame(raf);
    const f = core.snapshot();
    text('outcome',['Paused','You escaped!','Caught!'][result]);
    const total = f[6]+f[7];
    text('record',(f[5]/1000).toFixed(1)+' seconds · '+total+(total===1?' step':' steps'));
    text('change',result?'Change setup':'New game');
    $('resume').hidden = !!result;
    $('again').hidden = !result;
    $('result').showModal();
    $(result?'again':'resume').focus({preventScroll:true});
    board.render(core,mode,true);
  }
  function resume() {
    if (mode!=='paused') return;
    mode='game';
    $('result').close();
    document.activeElement.blur();
    last = performance.now();
    draw();
    raf = requestAnimationFrame(step);
  }
  $('pauseBtn').onclick = () => stop();
  $('resume').onclick = resume;
  $('again').onclick = start;
  $('result').oncancel = e => {
    e.preventDefault();
    if (mode==='paused') resume(); else leave();
  };
  // Paused/result screens have no simulation loop. Repaint on input/resize.
  const repaint = ()=>board.render(core,mode,false);
  window.addEventListener('resize',repaint);
  for (const event of ['pointerover','pointerout','pointerdown','pointerup','focusin','focusout']) {
    $('result').addEventListener(event,()=>requestAnimationFrame(repaint));
  }
  function release(token) {
    if (token===undefined) {
      if (!held.size) return;
      held.clear();
      core._mr_release();
      list('#dpad .pressed').forEach(btn=>btn.classList.remove('pressed'));
      return;
    }
    const direction = held.get(token);
    if (!direction) return;
    held.delete(token);
    if ([...held.values()].includes(direction)) {
      // Restore physical press order, oldest first, without moving the player.
      for (const other of held.values()) core._mr_prioritize(...directions[other]);
      return;
    }
    core._mr_lift(...directions[direction]);
    list('#dpad .pressed').forEach(btn=>{ if (btn.dataset.dir===direction) btn.classList.remove('pressed'); });
  }
  function press(direction,token) {
    if (mode!=='game'||!directions[direction]||core.snapshot()[9]) return;
    held.delete(token);
    held.set(token,direction);
    core._mr_press(...directions[direction]);
    draw();
  }
  function auto() {
    if (mode!=='game') return;
    release(); core._mr_auto(); draw();
  }
  $('auto').onclick = auto;
  function zoom(step) {
    if (mode!=='game') return;
    const factor = core._mr_zoom(step);
    $('minus').disabled = factor<=1;
    $('plus').disabled = factor>=64;
    board.render(core,mode,true);
  }
  $('plus').onclick=()=>zoom(1);
  $('minus').onclick=()=>zoom(-1);
  $('fit').onclick=()=>zoom(0);
  $('game').addEventListener('wheel',e=>{
    if (e.ctrlKey||!e.deltaY) return;
    e.preventDefault(); zoom(-Math.sign(e.deltaY));
  },{passive:false});
  window.addEventListener('keydown',e=>{
    if (e.ctrlKey||e.metaKey||e.altKey||mode==='setup'||mode==='loading') return;
    const k=e.code;
    if (k==='KeyQ' && !e.repeat) { $('quit').click(); return; }
    if (mode!=='game') return;
    const action = {KeyG:auto,Escape:()=>stop(),Home:()=>zoom(0),Equal:()=>zoom(1),
      NumpadAdd:()=>zoom(1),Minus:()=>zoom(-1),NumpadSubtract:()=>zoom(-1)}[k];
    if (!moves[k] && !action) return;
    e.preventDefault();
    if (!e.repeat) moves[k] ? press(moves[k],k) : action();
  });
  window.addEventListener('keyup',e=>release(e.code));
  for (const btn of list('#dpad button')) {
    btn.onpointerdown=e=>{
      if (e.button!==0) return;
      e.preventDefault();
      btn.setPointerCapture(e.pointerId);
      press(btn.dataset.dir,e.pointerId);
      if (held.has(e.pointerId)) btn.classList.add('pressed');
    };
    btn.onpointercancel = btn.onpointerup = btn.onlostpointercapture = e=>release(e.pointerId);
    btn.onclick=e=>{ if (!e.detail) {press(btn.dataset.dir,'access'); release('access');} };
  }
  window.addEventListener('blur',()=>stop());
  document.addEventListener('visibilitychange',()=>{if (document.hidden) stop();});
  window.addEventListener('pagehide',()=>stop());
})();
