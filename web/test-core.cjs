'use strict';
const assert = require('node:assert/strict');
const m = require('../build/web/core.js')();
const state = () => m.snapshot().slice();
function start(w,h,n,level,seed=42) {
  const p=m._mr_start(w,h,n,level,seed);
  assert(p);
  const f=state();
  assert.deepEqual(Array.from(f.subarray(0,4)),[w|1,h|1,w|1,(w|1)*((h|1)-1)-1]);
  assert.equal(f[13],n);
  assert.equal(f.length,15+5*n);
  const grid=m.grid(p,f[0]*f[1]);
  assert.equal(grid[f[2]],32);
  assert.equal(grid[f[3]],69);
  return grid;
}
assert.equal(m._mr_start(502,33,0,1,0),0);
// Changing the artwork cannot alter terrain, spawn order or a solver decision.
let baseline;
assert.equal(m._mr_set_theme(6),0);
for(let theme=0;theme<6;theme++){
  m._mr_discard();
  assert.equal(m._mr_set_theme(theme),1);
  const grid=start(33,33,6,1);
  const original=state();
  m._mr_auto();
  for(let tick=0;tick<12;tick++) m._mr_tick(100);
  const run={grid,original,after:state()};
  if(theme===0) baseline=run;
  else assert.deepEqual(run,baseline);
}
m._mr_discard();
m._mr_set_theme(0);
for (const size of [33,63,101]) for (const level of [0,1,2]) {
  const grid=start(size,size,10,level);
  const original=state();
  m._mr_tick(240);
  m._mr_press(0,-1);
  assert.deepEqual(state(),original);
  m._mr_press(0,1);
  assert.equal(state()[6],1);
  m._mr_release();
  m._mr_tick(240);
  assert.equal(state()[5],240);
  assert.equal(state()[6],1);
  m._mr_auto();
  assert.equal(state()[9],1);
  assert(state()[14]>0);
  for(let t=0;t<25;t++) m._mr_tick(80);
  assert(state()[7]>0 || state()[4]===2);
  assert.deepEqual(start(size,size,10,level),grid);
  assert.deepEqual(state(),original);
}
// Verify the first step with all ten monsters present, before any monster turn.
for (const level of [0,1,2]) {
  start(31,31,10,level,0);
  const initial = state();
  m._mr_press(0,1);
  const entered = state();
  assert.equal(entered[2], initial[2]+1);
  assert.equal(entered[4], 0, 'no immediate capture');
  assert.equal(entered[6], 1);
}

start(31,31,0,1);
m._mr_press(0,1);
m._mr_press(-1,0);
m._mr_press(0,-1);
m._mr_lift(0,-1);
m._mr_tick(219);
assert.equal(state()[6],2);
m._mr_tick(1);
assert.equal(state()[6],3,'right must resume even when up is blocked');
m._mr_release();

start(30,30,0,1,0xffffffff);
m._mr_auto();
for(let t=0; t<1000 && !state()[4];t++) m._mr_tick(120);
assert.equal(state()[4],1);
const won=state();
m._mr_tick(100);
assert.deepEqual(state(),won);
console.log('PASS: all presets, difficulties, frozen start, input, AI, auto route, seeds, victory');
