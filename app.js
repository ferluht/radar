// RADAR web: the same convolution reverb in the browser (Web Audio ConvolverNode) + the engineering plate on canvas.
const FILES = ['ir/dubna.wav', 'ir/narofominsk.wav'];
const NAMES = ['Дубна', 'Наро-Фоминск'];
const $ = (id) => document.getElementById(id);
const canvas = $('c'), g = canvas.getContext('2d');
let which = 1;                                   // 0 = Dubna, 1 = Naro-Fominsk
try { const v = new URLSearchParams(location.search).get('ir') ?? localStorage.getItem('radar-ir'); if (v === '0' || v === '1') which = +v; } catch (e) {}

// ------------------------------------------------------------------ audio
const AC = window.AudioContext || window.webkitAudioContext;
const ac = new AC({ latencyHint: 'interactive' });
const input = ac.createGain();                   // everything that is played into the reverb goes through here
const analyser = ac.createAnalyser(); analyser.fftSize = 1024;
input.connect(analyser);
const master = ac.createGain(); master.connect(ac.destination);
const conv = [ac.createConvolver(), ac.createConvolver()], mix = [ac.createGain(), ac.createGain()];
for (let i = 0; i < 2; i++) { conv[i].normalize = false; input.connect(conv[i]); conv[i].connect(mix[i]); mix[i].connect(master); mix[i].gain.value = 0; }
const norm = [1, 1];
let loaded = false;

(async () => {
  try {
    for (let i = 0; i < 2; i++) {
      const buf = await ac.decodeAudioData(await (await fetch(FILES[i])).arrayBuffer());
      let e = 0;                                  // unit L2 energy per channel: both impulses equally loud, wet RMS ~ input RMS
      for (let c = 0; c < buf.numberOfChannels; c++) { const d = buf.getChannelData(c); for (let k = 0; k < d.length; k++) e += d[k] * d[k]; }
      e /= buf.numberOfChannels; norm[i] = e > 1e-20 ? 1 / Math.sqrt(e) : 1;
      conv[i].buffer = buf;
    }
    loaded = true; applyIR(true); document.body.dataset.norm = norm.map((v) => v.toFixed(2)).join(',');
  } catch (err) { say('Не удалось загрузить импульсы: ' + err); }
})();

function applyIR(now) {
  for (let i = 0; i < 2; i++) {
    const v = i === which ? norm[i] : 0;
    if (now) mix[i].gain.value = v; else mix[i].gain.setTargetAtTime(v, ac.currentTime, 0.04);   // crossfade between the two impulses
  }
}
function setIR(i) { which = i; try { localStorage.setItem('radar-ir', String(i)); } catch (e) {} if (loaded) applyIR(false); cachePlate(); }

let noteTimer = 0;
function say(t) { const n = $('note'); n.textContent = t; n.classList.add('show'); clearTimeout(noteTimer); noteTimer = setTimeout(() => n.classList.remove('show'), 6000); }
function setMic(on) { const b = $('mic'); b.classList.toggle('on', on); b.title = b.ariaLabel = on ? 'Выключить микрофон' : 'Включить микрофон'; }
let micStream = null, micNode = null;
const store = { get: (k) => { try { return localStorage.getItem(k) || ''; } catch (e) { return ''; } }, set: (k, v) => { try { localStorage.setItem(k, v); } catch (e) {} } };
let inId = store.get('radar-in'), outId = store.get('radar-out');
function stopMic() { if (micNode) { micNode.disconnect(); micStream.getTracks().forEach((t) => t.stop()); micNode = micStream = null; } setMic(false); }
async function startMic() {
  const audio = { echoCancellation: false, noiseSuppression: false, autoGainControl: false };
  if (inId) audio.deviceId = { exact: inId };
  try {
    micStream = await navigator.mediaDevices.getUserMedia({ audio });
  } catch (err) {
    if (inId && err.name === 'OverconstrainedError') { inId = ''; store.set('radar-in', ''); micStream = await navigator.mediaDevices.getUserMedia({ audio: { ...audio, deviceId: undefined } }); }   // the saved device is gone
    else throw err;
  }
  micNode = ac.createMediaStreamSource(micStream); micNode.connect(input); setMic(true); refreshDevices();
}
$('mic').onclick = async () => {
  await ac.resume();
  if (micNode) { stopMic(); return; }
  try { await startMic(); say('Наденьте наушники: без них микрофон и колонки дадут обратную связь.'); }
  catch (err) { say('Нет доступа к микрофону: ' + err.message + '. Нужен https и разрешение в браузере.'); }
};

