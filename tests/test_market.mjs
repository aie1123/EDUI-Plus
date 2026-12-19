import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';

const script = readFileSync(process.argv[2] || new URL('../build/native-package/verified_market_list.as', import.meta.url), 'utf8');
const ids = { MARKET_STATE_BUYFROM: 1, MARKET_STATE_SELLTO: 2, MARKET_STATE_MANAGE: 3 };
let mode = 0;
const modes = { UI_MODE_REGULAR: 0, getCurrentMode: () => mode };
const app = { communicationManager: {
  GetGenericParam(request) {
    const prefix = 'EDUI-Plus.Search.MarketMatch.';
    assert.ok(request.startsWith(prefix));
    const [label, query] = request.slice(prefix.length).split('|');
    assert.match(query, /^[\x20-\x7e]+$/);
    const symbol = { '$gold_name;': 'GOLD', '$powergenerators_name;': 'POWERGENERATORS', '黄金': 'GOLD', 'Or': 'GOLD' }[label];
    if (symbol) return symbol.includes(query.replaceAll(' ', '')) ? 1 : 0;
    return /^[\x20-\x7e]+$/.test(label) && !label.startsWith('$') ? 2 : 0;
  },
} };

function bind(name) {
  const declaration = new RegExp('function ' + name + '\\(([^)]*)\\)\\s*:\\s*\\w+\\s*\\{');
  const match = declaration.exec(script);
  assert.ok(match, name);
  const start = match.index + match[0].length;
  const end = script.indexOf('\n      }', start);
  assert.ok(end > start, name);
  const body = script.slice(start, end)
    .replace(/for each\(var (\w+):\w+ in ([\w.]+)\)/g, 'for (const $1 of $2)')
    .replace(/var (\w+):\w+/g, 'let $1')
    .replace(/\bfocusable =/g, 'this.focusable =')
    .replace(/\bint\(/g, 'Math.trunc(');
  const args = match[1].replace(/:\w+/g, '');
  return new Function('MarketStates', 'UIModes', 'UIApplication', 'return function(' + args + '){' + body + '}')(ids, modes, app);
}

const category = { id: 'metals', isHeading: true };
const other = { id: 'minerals', isHeading: true };
const gold = { id: 10, label: '$gold_name;' };
const extra = { id: 11, label: 'Gold-2' };
const silver = { id: 12, label: 'Silver' };
const sellGold = { id: 110, label: 'Gold scrap', stolen: true };
const buy = { source: [category, gold, extra, other, silver], length: 5 };
const sell = { source: [category, sellGold], length: 2 };
let provider;
const host = {
  _state: 1, _searchQuery: '', _dataProvider: {},
  _buyDataProvider: buy, _sellDataProvider: sell,
  marketList: { setDataProvider: next => { provider = next; } },
  setSearchQuery: bind('setSearchQuery'),
  activeSearchSource: bind('activeSearchSource'),
  bindMarketSearch: bind('bindMarketSearch'),
};

host.setSearchQuery(' gold ');
assert.deepEqual(provider.source, [category, gold, extra]);
assert.equal(provider.source[1], gold);
assert.equal(host._hasSearchResults, true);
host._state = 2;
host.bindMarketSearch(host.activeSearchSource());
assert.deepEqual(provider.source, [category, sellGold]);
assert.equal(provider.source[1], sellGold);
assert.equal(buy.source.length, 5);
assert.equal(sell.source.length, 2);
host.setSearchQuery('silver');
assert.deepEqual(provider.source, []);
assert.equal(host._hasSearchResults, false);
host.setSearchQuery('');
assert.equal(provider, sell);
// A translated row may carry a localization key or just the final text.
const translated = { id: 50, label: '$gold_name;' };
const generators = { id: 51, label: '$powergenerators_name;' };
const localized = { id: 27, label: '黄金', stolen: true };
host._buyDataProvider = { source: [category, translated, other, generators], length: 4 };
host._sellDataProvider = { source: [category, localized], length: 2 };
host._state = 1;
host.setSearchQuery('gold');
assert.deepEqual(provider.source, [category, translated]);
assert.equal(provider.source[1], translated);
host.setSearchQuery('power gen');
assert.deepEqual(provider.source, [other, generators]);
host.setSearchQuery('name');
assert.deepEqual(provider.source, []);
host.setSearchQuery('黄金');
assert.equal(host._searchQuery, '');
assert.equal(provider, host._buyDataProvider);
host.setSearchQuery('ДÉ氢power gen');
assert.equal(host._searchQuery, 'POWER GEN');
assert.deepEqual(provider.source, [other, generators]);
const french = { id: 52, label: 'Or' };
host._buyDataProvider = { source: [category, french], length: 2 };
host.setSearchQuery('or');
assert.deepEqual(provider.source, []);
host.setSearchQuery('GOLD');
assert.equal(provider.source[1], french);
host._state = 2;
host.setSearchQuery('gOlD');
assert.deepEqual(provider.source, [category, localized]);
assert.equal(provider.source[1], localized);
host.setSearchQuery('');
assert.equal(provider, host._sellDataProvider);
host.setSearchQuery('gold');
mode = 1;
host._state = 3;
host.bindMarketSearch(buy);
assert.equal(provider, buy);
console.log('PASS market readback: BUY/SELL, English queries on translated rows, original trade rows, empty/clear, management bypass');
