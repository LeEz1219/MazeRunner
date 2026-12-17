// All mechanics are owned by the C++ Maze instance. This layer translates
// browser events, tracks time spent in the foreground, and presents snapshots.
(() => {
  const $ = id => document.getElementById(id);
  const list = selector => Array.from(document.querySelectorAll(selector));
  const labels = ['Low', 'Medium', 'High'];
  const directions = {Up:[-1,0], Down:[1,0], Left:[0,-1], Right:[0,1]};
  const moves = {KeyW:'Up', KeyS:'Down', KeyA:'Left', KeyD:'Right',
    ArrowUp:'Up', ArrowDown:'Down', ArrowLeft:'Left', ArrowRight:'Right'};
  const sizes = [33,63,101];
  const board = new Board($('board'));
  const touchLayout = matchMedia('(pointer:coarse), (max-width:850px)');
  // Use the same cell count with a taller initial layout on portrait phones.
  // Never change an active maze, even if the device rotates.
  if (matchMedia('(max-width:600px) and (orientation:portrait)').matches) {
    $('width').value=21; $('height').value=31;
  }
  let mode = 'titleScreen', core, level = 1, count = 5, config;
  let held = null, last = 0, remainder = 0, raf = 0, steps = 0, muted = false, audio;
  const text = (id, value) => { if ($(id).textContent !== value) $(id).textContent = value; };

  function tone(notes, length = .08, gain = .035) {
    if (muted || !window.AudioContext) return;
    try {
      audio ||= new AudioContext();
      if (audio.state === 'suspended') audio.resume().catch(() => {});
      notes.forEach((hz,i) => {
        const t = audio.currentTime + i*length, osc = audio.createOscillator(), amp = audio.createGain();
        osc.type = 'square';
        osc.frequency.value = hz;
        amp.gain.setValueAtTime(gain,t);
        amp.gain.exponentialRampToValueAtTime(.0001,t + length);
        osc.connect(amp).connect(audio.destination);
        osc.start(t); osc.stop(t + length);
      });
    } catch { /* Muted browsers have identical game behavior. */ }
  }
  function icon(id, symbol, name) {
    $(id).querySelector('use').setAttribute('href','#' + symbol);
    $(id).title = name;
    $(id).setAttribute('aria-label',name);
  }
  $('volume').onclick = () => {
    muted = !muted;
    icon('volume', muted ? 'muted' : 'sound', muted ? 'Enable sound' : 'Mute sound');
    tone([523,784]);
  };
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
  document.addEventListener('click', e => {
    if (e.target.closest('button:not(#volume):not([data-dir])')) tone([620],.055,.02);
  });
  function portrait(id,index,state=0) {
    const copy = document.createElement('canvas');
    copy.width = copy.height = 20;
    copy.getContext('2d').drawImage(spriteCanvas(index,state),0,0);
    $(id).replaceChildren(copy);
  }
  portrait('hero',0); portrait('door',11); portrait('villain',1,1);
  for (let i = 0;i < 34;i++) {
    const spark = document.createElement('i');
    spark.style.cssText = 'left:' + Math.random()*99 + '%;top:' + (18+Math.random()*90) +
      '%;--offset:-' + Math.random()*12 + 's;--duration:' + (4+7*Math.random())+'s';
    $('sparks').append(spark);
  }

  function show(screen) {
    release();
    cancelAnimationFrame(raf);
    mode = screen;
    if ($('result').open) $('result').close();
    for (const id of ['titleScreen','setup','game']) $(id).hidden = id !== mode;
    $('tools').hidden = $('night').hidden = $('sparks').hidden = mode === 'game';
    if (mode==='setup') $('setup').scrollTop = 0;
  }
  $('new').onclick = () => show('setup');
  $('back').onclick = () => show('titleScreen');
  $('how').onclick = () => $('instructions').showModal();
  $('closeGuide').onclick = $('gotIt').onclick = () => $('instructions').close();
  $('quit').onclick = () => show('titleScreen');
  $('change').onclick = () => show('setup');
  $('reload').onclick = () => location.reload();
  function select(group,index) {
    list('#'+group+' button').forEach((el,i)=>el.setAttribute('aria-pressed',String(i===index)));
  }
  list('#levels button').forEach((el,i)=>el.onclick = () => { level=i; select('levels',level); });
  list('#sizes button').forEach((el,i)=>el.onclick = () => {
    $('width').value = $('height').value = sizes[i];
    select('sizes',i);
  });
  function updateSize() {
    select('sizes',$('width').value===$('height').value?sizes.indexOf(+$('width').value):-1);
  }
  $('width').oninput = $('height').oninput = updateSize;
  function roster(delta) {
    count = Math.max(0,Math.min(10,count+delta));
    $('count').value = count;
    $('less').disabled = count===0;
    $('more').disabled = count===10;
    $('roster').replaceChildren();
    for (let i=1;i<=count;i++) $('roster').append(spriteCanvas(i));
    if (!count) text('roster','Free roam');
  }
  $('less').onclick = () => roster(-1);
  $('more').onclick = () => roster(1);
  roster(0);
  $('config').onsubmit = e => {
    e.preventDefault();
    const w = +$('width').value | 1, h = +$('height').value | 1;
    $('width').value = w; $('height').value = h; updateSize();
    const seed = $('seed').value === '' ? crypto.getRandomValues(new Uint32Array(1))[0] : +$('seed').value;
    config = { w,h,count,level,seed };
    start();
  };
  function start() {
    show('game');
    try {
      core ||= MazeCore();
      const {w,h,count,level,seed} = config;
      const p = core._mr_start(w,h,count,level,seed);
      if (!p) throw new Error('Maze generation failed');
      const f = core.snapshot();
      board.reset(core.grid(p,w*h),f);
      text('detail',labels[level]+' · '+w+' × '+h+' · '+f[13]+(f[13]===1?' monster':' monsters'));
      remainder = steps = 0;
      last = performance.now();
      tone([330,494,659]);
      draw(last);
      raf = requestAnimationFrame(step);
    } catch (err) {
      console.error(err);
      show('titleScreen');
      text('failure','The maze could not start. The file needs a current browser with WebAssembly and JavaScript enabled. A smaller maze uses less memory.');
      $('error').showModal();
    }
  }
  function step(now) {
    if (mode!=='game') return;
    // Never simulate a long background tab or sleep interval as a burst.
    const ms = Math.min(250, Math.max(0,now-last)) + remainder;
    last = now; remainder = ms - Math.floor(ms);
    core._mr_tick(Math.floor(ms));
    draw(now);
    if (mode==='game') raf = requestAnimationFrame(step);
  }
  function time(ms) {
    return [Math.floor(ms/60000),Math.floor(ms/1000)%60].map(n=>String(n).padStart(2,'0')).join(':');
  }
  function draw(now) {
    const f = core.snapshot();
    board.render(f,now);
    const n = f[6]+f[7], auto = !!f[9];
    if (steps !== n) {
      steps = n;
      if (!auto && !f[4]) tone([n%2?160:196],.04,.013);
    }
    text('steps',n+(n===1?' step':' steps'));
    text('clockText',time(f[5]));
    if ($('meter').value !== f[10]) $('meter').value = f[10];
    if ($('auto').getAttribute('aria-pressed')!==String(auto)) {
      $('auto').setAttribute('aria-pressed',String(auto));
      $('auto').firstChild.textContent = auto ? 'Stop auto ' : 'Auto-solve ';
    }
    let hunt = 0, search = 0;
    for (let i=0,p=17; i<f[13]; i++,p+=5) {
      if (f[p]===1) hunt++;
      if (f[p]===2) search++;
    }
    const touch = touchLayout.matches;
    text('hint',!f[8] ? (touch?'Move right to start':'Move right to start · D or →') :
      auto ? (f[12]?'Auto-solve · '+f[11]+'% progress':'Auto-solve · Route blocked') :
      f[13] ? hunt+' hunting · '+search+' searching' : 'Reach the green gate');
    $('minus').disabled = board.zoom<=1;
    $('plus').disabled = board.zoom>=board.maxZoom;
    if (f[4]) stop(f[4]);
  }
  function stop(result=0) {
    if (mode!=='game') return;
    mode = result?'finished':'paused';
    release();
    cancelAnimationFrame(raf);
    const f = core.snapshot();
    let tile = result===1 ? 11 : 0;
    for (let i=0,p=15; result===2 && i<f[13]; i++,p+=5)
      if (f[p+1]===f[2]) tile = 1 + f[p]%10;
    portrait('portrait',tile,result===2?1:0);
    text('outcome',['Paused','Escaped!','Caught!'][result]);
    const total = f[6]+f[7];
    const elapsed = time(f[5])+'.'+String(Math.floor(f[5]/10)%100).padStart(2,'0');
    text('record',elapsed+' · '+total+(total===1?' step':' steps')+(f[7]?' · Assisted':''));
    text('replaySeed','Seed '+config.seed+' · '+labels[config.level]+' · '+f[0]+' × '+f[1]);
    $('resume').hidden = !!result;
    $('again').classList.toggle('gold',!!result);
    $('result').showModal();
    $(result?'again':'resume').focus({preventScroll:true});
    if (result) tone(result===1?[392,494,587,784,988]:[220,165,110,82],.15);
  }
  function resume() {
    if (mode!=='paused') return;
    $('result').close();
    mode='game'; last = performance.now();
    raf = requestAnimationFrame(step);
  }
  $('pauseBtn').onclick = () => stop();
  $('resume').onclick = resume;
  $('again').onclick = start;
  $('result').oncancel = e => {
    e.preventDefault();
    if (mode==='paused') resume(); else show('setup');
  };
  function release(token) {
    if (held===null || (token!==undefined && held!==token)) return;
    held=null;
    core._mr_release();
    list('#dpad .pressed').forEach(btn=>btn.classList.remove('pressed'));
  }
  function press(direction,token) {
    if (mode!=='game'||!directions[direction]||core.snapshot()[9]) return;
    release();
    held = token;
    core._mr_press(...directions[direction]);
    draw(performance.now());
  }
  function auto() {
    if (mode!=='game') return;
    release(); core._mr_auto(); draw(performance.now());
  }
  $('auto').onclick = auto;
  function zoom(step) {
    if (mode!=='game') return;
    board.zoomBy(step);
    draw(performance.now());
  }
  $('plus').onclick=()=>zoom(1);
  $('minus').onclick=()=>zoom(-1);
  $('fit').onclick=()=>zoom(0);
  $('field').addEventListener('wheel',e=>{
    if (e.ctrlKey||!e.deltaY) return;
    e.preventDefault(); zoom(-Math.sign(e.deltaY));
  },{passive:false});
  window.addEventListener('keydown',e=>{
    if (e.ctrlKey||e.metaKey||e.altKey||document.querySelector('dialog[open]')) return;
    const k=e.code;
    if (mode==='titleScreen' && k==='Enter' && e.target===document.body) {
      e.preventDefault(); if(!e.repeat) show('setup'); return;
    }
    if (mode==='setup' && k==='Escape') { show('titleScreen'); return; }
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
      if (held===e.pointerId) btn.classList.add('pressed');
    };
    btn.onpointercancel = btn.onpointerup = btn.onlostpointercapture = e=>release(e.pointerId);
    btn.onclick=e=>{ if (!e.detail) {press(btn.dataset.dir,'access'); release('access');} };
  }
  window.addEventListener('blur',()=>stop());
  document.addEventListener('visibilitychange',()=>{if (document.hidden) stop();});
  window.addEventListener('pagehide',()=>stop());
})();
