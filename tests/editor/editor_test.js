// What the web editor does to the text of a level (web/editor/level.js): only the lines it has to change do.
'use strict';
const assert = require('assert');
const fs = require('fs');
const path = require('path');
const L = require('../../web/editor/level.js');

const parse = text => L.parse(new TextEncoder().encode(text));
const wrong = text => {
  try {
    parse(text);
  } catch (e) {
    return `${e.line} ${e.message}`;
  }
  return null;
};

const TEXT = `; my level
name  Wires        ; what a name
text  Some text.
need  wire 10
need  iron_bar 5	; two

use   belt drill roller smelter
time  10 20 30
cost  100 200 300
price belt 5
map
..BBBBBB  ; the bay
..BBBRRR

.p......
....i...
........
........  ; the end
`;
assert.equal(wrong(TEXT), null);

// Values: the comments and the blank lines stay.
assert.equal(L.setValue(TEXT, 'name', 'Wires'), TEXT);
assert.equal(L.setValue(TEXT, 'name', 'Bars'), TEXT.replace('Wires ', 'Bars '));
assert.equal(L.setValue(TEXT, 'need', 'iron_bar 7', 1), TEXT.replace('iron_bar 5', 'iron_bar 7'));
assert.equal(L.setValue(TEXT, 'need', 'coal 1', 2), TEXT.replace('; two\n', '; two\nneed  coal 1\n'));
assert.equal(L.setValue(TEXT, 'need', null, 0), TEXT.replace('need  wire 10\n', ''));
assert.equal(L.setValue(TEXT, 'text', null), TEXT.replace('text  Some text.\n', ''));
assert.equal(L.setValue(L.setValue(TEXT, 'text', null), 'text', 'Some text.'), TEXT);
assert.equal(L.setValue('map\n', 'name', 'A'), 'name  A\nmap\n');
assert.equal(L.setValue('', 'name', 'A'), 'name  A\n');
assert.equal(L.setPrice(TEXT, 'belt', '7'), TEXT.replace('belt 5', 'belt 7'));
assert.equal(L.setPrice(TEXT, 'drill', '0'), TEXT.replace('belt 5\n', 'belt 5\nprice drill 0\n'));
assert.equal(L.setPrice(TEXT, 'belt', null), TEXT.replace('price belt 5\n', ''));
const TWICE = TEXT.replace('price belt 5\n', 'price belt 5\nprice drill 1\nprice belt 6\n'); // the last one counts
assert.equal(parse(L.setPrice(TWICE, 'belt', '9')).price.belt, 9);
assert.deepEqual(parse(L.setPrice(TWICE, 'belt', null)).price, { drill: 1 });

// The map.
const rows = L.mapRows(TEXT);
assert.deepEqual(rows, parse(TEXT).map);
assert.equal(L.setRows(TEXT, rows), TEXT);
assert.equal(L.setRows(TEXT, L.paint(rows, 1, 2, 'c')), TEXT.replace('.p......', '.c......'));
assert.equal(L.paint(rows, 3, 1, 'c'), rows); // the bay is not painted over
assert.equal(L.paint(rows, 8, 2, 'c'), rows);
assert.equal(L.paint(rows, 0, 6, 'c'), rows);
assert.deepEqual(L.placeBay(rows, 99), rows); // it is at the right end
assert.deepEqual(L.placeBay(rows, -1).slice(0, 2), ['BBBBBB..', 'BBBRRR..']);
assert.deepEqual(L.mapRows('map\nabc\na\n'), ['abc', 'a..']);
assert.deepEqual(L.mapRows('map\na b\n'), ['a b']);
for (const [w, h] of [[8, 6], [8, 30], [32, 7], [12, 9]]) {
  const sized = L.setRows(TEXT, L.resize(rows, w, h));
  assert.equal(wrong(sized), null);
  assert.deepEqual([parse(sized).map[0].length, parse(sized).map.length], [w, h]);
  assert.ok(sized.includes('; the bay') && sized.endsWith('\n') && !sized.endsWith('\n\n'));
  assert.equal(L.setRows(sized, L.resize(L.mapRows(sized), 8, 6)).replace(/ +;/g, ' ;'), TEXT.replace(/ +;/g, ' ;'));
}
assert.deepEqual(L.resize(L.resize(rows, 20, 6).map((r, y) => L.placeBay(L.resize(rows, 20, 6), 14)[y]), 10, 6).slice(0, 2),
  ['....BBBBBB', '....BBBRRR']); // it moves in from the side cut off
assert.equal(wrong(L.setRows(TEXT.slice(0, TEXT.indexOf('map')), L.resize([], 8, 6))), null); // a map from nothing
assert.equal(L.setRows('', ['..']), 'map\n..\n');

// What cannot be made.
assert.deepEqual(L.hints(parse(TEXT)), []);
assert.deepEqual(L.hints(parse(TEXT.replace(' roller', '').replace('.p......', '.s......'))),
  ['Wire takes a roller, and the level does not allow one.', 'There is no copper ore on the map.']);

// Every level of the game can be made, and goes through the editor unchanged.
const folder = path.join(__dirname, '../../levels');
for (const name of fs.readdirSync(folder).filter(n => n.endsWith('.TXT'))) {
  const text = fs.readFileSync(path.join(folder, name), 'utf8');
  assert.deepEqual(L.hints(parse(text)), [], name);
  assert.equal(L.setRows(text, L.mapRows(text)), text, name);
  for (const key of ['name', 'text', 'need', 'use', 'time', 'cost', 'price']) {
    L.values(text, key).forEach((value, nth) => assert.equal(L.setValue(text, key, value, nth), text, name));
  }
}
console.log('the web editor changes the text of a level as it should');
