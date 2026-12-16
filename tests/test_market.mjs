import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';

const script = readFileSync(new URL('../build/native-package/verified_market_list.as', import.meta.url), 'utf8');
const ids = { MARKET_STATE_BUYFROM: 1, MARKET_STATE_SELLTO: 2, MARKET_STATE_MANAGE: 3 };
let mode = 0;
const modes = { UI_MODE_REGULAR: 0, getCurrentMode: () => mode };
const app = { communicationManager: { Translate: label => label === '$GOLD;' ? 'Gold' : label } };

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
    .replace(/\bfocusable =/g, 'this.focusable =');
  const args = match[1].replace(/:\w+/g, '');
  return new Function('MarketStates', 'UIModes', 'UIApplication', 'return function(' + args + '){' + body + '}')(ids, modes, app);
}

const category = { id: 'metals', isHeading: true };
const other = { id: 'minerals', isHeading: true };
const gold = { id: 10, label: '$GOLD;' };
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
host.setSearchQuery('gold');
mode = 1;
host._state = 3;
host.bindMarketSearch(buy);
assert.equal(provider, buy);
console.log('PASS market readback: BUY/SELL, localized query, original trade rows, empty/clear, management bypass');
