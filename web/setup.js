// Canvas equivalent of UiRenderer::setup. The desktop bitmap glyphs, widget
// bounds and sprite rows come from the native sources at packaging time.
// Native HTML controls above the drawing handle tab order and text entry.
function setupMenu($, launch) {
  const form = $('config'), canvas = $('menu'), ctx = canvas.getContext('2d');
  const ink='#0e1216', panel='#161b20', gold='#deb563', white='#ebebdb';
  const muted='#8f9ea8', line='#384045', warn='#fc7863';
  const levels = ['low','medium','high'], presets = ['small','standard','large'];
  const sizes = [33,63,101], fields = ['width','height','count'];
  const aliases = {CountMinus:'less',CountPlus:'more',Start:'enter',Quit:'exit'};
  const desktop = {how:[748,451,182,161]};
  for (const [name,box] of Object.entries(MENU.boxes)) {
    desktop[aliases[name] || name[0].toLowerCase()+name.slice(1)] = box;
  }
  // On phones the same sections stack, with the run summary below the inputs.
  const phone = {
    low:[14,115,116,90],medium:[137,115,116,90],high:[260,115,116,90],
    small:[22,257,111,43],standard:[140,257,111,43],large:[258,257,110,43],
    widthMinus:[22,334,44,44],width:[69,334,67,44],widthPlus:[139,334,44,44],
    heightMinus:[207,334,44,44],height:[254,334,67,44],heightPlus:[324,334,44,44],
    less:[22,471,44,44],count:[69,471,55,44],more:[127,471,44,44],
    how:[246,580,126,70],enter:[14,688,265,56],exit:[287,688,89,56]
  };
  const desc = [['MORE ROUTES','ROOM TO BREATHE'],['BALANCED CHASE','STAY ALERT'],['FAST PURSUIT','LESS FORGIVING']];
  let level=1, compact=false, boxes, scale, ox, oy, hover='', down='';
  let previousSeed='';
  const snapX=x=>Math.round(ox+x*scale), snapY=y=>Math.round(oy+y*scale);
  function rect(x,y,w,h,color) {
    ctx.fillStyle=color;
    const a=snapX(x), b=snapY(y);
    ctx.fillRect(a,b,snapX(x+w)-a,snapY(y+h)-b);
  }
  function border(x,y,w,h,color=line,t=1) {
    rect(x,y,w,t,color); rect(x,y+h-t,w,t,color);
    rect(x,y,t,h,color); rect(x+w-t,y,t,h,color);
  }
  function text(x,y,str,size,color=white) {
    for (const ch of str.toUpperCase()) {
      const rows=MENU.font[ch] || [];
      for(let r=0;r<rows.length;r++) for(let c=0;c<5;c++)
        if (rows[r] & (16>>c)) rect(x+c*size,y+r*size,size,size,color);
      x+=size*6;
    }
  }
  function icon(x,y,index,size) {
    // The native renderer aligns each sprite pixel to the logical grid.
    // Rounding the bounding box first shifts eyes and outlines at fractional scales.
    const tile=spriteCanvas(index);
    for (let r=0;r<20;r++) for (let c=0;c<20;c++) {
      if (SPRITES[index][r][c]==='.') continue;
      const left=snapX(x+c*size), top=snapY(y+r*size);
      ctx.drawImage(tile,c,r,1,1,left,top,
        snapX(x+(c+1)*size)-left,snapY(y+(r+1)*size)-top);
    }
  }
  function widget(id) {
    const el=$(id), [x,y,w,h]=boxes[id], focused=document.activeElement===el;
    const selected=el.getAttribute('aria-pressed')==='true', primary=id==='enter';
    if(id==='how') {
      if (focused || hover===id || compact) border(x,y,w,h,focused?gold:line,focused?2:1);
      return;
    }
    const base=primary?gold:selected?'#2b302b':panel;
    rect(x,y,w,h,el.disabled?'#262929':base);
    if (!el.disabled && (hover===id || down===id))
      rect(x,y,w,h,down===id?'#00000047':'#ffffff15');
    border(x,y,w,h,selected||focused?gold:line,focused?3:1);
    const field=fields.includes(id);
    if(field && focused && el.selectionStart!==el.selectionEnd)
      rect(x+10,y+8,w-20,h-16,'#3b4a59');
    const label=field?el.value:el.textContent;
    if (levels.includes(id)) {
      const [a,b]=desc[levels.indexOf(id)];
      const pad=compact?6:18;
      text(x+pad,y+(compact?12:19),label,compact?2.2:3,selected?gold:white);
      text(x+pad,y+(compact?39:62),a,compact?1.15:1.7,muted);
      text(x+pad,y+(compact?58:84),b,compact?1.15:1.6,muted);
      if(selected) rect(x+pad,y+h-7,w-2*pad,3,gold);
    } else {
      const size=primary?(compact?2.5:3):2;
      const tx=x+(w-(label.length*6-1)*size)/2;
      text(tx,y+(h-7*size)/2,label,size,el.disabled?muted:primary?ink:white);
      if (field && focused && el.selectionStart===el.selectionEnd)
        rect(tx+6*size*el.selectionEnd-1,y+h/2-9,1,18,gold);
    }
  }
  function roster(n) {
    for (let i=0;i<10;i++) {
      const x=compact?178+39*(i%5):300+37*i, y=compact?462+31*Math.floor(i/5):565;
      if(i<n) icon(x,y,i+1,1.3);
      else border(x+4,y+4,18,20,'#333b42');
    }
  }
  function drawDesktop(w,h,n,error) {
    text(50,38,'MAZE RUNNER',5); text(52,91,'CHOOSE YOUR NEXT ESCAPE.',2,muted);
    text(850,51,'V5.4.6',2,gold); rect(50,118,900,1,line);
    text(50,134,'01  DIFFICULTY',2,gold);
    text(50,302,'02  MAZE SIZE',2,gold); rect(50,328,650,171,panel);
    text(542,356,'PRESETS',1.6,muted);
    text(70,402,'WIDTH',1.6,muted); text(370,402,'HEIGHT',1.6,muted);
    text(70,481,'5-501 CELLS. EVEN VALUES ROUND UP. CLICK VALUES TO TYPE.',1.6,muted);
    text(50,522,'03  MONSTERS',2,gold); rect(50,546,650,76,panel);
    roster(n);
    text(50,634,error || '0 MONSTERS FOR A QUIET EXPLORE. 10 FOR A FULL HUNT.',error?1.8:1.7,error?warn:muted);
    rect(730,158,220,556,panel); border(730,158,220,556);
    icon(805,187,0,3.5); text(760,288,'YOUR RUN',2,gold);
    text(760,327,levels[level],2.5);
    if(error) text(760,366,'CHECK SETTINGS',1.6,muted);
    else {
      text(760,366,w+' X '+h+' CELLS',1.7);
      text(760,397,n+' MONSTERS',1.7);
    }
    rect(760,440,160,1,line); text(760,467,'HOW TO PLAY',1.7,gold);
    text(760,503,'WASD OR ARROWS',1.6); text(760,530,'G   AUTO-SOLVE',1.6);
    text(760,557,'ESC PAUSE',1.6); text(760,584,'WHEEL ZOOM',1.6);
    text(760,641,'REACH THE GREEN',1.5,muted); text(760,664,'EXIT TO ESCAPE.',1.5,muted);
    text(50,734,'MOUSE TO SELECT  /  TAB TO FOCUS  /  ENTER TO CONFIRM',1.7,muted);
  }
  function drawPhone(w,h,n,error) {
    text(14,18,'MAZE RUNNER',3.6);text(312,28,'V5.4.6',1.7,gold);
    text(14,56,'CHOOSE YOUR NEXT ESCAPE.',1.7,muted);rect(14,78,362,1,line);
    text(14,92,'01  DIFFICULTY',2,gold);
    text(14,222,'02  MAZE SIZE',2,gold);rect(14,248,362,166,panel);
    text(22,313,'WIDTH',1.6,muted);text(207,313,'HEIGHT',1.6,muted);
    text(22,392,'5-501 CELLS. EVEN VALUES ROUND UP.',1.6,muted);
    text(14,432,'03  MONSTERS',2,gold);rect(14,458,362,70,panel);roster(n);
    text(14,540,error || '0 FOR A QUIET EXPLORE. 10 FOR A FULL HUNT.',1.45,error?warn:muted);
    rect(14,572,362,89,panel);border(14,572,362,89);icon(22,585,0,3.1);
    text(95,582,'YOUR RUN',1.6,gold);text(95,602,levels[level],1.8);
    text(95,624,error?'CHECK SETTINGS':w+' X '+h+' CELLS',1.45);
    if (!error) text(95,641,n+' MONSTERS',1.45);
    text(257,595,'HOW TO PLAY',1.6,gold);text(263,620,'+ SETTINGS',1.5,muted);
    text(38,765,'REACH THE GREEN EXIT TO ESCAPE.',1.7,muted);
  }

  function value(id) {
    const raw=$(id).value;
    const n=Number(raw), count=id==='count';
    return /^\d{1,3}$/.test(raw) && n>=(count?0:5) && n<=(count?10:501) ? n : -1;
  }
  function paint() {
    if ($('setup').hidden || !boxes) return;
    const w=value('width')|1, h=value('height')|1, n=value('count');
    const error=w<0?'WIDTH MUST BE BETWEEN 5 AND 501.':h<0?'HEIGHT MUST BE BETWEEN 5 AND 501.':
      n<0?'MONSTERS MUST BE BETWEEN 0 AND 10.':'';
    $('enter').disabled=!!error;
    const summary=error || levels[level]+', '+w+' by '+h+', '+n+' monsters';
    if ($('summary').textContent!==summary) $('summary').textContent=summary;
    levels.forEach((id,i)=>$(id).setAttribute('aria-pressed',String(level===i)));
    presets.forEach((id,i)=>$(id).setAttribute('aria-pressed',String(!error && w===sizes[i] && w===h)));
    ctx.fillStyle='#050709';ctx.fillRect(0,0,canvas.width,canvas.height);
    rect(0,0,compact?390:1000,compact?795:760,ink);
    if (compact) drawPhone(w,h,n,error); else drawDesktop(w,h,n,error);
    for (const id of Object.keys(boxes)) widget(id);
  }
  function refresh() {
    const screen=$('setup');
    if(screen.hidden) return;
    const width=screen.clientWidth, height=screen.clientHeight;
    compact=width<700;
    boxes=compact?phone:desktop;
    const logicalW=compact?390:1000, logicalH=compact?795:760;
    // Preserve desktop letterboxing, with scroll space for narrow touch targets.
    const minH=compact?Math.min(width/390,1.24)*795:Math.min(475,width*.76);
    const heightCSS=Math.ceil(Math.max(height,minH));
    form.style.height=heightCSS+'px';
    const ratio=Math.min(devicePixelRatio||1,3);
    canvas.width=Math.round(width*ratio);canvas.height=Math.round(heightCSS*ratio);
    ctx.imageSmoothingEnabled=false;
    scale=Math.min(canvas.width/logicalW,canvas.height/logicalH);
    ox=(canvas.width-logicalW*scale)/2;oy=(canvas.height-logicalH*scale)/2;
    for (const [id,[x,y,w,h]] of Object.entries(boxes)) {
      Object.assign($(id).style,{left:snapX(x)/ratio+'px',top:snapY(y)/ratio+'px',
        width:(snapX(x+w)-snapX(x))/ratio+'px',height:(snapY(y+h)-snapY(y))/ratio+'px'});
    }
    paint();
  }
  function bump(id,direction) {
    const count=id==='count';
    let n=value(id);
    if(n<0) n=count?5:31;
    n+=direction*(count||n%2===0?1:2);
    $(id).value=Math.max(count?0:5,Math.min(count?10:501,n));
    paint();
  }
  levels.forEach((id,i)=>$(id).onclick=()=>{level=i;paint();});
  presets.forEach((id,i)=>$(id).onclick=()=>{$('width').value=$('height').value=sizes[i];paint();});
  for(const id of fields) {
    $(id==='count'?'less':id+'Minus').onclick=()=>bump(id,-1);
    $(id==='count'?'more':id+'Plus').onclick=()=>bump(id,1);
    const field=$(id);
    field.onfocus=()=>field.select();
    field.onclick=()=>field.select();
    field.oninput=()=>{field.value=field.value.replace(/\D/g,'');paint();};
    field.onkeydown=e=>{
      if(e.key==='ArrowUp' || e.key==='ArrowDown') {
        e.preventDefault();bump(id,e.key==='ArrowUp'?1:-1);field.select();
      } else if(e.key==='Escape') $('enter').focus();
    };
  }
  form.onsubmit=e=>{
    e.preventDefault();
    if ($('enter').disabled) return;
    const w=value('width')|1,h=value('height')|1;
    $('width').value=w; $('height').value=h;
    launch(w,h,value('count'),level);
  };
  form.onpointerover=e=>{if(e.pointerType==='mouse'){hover=e.target.id;paint();}};
  form.onpointerout=()=>{hover='';paint();};
  form.onpointerdown=e=>{down=e.target.id;paint();};
  window.addEventListener('pointerup',()=>{if(down){down='';paint();}});
  form.onpointercancel=()=>{down='';paint();};
  form.addEventListener('focusin',paint);
  form.addEventListener('focusout',paint);
  document.addEventListener('selectionchange',paint);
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
    if(e.code==='KeyQ') $('exit').click();
    else if(e.code==='F1') {e.preventDefault();$('how').click();}
    else if(e.target===document.body && ['Enter','NumpadEnter','Space'].includes(e.code)){
      e.preventDefault();$('enter').click();
    }
  });
  window.addEventListener('resize',refresh);
  refresh();
  $('enter').focus({preventScroll:true});
  paint();
  return {refresh};
}
