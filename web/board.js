// Canvas adapter for bridge.cpp. All drawing is independent of the simulation RNG.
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

class Board {
  constructor(canvas) {
    this.canvas = canvas;
    this.ctx = canvas.getContext('2d');
    this.terrain = document.createElement('canvas');
    this.zoom = 1;
    this.previous = new Int32Array(11);
    this.left = new Uint8Array(11);
    this.glows = ['#48d9ff', '#78ff7a', '#ff3d33', '#ffad2c'].map(color => {
      const light = document.createElement('canvas');
      light.width = light.height = 96;
      const ctx = light.getContext('2d');
      const ramp = ctx.createRadialGradient(48, 48, 0, 48, 48, 48);
      ramp.addColorStop(0, color + 'db');
      ramp.addColorStop(.48, color + '56');
      ramp.addColorStop(1, color + '00');
      ctx.fillStyle = ramp;
      ctx.fillRect(0, 0, 96, 96);
      return light;
    });
  }

  reset(grid, frame) {
    this.grid = grid;
    this.cols = frame[0];
    this.rows = frame[1];
    this.zoom = 1;
    this.cachedPitch = 0;
    this.previous.fill(-1);
    this.left.fill(0);
    this.steppedAt = -Infinity;
  }

  zoomBy(step) {
    this.zoom = step ? Math.max(1, Math.min(this.maxZoom || 64, this.zoom * 1.4 ** step)) : 1;
    return this.zoom;
  }

  // Cache a window with overscan. The maximum 501² map can be explored at
  // full detail without allocating a canvas the size of the zoomed world.
  paintTerrain(x0, y0, x1, y1, pitch, step, depth) {
    if (this.cachedPitch === pitch && x0 >= this.cx && y0 >= this.cy &&
        x1 <= this.cx + this.terrain.width && y1 <= this.cy + this.terrain.height) return;

    const {cols, rows, grid, terrain} = this;
    const overX = Math.ceil(this.canvas.width * .15);
    const overY = Math.ceil(this.canvas.height * .15);
    const a = this.cx = Math.max(0, x0 - overX);
    const b = this.cy = Math.max(0, y0 - overY);
    terrain.width = Math.min(Math.round(cols * pitch), x1 + overX) - a;
    terrain.height = Math.min(Math.round(rows * step) + depth, y1 + overY) - b;
    this.cachedPitch = pitch;
    const g = terrain.getContext('2d', {alpha:false});
    g.fillStyle = '#091123';
    g.fillRect(0, 0, terrain.width, terrain.height);
    const endRow = Math.min(rows, Math.ceil((b + terrain.height) / step));
    const endCol = Math.min(cols, Math.ceil((a + terrain.width) / pitch));
    const startCol = Math.max(0, Math.floor(a / pitch) - 1);
    const tops = ['#456795', '#4b6d9a', '#4e739f', '#486996'];
    const edge = Math.max(1, Math.round(pitch * .045));
    const unit = Math.max(1, Math.round(pitch * .06));
    for (let r = Math.max(0, Math.floor((b - depth) / step) - 1); r < endRow; r++) {
      const y = Math.round(r * step) - b, h = Math.round((r + 1) * step) - b - y;
      for (let c = startCol; c < endCol; c++) {
        const cell = r * cols + c;
        const x = Math.round(c * pitch) - a, w = Math.round((c + 1) * pitch) - a - x;
        const grain = Math.imul(cell ^ (cell >>> 5), 2654435761) >>> 12;
        if (grid[cell] !== 35) { // '#'
          if (pitch >= 13) {
            g.fillStyle = grain & 1 ? '#101c34' : '#0e1a31';
            g.fillRect(x + edge, y + depth + edge, w - edge, h - depth - edge);
            if (pitch > 24 && grain % 3 === 0) {
              g.fillStyle = '#1a2944';
              g.fillRect(x + 3 * unit, y + 7 * unit, unit * 2, unit);
            }
          }
          continue;
        }
        const exposed = r === rows - 1 || grid[cell + cols] !== 35;
        if (exposed && depth) {
          g.fillStyle = '#172e53';
          g.fillRect(x, y + h, w, depth);
          if (pitch > 11) {
            g.fillStyle = '#243e65';
            g.fillRect(x + edge, y + h, w - edge * 2, depth - edge);
          }
        }
        g.fillStyle = tops[grain & 3];
        g.fillRect(x, y, w, h);
        if (pitch < 5) continue;
        // Moonlit north and west edges, shaded south and east bevels.
        g.fillStyle = r && grid[cell - cols] === 35 ? '#5d80a7' : '#81acd2';
        g.fillRect(x, y, w, edge);
        if (pitch < 8) continue;
        g.fillStyle = '#668eb5';
        g.fillRect(x, y + edge, edge, h - edge);
        g.fillStyle = '#304e78';
        g.fillRect(x + w - edge, y + edge, edge, h - edge);
        g.fillStyle = exposed ? '#29436b' : '#365680';
        g.fillRect(x, y + h - edge, w - edge, edge);
        if (pitch < 14) continue;
        // Chips in the stone and occasional ivy on an exposed ledge.
        const chip = x + unit * (2 + ((grain >> 3) & 7));
        const row = y + unit * (2 + ((grain >> 7) & 7));
        if (grain & 4) {
          g.fillStyle = '#395a85';
          g.fillRect(chip, row, 2 * unit, unit);
          g.fillStyle = '#5c7eaa';
          g.fillRect(chip + unit, row + unit, unit, unit);
        }
        if (pitch > 22) {
          g.fillStyle = '#779bc1';
          g.fillRect(x + edge, y + edge, unit * (2 + (grain & 3)), unit);
          g.fillStyle = '#1739653d';
          g.fillRect(x + w - unit * 6, y + h - unit * 3, unit * 5, unit * 2);
          g.fillRect(x + w - unit * 3, y + h - unit * 5, unit * 2, unit * 2);
          if ((grain & 24) === 8) {
            g.fillStyle = '#345780';
            g.fillRect(chip, y, unit, unit * 3);
            g.fillRect(chip + unit, y + unit * 2, unit, unit * 2);
            g.fillRect(chip + 2 * unit, y + unit * 3, unit, unit);
          }
        }
        if (exposed && ((grain >> 10) & 7) === 1) {
          const lip = y + h - unit;
          g.fillStyle = '#22696d';
          g.fillRect(chip - unit, lip, unit * 5, unit * 2);
          g.fillRect(chip, lip + unit, unit, unit * 2);
          g.fillStyle = '#51b79f';
          g.fillRect(chip, lip - unit, unit * 2, unit);
          g.fillRect(chip + 2 * unit, lip, unit, unit);
        }
      }
    }
  }

