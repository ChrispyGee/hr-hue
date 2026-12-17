// Checks that the pattern preview in the web UI (src/index_html.h) matches the
// firmware's pattern engine (src/patterns.cpp) for the same cases as test/test_patterns.
const fs = require('fs'), vm = require('vm'), assert = require('assert');
const html = fs.readFileSync(__dirname + '/../src/index_html.h', 'utf8');
const js = html.slice(html.indexOf('const h2r'), html.indexOf('function css'));
const ctx = {}; vm.createContext(ctx); vm.runInContext(js + ';this.build=build;', ctx);
const hex = c => '#' + c.map(x => Math.round(x).toString(16).padStart(2, '0')).join('');
const run = (...a) => JSON.parse(JSON.stringify(ctx.build(...a).map(hex)));  // plain arrays (vm realm)

assert.deepStrictEqual(run('gradient', ['#000000', '#fefefe'], 3, 0), ['#000000', '#7f7f7f', '#fefefe']);
assert.deepStrictEqual(run('solid', ['#ff0000', '#00ff00'], 4, 0), Array(4).fill('#ff0000'));
assert.deepStrictEqual(run('bands', ['#111111', '#999999'], 4, 0), ['#111111', '#111111', '#999999', '#999999']);
assert.deepStrictEqual(run('reverse', ['#ff0000', '#0000ff'], 2, 0), ['#0000ff', '#ff0000']);
const mir = run('mirror', ['#ff0000', '#00ff00', '#0000ff'], 5, 0);
assert.deepStrictEqual([mir[0], mir[2], mir[4]], ['#ff0000', '#0000ff', '#ff0000']);
const lvl = run('level', ['#ff0000'], 4, 0.5);
assert.strictEqual(lvl[0], '#ff0000'); assert.strictEqual(lvl[1], '#ff0000'); assert.ok(parseInt(lvl[2].slice(1), 16) < 0x300000);
console.log('ui pattern parity: ok');
