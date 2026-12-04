// Visualizador de inputs del mando para el dashboard de Pico DOOM.
// Se incrusta en el firmware de SERVER (ver firmware/server/CMakeLists.txt)
// y se sirve en /input-overlay.js. No depende de Internet ni de otros scripts.
//
// Uso desde la página:
//   const overlay = PicoInputOverlay.mount(document.querySelector('#input-overlay'));
//   overlay.update(estadoDeApiStatus);  // tras cada respuesta HTTP correcta
//   overlay.clear('http');              // si falla la consulta HTTP
(function (global) {
  'use strict';

  // Mismo orden de bits que controller_button_t en firmware/input/controller_link.h.
  const BUTTONS = ['W', 'A', 'S', 'D', 'FIRE', 'USE', 'WEAPON', 'MENU'];
  const LABELS = { FIRE: 'Disparo', USE: 'Usar', WEAPON: 'Arma', MENU: 'Menú' };
  const AXIS_MAX = 100;

  const MESSAGES = {
    live: 'Mando conectado',
    controller: 'Mando desconectado',
    game: 'GAME sin señal UART',
    unsupported: 'GAME no envía datos del mando',
    http: 'Sin conexión con la Pico C',
    waiting: 'Esperando datos…'
  };

  const CSS =
    '.pio{--pio-bg:#26222a;--pio-key:#3a343f;--pio-on:#ff8c61;--pio-recent:#7a4a39;' +
    '--pio-text:#f7eee8;--pio-muted:#a89ea6;padding:1rem;background:var(--pio-bg);' +
    'border-radius:.4rem;color:var(--pio-text);font:inherit}' +
    '.pio-head{display:flex;justify-content:space-between;gap:.5rem;align-items:baseline;margin-bottom:.75rem}' +
    '.pio-title{margin:0;font-size:1rem}.pio-status{font-size:.85rem;color:var(--pio-muted)}' +
    '.pio-pad{display:grid;grid-template-columns:auto 1fr;gap:1rem;align-items:center}' +
    '.pio-move{display:grid;grid-template-columns:repeat(3,2.5rem);grid-template-rows:repeat(2,2.5rem);gap:.3rem}' +
    '.pio-move [data-key=W]{grid-column:2}.pio-move [data-key=A]{grid-column:1;grid-row:2}' +
    '.pio-move [data-key=S]{grid-column:2;grid-row:2}.pio-move [data-key=D]{grid-column:3;grid-row:2}' +
    '.pio-actions{display:grid;grid-template-columns:repeat(auto-fit,minmax(4.5rem,1fr));gap:.3rem}' +
    '.pio-key{display:flex;align-items:center;justify-content:center;min-height:2.5rem;' +
    'border-radius:.3rem;background:var(--pio-key);font-weight:600;font-size:.85rem;' +
    'transition:background-color 80ms}' +
    '.pio-key[data-state=recent]{background:var(--pio-recent)}' +
    '.pio-key[data-state=on]{background:var(--pio-on);color:#161419}' +
    '.pio-turn{margin-top:1rem}.pio-turn-label{display:flex;justify-content:space-between;' +
    'font-size:.85rem;color:var(--pio-muted)}' +
    '.pio-track{position:relative;height:.9rem;margin-top:.3rem;border-radius:.45rem;background:var(--pio-key)}' +
    '.pio-track::before{content:"";position:absolute;left:50%;top:-.2rem;bottom:-.2rem;width:2px;' +
    'margin-left:-1px;background:var(--pio-muted)}' +
    '.pio-mark{position:absolute;top:0;left:50%;width:.9rem;height:.9rem;margin-left:-.45rem;' +
    'border-radius:50%;background:var(--pio-on);transition:left 120ms linear}' +
    '.pio[data-live=false] .pio-key{opacity:.45}.pio[data-live=false] .pio-mark{background:var(--pio-muted)}' +
    '@media (max-width:22rem){.pio-pad{grid-template-columns:1fr;justify-items:center}}';

  function injectStyle(doc) {
    if (doc.getElementById('pio-style')) return;
    const style = doc.createElement('style');
    style.id = 'pio-style';
    style.textContent = CSS;
    doc.head.appendChild(style);
  }

  function bit(mask, index) {
    return ((mask >>> index) & 1) === 1;
  }

  // Convierte la respuesta de /api/status en el estado visual. Exportada para pruebas.
  function viewFor(state) {
    const off = { live: false, keys: BUTTONS.map(() => 'off'), turn: 0 };
    if (!state || state.connected !== true) return Object.assign(off, { reason: 'game' });
    if (typeof state.controller_connected !== 'boolean')
      return Object.assign(off, { reason: 'unsupported' });
    if (!state.controller_connected) return Object.assign(off, { reason: 'controller' });
    const now = Number(state.buttons) & 0xff;
    const recent = (Number(state.buttons_recent) & 0xff) | now;
    let turn = Math.round(Number(state.turn) || 0);
    turn = Math.max(-AXIS_MAX, Math.min(AXIS_MAX, turn));
    return {
      live: true,
      reason: 'live',
      keys: BUTTONS.map((_, i) => (bit(now, i) ? 'on' : bit(recent, i) ? 'recent' : 'off')),
      turn
    };
  }

  function mount(root) {
    if (!root) return null;
    const doc = root.ownerDocument;
    injectStyle(doc);
    root.classList.add('pio');

    const head = doc.createElement('div');
    head.className = 'pio-head';
    const title = doc.createElement('h2');
    title.className = 'pio-title';
    title.textContent = 'Mando';
    const status = doc.createElement('span');
    status.className = 'pio-status';
    head.append(title, status);

    const pad = doc.createElement('div');
    pad.className = 'pio-pad';
    const move = doc.createElement('div');
    move.className = 'pio-move';
    const actions = doc.createElement('div');
    actions.className = 'pio-actions';
    const keys = BUTTONS.map((name, i) => {
      const key = doc.createElement('span');
      key.className = 'pio-key';
      key.dataset.key = name;
      key.dataset.state = 'off';
      key.textContent = LABELS[name] || name;
      (i < 4 ? move : actions).appendChild(key);
      return key;
    });
    pad.append(move, actions);

    const turnBox = doc.createElement('div');
    turnBox.className = 'pio-turn';
    const turnLabel = doc.createElement('div');
    turnLabel.className = 'pio-turn-label';
    const turnName = doc.createElement('span');
    turnName.textContent = 'Giro';
    const turnValue = doc.createElement('span');
    turnLabel.append(turnName, turnValue);
    const track = doc.createElement('div');
    track.className = 'pio-track';
    track.setAttribute('role', 'meter');
    track.setAttribute('aria-valuemin', String(-AXIS_MAX));
    track.setAttribute('aria-valuemax', String(AXIS_MAX));
    track.setAttribute('aria-label', 'Giro horizontal');
    const mark = doc.createElement('span');
    mark.className = 'pio-mark';
    track.appendChild(mark);
    turnBox.append(turnLabel, track);

    root.replaceChildren(head, pad, turnBox);

    function render(view) {
      root.dataset.live = String(view.live);
      root.dataset.reason = view.reason;
      status.textContent = MESSAGES[view.reason] || '';
      keys.forEach((key, i) => {
        key.dataset.state = view.keys[i];
      });
      mark.style.left = 50 + (view.turn / AXIS_MAX) * 50 + '%';
      turnValue.textContent = view.live ? (view.turn > 0 ? '+' : '') + view.turn : '—';
      track.setAttribute('aria-valuenow', String(view.turn));
    }

    function clear(reason) {
      render({ live: false, reason: reason || 'waiting', keys: BUTTONS.map(() => 'off'), turn: 0 });
    }

    clear('waiting');
    return {
      update(state) {
        render(viewFor(state));
      },
      clear
    };
  }

  global.PicoInputOverlay = { mount, viewFor, BUTTONS, MESSAGES };
})(typeof window !== 'undefined' ? window : globalThis);