  drawRoute(frame) {
    const {ctx, cols, x, y, pitch, step, dpr} = this;
    const start = 15 + 5 * frame[13], end = start + frame[14];
    ctx.beginPath();
    for (let i = start; i < end; i++) {
      const id = frame[i];
      ctx.lineTo(x + (id % cols + .5) * pitch, y + (Math.floor(id / cols) + .5) * step);
    }
    ctx.lineJoin = ctx.lineCap = 'round';
    ctx.strokeStyle = frame[12] ? 'hsl(' + (frame[5] * .108 % 360) + ',100%,61%)' : '#ffa600';
    ctx.lineWidth = Math.max(2 * dpr, pitch * .31);
    ctx.globalAlpha = .26;
    ctx.stroke();
    ctx.globalAlpha = 1;
    ctx.lineWidth = Math.max(dpr, pitch * .12);
    ctx.stroke();
  }

  drawActor(index, cell, state, scan) {
    const {ctx, cols, pitch, step, dpr, time} = this;
    const knight = index === 0, portal = index === 11;
    const col = cell % cols;
    const x = Math.round(this.x + (col + .5) * pitch);
    const y = Math.round(this.y + (Math.floor(cell / cols) + .5) * step);
    if (!portal && cell !== this.previous[index]) {
      const old = this.previous[index];
      if (old >= 0 && old % cols !== col) this.left[index] = col < old % cols;
      if (knight && old >= 0) this.steppedAt = time;
      this.previous[index] = cell;
    }
    const size = Math.round(Math.max((knight || portal ? 13 : 9) * dpr, pitch * 1.02));
    if (x < -size || y < -size || x > this.canvas.width + size || y > this.canvas.height + size) return;
    const half = Math.round(size / 2);
    const hover = index === 3 || index === 6 || index === 9;
    const bob = hover ? .055 * (1 + Math.sin(time / 300 + index)) :
      knight && time - this.steppedAt < 95 ? .065 : 0;
    const top = y - half - Math.round((.05 + bob) * size);
    const line = Math.max(1, Math.round(size * .073));
    if (portal || knight || state) {
      const radius = Math.round(size * (1.05 + .11 * Math.sin(time / 325)));
      const light = portal ? 1 : knight ? 0 : state + 1;
      ctx.drawImage(this.glows[light], x - radius, y - radius, radius * 2, radius * 2);
    }
    if (knight) {
      ctx.strokeStyle = '#54dbff';
      ctx.lineWidth = line;
      ctx.beginPath();
      ctx.ellipse(x, y + .32 * size, .43 * size, .18 * size, 0, 0, 2 * Math.PI);
      ctx.stroke();
    }
    if (this.left[index]) {
      ctx.save();
      ctx.translate(x, 0);
      ctx.scale(-1, 1);
      ctx.drawImage(spriteCanvas(index, state), -half, top, size, size);
      ctx.restore();
    } else {
      ctx.drawImage(spriteCanvas(index, state), x - half, top, size, size);
    }
    // Silhouettes remain distinct even when the eye pixels disappear at fit zoom.
    if (state || knight) {
      const mark = top - line;
      const width = Math.round(.24 * size);
      ctx.lineCap = 'square';
      ctx.lineJoin = 'miter';
      ctx.beginPath();
      ctx.moveTo(x - width, mark);
      ctx.lineTo(x, mark + (knight ? .65 : state === 1 ? -.7 : 0) * width);
      ctx.lineTo(x + width, mark);
      ctx.strokeStyle = '#071122';
      ctx.lineWidth = line + 2;
      ctx.stroke();
      ctx.strokeStyle = knight ? '#69eeff' : state === 1 ? '#ff5143' : '#ffcc3b';
      ctx.lineWidth = line;
      ctx.stroke();
      if (scan && state === 2) {
        const sweep = Math.round(Math.sin(time / 120) * .4 * size);
        ctx.fillStyle = '#ffb340';
        ctx.fillRect(x + sweep - line, y + half - line, line * 2, line * 2);
      }
    }
  }