// ------------------------------------------------------------------ device choice
const selIn = $('selIn'), selOut = $('selOut'), canSink = typeof ac.setSinkId === 'function';
function fillSel(sel, list, cur, what) {
  sel.textContent = '';
  const add = (v, t) => { const o = document.createElement('option'); o.value = v; o.textContent = t; sel.appendChild(o); };
  add('', 'По умолчанию');
  list.forEach((d, n) => { if (d.deviceId && d.deviceId !== 'default') add(d.deviceId, d.label || what + ' ' + (n + 1)); });
  sel.value = [...sel.options].some((o) => o.value === cur) ? cur : '';
}
async function refreshDevices() {
  let ds = []; try { ds = await navigator.mediaDevices.enumerateDevices(); } catch (e) {}
  fillSel(selIn, ds.filter((d) => d.kind === 'audioinput'), inId, 'Вход');
  if (canSink) fillSel(selOut, ds.filter((d) => d.kind === 'audiooutput'), outId, 'Выход');
  else { selOut.textContent = ''; const o = document.createElement('option'); o.textContent = 'не поддерживается этим браузером'; selOut.appendChild(o); selOut.disabled = true; }
  $('hint').hidden = ds.some((d) => d.label);
}
async function applyOut() { if (!canSink) return; try { await ac.setSinkId(outId || ''); } catch (err) { say('Не удалось выбрать выход: ' + err.message); } }
selIn.onchange = async () => { inId = selIn.value; store.set('radar-in', inId); if (micNode) { stopMic(); try { await startMic(); } catch (err) { say('Не удалось открыть вход: ' + err.message); } } };
selOut.onchange = async () => { outId = selOut.value; store.set('radar-out', outId); await applyOut(); };
$('cfg').onclick = (e) => { e.stopPropagation(); const p = $('panel'); p.hidden = !p.hidden; $('cfg').classList.toggle('on', !p.hidden); if (!p.hidden) { refreshDevices(); $('note').classList.remove('show'); } };
document.addEventListener('pointerdown', (e) => { const p = $('panel'); if (!p.hidden && !p.contains(e.target) && !$('cfg').contains(e.target)) { p.hidden = true; $('cfg').classList.remove('on'); } });
if (navigator.mediaDevices) navigator.mediaDevices.addEventListener?.('devicechange', refreshDevices);
refreshDevices(); applyOut();
$('click').onclick = async () => {
  $('click').classList.add('hit'); setTimeout(() => $('click').classList.remove('hit'), 150);              // a short noise burst: hear the room without a microphone
  await ac.resume();
  const n = Math.round(ac.sampleRate * 0.004), b = ac.createBuffer(1, n, ac.sampleRate), d = b.getChannelData(0);
  for (let i = 0; i < n; i++) d[i] = (Math.random() * 2 - 1) * 0.6 * (1 - i / n);
  const s = ac.createBufferSource(); s.buffer = b; s.connect(input); s.start();
};

