// Executa as regras originais, extraídas do index.html, e imprime os resultados.
// rules_test.cpp faz as mesmas contas em C++; run.sh compara as duas saídas.
const fs = require('fs'), path = require('path');
const src = fs.readFileSync(path.join(__dirname, '../../index.html'), 'utf8');
const lines = src.split('\n');
// Diferença proposital: no original, um inimigo morto pelo Espelho da Verdade voltava ao estado
// "quebrado" e podia ser finalizado de novo, com saque em dobro. A versão em C++ não faz isso.
const fixMirror = code => {
  const bug = 'if(e.post>=e.maxPost)breakEnemy(e);return;}', fix = "if(e.post>=e.maxPost&&e.state!=='dead')breakEnemy(e);return;}";
  if (!code.includes(bug)) throw new Error('trecho do Espelho não encontrado');
  return code.replace(bug, fix);
};
const between = (from, to) => {
  const a = lines.findIndex(l => l.startsWith(from)), b = lines.findIndex((l, i) => i > a && l.startsWith(to));
  if (a < 0 || b < 0) throw new Error('trecho não encontrado: ' + from);
  return lines.slice(a, b).join('\n');
};
class V {
  constructor(x = 0, y = 0, z = 0) { Object.assign(this, { x, y, z }); }
  clone() { return new V(this.x, this.y, this.z); }
  add(o) { this.x += o.x; this.y += o.y; this.z += o.z; return this; }
  sub(o) { this.x -= o.x; this.y -= o.y; this.z -= o.z; return this; }
  addScaledVector(o, s) { this.x += o.x * s; this.y += o.y * s; this.z += o.z * s; return this; }
  length() { return Math.hypot(this.x, this.y, this.z); }
  normalize() { const l = this.length() || 1; this.x /= l; this.y /= l; this.z /= l; return this; }
  dot(o) { return this.x * o.x + this.y * o.y + this.z * o.z; }
}
const code = `
const Math=Object.create(globalThis.Math,Object.getOwnPropertyDescriptors(globalThis.Math));
let RNG=Math.random;const rand=(a,b)=>a+RNG()*(b-a);const clamp=(x,a,b)=>Math.max(a,Math.min(b,x));
let STAGE=0,MODE='world',GOD=false,gt=0,slowT=0,fovKick=0,dmgFlash=0,fxL=0,lockT=null;
const DOM={on:false,stage:0},FX={};const inDom=()=>false,nop=()=>{};
const burst=nop,slashFx=nop,shockwave=nop,dmgNum=nop,sfx=nop,shake=nop,hitStop=nop,toast=nop,banner=nop,pose=nop,screenFlash=nop,dropLoot=nop,checkCostumes=nop,onDungeonClear=nop,nearest=nop;
const fxLight={color:{setHex:nop},position:{copy:nop}};
const P={m:{},hp:0,maxHp:0};
const chestOf=e=>e.pos.clone();
function endMove(){P.state='idle';}
${lines.find(l => l.startsWith('function mulberry32'))}
${between('const DG=52', 'function setDungeonAtmos')}
${between('const RAR=', '/* ---------- trajes')}
${between('const KINDS=', 'function spawn(')}
${between('const MOVES=', 'function moveDir')}
${fixMirror(between('function hurtPlayer', '/* ---------- loot'))}
${between('function upCost', 'function card(')}
return {
  P, KINDS, MOVES, ARTS, UNIQ, AFF, SLOT_KEYS, mulberry32, genDungeon, makeItem, makeUnique, rollRar, upCost, salvVal, power, calcStats, enemyStrike, hitEnemy,
  st:()=>ST, floor:()=>DW, seed:s=>{Math.random=RNG=mulberry32(s);}, sv:v=>{SV=v;}, stage:v=>{STAGE=v;}, time:v=>{gt=v;}, V};`;
