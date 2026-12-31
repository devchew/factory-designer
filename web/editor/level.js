// A level file: its rules, and changes to its text. No page needed: tests/editor runs this in Node.
// The rules are those of FactoryDesigner/src/level/Level.cpp and scripts/levels.py, with the same words for what is
// wrong; scripts/test.sh compares the three.
'use strict';

const LEVEL = (() => {
  // Names in the files, in the order of ITEM_* (Items.h), and in the game.
  const ITEMS = {
    coal: 'Coal', iron_ore: 'Iron ore', copper_ore: 'Copper ore', iron_bar: 'Iron bar', copper_bar: 'Copper bar',
    diamond: 'Diamond', silver_ore: 'Silver ore', crushed_silver: 'Crushed silver', silver_bar: 'Silver bar',
    wire: 'Wire', motor: 'Motor', circuit: 'Circuit', ring: 'Ring', robot: 'Robot',
  };
  // The machines and what they cost unless a level says otherwise.
  const PRICES = { belt: 3, splitter: 20, drill: 25, smelter: 60, crusher: 80, roller: 70, assembler: 120, jeweller: 150 };
  // What is made of what, for the hints.
  const RECIPES = {
    iron_bar: ['smelter', 'iron_ore'], copper_bar: ['smelter', 'copper_ore'], silver_bar: ['smelter', 'crushed_silver'],
    crushed_silver: ['crusher', 'silver_ore'], wire: ['roller', 'copper_bar'], motor: ['assembler', 'iron_bar', 'wire'],
    circuit: ['assembler', 'silver_bar', 'wire'], robot: ['assembler', 'circuit', 'motor'],
    ring: ['jeweller', 'silver_bar', 'diamond'],
  };
  const ORES = { c: 'coal', i: 'iron_ore', p: 'copper_ore', v: 'silver_ore', d: 'diamond' }; // by their map character

  const REQUIRED = ['name', 'need', 'use', 'time', 'cost'];
  const ORDER = ['name', 'text', 'need', 'use', 'time', 'cost', 'price', 'map']; // as the editor writes them
  const MAX_BYTES = 2048, LINE_CHARS = 120, NAME_CHARS = 18, TEXT_CHARS = 95, TEXT_COLS = 19, TEXT_ROWS = 5, MAX_ORDERS = 3;
  const MIN_WIDTH = 8, MIN_HEIGHT = 6, MAX_SIDE = 32, MAX_CELLS = 240;
  const BAY = ['BBBBBB', 'BBBRRR'];
  const FILE_NAME = /^[A-Z0-9_-]{1,8}$/; // without .TXT

  const has = (object, key) => Object.prototype.hasOwnProperty.call(object, key);
  const wordsOf = value => value.split(' ').filter(Boolean);

  // ---- The rules ----

  class LevelError extends Error {
    constructor(line, message) {
      super(message);
      this.line = line; // 0: the whole file
    }
  }

  // The bytes of a line without its comment and the blanks around it.
  function cleanLine(raw, number) {
    let line = '', comment = false;
    for (let c of raw) {
      c = c === 9 ? 32 : c;
      if (c === 13) continue;
      if (c < 32 || c >= 127) throw new LevelError(number, 'Only plain ASCII characters, please');
      if (c === 59) comment = true;
      else if (comment || (c === 32 && (line.length === 0 || line.length === LINE_CHARS))) continue;
      else if (line.length === LINE_CHARS) throw new LevelError(number, 'The line is too long');
      else line += String.fromCharCode(c);
    }
    return line.replace(/ +$/, '');
  }

  // The lines of a text, broken between words; a word longer than a line is cut.
  function wrap(text, cols = TEXT_COLS) {
    const lines = [];
    while ((text = text.replace(/^ +/, ''))) {
      let length = text.length <= cols ? text.length : text.lastIndexOf(' ', cols);
      if (length <= 0) length = cols;
      lines.push(text.slice(0, length).replace(/ +$/, ''));
      text = text.slice(length);
    }
    return lines;
  }

  // null if it is not a number of at most `limit`.
  const number = (word, limit) => (/^[0-9]+$/.test(word) && Number(word) <= limit ? Number(word) : null);

  // Puts a key's value into `level`; returns what is wrong with it.
  function parseValue(level, key, value) {
    const words = wordsOf(value);
    switch (key) {
      case 'name':
        if (value.length < 1 || value.length > NAME_CHARS) return 'The name must have 1 to 18 characters';
        level.name = value;
        break;
      case 'text':
        if (value.length > TEXT_CHARS || wrap(value).length > TEXT_ROWS) return 'The text must fit in 95 characters and 5 lines of 19';
        level.text = value;
        break;
      case 'need': {
        if (level.need.length === MAX_ORDERS) return 'At most 3 orders';
        if (!words.length || !has(ITEMS, words[0])) return 'Unknown item';
        if (level.need.some(([item]) => item === words[0])) return 'This item was ordered before';
        const amount = words.length === 2 ? number(words[1], 999) : null;
        if (!amount) return 'The amount must be 1 to 999';
        level.need.push([words[0], amount]);
        break;
      }
      case 'use':
        for (const word of words) {
          if (!has(PRICES, word)) return 'Unknown machine';
          if (level.use.includes(word)) return 'This machine was given before';
          level.use.push(word);
        }
        if (!words.length) return 'No machines given';
        break;
      case 'time':
      case 'cost': {
        const [a, b, c] = words.map(w => number(w, 60000));
        if (words.length !== 3 || a === null || b === null || c === null || !(0 < a && a < b && b < c)) {
          return 'Three rising numbers, please, 1 to 60000';
        }
        level[key] = [a, b, c];
        break;
      }
      case 'price': {
        if (!words.length || !has(PRICES, words[0])) return 'Unknown machine';
        const price = words.length === 2 ? number(words[1], 999) : null;
        if (price === null) return 'The price must be 0 to 999';
        level.price[words[0]] = price;
        break;
      }
      case 'map':
        if (words.length) return 'The map starts on the next line';
        for (const required of REQUIRED) {
          if (!level[required].length) return `"${required}" is missing above the map`;
        }
    }
    return null;
  }

  function bayRight(rows, row) {
    const pieces = row.replace(/[^BR]/g, '').length, y = rows.length;
    if (y >= BAY.length) return pieces === 0;
    const at = row.indexOf(BAY[y]);
    return at >= 0 && pieces === BAY[y].length && (y === 0 || rows[0].indexOf(BAY[0]) === at);
  }

  // What is wrong with the next row of a map.
  function checkRow(rows, row) {
    if (/[^.cipvdsBRw]/.test(row)) return 'Unknown character in the map';
    if (row.includes('w')) return 'There is no water in the game yet';
    if (!rows.length && (row.length < MIN_WIDTH || row.length > MAX_SIDE)) return 'The map must be 8 to 32 cells wide';
    if (rows.length && row.length !== rows[0].length) return 'This row is not as wide as the first';
    if ((rows.length + 1) * row.length > MAX_CELLS) return 'The map has over 240 cells';
    if (!bayRight(rows, row)) return 'The bay must be BBBBBB over BBBRRR in the top rows, once';
    return null;
  }

  // A level file's content (bytes); throws a LevelError for the first thing that is wrong.
  function parse(bytes) {
    if (bytes.length > MAX_BYTES) throw new LevelError(0, 'The file is over 2 KB');
    const level = { name: '', text: '', need: [], use: [], time: [], cost: [], price: {}, map: null };
    const seen = new Set();
    let last = 1; // the last line with something on it
    for (let n = 1, start = 0; start <= bytes.length; n++) {
      let end = bytes.indexOf(10, start);
      if (end < 0) end = bytes.length;
      const line = cleanLine(bytes.subarray(start, end), n);
      start = end + 1;
      if (!line) continue;
      last = n;
      let wrong;
      if (level.map) {
        wrong = checkRow(level.map, line);
        level.map.push(line);
      } else {
        const key = line.split(' ', 1)[0];
        if (!ORDER.includes(key)) wrong = 'Unknown key';
        else if (seen.has(key) && key !== 'need' && key !== 'price') wrong = 'This key was given before';
        else {
          wrong = parseValue(level, key, line.slice(key.length).replace(/^ +/, ''));
          seen.add(key);
          if (key === 'map') level.map = [];
        }
      }
      if (wrong) throw new LevelError(n, wrong);
    }
    if (!level.map) throw new LevelError(last, 'There is no map');
    if (level.map.length < MIN_HEIGHT) throw new LevelError(last, 'The map must have 6 rows or more');
    return level;
  }

  // What the rules allow, but keeps the order from ever being complete.
  function hints(level) {
    const found = new Set();
    const cells = level.map.join('');
    const look = item => {
      const recipe = RECIPES[item];
      const machine = recipe ? recipe[0] : 'drill';
      if (!level.use.includes(machine)) found.add(`${ITEMS[item]} takes a ${machine}, and the level does not allow one.`);
      if (recipe) recipe.slice(1).forEach(look);
      else if (!cells.includes(Object.keys(ORES).find(c => ORES[c] === item))) found.add(`There is no ${ITEMS[item].toLowerCase()} on the map.`);
    };
    level.need.forEach(([item]) => look(item));
    return [...found];
  }

  // ---- The text, right or wrong ----
  // The editor changes only the lines it has to: comments, blank lines and the order of the keys stay. Lines end with \n.

  // A line cut in three: [the blanks before, what counts, the blanks and the comment after].
  function cut(line) {
    const semicolon = line.indexOf(';');
    const body = semicolon < 0 ? line : line.slice(0, semicolon);
    const value = body.replace(/^[ \t]+|[ \t]+$/g, '');
    const start = value ? body.indexOf(value) : body.length;
    return [line.slice(0, start), value, line.slice(start + value.length)];
  }

  // {keys: [{key, value, line}], mapLine: -1 if none, rows: [{cells, line}]}; `line` counts from 0.
  function scan(text) {
    const found = { keys: [], mapLine: -1, rows: [] };
    text.split('\n').forEach((raw, line) => {
      const value = cut(raw)[1].replace(/\t/g, ' ');
      if (!value) return;
      if (found.mapLine >= 0) {
        found.rows.push({ cells: value, line });
        return;
      }
      const key = value.split(' ', 1)[0];
      if (key === 'map') found.mapLine = line;
      else found.keys.push({ key, value: value.slice(key.length).trim(), line });
    });
    return found;
  }

  const values = (text, key) => scan(text).keys.filter(k => k.key === key).map(k => k.value);

  // Gives the `nth` line of a key a new value; null takes the line out. A line that is not there yet is put in its place.
  function setValue(text, key, value, nth = 0) {
    const lines = text.split('\n'), { keys, mapLine } = scan(text);
    const same = keys.filter(k => k.key === key);
    const written = value === null ? null : (key.padEnd(5) + ' ' + value).trimEnd();
    if (nth < same.length) {
      const { line, value: old } = same[nth];
      if (value === old) return text;
      if (value === null) lines.splice(line, 1);
      else {
        const [before, , after] = cut(lines[line]);
        lines[line] = before + written + after;
      }
    } else if (value !== null) {
      const above = keys.filter(k => ORDER.indexOf(k.key) <= ORDER.indexOf(key)).pop(); // an unknown key counts as above
      const at = above ? above.line + 1 : keys.length ? keys[0].line : mapLine >= 0 ? mapLine : text.trim() ? text.trimEnd().split('\n').length : 0;
      lines.splice(at, 0, written);
    }
    return lines.join('\n');
  }

  function setPrice(text, machine, price) {
    const lines = values(text, 'price');
    const mine = lines.map((v, i) => (wordsOf(v)[0] === machine ? i : -1)).filter(i => i >= 0);
    // The last one counts: that is the one to change. Without a price they all go.
    if (price === null) return mine.reverse().reduce((t, i) => setValue(t, 'price', null, i), text);
    return setValue(text, 'price', `${machine} ${price}`, mine.length ? mine.pop() : lines.length);
  }

  // The rows of the map, all as wide as the widest: short ones are filled up with earth.
  function mapRows(text) {
    const rows = scan(text).rows.map(r => r.cells);
    const width = Math.max(0, ...rows.map(r => r.length));
    return rows.map(r => r.padEnd(width, '.'));
  }

  function setRows(text, rows) {
    if (scan(text).mapLine < 0) text = text.replace(/\n*$/, text.trim() ? '\nmap\n' : 'map\n');
    const lines = text.split('\n'), found = scan(text), old = found.rows;
    rows.slice(0, old.length).forEach((row, y) => {
      const [before, , after] = cut(lines[old[y].line]);
      lines[old[y].line] = before + row + after;
    });
    if (rows.length > old.length) {
      const last = old.length ? old[old.length - 1].line : found.mapLine;
      lines.splice(last + 1, 0, ...rows.slice(old.length));
      if (last + 1 + rows.length - old.length === lines.length) lines.push(''); // the file ends with a line end
    }
    old.slice(rows.length).reverse().forEach(row => lines.splice(row.line, 1));
    return lines.join('\n');
  }

  // ---- The map: rows in, rows out ----

  const isBay = c => c === 'B' || c === 'R';
  const bayColumn = rows => (rows.length ? rows[0].indexOf('B') : -1);

  function paint(rows, x, y, cell) {
    if (!rows[y] || x < 0 || x >= rows[y].length || isBay(rows[y][x])) return rows;
    return rows.map((row, i) => (i === y ? row.slice(0, x) + cell + row.slice(x + 1) : row));
  }

  // The bay with its left end in column x, or as near as it fits. Where it was, there is earth.
  function placeBay(rows, x) {
    const width = rows.length ? rows[0].length : 0;
    if (width < BAY[0].length || rows.length < BAY.length) return rows;
    x = Math.max(0, Math.min(x, width - BAY[0].length));
    return rows.map((row, y) => {
      row = row.replace(/[BR]/g, '.');
      return y < BAY.length ? row.slice(0, x) + BAY[y] + row.slice(x + BAY[y].length) : row;
    });
  }

  // Cells come and go at the right and at the bottom; the bay moves left if it has to.
  function resize(rows, width, height) {
    const sized = Array.from({ length: height }, (_, y) => (rows[y] || '').slice(0, width).padEnd(width, '.'));
    return placeBay(sized, Math.max(0, bayColumn(rows)));
  }

  return {
    ITEMS, PRICES, RECIPES, ORES, TEXT_COLS, TEXT_ROWS, TEXT_CHARS, NAME_CHARS, MAX_ORDERS, MIN_WIDTH, MIN_HEIGHT, MAX_SIDE,
    MAX_CELLS, MAX_BYTES, FILE_NAME, LevelError, parse, wrap, hints, wordsOf, values, setValue, setPrice, scan, mapRows, setRows, isBay,
    bayColumn, paint, placeBay, resize,
  };
})();

if (typeof module !== 'undefined') module.exports = LEVEL;