// ------------------------------------------------------------------ picture
const plateCv = document.createElement('canvas'), pg = plateCv.getContext('2d');
let K = 1, OX = 0, OY = 0, mobile = false, PW = PLATE_W, PH = PLATE_H, CX = 0;   // K: canvas px per plate unit; OX/OY: plate origin on the canvas; CX: content shift
const ICON_H = 76;                                // room for the icon buttons under the plate on a phone
function layout() {
  const dpr = window.devicePixelRatio || 1, w = window.innerWidth, h = window.innerHeight;
  mobile = h > w * 1.05 && w < 900;
  document.body.classList.toggle('mobile', mobile);
  PW = mobile ? MOB_W : PLATE_W; PH = mobile ? MOB_H : DESK_H; CX = mobile ? -MOB_OX : 0;
  const availH = mobile ? h - ICON_H : h;
  const k = Math.min(w / PW, availH / PH);        // the sheet fills the window
  canvas.style.width = w + 'px'; canvas.style.height = h + 'px';
  canvas.width = Math.round(w * dpr); canvas.height = Math.round(h * dpr);
  K = k * dpr; OX = (canvas.width - PW * K) / 2; OY = ((mobile ? availH * dpr : canvas.height) - PH * K) / 2;
  const t = document.querySelector('.tools'), dp = window.devicePixelRatio || 1;
  t.style.cssText = '';
  if (mobile) { const textEnd = (OY + 360 * K) / dp, mid = (textEnd + h) / 2; t.style.bottom = 'auto'; t.style.top = mid - 23 + 'px'; }   // midway between the end of the text and the bottom edge
  if (!mobile) { t.style.right = Math.max(8, w - (OX + (PW - 16) * K) / dp) + 'px'; t.style.top = (OY + 46 * K) / dp + 'px'; }
  const pn = $('panel'); pn.style.cssText = ''; if (mobile) { pn.style.bottom = (h - parseFloat(t.style.top) + 10) + 'px'; } if (!mobile) { pn.style.right = t.style.right; pn.style.top = (OY + 46 * K) / dp + 56 + 'px'; }
  cachePlate();
}
function cachePlate() {
  plateCv.width = canvas.width; plateCv.height = canvas.height;
  pg.setTransform(1, 0, 0, 1, 0, 0); drawPaper(pg, plateCv.width, plateCv.height, Math.round(plateCv.width * plateCv.height / 160));
  pg.setTransform(K, 0, 0, K, OX, OY); drawPlate(pg, which, mobile, false);
}
window.addEventListener('resize', layout);

// Wavefronts are traced as rays: the source sits on the axis a little above the base, every ray bounces specularly off the
// spherical shell and the floor, and a wave is the curve through the points all rays have reached after the same path length.
const NRAY = 480, SRC_H = 7, rayCache = {};
function tracePaths(w) {
  const D = plateInfo(w), cx = D.cx, cy = D.cy, Ri = D.ri, floor = D.cut, maxS = 4.7 * Ri, out = [];
  for (let k = 0; k < NRAY; k++) {
    const th = 2 * Math.PI * (k + 0.5) / NRAY;                                    // all directions: the downward rays are reflected by the floor
    let x = cx, y = floor - SRC_H, dx = Math.cos(th), dy = -Math.sin(th), s = 0;
    const P = [[s, x, y]];
    for (let n = 0; n < 80 && s < maxS; n++) {
      const px = x - cx, py = y - cy, b = px * dx + py * dy, c = px * px + py * py - Ri * Ri, t = -b + Math.sqrt(Math.max(0, b * b - c));   // exit of the circle
      let tw = t, hitFloor = false;
      if (dy > 1e-9) { const tf = (floor - y) / dy; if (tf > 1e-6 && tf < tw) { tw = tf; hitFloor = true; } }
      x += dx * tw; y += dy * tw; s += tw; P.push([s, x, y]);
      if (hitFloor) { dy = -dy; y = floor - 0.01; }
      else { const nx = (cx - x) / Ri, ny = (cy - y) / Ri, dn = dx * nx + dy * ny; dx -= 2 * dn * nx; dy -= 2 * dn * ny; }
    }
    out.push(P);
  }
  return out;
}
function pathAt(P, s) {
  let j = 1; while (j < P.length - 1 && P[j][0] < s) j++;
  const a = P[j - 1], b = P[j], f = b[0] > a[0] ? Math.min(1, Math.max(0, (s - a[0]) / (b[0] - a[0]))) : 0;
  return [a[1] + (b[1] - a[1]) * f, a[2] + (b[2] - a[2]) * f];
}
const rings = Array.from({ length: 8 }, () => ({ alive: false, s: 0 }));   // s: distance the wave has travelled inside the sphere
let ringCd = 0;
const buf = new Float32Array(1024);
const nameRect = [null, null];

