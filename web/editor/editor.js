// The page of the level editor. The text of the file is the level: the map and the form are made from it after each
// change, and what is done in them changes its lines (level.js).
'use strict';

const $ = id => document.getElementById(id);
const FENCE = 8, CELL = 32; // pixels of the canvas: the ground around the map, and a cell (the game's 16, twice)
const DRAFT = 'factory-designer-level'; // in localStorage
const TILES = [
  ['.', 'Earth', 'map/empty'], ['s', 'Rock', 'map/stone'], ['c', 'Coal', 'map/deposit_coal'], ['i', 'Iron', 'map/iron'],
  ['p', 'Copper', 'map/deposit_copper'], ['v', 'Silver', 'map/deposit_silver'], ['d', 'Diamonds', 'map/deposit_diamond'],
  ['B', 'Loading bay', 'loading_bay/ramp'],
];
const ICONS = { belt: 'icons/conveyor', copper_ore: 'items/Copper_Rock' }; // the others go by their names
const NEW_LEVEL = `name  New level
text  Deliver the coal.
need  coal 10
use   belt drill
time  20 40 60
cost  50 100 200
map
.BBBBBB.
.BBBRRR.
........
........
...c....
........
`;

let state = { file: 'MY-LEVEL', text: NEW_LEVEL };
const undone = [], done = []; // earlier states, and those taken back
let lastField = null, lastTime = 0;
let level = null, errorLine = 0;
let brush = 'c';
let pointed = null;  // the cell under the pointer or the arrow keys
let stroke = null;   // while painting: {cell, last}

// ---- Pictures ----

const pictures = {};
function picture(name) {
  if (pictures[name]) return pictures[name];
  const rows = DATA.pictures[name], canvas = document.createElement('canvas');
  canvas.width = rows[0].length;
  canvas.height = rows.length;
  const g = canvas.getContext('2d');
  rows.forEach((row, y) => [...row].forEach((c, x) => {
    if (c === 'f') return;
    g.fillStyle = DATA.palette[parseInt(c, 16)];
    g.fillRect(x, y, 1, 1);
  }));
  return (pictures[name] = canvas);
}

function icon(name, size) {
  const from = picture(name), canvas = document.createElement('canvas');
  canvas.width = from.width;
  canvas.height = from.height;
  canvas.style.width = canvas.style.height = size + 'px';
  canvas.getContext('2d').drawImage(from, 0, 0);
  return canvas;
}

function element(tag, properties = {}, ...children) {
  const e = Object.assign(document.createElement(tag), properties);
  e.append(...children);
  return e;
}

// ---- Changes ----

// `field`: what is being typed or painted in; changes that follow quickly in the same one are undone together.
function change(next, field = null) {
  next = { ...state, ...next };
  if (next.text === state.text && next.file === state.file) return;
  const now = Date.now();
  if (!field || field !== lastField || now - lastTime > 1500) {
    done.push(state);
    if (done.length > 300) done.shift();
  }
  lastField = field;
  lastTime = now;
  undone.length = 0;
  state = next;
  render();
}
const edit = (text, field) => change({ text }, field);

function step(from, to) {
  if (!from.length) return;
  to.push(state);
  state = from.pop();
  lastField = null;
  document.activeElement.blur(); // or its field would keep what was typed
  render();
}

// ---- Showing the state ----

const LIMITS = ['time', 'cost'];
const inside = e => e.contains(document.activeElement);

// Puts a value in a field, unless it is the one being typed in: "a " is "a" in the file already.
function show(input, value) {
  if (input !== document.activeElement && input.value !== value) input.value = value;
}

