// RADAR engineering plate on canvas 2D: a port of Source/Plate.cpp (same geometry, same text). Logical size 720 x 500.
const PLATE_W = 720, PLATE_H = 500, GY = 226;
const SHOW_ALL = false;                          // the web version shows Fig. 1 only; flip to bring Figs. 2-6 back
const DESK_H = 350;
const MOB_W = 340, MOB_H = 372, MOB_OX = 190;      // portrait layout: only Fig. 1 (the sphere), cropped around the dome
const PAPER = '#ece6d2', INK = '#1d1b18', GREY = '#5f5a50', PALE = '#8f8878';
const PI = Math.PI;
const FONT = '"DejaVu Serif","Times New Roman",Georgia,serif';

// ri: inner radius of the shell; cut: the horizontal plane where the sphere is truncated (roof of the hall / foundation ring)
function plateInfo(which) { return which ? { cx: 360, cy: 144, r: 66, ri: 62.6, cut: 164, gy: GY } : { cx: 360, cy: 174, r: 76, ri: 72.6, cut: GY - 10, gy: GY }; }

function hsh(i) { i = Math.imul(i >>> 0, 2654435761) >>> 0; i = (i ^ (i >>> 15)) >>> 0; i = Math.imul(i, 2246822519) >>> 0; return (i ^ (i >>> 13)) >>> 0; }
function num(v) { const n = Math.round(v / 50) * 50; return n >= 1000 ? Math.floor(n / 1000) + ' ' + String(n % 1000).padStart(3, '0') : String(n); }

// the sheet itself: paper, grain, darker edges (also used by the page to paper over the whole window)
function drawPaper(ctx, W, H, grains) {
  ctx.fillStyle = PAPER; ctx.fillRect(0, 0, W, H);
  let seed = 77; const rnd = () => { seed = (Math.imul(seed, 1664525) + 1013904223) >>> 0; return seed / 4294967296; };
  const sz = Math.max(1.2, Math.sqrt(W * H / (PLATE_W * PLATE_H)) * 0.8);
  for (let i = 0; i < grains; i++) { ctx.fillStyle = `rgba(107,93,58,${0.02 + rnd() * 0.05})`; ctx.fillRect(rnd() * W, rnd() * H, sz, sz); }
  const vg = ctx.createRadialGradient(W / 2, H / 2, 0, W / 2, H / 2, Math.hypot(W, H) / 2);
  vg.addColorStop(0, 'rgba(96,74,32,0)'); vg.addColorStop(1, 'rgba(96,74,32,0.19)'); ctx.fillStyle = vg; ctx.fillRect(0, 0, W, H);
}

