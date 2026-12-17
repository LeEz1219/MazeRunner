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
assert.equal(m._mr_start(0,5,0,1,0),0);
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
start(30,20,0,1,0xffffffff);
m._mr_auto();
for(let t=0; t<1000 && !state()[4];t++) m._mr_tick(120);
assert.equal(state()[4],1);
const won=state();
m._mr_tick(100);
assert.deepEqual(state(),won);
console.log('PASS: all presets, difficulties, frozen start, input, AI, auto route, seeds, victory');