function render() {
  const { file, text } = state;
  level = null;
  errorLine = 0;
  let wrong = null;
  try {
    level = LEVEL.parse(new TextEncoder().encode(text));
  } catch (e) {
    if (!(e instanceof LEVEL.LevelError)) throw e;
    errorLine = e.line;
    wrong = (e.line ? `Line ${e.line}: ` : '') + e.message;
  }
  if (!wrong && !LEVEL.FILE_NAME.test(file)) wrong = 'The file name must be 1 to 8 of A-Z 0-9 _ -';
  $('verdict').textContent = wrong || 'The level is right.';
  $('verdict').classList.toggle('bad', !!wrong);
  $('play').disabled = !!wrong;
  $('hints').replaceChildren(...(level ? LEVEL.hints(level) : []).map(hint => element('li', { textContent: hint })));
  $('undo').disabled = !done.length;
  $('redo').disabled = !undone.length;

  show($('file'), file);
  $('file').classList.toggle('bad', !LEVEL.FILE_NAME.test(file));
  if ($('text').value !== text) $('text').value = text;
  const lines = text.split('\n').length;
  $('text').rows = lines + 1;
  $('numbers').replaceChildren(...Array.from({ length: lines }, (_, i) =>
    element('span', { textContent: i + 1, className: i + 1 === errorLine ? 'bad' : '' })));

  renderForm(text);
  renderMap();
  try {
    localStorage.setItem(DRAFT, JSON.stringify(state));
  } catch (e) { /* private window: no draft */ }
}

function renderForm(text) {
  const first = key => LEVEL.values(text, key)[0] || '';
  const name = first('name'), brief = first('text');
  show($('name'), name);
  show($('brief'), brief);
  $('namecount').textContent = `${name.length} of ${LEVEL.NAME_CHARS}`;
  $('textcount').textContent = `${brief.length} of ${LEVEL.TEXT_CHARS}`;
  $('wrapped').replaceChildren(...LEVEL.wrap(brief).map((line, i) =>
    element('span', { textContent: line + '\n', className: i >= LEVEL.TEXT_ROWS ? 'over' : '' })));

  const needs = LEVEL.values(text, 'need');
  if ($('needs').children.length !== needs.length) $('needs').replaceChildren(...needs.map((_, i) => needRow(i)));
  needs.forEach((need, i) => {
    const [item = '', amount = ''] = LEVEL.wordsOf(need), [picked, select, input] = $('needs').children[i].children;
    select.value = LEVEL.ITEMS[item] ? item : '';
    show(input, amount === '?' ? '' : amount);
    picked.replaceChildren(...(LEVEL.ITEMS[item] ? [icon(ICONS[item] || 'items/' + item, 24)] : []));
  });
  $('addneed').hidden = needs.length >= LEVEL.MAX_ORDERS;

  for (const key of LIMITS) {
    if (inside($(key))) continue;
    const words = LEVEL.wordsOf(first(key));
    $(key).querySelectorAll('input').forEach((input, i) => show(input, words[i] === '?' ? '' : words[i] || ''));
  }

  const use = LEVEL.wordsOf(first('use')), prices = {};
  for (const [machine, price = ''] of LEVEL.values(text, 'price').map(LEVEL.wordsOf)) prices[machine] = price;
  for (const row of $('machines').tBodies[0].rows) {
    const machine = row.dataset.machine, at = use.indexOf(machine);
    const [check, price] = row.querySelectorAll('input'), sooner = row.querySelector('button');
    check.checked = at >= 0;
    row.querySelector('output').textContent = at >= 0 ? at + 1 : '';
    sooner.disabled = at <= 0;
    sooner.style.visibility = at >= 0 ? '' : 'hidden';
    show(price, prices[machine] || '');
  }
}