function drawPlate(ctx, which, mobile = false, bg = true, bare = false) {   // bare: the drawing only, no labels, figure titles or captions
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
    ctx.fillStyle = INK; font(9.5); ctx.textAlign = 'center'; ctx.fillText('~' + txt, (x1 + x2) / 2, y - 3);
  };
  const dimV = (x, y1, y2, txt) => {
    ln(x, y1, x, y2, 0.7); arrow(x, y1, 0, -1); arrow(x, y2, 0, 1);
    ctx.save(); ctx.translate(x - 2, (y1 + y2) / 2); ctx.rotate(-PI / 2);
    ctx.fillStyle = INK; font(9.5); ctx.textAlign = 'center'; ctx.fillText('~' + txt, 0, -3); ctx.restore();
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
  // honeycomb of hexagonal cells (pointy-top, circumradius r) filling the clip region; the grid is rotated by ang around (px,py)
  const honeycomb = (p, bb, r, ang = 0, px = 0, py = 0, w = 0.45, c = GREY) => {
    ctx.save(); ctx.clip(p); ctx.translate(px, py); ctx.rotate(ang); ctx.translate(-px, -py);
    ctx.strokeStyle = c; ctx.lineWidth = w; ctx.beginPath();
    const dx = Math.sqrt(3) * r, dy = 1.5 * r, ext = Math.hypot(bb[2], bb[3]) + 2 * r;
    const x0 = px - ext, y0 = py - ext;
    for (let row = 0; row * dy < 2 * ext; row++) for (let col = 0; col * dx < 2 * ext; col++) {
      const hx = x0 + col * dx + (row & 1 ? dx / 2 : 0), hy = y0 + row * dy;
      for (let k = 0; k < 6; k++) { const a = PI / 6 + k * PI / 3 - PI / 3; const X = hx + r * Math.cos(a), Y = hy + r * Math.sin(a); if (k === 0) ctx.moveTo(X, Y); else ctx.lineTo(X, Y); }
      ctx.closePath();
    }
    ctx.stroke(); ctx.restore();
  };

  // meridians and parallels drawn on the inside of the sphere
  const isoLines = (cx, cy, Ri) => {
    ctx.strokeStyle = PALE; ctx.lineWidth = 0.5;
    for (let k = 1; k < 8; k++) { const rx = Ri * Math.cos(k * PI / 8); ctx.beginPath(); ctx.ellipse(cx, cy, Math.abs(rx), Ri, 0, 0, 2 * PI); ctx.stroke(); }
    for (let k = -3; k <= 3; k++) { const a = k * PI / 8, rx = Ri * Math.cos(a), yy = cy - Ri * Math.sin(a); ctx.beginPath(); ctx.ellipse(cx, yy, rx, rx * 0.14, 0, 0, PI); ctx.stroke(); }
  };
  // shell of a sphere (centre cx,cy, outer radius R, thickness t) cut by the horizontal plane y = cutY; both ends are horizontal
  const domeSection = (cx, cy, R, t, cutY, lines = true, fill = true) => {
    const Ri = R - t, d = cutY - cy, po = Math.asin(Math.max(-1, Math.min(1, d / R))), pi_ = Math.asin(Math.max(-1, Math.min(1, d / Ri)));
    if (lines || fill) {
      ctx.save(); ctx.beginPath(); ctx.rect(0, 0, PLATE_W, cutY); ctx.clip(); ctx.beginPath(); ctx.arc(cx, cy, Ri, 0, 2 * PI); ctx.clip();
      if (fill) { ctx.fillStyle = PAPER; ctx.fillRect(0, 0, PLATE_W, PLATE_H); }
      if (lines) {
        isoLines(cx, cy, Ri);
      }
      ctx.restore();
    }
    const ring = new Path2D(), N = 90;
    for (let i = 0; i <= N; i++) { const th = -po + (PI + 2 * po) * i / N; const x = cx + R * Math.cos(th), y = cy - R * Math.sin(th); if (i === 0) ring.moveTo(x, y); else ring.lineTo(x, y); }
    for (let i = N; i >= 0; i--) { const th = -pi_ + (PI + 2 * pi_) * i / N; ring.lineTo(cx + Ri * Math.cos(th), cy - Ri * Math.sin(th)); }
    ring.closePath(); ctx.fillStyle = PAPER; ctx.fill(ring); hatch(ring, [cx - R, cy - R, 2 * R, 2 * R], 2.2, 0.6, INK);
    ctx.strokeStyle = INK; ctx.lineWidth = 1.2; ctx.stroke(ring);
  };
  const DUB_CUT = GY - 10;                                       // where the Dubna sphere stands on its foundation ring

  // ---------------------------------------------------------------- page
  const W = mobile ? MOB_W : PLATE_W, H = mobile ? MOB_H : DESK_H;
  if (bg) drawPaper(ctx, W, H, mobile ? 800 : 2200);
  if (mobile) { ctx.save(); ctx.translate(-MOB_OX, 0); }

  if (!mobile && !bare) { ctx.fillStyle = INK; font(11.5, 'italic'); ctx.textAlign = 'right'; }
  if (!mobile && !bare) ctx.fillText(naro ? 'Лист 2. (Наро-Фоминск.)' : 'Лист 1. (Дубна.)', PLATE_W - 16, 26);

  // ---------------------------------------------------------------- Fig. 1
  const D = plateInfo(which), cx = D.cx, cy = D.cy, R = D.r;
  if (!mobile && !bare) figTitle(80, 44, 1);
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
    domeSection(cx, cy, R, 3.4, top - 6, true, false);
  } else {
    // the sphere stands on a ring foundation; nothing of it is buried
    const Rd = R - 3.4, d = DUB_CUT - cy, ao = R * Math.cos(Math.asin(d / R)), ai = Rd * Math.cos(Math.asin(d / Rd));
    const fb = GY + 14;                                          // bottom of the footing
    domeSection(cx, cy, R, 3.4, DUB_CUT, true, true);
    ctx.fillStyle = PAPER; ctx.fillRect(cx - ai, DUB_CUT - 0.5, 2 * ai, GY - DUB_CUT + 0.5);   // the hall behind the section hides the forest
    ctx.save(); ctx.beginPath(); ctx.rect(cx - ai, DUB_CUT - 0.5, 2 * ai, GY - DUB_CUT + 0.5); ctx.clip(); ctx.beginPath(); ctx.arc(cx, cy, Rd, 0, 2 * PI); ctx.clip(); isoLines(cx, cy, Rd); ctx.restore();   // the grid runs on down to the ground
    for (const sg of [-1, 1]) {
      const x0 = sg < 0 ? cx - ao - 4 : cx + ai - 5;
      cutRect(x0, DUB_CUT, ao - ai + 9, fb - DUB_CUT, 2.4);
    }
    ln(cx - ai + 5, GY, cx + ai - 5, GY, 1.5);                               // the ground line continues between the footings
  }
  dashdot(cx, 70, cx, naro ? 252 : 258);
  const scale = naro ? 30000 / (2 * R) : 18000 / (2 * R);
  const xl = cx - R, xr = cx + R;
  ln(xl, cy, xl, 70, 0.5, PALE); ln(xr, cy, xr, 70, 0.5, PALE);
  dimH(xl, xr, 73, num(2 * R * scale));
  const topY = cy - R;
  ln(cx + 10, topY, 524, topY, 0.5, PALE);
  dimV(520, topY, GY, num((GY - topY) * scale));
  if (naro) {
    const xs = [214, 270, 450, 492];
    for (const x of xs) ln(x, GY + 18, x, 258, 0.5, PALE);
    for (let i = 0; i < 3; i++) dimH(xs[i], xs[i + 1], 256, num((xs[i + 1] - xs[i]) * scale));
  } else {
    const d = DUB_CUT - cy, ao = R * Math.cos(Math.asin(d / R)), xl2 = cx - ao - 4, xr2 = cx + ao + 4;
    ln(xl2, GY + 16, xl2, 258, 0.5, PALE); ln(xr2, GY + 16, xr2, 258, 0.5, PALE);
    dimH(xl2, xr2, 256, num((xr2 - xl2) * scale));
  }

  // ---------------------------------------------------------------- Fig. 2..6
  const cyr = 340;
  if (SHOW_ALL) { // Fig. 2: plan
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
  if (SHOW_ALL) { // Fig. 3: section ab (the same truncated sphere as Fig. 1, on a smaller scale)
    const cx3 = 224, R3 = 41, yb = cyr + 14; figTitle(cx3, 270, 3);
    const dN = (naro ? (170 - 6 - 144) / 66 : (DUB_CUT - 174) / 76) * R3;   // the centre sits dN above the cut plane
    const c3 = yb - dN;
    domeSection(cx3, c3, R3, 2.6, yb, false, false);
    const ao = R3 * Math.cos(Math.asin(dN / R3));
    for (const sg of [-1, 1]) cutRect(sg < 0 ? cx3 - ao - 4 : cx3 + ao - 8, yb, 12, 5, 2);
    ln(cx3 - R3 - 10, yb + 5, cx3 + R3 + 10, yb + 5, 0.8);
    dashdot(cx3, c3 - R3 - 6, cx3, yb + 14);
    ctx.fillStyle = INK; font(11, 'italic'); ctx.textAlign = 'center';
    ctx.fillText('a', cx3 - R3 - 17, yb + 9); ctx.fillText('b', cx3 + R3 + 17, yb + 9);
  }
  if (SHOW_ALL) { // Fig. 4: joint of the shell with its ring (enlarged)
    const cx4 = 360, y0 = cyr + 26; figTitle(cx4, 270, 4);
    cutRect(cx4 - 58, y0 - 14, 116, 14, 2.8);                       // concrete ring beam
    cutRect(cx4 - 34, y0 - 20, 68, 6, 2.2);                         // ring flange
    cutRect(cx4 - 34, y0 - 26, 68, 6, 2.2);                         // flange of the shell
    const wall = new Path2D(); wall.moveTo(cx4 - 6, y0 - 26); wall.lineTo(cx4 - 6, y0 - 70); wall.lineTo(cx4 - 2, y0 - 73); wall.lineTo(cx4 + 2, y0 - 67); wall.lineTo(cx4 + 6, y0 - 70); wall.lineTo(cx4 + 6, y0 - 26); wall.closePath();
    ctx.fillStyle = PAPER; ctx.fill(wall); honeycomb(wall, [cx4 - 6, y0 - 73, 12, 47], 2.1, 0, cx4, y0 - 50, 0.5, INK);   // honeycomb core between two skins
    ln(cx4 - 5, y0 - 26, cx4 - 5, y0 - 70.5, 2, INK); ln(cx4 + 5, y0 - 26, cx4 + 5, y0 - 70.5, 2, INK);                    // the two glass-fibre skins
    ctx.strokeStyle = INK; ctx.lineWidth = 0.9; ctx.stroke(wall);
    ctx.fillStyle = INK;                                           // welds
    for (const s of [-1, 1]) { ctx.beginPath(); ctx.moveTo(cx4 + s * 6, y0 - 26); ctx.lineTo(cx4 + s * 6, y0 - 38); ctx.lineTo(cx4 + s * 13, y0 - 26); ctx.closePath(); ctx.fill(); }
    for (const s of [-1, 1]) {                                      // bolts
      const bx = cx4 + s * 22;
      ctx.fillStyle = PAPER; ctx.fillRect(bx - 2.2, y0 - 31, 4.4, 36); ctx.strokeStyle = INK; ctx.lineWidth = 0.9; ctx.strokeRect(bx - 2.2, y0 - 31, 4.4, 36);
      ctx.fillRect(bx - 5.5, y0 - 31 - 4, 11, 4); ctx.strokeRect(bx - 5.5, y0 - 31 - 4, 11, 4);
      ctx.fillRect(bx - 5.5, y0 + 5, 11, 4); ctx.strokeRect(bx - 5.5, y0 + 5, 11, 4);
      dashdot(bx, y0 - 42, bx, y0 + 15);
    }
    dashdot(cx4, y0 - 82, cx4, y0 + 15);
    dimV(cx4 + 72, y0 - 14, y0, '60'); dimH(cx4 - 22, cx4 + 22, y0 + 22, '420');
  }
  if (SHOW_ALL) { // Fig. 5: a panel is a sector of the sphere: a trapezoid with arched sides; sandwich of two skins and a honeycomb core (the upper skin cut away)
    const cx5 = 496, topY = cyr - 26, botY = cyr + 26, tw = 16, bw = 36; figTitle(cx5, 270, 5);
    const P = new Path2D();
    P.moveTo(cx5 - tw, topY); P.quadraticCurveTo(cx5, topY - 4, cx5 + tw, topY);
    P.quadraticCurveTo(cx5 + (tw + bw) / 2 + 6, (topY + botY) / 2, cx5 + bw, botY);
    P.quadraticCurveTo(cx5, botY + 6, cx5 - bw, botY);
    P.quadraticCurveTo(cx5 - (tw + bw) / 2 - 6, (topY + botY) / 2, cx5 - tw, topY); P.closePath();
    ctx.fillStyle = PAPER; ctx.fill(P);
    honeycomb(P, [cx5 - bw, topY - 4, 2 * bw, botY - topY + 10], 3.4, 0, cx5, cyr);
    // the upper skin covers the top part: hatched, separated from the cells by a torn edge
    const tear = []; for (let i = 0; i <= 12; i++) { const x = cx5 - 44 + i * 88 / 12; tear.push([x, cyr + 1 - (x - (cx5 - 44)) * 0.12 + (i & 1 ? 2.5 : -2.5)]); }
    const skin = new Path2D(); skin.moveTo(cx5 - 44, topY - 12); skin.lineTo(cx5 + 44, topY - 12); for (let i = 12; i >= 0; i--) skin.lineTo(tear[i][0], tear[i][1]); skin.closePath();
    ctx.save(); ctx.clip(P); ctx.fillStyle = PAPER; ctx.fill(skin); ctx.restore();
    ctx.save(); ctx.clip(P); hatch(skin, [cx5 - 44, topY - 12, 88, 70], 2.6, 0.4, GREY, true); ctx.restore();
    ctx.save(); ctx.clip(P); ctx.strokeStyle = INK; ctx.lineWidth = 0.9; ctx.beginPath(); tear.forEach((q, i) => i ? ctx.lineTo(q[0], q[1]) : ctx.moveTo(q[0], q[1])); ctx.stroke(); ctx.restore();
    ctx.strokeStyle = INK; ctx.lineWidth = 1.3; ctx.stroke(P);
    dashdot(cx5, topY - 10, cx5, botY + 12);
    dimH(cx5 - bw, cx5 + bw, botY + 14, '1 800'); dimV(cx5 + 54, topY, botY, '3 200');
  }
  if (SHOW_ALL) { // Fig. 6: fence post (Naro-Fominsk) / footing of the sphere (Dubna)
    const cx6 = 632, gy = cyr + 18; figTitle(cx6, 270, 6);
    if (naro) {
      ln(cx6 - 46, gy, cx6 + 46, gy, 1.4);
      hatch(rectP(cx6 - 46, gy, 92, 24), [cx6 - 46, gy, 92, 24], 3.5, 0.5, PALE);
      for (const x of [cx6 - 30, cx6 + 30]) {
        cutRect(x - 7, gy, 14, 20, 2.2); ctx.fillStyle = PAPER; ctx.fillRect(x - 2.5, gy - 52, 5, 52); ctx.strokeStyle = INK; ctx.lineWidth = 1; ctx.strokeRect(x - 2.5, gy - 52, 5, 52);
        ln(x, gy - 52, x + 7, gy - 59, 1); ln(x, gy - 52, x - 7, gy - 59, 1);
      }
      for (const y of [gy - 44, gy - 34, gy - 24]) wire(cx6 - 30, cx6 + 30, y);
      dimV(cx6 - 40, gy - 52, gy, '2 400');
    } else {
      ln(cx6 - 50, gy, cx6 + 50, gy, 1.4);
      hatch(rectP(cx6 - 50, gy, 100, 36), [cx6 - 50, gy, 100, 36], 3.5, 0.5, PALE);
      ln(cx6 - 50, gy + 36, cx6 + 50, gy + 36, 0.5, PALE);
      cutRect(cx6 - 24, gy - 8, 34, 30, 2.4);                         // footing ring with its plinth
      cutRect(cx6 + 10, gy, 40, 6, 2.4);                              // floor slab
      const tilt = 33.5 * PI / 180, L = 46, x0 = cx6 - 12, yw = gy - 8, th = 10;    // shell wall: the tangent of the sphere at its foot
      const sn = Math.sin(tilt), cs = Math.cos(tilt), tx = x0 + L * sn, ty = yw - L * cs;
      const w = new Path2D(); w.moveTo(x0, yw); w.lineTo(tx, ty); w.lineTo(tx + th * 0.3, ty + 3); w.lineTo(tx + th * 0.65, ty - 2); w.lineTo(tx + th, ty); w.lineTo(x0 + th, yw); w.closePath();
      ctx.fillStyle = PAPER; ctx.fill(w); honeycomb(w, [x0, ty - 2, th + L * sn, L + 2], 1.9, tilt, x0 + th / 2, yw, 0.5, INK);
      ln(x0 + 0.9 * cs, yw + 0.9 * sn * 0, tx + 0.9, ty + 0.5, 1.8, INK); ln(x0 + th - 0.9, yw, tx + th - 0.9, ty + 0.5, 1.8, INK);
      ctx.strokeStyle = INK; ctx.lineWidth = 0.9; ctx.stroke(w);
      dimV(cx6 - 38, gy - 8, gy + 22, '2 100');
    }
  }

  if (mobile) ctx.restore();
  if (bare) return;
  // ---------------------------------------------------------------- caption
  const cap = naro
    ? 'Фиг. 1 — продольный разрез купола на здании; 2 — вид сверху с кольцом фланца; 3 — сечение по ab; 4 — узел крепления купола к фланцу (увеличено); 5 — сотовая панель оболочки; 6 — ограждение.'
    : 'Фиг. 1 — продольный разрез шара на фундаментном кольце; 2 — вид сверху; 3 — сечение по ab; 4 — узел крепления оболочки к кольцу (увеличено); 5 — сотовая панель оболочки; 6 — фундаментное кольцо.';
  const wrap = (txt, maxW, y, lh) => {
    const words = txt.split(' '); let line = '';
    for (const wd of words) { const t = line ? line + ' ' + wd : wd; if (ctx.measureText(t).width > maxW && line) { ctx.fillText(line, W / 2, y); y += lh; line = wd; } else line = t; }
    ctx.fillText(line, W / 2, y);
  };
  const ttl = naro ? 'Свёрточный ревербератор на основе импульсной характеристики системы ПРО А-35.' : 'Свёрточный ревербератор на основе импульсной характеристики шара под Дубной.';
  if (mobile) {
    ctx.fillStyle = GREY; font(10.5, 'italic'); ctx.textAlign = 'center'; ctx.fillText(naro ? 'Лист 2. (Наро-Фоминск.)' : 'Лист 1. (Дубна.)', W / 2, 300);
    ctx.fillStyle = INK; font(13, 'bold italic'); wrap(ttl, W - 36, 322, 17); return;
  }
  ctx.fillStyle = INK;
  font(12, 'bold italic'); ctx.fillText(ttl, PLATE_W / 2, DESK_H - 28);
}