const G = new Function('V', code)(V);
const out = [], n = x => x.toFixed(6), put = (...a) => out.push(a.join(' '));
const STATS = Object.keys(G.AFF), UN = [undefined, 'pena', 'vela', 'espelho', 'rosario', 'sombra'];
const showItem = i => {
  const u = G.upCost(i), s = G.salvVal(i);
  put('item', i.slot, i.rar, i.tier, i.lvl, UN.indexOf(i.uniq), JSON.stringify(i.name), STATS.map(k => n(i.base[k] || 0)).join(' '),
    '|', i.aff.map(a => a.k + '=' + n(a.v)).join(' '), '|', u.c, u.m, s.c, s.m, G.power(i));
};
for (let seed = 1; seed <= 3000; seed++) {
  const w = seed % 5, t = seed % 13, rar = seed % 5;
  G.sv({ nextId: 1, cycle: 0, inv: [], eq: {}, kills: 0 }); G.seed(seed);
  const inv = [];
  G.SLOT_KEYS.forEach((slot, k) => {
    const it = (seed + k) % 7 === 0 ? G.makeUnique(G.UNIQ[(seed + k) % 5], t) : G.makeItem(slot, rar, t);
    it.lvl = (seed + k) % 11; it.id = k + 1; showItem(it); inv.push(it);
  });
  const eq = {}; inv.forEach(i => { eq[i.slot] = i.id; });
  G.sv({ nextId: 9, cycle: 0, inv, eq, kills: 0 }); G.P.maxHp = 0; G.calcStats();
  const S = G.st();
  put('stats', [S.dmg, S.post, S.hp, S.def, S.spd, S.crit, S.critDmg, S.ls, S.spReg, S.defl, S.pres, S.coin, S.heal].map(n).join(' '), UN.slice(1).map(u => +S.uniq.has(u)).join(''));
  G.stage(w); put('rar', G.rollRar(seed % 3));

  // combate: 12 trocas de golpes contra o mesmo inimigo
  const kinds = Object.keys(G.KINDS), kind = kinds[seed % 5], k = G.KINDS[kind];
  const node = { style: {} }, mult = 1 + .35 * w;
  const e = { kind, k, m: { bladeMat: { emissive: { setHex() {} } } }, per: node, mark: node, pos: new V(0, 0, 0), yaw: 0, hp: k.hp * mult, maxHp: k.hp * mult, post: 0, maxPost: k.post * (1 + w * .18),
    state: 'idle', lives: k.lives, recent: 0, cool: 1, dmg: k.dmg * (1 + .22 * w) };
  const P = G.P; Object.assign(P, { hp: S.hp, maxHp: S.hp, post: 0, maxPost: 100, sp: 30, dom: 0, state: 'idle', iframes: 0, velaUsed: false, pos: new V(0, 0, 1) });
  const rnd = G.mulberry32(seed * 7919), ES = ['idle', 'windup', 'strike', 'recover', 'aim', 'stagger', 'blockstun', 'broken', 'dead'], PS = ['idle', 'move', 'charge', 'dodge', 'heal', 'stagger', 'broken', 'dead'];
  for (let step = 0; step < 12; step++) {
    const a = rnd(), b = rnd(), c = rnd(), d = rnd();
    if (P.state !== 'dead') P.state = PS[Math.floor(b * 3)];
    P.iframes = 0; P.pos = new V(0, 0, 1); e.pos = new V();
    if (a < .5) {
      if (!['dead', 'broken'].includes(e.state)) {
        if (P.state === 'dead') continue;
        e.yaw = 0; e.state = 'strike'; e.atk = c < .25 ? 'sweep' : 'slash'; P.pos.y = d < .4 ? 1 : 0;
        P.guard = d > .3; G.time(10); P.guardPressT = 10 - d * .5; P.lastPerfect = -9; G.enemyStrike(e); P.guard = false;
      }
    } else {
      if (!['dead', 'broken'].includes(e.state)) e.state = ES[Math.floor(c * 7)];
      e.yaw = d < .3 ? Math.PI : 0;
      G.hitEnemy(e, S.dmg * (1 + b * 2), S.post * (1 + c), ['sword', 'shadow', 'mirror', 'domain'][Math.floor(d * 4)], { unblock: b > .8 });
    }
    put('turn', step, n(P.hp), n(P.post), n(P.sp), n(P.dom), PS.indexOf(P.state), n(e.hp), n(e.post), e.lives, e.recent, ES.indexOf(e.state), +(e.cool === 0));
  }
}
for (let seed = 0; seed < 1000; seed++) {
  const rooms = G.genDungeon(seed * 104729); let h = 0;
  for (const c of G.floor()) h = (Math.imul(h, 31) + c) >>> 0;
  put('dungeon', h, rooms.map(r => [r.x0, r.z0, r.x1, r.z1].join(',')).join(' '));
}
Object.values(G.MOVES).forEach(m => put('move', n(m.dur), n(m.lunge || 0), n(m.range || 2.7), n(m.arc === undefined ? .15 : m.arc), n(m.iframes || 0), +!!m.unblock, m.hits.flat().map(n).join(' ')));
G.ARTS.forEach(a => put('art', a.n, a.kj, a.cost, Object.keys(G.MOVES).indexOf(a.mv), a.from === undefined ? -1 : a.from));
Object.entries(G.KINDS).forEach(([id, k]) => put('kind', id === 'boss' ? 'Chefe' : k.name, [k.hp, k.post, k.speed, k.cool, k.block, k.perigo, k.combo, k.dmg, k.scale, k.lives, k.coin, k.drop].map(n).join(' '), +!!k.armor));
console.log(out.join('\n'));