function renderMap() {
  const rows = LEVEL.mapRows(state.text), canvas = $('map');
  canvas.hidden = !rows.length;
  $('nomap').hidden = !!rows.length;
  if (!rows.length) return;
  const w = rows[0].length, h = rows.length;
  canvas.width = w * CELL + 2 * FENCE;
  canvas.height = h * CELL + 2 * FENCE;
  // As large as there is room for, but no larger than 40 pixels a cell.
  canvas.style.width = `min(100%, ${canvas.width * 40 / CELL}px)`;
  const g = canvas.getContext('2d');
  g.imageSmoothingEnabled = false;
  g.fillStyle = DATA.palette[6];
  g.fillRect(0, 0, canvas.width, canvas.height);
  g.strokeStyle = DATA.palette[9];
  g.setLineDash([4, 4]);
  g.lineWidth = 2;
  g.strokeRect(FENCE - 1, FENCE - 1, w * CELL + 2, h * CELL + 2);
  g.setLineDash([]);
  g.translate(FENCE, FENCE);
  const ground = Object.fromEntries(TILES.map(([cell, , name]) => [cell, name]));
  const bayX = LEVEL.bayColumn(rows), bay = picture('loading_bay/loading_bay');
  rows.forEach((row, y) => [...row].forEach((c, x) => {
    const at = [x * CELL, y * CELL, CELL, CELL];
    const inBay = LEVEL.isBay(c) && y < 2 && x - bayX < 6 && bayX >= 0 && x >= bayX;
    if (inBay) g.drawImage(bay, (x - bayX) * 16, y * 16, 16, 16, ...at);
    else if (ground[c] && c !== 'B') g.drawImage(picture(ground[c]), ...at);
    else { // a mistake
      g.fillStyle = DATA.palette[10];
      g.fillRect(...at);
      g.fillStyle = '#fff';
      g.font = '20px monospace';
      g.textAlign = 'center';
      g.fillText(c, at[0] + CELL / 2, at[1] + 23);
    }
    if (!inBay) {
      g.strokeStyle = 'rgba(0, 0, 0, .25)';
      g.lineWidth = 1;
      g.strokeRect(at[0] + .5, at[1] + .5, CELL, CELL);
    }
  }));
  if (pointed && pointed.x < w && pointed.y < h) {
    const isBay = brush === 'B';
    g.strokeStyle = '#fff';
    g.lineWidth = 2;
    if (isBay) g.strokeRect(bayLeft(pointed.x, w) * CELL + 1, 1, 6 * CELL - 2, 2 * CELL - 2);
    else g.strokeRect(pointed.x * CELL + 1, pointed.y * CELL + 1, CELL - 2, CELL - 2);
  }
  show($('width'), String(w));
  show($('height'), String(h));
  $('size').textContent = `${w * h} of ${LEVEL.MAX_CELLS} cells`;
  for (const button of $('tiles').children) button.setAttribute('aria-pressed', button.dataset.cell === brush);
}

// ---- The map ----

const bayLeft = (x, width) => Math.max(0, Math.min(x - 3, width - 6)); // the bay is held by its middle

function cellAt(event) {
  const box = $('map').getBoundingClientRect(), scale = $('map').width / box.width;
  return {
    x: Math.floor(((event.clientX - box.left) * scale - FENCE) / CELL),
    y: Math.floor(((event.clientY - box.top) * scale - FENCE) / CELL),
  };
}

// Paints the cells from one to another, so that a quick drag leaves no gaps.
function paintLine(from, to, cell, field) {
  let rows = LEVEL.mapRows(state.text);
  if (cell === 'B') rows = LEVEL.placeBay(rows, bayLeft(to.x, rows[0].length));
  else {
    const steps = Math.max(Math.abs(to.x - from.x), Math.abs(to.y - from.y), 1);
    for (let i = 0; i <= steps; i++) {
      rows = LEVEL.paint(rows, Math.round(from.x + (to.x - from.x) * i / steps), Math.round(from.y + (to.y - from.y) * i / steps), cell);
    }
  }
  edit(LEVEL.setRows(state.text, rows), field);
}

function setBrush(cell) {
  brush = cell;
  renderMap();
}

