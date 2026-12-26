// The six arrangements share a single form and preserve the same run settings.
// Only the visual theme persists. File URLs can have storage disabled.
function setupMenu($, launch) {
  const levels = ['low','medium','high'], presets = ['small','standard','large'];
  const sizes = [33,63,101], fields = ['width','height','count'];
  const hints = ['More escape routes and gentler pursuit.',
    'A steady chase with alternate routes.', 'Faster hunters can spot you down corridors.'];
  const storageKey = 'mazerunner.theme';
  let theme = 0, level = 1, width = 33, height = 33, previousSeed = '';
  const choose = (el,selected) => el.setAttribute('aria-pressed',String(selected));

  // Decorative miniatures for the three Sunken Keep cards.
  function miniature(index) {
    const canvas=document.createElement('canvas'), ctx=canvas.getContext('2d');
    const side=[13,21,31][index];
    canvas.width=canvas.height=side;
    canvas.setAttribute('aria-hidden','true');
    ctx.fillStyle='#a3efe9';
    ctx.fillRect(0,0,side,side);
    let stamp=index+2;
    for(let y=1;y<side;y+=2) for(let x=1;x<side;x+=2) {
      stamp=Math.imul(stamp,1664525)+1013904223;
      if(y===1 || (x>1 && stamp&128)) ctx.clearRect(x-1,y,2,1);
      else ctx.clearRect(x,y-1,1,2);
    }
    ctx.clearRect(side-1,side-2,1,1);
    return canvas;
  }
  presets.forEach((id,i)=>$(id).prepend(miniature(i)));
  levels.forEach((id,i)=>{
    const tile = spriteCanvas([5,1,2][i]);
    tile.setAttribute('aria-hidden','true');
    const diamonds=document.createElement('span');
    diamonds.className='diamonds';
    diamonds.setAttribute('aria-hidden','true');
    for(let j=0;j<=i;j++) diamonds.append(document.createElement('i'));
    $(id).prepend(tile,diamonds);
  });

  function selectTheme(index,save=true) {
    theme=(index+THEMES.length)%THEMES.length;
    const selected=THEMES[theme];
    document.body.dataset.theme=selected.slug;
    $('theme').selectedIndex=theme;
    $('menu').src=selected.image;
    Array.from($('themeList').children).forEach((button,i)=>choose(button,i===theme));
    $('enter').firstElementChild.textContent=theme===5?'Dive in':
      (theme===1||theme===3)?'Start run':'Enter the maze';
    document.querySelector('meta[name=theme-color]').content=
      getComputedStyle(document.body).getPropertyValue('--ink').trim();
    if(save) {
      try { localStorage.setItem(storageKey,selected.slug); } catch { /* session only */ }
    }
    refresh();
  }
  THEMES.forEach(({name,slug},i)=>{
    const button=document.createElement('button');
    button.type='button';
    button.textContent=name;
    button.onclick=()=>selectTheme(i);
    $('themeList').append(button);
    $('theme').add(new Option(name,slug));
  });
  $('theme').onchange=()=>selectTheme($('theme').selectedIndex);
  $('prevTheme').onclick=()=>selectTheme(theme-1);
  $('nextTheme').onclick=()=>selectTheme(theme+1);

  function value(id) {
    const raw=$(id).value;
    const n=Number(raw), count=id==='count';
    return /^\d{1,3}$/.test(raw) && n>=(count?0:5) && n<=(count?10:501) ? n : -1;
  }
  function refresh() {
    const n=value('count'), label=width+' × '+height;
    levels.forEach((id,i)=>choose($(id),i===level));
    presets.forEach((id,i)=>choose($(id),width===sizes[i]&&width===height));
    $('levelLabel').value=levels[level];
    $('sizeLabel').value=label;
    $('difficultyHint').textContent=hints[level];
    const custom=width!==height || !sizes.includes(width);
    $('custom').textContent=custom&&theme!==1&&theme!==3?'Custom · '+label:'Custom';
    $('custom').setAttribute('aria-label','Custom size, currently '+label);
    $('count').setAttribute('aria-invalid',String(n<0));
    $('countError').hidden=n>=0;
    $('enter').disabled=n<0;
    $('summary').value=THEMES[theme].name+', '+levels[level]+', '+label+(n<0?'':', '+n+' monsters');
    const roster=$('roster');
    roster.replaceChildren();
    if(n===0) roster.textContent='Quiet run';
    // Ember Crown also displays the first few sprites on its difficulty cards.
    for(let i=1;i<=n;i++) {
      const sprite=spriteCanvas(i), tile=sprite.cloneNode(false);
      tile.getContext('2d').drawImage(sprite,0,0);
      roster.append(tile);
    }
  }
  function updateDimensions() {
    const w=value('width')|1,h=value('height')|1;
    const valid=w>0&&h>0;
    $('sizePreview').value=valid?w+' × '+h+' cells':'Choose 5 to 501 for each side.';
    $('applySize').disabled=!valid;
    $('width').setAttribute('aria-invalid',String(w<0));
    $('height').setAttribute('aria-invalid',String(h<0));
  }
  function setSize(w,h) {
    width=w; height=h;
    $('width').value=width; $('height').value=height;
    refresh();
  }
  function cycleSize(direction) {
    const i=width===height?sizes.indexOf(width):-1;
    const size=sizes[i<0?(direction>0?0:2):(i+direction+3)%3];
    setSize(size,size);
  }
  levels.forEach((id,i)=>$(id).onclick=()=>{level=i;refresh();});
  presets.forEach((id,i)=>$(id).onclick=()=>setSize(sizes[i],sizes[i]));
  $('prevLevel').onclick=()=>{level=(level+2)%3;refresh();};
  $('nextLevel').onclick=()=>{level=(level+1)%3;refresh();};
  $('prevSize').onclick=()=>cycleSize(-1);
  $('nextSize').onclick=()=>cycleSize(1);
  $('custom').onclick=()=>{
    $('width').value=width;
    $('height').value=height;
    updateDimensions();
    $('dimensions').showModal();
    $('width').focus();
  };
  $('closeSize').onclick=()=>$('dimensions').close();
  $('dimensions').onclose=()=>{
    $('width').value=width;
    $('height').value=height;
  };
  $('customForm').onsubmit=e=>{
    e.preventDefault();
    if($('applySize').disabled) return;
    setSize(value('width')|1,value('height')|1);
    $('dimensions').close();
  };
  for(const id of fields) {
    const field=$(id), count=id==='count', update=count?refresh:updateDimensions;
    function bump(direction) {
      let n=value(id);
      if(n<0) n=count?6:33;
      n+=direction*(count||n%2===0?1:2);
      field.value=Math.max(count?0:5,Math.min(count?10:501,n));
      update();
    }
    $(count?'less':id+'Minus').onclick=()=>bump(-1);
    $(count?'more':id+'Plus').onclick=()=>bump(1);
    field.onfocus=field.onclick=()=>field.select();
    field.oninput=()=>{field.value=field.value.replace(/\D/g,'');update();};
    field.onkeydown=e=>{
      if(e.ctrlKey || e.altKey || e.metaKey) return;
      if(e.key==='ArrowUp' || e.key==='ArrowDown') {
        e.preventDefault();bump(e.key==='ArrowUp'?1:-1);field.select();
      } else if(e.key==='Escape' && count) {
        field.blur();
        $('enter').focus();
      } else if(e.key.length===1 && !/\d/.test(e.key)) {
        e.preventDefault();
      }
    };
  }
  $('config').onsubmit=e=>{
    e.preventDefault();
    if (value('count')>=0) launch(width,height,value('count'),level,theme);
  };
  $('how').onclick=()=>{
    previousSeed=$('seed').value;
    $('instructions').showModal();
  };
  $('options').onsubmit=e=>{e.preventDefault();$('instructions').close();};
  $('instructions').onclose=()=>{if (!$('seed').validity.valid) $('seed').value=previousSeed;};
  $('closeGuide').onclick=()=>$('instructions').close();
  $('exit').onclick=()=>$('exitDialog').showModal();
  $('return').onclick=()=>$('exitDialog').close();
  window.addEventListener('keydown',e=>{
    if ($('setup').hidden || document.querySelector('dialog[open]') || e.altKey || e.metaKey || e.ctrlKey) return;
    if(e.code==='KeyQ') {
      if (fields.includes(e.target.id)) e.preventDefault();
      else $('exit').click();
    }
    else if(e.code==='F1') {e.preventDefault();$('how').click();}
    else if(e.target===document.body && ['Enter','NumpadEnter','Space'].includes(e.code)){
      e.preventDefault();$('enter').click();
    }
  });
  let saved='';
  try { saved=localStorage.getItem(storageKey); } catch { /* use default */ }
  selectTheme(Math.max(0,THEMES.findIndex(t=>t.slug===saved)),false);
  $('enter').focus({preventScroll:true});
  return {refresh};
}