function frame() {
  analyser.getFloatTimeDomainData(buf);
  let pk = 0; for (let i = 0; i < buf.length; i++) pk = Math.max(pk, Math.abs(buf[i]));
  const D = plateInfo(which);
  if (ringCd > 0) ringCd--;
  if (pk > 0.04 && ringCd === 0) { const r = rings.find((q) => !q.alive); if (r) { r.alive = true; r.s = 0; ringCd = 20; } }
  for (const r of rings) if (r.alive) { r.s += 1.3; if (r.s > 4.6 * D.ri) r.alive = false; }               // dies after ~4 reflections

  g.setTransform(1, 0, 0, 1, 0, 0); g.drawImage(plateCv, 0, 0);
  g.setTransform(K, 0, 0, K, OX, OY);
  g.save(); g.translate(CX, 0); g.beginPath(); g.rect(0, 0, PLATE_W, D.cut); g.clip(); g.beginPath(); g.arc(D.cx, D.cy, D.ri - 0.6, 0, 2 * Math.PI); g.clip();   // waves live inside the shell only
  g.lineWidth = 1.1; g.setLineDash([6, 4]);
  const paths = rayCache[which] || (rayCache[which] = tracePaths(which));
  for (const r of rings) if (r.alive) {
    g.strokeStyle = `rgba(29,27,24,${0.8 * Math.exp(-0.7 * r.s / D.ri)})`;       // fades with the path travelled (about one half per wall hit)
    g.beginPath();
    for (let k = 0; k < paths.length; k++) { const q = pathAt(paths[k], r.s); if (k) g.lineTo(q[0], q[1]); else g.moveTo(q[0], q[1]); }
    g.closePath(); g.stroke();
  }
  g.restore(); g.setLineDash([]);

  // header, top centre: the name with the red star, and under it the two sites, the chosen one underlined
  const mid = PW / 2;
  { // page title: top centre of the window, in screen pixels
    const dp = canvas.width / window.innerWidth, fs = (mobile ? 30 : 36) * dp;
    g.setTransform(1, 0, 0, 1, 0, 0); g.textAlign = 'left'; g.fillStyle = INK; g.font = `bold ${fs}px ${FONT}`;
    const tw = g.measureText('RADAR').width, sw = fs * 0.75, gx = (canvas.width - tw - sw) / 2, namesTop = OY + 27 * K, by = Math.max(fs * 0.9, namesTop / 2 + fs * 0.35);   // vertically midway between the window top and the site names
    g.fillText('RADAR', gx, by);
    const cx = gx + tw + fs * 0.45, cy = by - fs * 0.33; g.fillStyle = '#c8372d'; g.beginPath();
    for (let k = 0; k < 10; k++) { const an = -Math.PI / 2 + k * Math.PI / 5, rr = (k % 2 ? 0.17 : 0.34) * fs; g[k ? 'lineTo' : 'moveTo'](cx + rr * Math.cos(an), cy + rr * Math.sin(an)); }
    g.closePath(); g.fill();
    g.setTransform(K, 0, 0, K, OX, OY);
  }
  g.textAlign = 'left';
  g.font = `bold 15px ${FONT}`;
  const ws = NAMES.map((n) => g.measureText(n).width), gap = 26; let x = mid - (ws[0] + ws[1] + gap) / 2;
  for (let i = 0; i < 2; i++) {
    nameRect[i] = [x - 8, 22, ws[i] + 16, 24];
    g.fillStyle = i === which ? INK : PALE; g.fillText(NAMES[i], x, 38);
    if (i === which) g.fillRect(x, 42, ws[i], 1.4);
    x += ws[i] + gap;
  }
  requestAnimationFrame(frame);
}
function hit(e) { const r = canvas.getBoundingClientRect(), d = canvas.width / r.width, x = ((e.clientX - r.left) * d - OX) / K, y = ((e.clientY - r.top) * d - OY) / K; for (let i = 0; i < 2; i++) { const q = nameRect[i]; if (q && x >= q[0] && x <= q[0] + q[2] && y >= q[1] && y <= q[1] + q[3]) return i; } return -1; }
canvas.addEventListener('pointerdown', (e) => { const i = hit(e); if (i >= 0 && i !== which) setIR(i); });
canvas.addEventListener('pointermove', (e) => { canvas.style.cursor = hit(e) >= 0 ? 'pointer' : 'default'; });

document.fonts.ready.then(() => { layout(); requestAnimationFrame(frame); });