function setUpMap() {
  const map = $('map');
  $('tiles').append(...TILES.map(([cell, name, art], i) => {
    const button = element('button', { title: `Key ${i + 1}`, onclick: () => setBrush(cell) }, icon(art, 24), name);
    button.dataset.cell = cell;
    return button;
  }));
  map.addEventListener('pointerdown', e => {
    if (e.button !== 0 && e.button !== 2) return;
    map.setPointerCapture(e.pointerId);
    pointed = cellAt(e);
    stroke = { cell: e.button === 2 ? '.' : brush, last: pointed, field: {} }; // {}: a stroke is undone alone, and whole
    paintLine(pointed, pointed, stroke.cell, stroke.field);
    renderMap();
  });
  map.addEventListener('pointermove', e => {
    const passed = e.getCoalescedEvents ? e.getCoalescedEvents() : []; // a quick turn comes as one event
    let moved = false;
    for (const event of passed.length ? passed : [e]) {
      const cell = cellAt(event);
      if (pointed && cell.x === pointed.x && cell.y === pointed.y) continue;
      moved = true;
      pointed = cell;
      if (stroke) {
        lastTime = Date.now();
        paintLine(stroke.last, cell, stroke.cell, stroke.field);
        stroke.last = cell;
      }
    }
    if (moved) renderMap();
  });
  const end = () => { stroke = null; };
  map.addEventListener('pointerup', end);
  map.addEventListener('pointercancel', end);
  map.addEventListener('pointerleave', () => { pointed = null; renderMap(); });
  map.addEventListener('contextmenu', e => e.preventDefault());
  map.addEventListener('keydown', e => {
    const move = { ArrowLeft: [-1, 0], ArrowRight: [1, 0], ArrowUp: [0, -1], ArrowDown: [0, 1] }[e.key];
    const rows = LEVEL.mapRows(state.text);
    if (move) {
      const from = pointed || { x: -1, y: 0 };
      pointed = {
        x: Math.max(0, Math.min(from.x + move[0], rows[0].length - 1)),
        y: Math.max(0, Math.min(from.y + move[1], rows.length - 1)),
      };
      renderMap();
    } else if (e.key === ' ' && pointed) paintLine(pointed, pointed, brush);
    else return;
    e.preventDefault();
  });

  const resize = () => {
    const limit = (input, low, high) => Math.max(low, Math.min(high, Math.floor(Number(input.value)) || low));
    let w = limit($('width'), LEVEL.MIN_WIDTH, LEVEL.MAX_SIDE), h = limit($('height'), LEVEL.MIN_HEIGHT, 30);
    // Too many cells: the side that was changed stops.
    if (w * h > LEVEL.MAX_CELLS) {
      if (document.activeElement === $('height')) h = Math.floor(LEVEL.MAX_CELLS / w);
      else w = Math.floor(LEVEL.MAX_CELLS / h);
    }
    $('width').value = w;
    $('height').value = h;
    edit(LEVEL.setRows(state.text, LEVEL.resize(LEVEL.mapRows(state.text), w, h)), 'size');
  };
  $('width').onchange = $('height').onchange = resize;
  $('addmap').onclick = () => edit(LEVEL.setRows(state.text, LEVEL.resize([], LEVEL.MIN_WIDTH, LEVEL.MIN_HEIGHT)));
}

// ---- The form ----

// One line, and nothing that would start a comment.
const plain = value => value.replace(/;/g, ',').replace(/\s/g, ' ');
const word = value => value.replace(/[;\s]/g, '') || '?'; // ?: keeps the place of what is still empty

function needRow(i) {
  const row = element('div', { className: 'need' });
  const select = element('select', { ariaLabel: 'Item' }, element('option', { value: '', textContent: 'Which item?', disabled: true }),
    ...Object.entries(LEVEL.ITEMS).map(([value, textContent]) => element('option', { value, textContent })));
  const amount = element('input', { inputMode: 'numeric', maxLength: 3, ariaLabel: 'Amount' });
  const update = field => edit(LEVEL.setValue(state.text, 'need', `${select.value || '?'} ${word(amount.value)}`, i), field);
  select.onchange = () => update();
  amount.oninput = () => update('need' + i);
  row.append(element('span'), select, amount, element('button', {
    textContent: 'Remove', onclick: () => edit(LEVEL.setValue(state.text, 'need', null, i)),
  }));
  return row;
}

