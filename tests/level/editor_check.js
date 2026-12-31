// The web editor's reader of level files (web/editor/level.js), with the answers of level_test:
//   node editor_check.js LIST    LIST: a file with a path a line
//   node editor_check.js recipes
'use strict';
const fs = require('fs');
const LEVEL = require('../../web/editor/level.js');

const ITEMS = Object.keys(LEVEL.ITEMS); // ITEM_* - 1
const MACHINES = [null, 'belt', 'drill', 'smelter', null, 'crusher', 'splitter', 'roller', 'assembler', 'jeweller']; // ENTITY_*
const TILES = '.siBRcpdv';                                                                                         // MAP_*
const item = name => ITEMS.indexOf(name) + 1;

function describe(bytes) {
  let level;
  try {
    level = LEVEL.parse(bytes);
  } catch (e) {
    if (!(e instanceof LEVEL.LevelError)) throw e;
    return `${e.line}|${e.message}`;
  }
  const prices = { ...LEVEL.PRICES, ...level.price };
  return ['', level.name, level.text, LEVEL.wrap(level.text).map(line => line + '/').join(''),
    ...level.need.map(([name, amount]) => `${item(name)} ${amount}`),
    ['use', ...level.use.map(name => MACHINES.indexOf(name))].join(' '), level.time.join(' '), level.cost.join(' '),
    ['price', ...MACHINES.map(name => prices[name] ?? 0)].join(' '),
    `${level.map[0].length}x${level.map.length} bay ${LEVEL.bayColumn(level.map)} ` + [...level.map.join('')].map(c => TILES.indexOf(c)).join(''),
  ].join('|');
}

if (process.argv[2] === 'recipes') {
  for (const name of ITEMS) {
    const [machine, a, b] = LEVEL.RECIPES[name] || [];
    const ore = Object.keys(LEVEL.ORES).find(c => LEVEL.ORES[c] === name);
    const made = machine ? `${MACHINES.indexOf(machine)} ${item(a)} ${b ? item(b) : 0}` : `ore ${TILES.indexOf(ore)}`;
    console.log(`${item(name)} ${LEVEL.ITEMS[name]}: ${made}`);
  }
} else {
  for (const path of fs.readFileSync(process.argv[2], 'utf8').split('\n').filter(Boolean)) {
    console.log(describe(new Uint8Array(fs.readFileSync(path))));
  }
}
