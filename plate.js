// RADAR engineering plate on canvas 2D: a port of Source/Plate.cpp (same geometry, same text). Logical size 720 x 500.
const PLATE_W = 720, PLATE_H = 500, GY = 226;
const PAPER = '#ece6d2', INK = '#1d1b18', GREY = '#5f5a50', PALE = '#8f8878';
const PI = Math.PI;
const FONT = '"DejaVu Serif","Times New Roman",Georgia,serif';

function plateInfo(which) { return which ? { cx: 360, cy: 144, r: 66, gy: GY } : { cx: 360, cy: 174, r: 76, gy: GY }; }

function hsh(i) { i = Math.imul(i >>> 0, 2654435761) >>> 0; i = (i ^ (i >>> 15)) >>> 0; i = Math.imul(i, 2246822519) >>> 0; return (i ^ (i >>> 13)) >>> 0; }
function num(v) { const n = Math.round(v / 50) * 50; return n >= 1000 ? Math.floor(n / 1000) + ' ' + String(n % 1000).padStart(3, '0') : String(n); }

function drawPlate(ctx, which) {
  const naro = which === 1;
  const font = (size, style = '') => { ctx.font = `${style} ${size}px ${FONT}`.trim(); };
  const ln = (x1, y1, x2, y2, w = 0.8, c = INK) => { ctx.strokeStyle = c; ctx.lineWidth = w; ctx.beginPath(); ctx.moveTo(x1, y1); ctx.lineTo(x2, y2); ctx.stroke(); };
  const dashdot = (x1, y1, x2, y2, c = GREY) => { ctx.save(); ctx.setLineDash([9, 2, 1.5, 2]); ln(x1, y1, x2, y2, 0.6, c); ctx.restore(); };
  const rectP = (x, y, w, h) => { const p = new Path2D(); p.rect(x, y, w, h); return p; };
  const ellP = (cx, cy, rx, ry) => { const p = new Path2D(); p.ellipse(cx, cy, rx, ry, 0, 0, 2 * PI); return p; };
  const hatch = (p, bb, sp = 3, w = 0.5, c = GREY, flip = false, rule = 'nonzero') => {
    ctx.save(); ctx.clip(p, rule); ctx.strokeStyle = c; ctx.lineWidth = w; ctx.beginPath();
    for (let t = -bb[3]; t < bb[2]; t += sp) {
      if (!flip) { ctx.moveTo(bb[0] + t, bb[1] + bb[3]); ctx.lineTo(bb[0] + t + bb[3], bb[1]); }
      else { ctx.moveTo(bb[0] + t, bb[1]); ctx.lineTo(bb[0] + t + bb[3], bb[1] + bb[3]); }
    }
    ctx.stroke(); ctx.restore();
  };
  const cutRect = (x, y, w, h, sp = 2.6) => {
    const p = rectP(x, y, w, h); ctx.fillStyle = PAPER; ctx.fill(p); hatch(p, [x, y, w, h], sp, 0.55, GREY);
    ctx.strokeStyle = INK; ctx.lineWidth = 1; ctx.stroke(p);
  };
  const arrow = (tx, ty, dx, dy) => {
    ctx.fillStyle = INK; ctx.beginPath(); ctx.moveTo(tx, ty);
    ctx.lineTo(tx - dx * 7 - dy * 1.9, ty - dy * 7 + dx * 1.9); ctx.lineTo(tx - dx * 7 + dy * 1.9, ty - dy * 7 - dx * 1.9); ctx.closePath(); ctx.fill();
  };
  const dimH = (x1, x2, y, txt) => {
    ln(x1, y, x2, y, 0.7); arrow(x1, y, -1, 0); arrow(x2, y, 1, 0);
    ctx.fillStyle = INK; font(9.5); ctx.textAlign = 'center'; ctx.fillText(txt, (x1 + x2) / 2, y - 3);
  };
  const dimV = (x, y1, y2, txt) => {
    ln(x, y1, x, y2, 0.7); arrow(x, y1, 0, -1); arrow(x, y2, 0, 1);
    ctx.save(); ctx.translate(x - 2, (y1 + y2) / 2); ctx.rotate(-PI / 2);
    ctx.fillStyle = INK; font(9.5); ctx.textAlign = 'center'; ctx.fillText(txt, 0, -3); ctx.restore();
  };
  const figTitle = (cx, y, n) => { ctx.fillStyle = INK; font(11.5, 'bold'); ctx.textAlign = 'center'; ctx.fillText('Фиг. ' + n + '.', cx, y + 11); };
  const spruce = (x, base, h, line) => {
    const T = h > 50 ? 5 : 4, hw = h * 0.27, p = new Path2D();
    p.moveTo(x, base - h);
    for (let t = 0; t < T; t++) { const yb = base - h + (t + 1) * h * 0.9 / T, w = hw * (t + 1) / T + 1; p.lineTo(x + w, yb); p.lineTo(x + w * 0.42, yb); }
    p.lineTo(x + 1, base); p.lineTo(x - 1, base);
    for (let t = T - 1; t >= 0; t--) { const yb = base - h + (t + 1) * h * 0.9 / T, w = hw * (t + 1) / T + 1; p.lineTo(x - w * 0.42, yb); p.lineTo(x - w, yb); }
    p.closePath(); ctx.fillStyle = PAPER; ctx.fill(p); ctx.strokeStyle = line; ctx.lineWidth = 0.8; ctx.stroke(p);
  };
  const leafy = (x, base, h, line) => {
    const cy = base - h * 0.66, rx = h * 0.2 + 2, ry = h * 0.34;
    ln(x, base, x, cy, 0.9, line);
    const p = ellP(x, cy, rx, ry); ctx.fillStyle = PAPER; ctx.fill(p); ctx.strokeStyle = line; ctx.lineWidth = 0.8; ctx.stroke(p);
  };
  const forest = (x0, x1, seed, density, hmin, hmax, line) => {
    for (let x = x0; x < x1; x += 11 / density) {
      const h = hsh(Math.floor(x * 3) + seed), xx = x + (h % 7), ht = hmin + ((h >>> 5) % 100) / 100 * (hmax - hmin);
      if (((h >>> 12) % 5) < 3) spruce(xx, GY - 1, ht, line); else leafy(xx, GY - 1, ht * 0.8, line);
    }
  };
  const fencePost = (x) => { ln(x, GY, x, GY - 24, 1.2); ln(x, GY - 24, x + 6, GY - 30, 1); ln(x, GY - 24, x - 6, GY - 30, 1); };
  const wire = (x1, x2, y) => {
    ctx.strokeStyle = GREY; ctx.lineWidth = 0.6; ctx.beginPath(); ctx.moveTo(x1, y); ctx.quadraticCurveTo((x1 + x2) / 2, y + 5, x2, y); ctx.stroke();
    for (let x = x1 + 6; x < x2 - 3; x += 7) {
      const yy = y + 5 * (1 - Math.pow((x - (x1 + x2) / 2) / ((x2 - x1) / 2), 2)) * 0.5 + 0.2;
      ln(x - 1.5, yy - 1.5, x + 1.5, yy + 1.5, 0.5, GREY); ln(x - 1.5, yy + 1.5, x + 1.5, yy - 1.5, 0.5, GREY);
    }
  };
  const domeSection = (cx, cy, R, t, cutY) => {
    const ph = Math.asin(Math.max(-1, Math.min(1, (cutY - cy) / R))), Ri = R - t;
    ctx.save(); ctx.beginPath(); ctx.rect(0, 0, PLATE_W, cutY); ctx.clip(); ctx.beginPath(); ctx.arc(cx, cy, Ri, 0, 2 * PI); ctx.clip();
    ctx.strokeStyle = PALE; ctx.lineWidth = 0.5;
    for (let k = 1; k < 8; k++) { const rx = Ri * Math.cos(k * PI / 8); ctx.beginPath(); ctx.ellipse(cx, cy, Math.abs(rx), Ri, 0, 0, 2 * PI); ctx.stroke(); }
    for (let k = -3; k <= 3; k++) { const a = k * PI / 8, rx = Ri * Math.cos(a), yy = cy - Ri * Math.sin(a); ctx.beginPath(); ctx.ellipse(cx, yy, rx, rx * 0.14, 0, 0, PI); ctx.stroke(); }
    ctx.restore();
    const ring = new Path2D();
    for (let i = 0; i <= 90; i++) { const th = -ph + (PI + 2 * ph) * i / 90; const x = cx + R * Math.cos(th), y = cy - R * Math.sin(th); if (i === 0) ring.moveTo(x, y); else ring.lineTo(x, y); }
    for (let i = 90; i >= 0; i--) { const th = -ph + (PI + 2 * ph) * i / 90; ring.lineTo(cx + Ri * Math.cos(th), cy - Ri * Math.sin(th)); }
    ring.closePath(); ctx.fillStyle = PAPER; ctx.fill(ring); hatch(ring, [cx - R, cy - R, 2 * R, 2 * R], 2.2, 0.6, INK);
    ctx.strokeStyle = INK; ctx.lineWidth = 1.2; ctx.stroke(ring);
  };

  // ---------------------------------------------------------------- page
  ctx.fillStyle = PAPER; ctx.fillRect(0, 0, PLATE_W, PLATE_H);
  let seed = 77; const rnd = () => { seed = (Math.imul(seed, 1664525) + 1013904223) >>> 0; return seed / 4294967296; };
  for (let i = 0; i < 2200; i++) { ctx.fillStyle = `rgba(107,93,58,${0.02 + rnd() * 0.05})`; ctx.fillRect(rnd() * PLATE_W, rnd() * PLATE_H, 1.2, 1.2); }
  const vg = ctx.createRadialGradient(PLATE_W / 2, PLATE_H / 2, 0, PLATE_W / 2, PLATE_H / 2, Math.hypot(PLATE_W, PLATE_H) / 2);
  vg.addColorStop(0, 'rgba(96,74,32,0)'); vg.addColorStop(1, 'rgba(96,74,32,0.19)'); ctx.fillStyle = vg; ctx.fillRect(0, 0, PLATE_W, PLATE_H);

  ctx.fillStyle = INK; font(11.5, 'italic'); ctx.textAlign = 'right';
  ctx.fillText(naro ? 'Лист 2. (Наро-Фоминск.)' : 'Лист 1. (Дубна.)', PLATE_W - 16, 26);

  // ---------------------------------------------------------------- Fig. 1
  const D = plateInfo(which), cx = D.cx, cy = D.cy, R = D.r;
  figTitle(360, 38, 1);
  if (naro) { forest(24, 206, 3, 1, 38, 64, PALE); forest(500, 696, 9, 1, 38, 64, PALE); } else forest(24, 696, 5, 1.3, 40, 74, PALE);
  const gb = naro ? 244 : 250;
  hatch(rectP(22, GY, 676, gb - GY), [22, GY, 676, gb - GY], 4, 0.5, PALE);
  ln(22, GY, 698, GY, 1.5); ln(22, gb, 698, gb, 0.5, PALE);

  if (naro) {
    for (const x of [40, 68, 96, 624, 652, 680]) fencePost(x);
    for (const y of [GY - 20, GY - 11]) { wire(40, 68, y); wire(68, 96, y); wire(624, 652, y); wire(652, 680, y); }
    const bx0 = 270, bx1 = 450, top = 170;
    cutRect(266, GY, 188, 12, 3);
    ctx.fillStyle = PAPER; ctx.fillRect(bx0, top, bx1 - bx0, GY - top);
    ctx.strokeStyle = GREY; ctx.lineWidth = 0.7;
    for (let x = bx0 + 18; x < bx1 - 12; x += 26) ctx.strokeRect(x, top + 14, 11, 14);
    ctx.strokeRect(bx0 + 6 + 74, GY - 24, 8, 24);
    ln(bx0 + 6, 198, bx1 - 6, 198, 0.6, GREY);
    cutRect(bx0, top - 6, bx1 - bx0, 6); cutRect(bx0, top, 6, GY - top); cutRect(bx1 - 6, top, 6, GY - top);
    cutRect(332, 198, 4, GY - 198); cutRect(402, 198, 4, GY - 198);
    cutRect(214, 192, 56, 4); cutRect(214, 192, 5, GY - 192);
    ctx.fillStyle = PAPER; ctx.fillRect(219, 196, 51, GY - 196); ctx.strokeStyle = GREY; ctx.lineWidth = 0.7; ctx.strokeRect(232, GY - 20, 8, 12);
    ln(270, 192, 270, GY, 1);
    cutRect(450, 200, 42, 4); cutRect(487, 200, 5, GY - 200);
    ctx.fillStyle = PAPER; ctx.fillRect(450, 204, 37, GY - 204); ln(450, 204, 450, GY, 1);
    cutRect(cx - 63 - 8, top - 6 - 5, 16, 5, 2); cutRect(cx + 63 - 8, top - 6 - 5, 16, 5, 2);
    domeSection(cx, cy, R, 3.4, top - 6);
  } else {
    const Ri = R - 3.4, inner = ellP(cx, cy, Ri, Ri);
    ctx.fillStyle = PAPER; ctx.fill(inner);
    ctx.save(); ctx.beginPath(); ctx.rect(0, GY, PLATE_W, 60); ctx.clip(); ctx.clip(inner); ctx.strokeStyle = PALE; ctx.lineWidth = 0.5;
    for (let k = 1; k < 8; k++) { const rx = Ri * Math.cos(k * PI / 8); ctx.beginPath(); ctx.ellipse(cx, cy, Math.abs(rx), Ri, 0, 0, 2 * PI); ctx.stroke(); }
    ctx.restore();
    domeSection(cx, cy, R, 3.4, GY);
    const low = new Path2D(), ph = Math.asin((GY - cy) / R);
    for (let i = 0; i <= 60; i++) { const th = -ph - (PI - 2 * ph) * i / 60; const x = cx + R * Math.cos(th), y = cy - R * Math.sin(th); if (i === 0) low.moveTo(x, y); else low.lineTo(x, y); }
    for (let i = 60; i >= 0; i--) { const th = -ph - (PI - 2 * ph) * i / 60; low.lineTo(cx + Ri * Math.cos(th), cy - Ri * Math.sin(th)); }
    low.closePath(); ctx.fillStyle = PAPER; ctx.fill(low); hatch(low, [cx - R, GY, 2 * R, R + 30], 2.2, 0.6, INK); ctx.strokeStyle = INK; ctx.lineWidth = 1.2; ctx.stroke(low);
    for (let x = cx - R - 26; x < cx + R + 26; x += 7) {
      if (x > cx - R * 0.98 && x < cx + R * 0.98) continue;
      const h = 3 + (hsh(Math.floor(x) * 5) % 5); ln(x, GY, x - 2, GY - h, 0.8); ln(x, GY, x + 1, GY - h - 1, 0.8);
    }
    spruce(cx - R + 6, GY + 2, 58, INK); spruce(cx + R - 8, GY + 2, 66, INK); leafy(cx + R + 26, GY + 2, 48, INK); spruce(cx - R - 30, GY + 2, 60, INK);
  }
  dashdot(cx, 66, cx, naro ? 252 : 258);
  const scale = naro ? 18000 / (2 * 62.9) : 18000 / (2 * R);
  const xl = cx - R, xr = cx + R;
  ln(xl, cy, xl, 63, 0.5, PALE); ln(xr, cy, xr, 63, 0.5, PALE);
  dimH(xl, xr, 66, num(2 * R * scale));
  const topY = cy - R;
  ln(cx + 10, topY, 524, topY, 0.5, PALE);
  dimV(520, topY, GY, num((GY - topY) * scale));
  if (naro) {
    const xs = [214, 270, 450, 492];
    for (const x of xs) ln(x, GY + 18, x, 258, 0.5, PALE);
    for (let i = 0; i < 3; i++) dimH(xs[i], xs[i + 1], 256, num((xs[i + 1] - xs[i]) * scale));
  } else {
    ln(cx + R + 4, gb, 540, gb, 0.5, PALE); ln(cx + R + 4, GY, 540, GY, 0.5, PALE);
    dimV(536, GY, cy + R, num((cy + R - GY) * scale));
  }

  // ---------------------------------------------------------------- Fig. 2..6
  const cyr = 340;
  { // Fig. 2: plan
    const cx2 = 88, r = 41; figTitle(cx2, 270, 2);
    for (let k = 0; k < 12; k++) { const a = k * PI / 6; ln(cx2, cyr, cx2 + (r - 3) * Math.cos(a), cyr + (r - 3) * Math.sin(a), 0.4, PALE); }
    ctx.strokeStyle = PALE; ctx.lineWidth = 0.5; for (const rr of [13, 26]) { ctx.beginPath(); ctx.arc(cx2, cyr, rr, 0, 2 * PI); ctx.stroke(); }
    ctx.strokeStyle = INK; ctx.lineWidth = 1.2; ctx.beginPath(); ctx.arc(cx2, cyr, r, 0, 2 * PI); ctx.stroke();
    ctx.lineWidth = 0.8; ctx.beginPath(); ctx.arc(cx2, cyr, r - 3.4, 0, 2 * PI); ctx.stroke();
    if (naro) {
      const rf = 45; ctx.lineWidth = 1.2; ctx.beginPath(); ctx.arc(cx2, cyr, rf + 4, 0, 2 * PI); ctx.stroke();
      for (let k = 0; k < 16; k++) { const a = k * PI / 8, bx = cx2 + rf * Math.cos(a), by = cyr + rf * Math.sin(a); ctx.fillStyle = PAPER; ctx.beginPath(); ctx.arc(bx, by, 1.9, 0, 2 * PI); ctx.fill(); ctx.strokeStyle = INK; ctx.lineWidth = 0.8; ctx.stroke(); }
    }
    dashdot(cx2 - 60, cyr, cx2 + 60, cyr); dashdot(cx2, cyr - 56, cx2, cyr + 56);
    ctx.fillStyle = INK; font(11, 'italic'); ctx.textAlign = 'center'; ctx.fillText('a', cx2 - 66, cyr - 6); ctx.fillText('b', cx2 + 66, cyr - 6);
  }
  { // Fig. 3: section ab
    const cx3 = 224, R3 = 44, Ri3 = 40, yb = cyr + 8; figTitle(cx3, 270, 3);
    const ring = new Path2D();
    for (let i = 0; i <= 60; i++) { const th = PI * i / 60, x = cx3 + R3 * Math.cos(th), y = yb - R3 * Math.sin(th); if (i === 0) ring.moveTo(x, y); else ring.lineTo(x, y); }
    for (let i = 60; i >= 0; i--) { const th = PI * i / 60; ring.lineTo(cx3 + Ri3 * Math.cos(th), yb - Ri3 * Math.sin(th)); }
    ring.closePath(); ctx.fillStyle = PAPER; ctx.fill(ring); hatch(ring, [cx3 - R3, yb - R3, 2 * R3, R3], 2.2, 0.6, INK); ctx.strokeStyle = INK; ctx.lineWidth = 1.2; ctx.stroke(ring);
    for (let k = 1; k < 6; k++) {
      const th = PI * k / 6, x = cx3 + Ri3 * Math.cos(th), y = yb - Ri3 * Math.sin(th);
      ctx.save(); ctx.translate(x, y); ctx.rotate(PI / 2 - th);
      const rb = rectP(-1.8, 0, 3.6, 6); ctx.fillStyle = PAPER; ctx.fill(rb); hatch(rb, [-1.8, 0, 3.6, 6], 1.8, 0.5, GREY); ctx.strokeStyle = INK; ctx.lineWidth = 0.8; ctx.stroke(rb); ctx.restore();
    }
    ln(cx3 - R3 - 8, yb, cx3 + R3 + 8, yb, 0.8); dashdot(cx3, cyr - 46, cx3, cyr + 30);
    ctx.fillStyle = INK; font(11, 'italic'); ctx.textAlign = 'center'; ctx.fillText('a b', cx3, cyr + 25);
  }
  { // Fig. 4: flange / joint detail
    const cx4 = 360, y0 = cyr + 22; figTitle(cx4, 270, 4);
    cutRect(cx4 - 56, y0 - 14, 112, 14, 2.8); cutRect(cx4 - 40, y0 - 24, 80, 10, 2.4);
    for (const s of [-1, 1]) {
      const bx = cx4 + s * 28; ctx.fillStyle = PAPER; ctx.fillRect(bx - 2.5, y0 - 31, 5, 38); ctx.strokeStyle = INK; ctx.lineWidth = 0.9;
      ctx.strokeRect(bx - 2.5, y0 - 31, 5, 38); ctx.strokeRect(bx - 6, y0 - 36, 12, 5); ctx.strokeRect(bx - 6, y0 + 6, 12, 5); dashdot(bx, y0 - 44, bx, y0 + 18);
    }
    const wall = new Path2D(); wall.moveTo(cx4 - 4, y0 - 24); wall.lineTo(cx4 + 3, y0 - 24); wall.lineTo(cx4 + 10, y0 - 70); wall.lineTo(cx4 + 3, y0 - 70); wall.closePath();
    ctx.fillStyle = PAPER; ctx.fill(wall); hatch(wall, [cx4 - 4, y0 - 70, 14, 46], 2, 0.55, INK); ctx.strokeStyle = INK; ctx.lineWidth = 1.1; ctx.stroke(wall);
    ln(cx4 + 2, y0 - 72, cx4 + 11, y0 - 72, 0.8); ln(cx4 + 4, y0 - 76, cx4 + 13, y0 - 66, 0.8);
    dimV(cx4 - 66, y0 - 14, y0, '60'); dimH(cx4 - 28, cx4 + 28, y0 + 22, '420');
  }
  { // Fig. 5: panel net
    const cx5 = 496, R5 = 44; figTitle(cx5, 270, 5);
    const v = [], w = [];
    for (let i = 0; i < 6; i++) { const a = i * PI / 3; v.push([cx5 + R5 * Math.cos(a), cyr + R5 * Math.sin(a)]); w.push([cx5 + R5 * 0.5 * Math.cos(a + PI / 6), cyr + R5 * 0.5 * Math.sin(a + PI / 6)]); }
    for (let i = 0; i < 6; i++) {
      const j = (i + 1) % 6;
      ln(v[i][0], v[i][1], v[j][0], v[j][1], 1.2); ln(cx5, cyr, v[i][0], v[i][1], 0.6, GREY);
      ln(w[i][0], w[i][1], v[i][0], v[i][1], 0.5, GREY); ln(w[i][0], w[i][1], v[j][0], v[j][1], 0.5, GREY); ln(w[i][0], w[i][1], w[j][0], w[j][1], 0.5, GREY);
    }
    const t = new Path2D(); t.moveTo(cx5, cyr); t.lineTo(v[0][0], v[0][1]); t.lineTo(w[0][0], w[0][1]); t.closePath(); hatch(t, [cx5, cyr - 20, R5, 40], 2, 0.5, INK);
    dimH(v[3][0], v[0][0], cyr + R5 * 0.866 + 10, '1 800');
  }
  { // Fig. 6: fence post / burial detail
    const cx6 = 632, gy = cyr + 18; figTitle(cx6, 270, 6);
    ln(cx6 - 46, gy, cx6 + 46, gy, 1.4);
    const sh = naro ? 24 : 36; hatch(rectP(cx6 - 46, gy, 92, sh), [cx6 - 46, gy, 92, sh], 3.5, 0.5, PALE);
    if (naro) {
      for (const x of [cx6 - 30, cx6 + 30]) {
        cutRect(x - 7, gy, 14, 20, 2.2); ctx.fillStyle = PAPER; ctx.fillRect(x - 2.5, gy - 52, 5, 52); ctx.strokeStyle = INK; ctx.lineWidth = 1; ctx.strokeRect(x - 2.5, gy - 52, 5, 52);
        ln(x, gy - 52, x + 7, gy - 59, 1); ln(x, gy - 52, x - 7, gy - 59, 1);
      }
      for (const y of [gy - 44, gy - 34, gy - 24]) wire(cx6 - 30, cx6 + 30, y);
      dimV(cx6 - 40, gy - 52, gy, '2 400');
    } else {
      const rc = 30, ccy = gy + 4, inner = ellP(cx6, ccy, rc, rc); ctx.fillStyle = PAPER; ctx.fill(inner);
      const ring = new Path2D(); ring.ellipse(cx6, ccy, rc + 3.4, rc + 3.4, 0, 0, 2 * PI); ring.moveTo(cx6 + rc, ccy); ring.ellipse(cx6, ccy, rc, rc, 0, 0, 2 * PI);
      hatch(ring, [cx6 - rc - 4, ccy - rc - 4, 2 * rc + 8, 2 * rc + 8], 2, 0.6, INK, false, 'evenodd'); ctx.strokeStyle = INK; ctx.lineWidth = 1.1; ctx.stroke(ring);
      ln(cx6 - 46, gy, cx6 - rc - 3.4, gy, 1.4); ln(cx6 + rc + 3.4, gy, cx6 + 46, gy, 1.4);
      for (let x = cx6 - 44; x < cx6 + 44; x += 8) { if (Math.abs(x - cx6) < 28) continue; ln(x, gy, x - 2, gy - 6, 0.8); }
      dimV(cx6 - 44, gy, gy + 34, '2 800');
    }
  }

  // ---------------------------------------------------------------- caption
  const cap = naro
    ? 'Фиг. 1. Продольный разрез купола на здании. Фиг. 2. Вид сверху с кольцом фланца. Фиг. 3. Сечение по ab. Фиг. 4. Узел крепления купола к фланцу в увеличенном масштабе. Фиг. 5. Схема панелей оболочки. Фиг. 6. Ограждение на столбах.'
    : 'Фиг. 1. Продольный разрез шара, заглублённого в грунт. Фиг. 2. Вид сверху. Фиг. 3. Сечение по ab. Фиг. 4. Узел стыка оболочки в увеличенном масштабе. Фиг. 5. Схема панелей оболочки. Фиг. 6. Заглубление шара в грунт.';
  ctx.fillStyle = INK; font(12.5, 'bold'); ctx.textAlign = 'center';
  { const maxW = PLATE_W - 68, words = cap.split(' '); let line = '', y = 408;
    for (const wd of words) { const t = line ? line + ' ' + wd : wd; if (ctx.measureText(t).width > maxW && line) { ctx.fillText(line, PLATE_W / 2, y); y += 16; line = wd; } else line = t; }
    ctx.fillText(line, PLATE_W / 2, y); }
  font(13.5, 'bold italic'); ctx.fillText('Свёрточный ревербератор на основе импульсной характеристики системы ПРО А-35.', PLATE_W / 2, 474);
}