function setUpForm() {
  $('name').oninput = () => edit(LEVEL.setValue(state.text, 'name', plain($('name').value).trim()), 'name');
  $('brief').oninput = () => edit(LEVEL.setValue(state.text, 'text', plain($('brief').value).trim() || null), 'brief');
  $('addneed').onclick = () => {
    const ordered = LEVEL.values(state.text, 'need');
    const item = Object.keys(LEVEL.ITEMS).find(name => !ordered.some(need => LEVEL.wordsOf(need)[0] === name));
    edit(LEVEL.setValue(state.text, 'need', item + ' 10', ordered.length));
  };
  for (const key of LIMITS) {
    const inputs = [3, 2, 1].map(n => element('input', { inputMode: 'numeric', maxLength: 5, ariaLabel: `${key} for ${n}` }));
    inputs.forEach(input => {
      $(key).append(element('td', {}, input));
      input.oninput = () => edit(LEVEL.setValue(state.text, key, inputs.map(i => word(i.value)).join(' ')), key);
    });
  }
  for (const [machine, price] of Object.entries(LEVEL.PRICES)) {
    const title = machine[0].toUpperCase() + machine.slice(1);
    const used = () => LEVEL.wordsOf(LEVEL.values(state.text, 'use')[0] || '');
    const setUse = list => edit(LEVEL.setValue(state.text, 'use', list.join(' ')));
    const check = element('input', {
      type: 'checkbox', onchange: () => setUse(check.checked ? [...used(), machine] : used().filter(name => name !== machine)),
    });
    const sooner = element('button', {
      textContent: '←', title: 'Sooner', ariaLabel: `${title}: sooner in the bar`, onclick: () => {
        const list = used(), at = list.indexOf(machine);
        [list[at - 1], list[at]] = [list[at], list[at - 1]];
        setUse(list);
      },
    });
    const cost = element('input', { inputMode: 'numeric', maxLength: 3, placeholder: price, ariaLabel: `Price of the ${machine}` });
    cost.oninput = () => edit(LEVEL.setPrice(state.text, machine, cost.value.trim() ? word(cost.value) : null), 'price ' + machine);
    const row = element('tr', {},
      element('td', {}, element('label', {}, check, icon(ICONS[machine] || 'icons/' + machine, 16), title)),
      element('td', {}, sooner, ' ', element('output')), element('td', {}, cost));
    row.dataset.machine = machine;
    $('machines').tBodies[0].append(row);
  }
  // A field left alone shows what is in the file.
  document.addEventListener('focusout', () => setTimeout(() => renderForm(state.text)));
}

// ---- Files ----

const fileName = name => name.toUpperCase().replace(/\.TXT$/, '').replace(/[^A-Z0-9_-]/g, '-').slice(0, 8);
const lineEnds = text => text.replace(/\r/g, '');

async function openFile(file) {
  if (!file) return;
  if (file.size > 20000) {
    alert(`${file.name} is too large for a level: they have at most 2 KB.`);
    return;
  }
  const text = new TextDecoder('utf-8', { ignoreBOM: true }).decode(await file.arrayBuffer());
  change({ file: fileName(file.name), text: lineEnds(text) });
}

function save() {
  const link = element('a', { href: URL.createObjectURL(new Blob([state.text], { type: 'text/plain' })), download: state.file + '.TXT' });
  document.body.append(link);
  link.click();
  link.remove();
  setTimeout(() => URL.revokeObjectURL(link.href), 20000);
}

function goToError() {
  if (!errorLine) return;
  const lines = state.text.split('\n'), start = lines.slice(0, errorLine - 1).join('\n').length + (errorLine > 1 ? 1 : 0);
  $('text').focus({ preventScroll: true });
  $('text').setSelectionRange(start, start + lines[errorLine - 1].length);
  $('numbers').children[errorLine - 1].scrollIntoView({ block: 'center' });
}

// ---- Playing ----
// The emulator's page is loaded in a frame, and the level goes on its card before anyone gets to the game's list. The
// functions used are those of its own "add files" button (CHGame_Emulator.html, version in scripts/common.sh).