  render(frame, timeMs) {
    const {canvas, ctx, cols, rows} = this;
    const cw = canvas.clientWidth, ch = canvas.clientHeight;
    if (!cw || !ch || !this.grid) return;
    const dpr = this.dpr = Math.min(window.devicePixelRatio || 1, 2.5,
      3000 / Math.max(cw, ch), Math.sqrt(5e6 / (cw * ch)));
    const width = Math.round(cw * dpr), height = Math.round(ch * dpr);
    if (canvas.width !== width) canvas.width = width;
    if (canvas.height !== height) canvas.height = height;
    ctx.clearRect(0, 0, width, height);
    ctx.imageSmoothingEnabled = false;
    this.time = timeMs;
    // Orthographic 25° tilt, with an edge-clamped camera following the knight.
    // Reserve a few physical pixels for the knight and portal at the two
    // outermost cells, even if the scaled tile is smaller than the marker.
    const inset = Math.min(7 * dpr, Math.min(width, height) * .05);
    const fit = Math.min((width - 2 * inset) / cols, (height - 2 * inset) / (rows * .9063 + .1606));
    this.maxZoom = Math.max(1, Math.min(64, 128 * dpr / fit));
    this.zoom = Math.min(this.zoom, this.maxZoom);
    const pitch = this.pitch = fit * this.zoom;
    const step = this.step = .9063 * pitch;
    const depth = Math.round(.1606 * pitch);
    const mapWidth = Math.round(pitch * cols), mapHeight = Math.round(step * rows) + depth;
    const px = (frame[2] % cols + .5) * pitch;
    const py = (Math.floor(frame[2] / cols) + .5) * step + depth * .5;
    const margin = Math.max(0, inset - .4 * pitch);
    const left = Math.round(mapWidth < width - 2 * margin ? (width - mapWidth) / 2 :
      Math.min(margin, Math.max(width - margin - mapWidth, width / 2 - px)));
    const top = Math.round(mapHeight < height - 2 * margin ? (height - mapHeight) / 2 :
      Math.min(margin, Math.max(height - margin - mapHeight, height / 2 - py)));
    this.paintTerrain(Math.max(0, -left), Math.max(0, -top),
      Math.min(mapWidth, width - left), Math.min(mapHeight, height - top), pitch, step, depth);
    ctx.drawImage(this.terrain, left + this.cx, top + this.cy);
    this.x = left;
    this.y = top + depth * .5;
    if (frame[9] && frame[14] > 1) this.drawRoute(frame);
    this.drawActor(11, frame[3], 0, false);
    for (let i = 0, p = 15; i < frame[13]; i++, p += 5) {
      this.drawActor(1 + frame[p] % 10, frame[p + 1], frame[p + 2], frame[p + 4]);
    }
    this.drawActor(0, frame[2], 0, false);
  }
}
