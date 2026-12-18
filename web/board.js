// Small icons for the setup form and help. Renderer.cpp draws the entire maze.
const spriteCanvas = (() => {
  const palette = {
    K:'#0b0d11', S:'#4a596e', L:'#dbebf7', W:'#f0deab', Y:'#ffd46e', A:'#d19430',
    B:'#3066de', T:'#733b1f', R:'#f53036', r:'#8c0f1f', G:'#66c745', g:'#2b6321',
    P:'#b54ac4', p:'#5c1c6e', C:'#52bad6', D:'#245782'
  };
  const eyes = ['#ffd43b', '#ff1f14', '#ff851a']; // Patrol, hunt, search.
  const cache = [];
  return (index, state = 0) => {
    const key = index * 3 + state;
    if (cache[key]) return cache[key];
    const tile = document.createElement('canvas');
    tile.width = tile.height = 20;
    const ctx = tile.getContext('2d');
    SPRITES[index].forEach((row, y) => {
      for (let x = 0; x < 20; x++) {
        const p = row[x];
        if (p === '.') continue;
        ctx.fillStyle = p === 'E' ? eyes[state] : palette[p];
        ctx.fillRect(x, y, 1, 1);
      }
    });
    return cache[key] = tile;
  };
})();

// The desktop C++ renderers draw every visible pixel of the game. HTML
// buttons over the native widgets provide focus, keyboard and pointer input.
function gameView(canvas) {
  const screens = {loading:1, game:2, paused:3, finished:4};
  const ids = ['', 'auto', 'pauseBtn', 'resume', 'again', 'change', 'quit'];
  const controls = ids.map(id=>document.getElementById(id));
  const touch = matchMedia('(pointer:coarse), (max-width:699px)');
  const button = el=>Math.max(0,controls.indexOf(el));
  let lastLayout = '', lastInput = '';

  function render(core,mode,refresh) {
    if (!core || !screens[mode]) return;
    const compact = touch.matches;
    document.body.classList.toggle('touch',compact);
    const w = canvas.clientWidth, h = canvas.clientHeight;
    const ratio = window.devicePixelRatio || 1;
    if (!w || !h) return;
    const layout = [w,h,ratio,mode,compact].join('/');
    const changed = lastLayout!==layout;
    if (changed) {
      const width=Math.round(w*ratio), height=Math.round(h*ratio);
      if (canvas.width!==width) canvas.width=width;
      if (canvas.height!==height) canvas.height=height;
    }
    const focus = button(document.activeElement);
    const hover = button(document.querySelector('#hud button:hover,#result button:hover'));
    const down = button(document.querySelector('#hud button:active,#result button:active'));
    const input = [focus,hover,down].join('/');
    if (!refresh && !changed && input===lastInput) return;
    core._mr_draw(canvas.width,canvas.height,screens[mode],+compact,focus,hover,down);
    if (changed) {
      controls.slice(1).forEach((el,i)=>{
        const box = compact ? null : core.buttonBox(i+1,w,h);
        if (!box) { el.removeAttribute('style'); return; }
        const [x,y,width,height] = box;
        Object.assign(el.style,{left:x+'px',top:y+'px',width:width+'px',height:height+'px'});
      });
    }
    lastLayout = layout;
    lastInput = input;
  }
  return {render};
}
