// Prueba host del visualizador de inputs, sin dependencias:
//   node tests/input_overlay_test.js
'use strict';
const assert = require('assert');
const fs = require('fs');
const path = require('path');
const vm = require('vm');

// DOM mínimo con lo que usa firmware/server/web/input-overlay.js.
class FakeElement {
  constructor(doc, tag) {
    this.ownerDocument = doc;
    this.tagName = tag.toUpperCase();
    this.children = [];
    this.dataset = {};
    this.style = {};
    this.attributes = {};
    this.textContent = '';
    this.id = '';
    const classes = new Set();
    this.classList = { add: (c) => classes.add(c), contains: (c) => classes.has(c) };
    Object.defineProperty(this, 'className', {
      get: () => [...classes].join(' '),
      set: (v) => { classes.clear(); v.split(/\s+/).filter(Boolean).forEach((c) => classes.add(c)); }
    });
  }
  appendChild(child) { this.children.push(child); return child; }
  append(...nodes) { nodes.forEach((n) => this.appendChild(n)); }
  replaceChildren(...nodes) { this.children = []; this.append(...nodes); }
  setAttribute(name, value) { this.attributes[name] = String(value); }
  getAttribute(name) { return this.attributes[name]; }
  all() { return this.children.flatMap((c) => [c, ...c.all()]); }
}

function makeDocument() {
  const doc = {};
  doc.createElement = (tag) => new FakeElement(doc, tag);
  doc.head = doc.createElement('head');
  doc.getElementById = (id) => doc.head.all().find((e) => e.id === id) || null;
  return doc;
}

const source = fs.readFileSync(
  path.join(__dirname, '../firmware/server/web/input-overlay.js'), 'utf8');
const sandbox = { window: {} };
vm.runInNewContext(source, sandbox);
const { PicoInputOverlay } = sandbox.window;
assert.ok(PicoInputOverlay, 'el script define window.PicoInputOverlay');

// Orden de bits de firmware/input/controller_link.h.
const header = fs.readFileSync(
  path.join(__dirname, '../firmware/input/controller_link.h'), 'utf8');
const enumBody = header.match(/BUTTON_W,[^}]*BUTTON_COUNT/)[0];
const cNames = enumBody.split(',').map((s) => s.trim().replace('BUTTON_', ''))
  .filter((s) => s && s !== 'COUNT');
assert.deepStrictEqual([...PicoInputOverlay.BUTTONS], cNames);

const doc = makeDocument();
const root = doc.createElement('section');
const overlay = PicoInputOverlay.mount(root);
const keys = () => Object.fromEntries(
  root.all().filter((e) => e.dataset.key).map((e) => [e.dataset.key, e.dataset.state]));
const mark = () => root.all().find((e) => e.className === 'pio-mark');
const status = () => root.all().find((e) => e.className === 'pio-status').textContent;
const allOff = () => Object.values(keys()).every((s) => s === 'off');

// Estado inicial.
assert.strictEqual(root.dataset.reason, 'waiting');
assert.ok(allOff());
assert.strictEqual(mark().style.left, '50%');
assert.ok(doc.getElementById('pio-style'), 'estilos inyectados una sola vez');
PicoInputOverlay.mount(doc.createElement('section'));
assert.strictEqual(doc.head.children.length, 1);

// Botones simultáneos (W + FIRE) y un toque breve retenido (MENU), giro a la izquierda.
overlay.update({ connected: true, active: true, controller_connected: true,
  buttons: 0x11, buttons_recent: 0x91, turn: -100 });
let k = keys();
assert.strictEqual(root.dataset.live, 'true');
assert.strictEqual(status(), 'Mando conectado');
assert.strictEqual(k.W, 'on');
assert.strictEqual(k.FIRE, 'on');
assert.strictEqual(k.MENU, 'recent');
assert.strictEqual(k.A, 'off');
assert.strictEqual(mark().style.left, '0%');

// Giro a la derecha y vuelta al centro, desde el menú (active = false).
overlay.update({ connected: true, active: false, controller_connected: true,
  buttons: 0, buttons_recent: 0, turn: 100 });
assert.strictEqual(mark().style.left, '100%');
assert.strictEqual(root.dataset.live, 'true', 'los inputs se ven fuera de partida');
overlay.update({ connected: true, active: false, controller_connected: true,
  buttons: 0, buttons_recent: 0, turn: 0 });
assert.strictEqual(mark().style.left, '50%');
assert.ok(allOff());

// Valores fuera de rango se saturan.
overlay.update({ connected: true, controller_connected: true, buttons: 0, turn: 400 });
assert.strictEqual(mark().style.left, '100%');

// Cada tipo de pérdida limpia los indicadores con un mensaje distinto.
const losses = [
  [{ connected: true, active: true, controller_connected: false, buttons: 0, turn: 0 },
    'controller', 'Mando desconectado'],
  [{ connected: false, active: false }, 'game', 'GAME sin señal UART'],
  [{ connected: true, active: true }, 'unsupported', 'GAME no envía datos del mando']
];
for (const [state, reason, text] of losses) {
  overlay.update({ connected: true, controller_connected: true, buttons: 0xff, turn: 60 });
  assert.ok(!allOff());
  overlay.update(state);
  assert.strictEqual(root.dataset.reason, reason);
  assert.strictEqual(status(), text);
  assert.ok(allOff(), reason + ' apaga todos los botones');
  assert.strictEqual(mark().style.left, '50%', reason + ' centra el giro');
}
overlay.update({ connected: true, controller_connected: true, buttons: 0xff, turn: -60 });
overlay.clear('http');
assert.strictEqual(status(), 'Sin conexión con la Pico C');
assert.ok(allOff());

// Reconexión.
overlay.update({ connected: true, controller_connected: true, buttons: 0x02, turn: 25 });
assert.strictEqual(keys().A, 'on');
assert.strictEqual(mark().style.left, '62.5%');
assert.strictEqual(PicoInputOverlay.mount(null), null);

console.log('input overlay tests passed');