let playing = 0;
async function play() {
  const { file, text } = state, mine = ++playing, frame = $('frame');
  const path = `FACTORY/${file}.TXT`, bytes = new TextEncoder().encode(text);
  const note = message => { $('gamenote').textContent = message; };
  $('game').hidden = false;
  document.body.style.overflow = 'hidden';
  note('Starting the emulator…');
  try {
    const list = await fetch('../games.json'); // made by scripts/web.sh
    if (!list.ok) throw new Error('it is not beside this page');
    const games = await list.json();
    if (mine !== playing) return;
    frame.src = `../CHGame_Emulator.html?board=rev1&rom=${encodeURIComponent(games[0].file)}`;
    const until = Date.now() + 60000;
    while (!(frame.contentWindow.ready && frame.contentWindow.FS)) { // it has read its card, and starts the game
      if (Date.now() > until) throw new Error('it does not start');
      await new Promise(resolve => setTimeout(resolve, 100));
      if (mine !== playing) return;
    }
    const emulator = frame.contentWindow;
    emulator.addToSd([{ webkitRelativePath: path, name: file + '.TXT', arrayBuffer: async () => bytes.slice().buffer }]);
    while (!(emulator.FS.analyzePath('/chgame/sdcard/' + path).exists &&
             new TextDecoder().decode(emulator.FS.readFile('/chgame/sdcard/' + path)) === text)) {
      if (Date.now() > until) throw new Error('the level does not get on its card');
      await new Promise(resolve => setTimeout(resolve, 50));
      if (mine !== playing) return;
    }
    const name = LEVEL.values(text, 'name')[0];
    note(`"${name}" is on the emulator's card as ${file}.TXT. Press Enter (START) for the list of levels: it is there, by file name. Save the file to keep it: an update of the game empties this card.`);
    emulator.focus();
  } catch (e) {
    if (mine === playing) note(`The emulator cannot be used from here (${e.message}). Save the file, and add it to the card with the emulator's own buttons.`);
  }
}

function stopPlaying() {
  playing++;
  $('frame').src = 'about:blank';
  $('game').hidden = true;
  document.body.style.overflow = '';
  $('play').focus();
}

// ---- Start ----

function setUpPage() {
  $('file').oninput = () => change({ file: $('file').value.toUpperCase() }, 'file');
  $('text').oninput = () => edit(lineEnds($('text').value), 'text');
  $('new').onclick = () => change({ file: 'MY-LEVEL', text: NEW_LEVEL });
  $('open').onclick = () => $('pick').click();
  $('pick').onchange = () => { openFile($('pick').files[0]); $('pick').value = ''; };
  for (const [file, text] of Object.entries(DATA.levels)) {
    $('levels').append(element('option', { value: file, textContent: `${file} ${LEVEL.values(text, 'name')[0]}` }));
  }
  $('levels').onchange = () => { // under another name: the game's own level stays on the card
    const file = $('levels').value;
    $('levels').value = '';
    change({ file: fileName('MY-' + file), text: DATA.levels[file] });
  };
  $('undo').onclick = () => step(done, undone);
  $('redo').onclick = () => step(undone, done);
  $('save').onclick = save;
  $('play').onclick = play;
  $('close').onclick = stopPlaying;
  $('verdict').onclick = goToError;
  document.addEventListener('keydown', e => {
    if ((e.ctrlKey || e.metaKey) && !e.altKey) {
      const key = e.key.toLowerCase();
      if (key === 'z') e.shiftKey ? step(undone, done) : step(done, undone);
      else if (key === 'y') step(undone, done);
      else if (key === 's') save();
      else return;
      e.preventDefault();
    } else if (/^[1-8]$/.test(e.key) && !/^(INPUT|TEXTAREA|SELECT)$/.test(e.target.tagName)) setBrush(TILES[e.key - 1][0]);
  });
  document.addEventListener('dragover', e => e.preventDefault());
  document.addEventListener('drop', e => {
    if (!e.dataTransfer.files.length) return;
    e.preventDefault();
    openFile(e.dataTransfer.files[0]);
  });
}

setUpPage();
setUpMap();
setUpForm();
try {
  const draft = JSON.parse(localStorage.getItem(DRAFT));
  if (draft && typeof draft.text === 'string' && typeof draft.file === 'string') state = { file: draft.file, text: draft.text };
} catch (e) { /* no draft */ }
render();
