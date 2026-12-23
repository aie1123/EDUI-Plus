import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { dirname, join } from 'node:path';
import { fileURLToPath } from 'node:url';

const listPath = process.argv[2] || fileURLToPath(new URL('../build/native-package/verified_market_list.as', import.meta.url));
const list = readFileSync(listPath, 'utf8');
const content = readFileSync(join(dirname(listPath), 'verified_market_content.as'), 'utf8');
const ids = { MARKET_STATE_BUYFROM: 0, MARKET_STATE_SELLTO: 1, MARKET_STATE_MANAGE: 2 };
let mode = 0;
const modes = { UI_MODE_REGULAR: 0, UI_MODE_MANAGE_CARRIER: 1, getCurrentMode: () => mode };
const selections = [];
const pending = [];
const field = { setSelection(start,end) { this.selectionBeginIndex=start; this.selectionEndIndex=end; } };
const stage = { focus:field };
const focus = { instance:{ setFocus(target) { this.current = target; } } };
const comm = { instance: { onMarketItemSelect: (state, id) => selections.push([state, id]) } };
const app = { communicationManager: {
  GetGenericParam(request) {
    if (request === 'EDUI-Plus.Search.MarketRefresh') return 1;
    if (request === 'EDUI-Plus.Search.Read') return pending.shift() ?? 0;
    if (request === 'EDUI-Plus.Search.Applied') return 0;
    const prefix = 'EDUI-Plus.Search.MarketMatch.';
    assert.ok(request.startsWith(prefix));
    const [label, query] = request.slice(prefix.length).split('|');
    assert.match(query, /^[\x20-\x7e]+$/);
    const symbol = { '$gold_name;': 'GOLD', '$powergenerators_name;': 'POWERGENERATORS', '黄金': 'GOLD', 'Or': 'GOLD' }[label];
    if (symbol) return symbol.includes(query.replaceAll(' ', '')) ? 1 : 0;
    return /^[\x20-\x7e]+$/.test(label) && !label.startsWith('$') ? 2 : 0;
  },
} };

function bind(name, script = list) {
  const declaration = new RegExp('function ' + name + '\\(([^)]*)\\)\\s*:\\s*\\w+\\s*\\{');
  const match = declaration.exec(script);
  assert.ok(match, name);
  const start = match.index + match[0].length;
  const end = script.indexOf('\n      }', start);
  assert.ok(end > start, name);
  const body = script.slice(start, end)
    .replace(/for each\(var (\w+):\w+ in ([\w.]+)\)/g, 'for (const $1 of $2)')
    .replace(/var (\w+):[\w*]+/g, 'let $1')
    .replace(/ as ArrayCollection/g, '')
    .replace(/(?<!\.)\bfocusable =/g, 'this.focusable =')
    .replace(/\bint\(/g, 'Math.trunc(');
  const args = match[1].replace(/:\w+/g, '');
  return new Function('MarketStates', 'UIModes', 'UIApplication', 'GameComm', 'IItemRenderer', 'MarketHeadingItem', 'FocusManager',
    'InputManager','MovieGlobals','InputFieldSkin','return function(' + args + '){' + body + '}')(
      ids, modes, app, comm, x => x, 'heading', focus, {instance:{isEnabled:() => true}}, {stage}, x => x);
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
  _state: ids.MARKET_STATE_BUYFROM, _searchQuery: '', _dataProvider: {},
  _buyDataProvider: buy, _sellDataProvider: sell,
  marketList: { setDataProvider: next => { provider = next; }, getStyle: () => 'ManagementItem' },
  onDataProviderUpdate: bind('onDataProviderUpdate'),
  onMarketItemSelect: bind('onMarketItemSelect'),
  setSearchQuery: bind('setSearchQuery'),
  activeSearchSource: bind('activeSearchSource'),
  bindMarketSearch: bind('bindMarketSearch'),
};

host.setSearchQuery(' gold ');
assert.deepEqual(provider.source, [category, gold, extra]);
assert.equal(provider.source[1], gold);
assert.equal(host._hasSearchResults, true);
host._state = ids.MARKET_STATE_SELLTO;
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
host._state = ids.MARKET_STATE_BUYFROM;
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
host._state = ids.MARKET_STATE_SELLTO;
host.setSearchQuery('gOlD');
assert.deepEqual(provider.source, [category, localized]);
assert.equal(provider.source[1], localized);
host.setSearchQuery('');
assert.equal(provider, host._sellDataProvider);
host.setSearchQuery('gold');
mode = modes.UI_MODE_MANAGE_CARRIER;
host._state = ids.MARKET_STATE_MANAGE;
const listing = { id: 124, label: '黄金', managementState: 2, supply: 100 };
const carrier = { source: [other, silver, category, listing], length: 4 };
host._buyDataProvider = carrier; // SetCarrierMarketData is delivered through setBuyData.
host.bindMarketSearch(carrier);
assert.deepEqual(provider.source, [category, listing]);
assert.equal(provider.source[1], listing);
host.onMarketItemSelect({ target: { getData: () => provider.source[1] } });
assert.deepEqual(selections, [[ids.MARKET_STATE_MANAGE, 124]]);
carrier.source[3] = { ...listing, id: 125, supply: 10 };
host.onDataProviderUpdate({ target: carrier });
assert.equal(provider.source[1], carrier.source[3]);
assert.equal(provider.source[0].itemRendererStyle, 'managementStyleHeading');
host.setSearchQuery('hydrogen');
assert.equal(host.focusable, false);
host.setSearchQuery('');
assert.equal(provider, carrier);
assert.equal(host.focusable, true);
host._isBartender = true;
host.setSearchQuery('gold');
host.bindMarketSearch(carrier);
assert.equal(provider, carrier);

// The carrier and bartender share the same movie and navigation mode.
host._isBartender = false;
host.setSearchQuery('');
const screen = {
  _isBartender:false, heading:{ setHeadingAndIcon() {} },
  marketInfo:{ setBartender() {}, setInfoVisible() {} }, buySellPopup:{ setIsBartender() {} },
  marketContainer:Object.assign(host, {
    setState(state) { this._state = state; this.bindMarketSearch(carrier); },
    setBartender(value) { this._isBartender = value; this.bindMarketSearch(carrier); },
  }),
  endQuantity() {}, finishSearchEditing() {}, updateSearchKeys() {},
  beginMarketEditing() { focus.instance.setFocus(this.searchInput); },
};
for (const name of ['searchButton','searchButtonLabel','searchInput','searchKeys','searchRow','filtersLabel',
  'filterButton','miscButtons','keyIllegal','keyStolen','iconStolen','iconIllegal','toggleSpacer','buyToggle',
  'sellToggle','compareTheMarket','compareLabel','keyContainer']) screen[name] = {};
for (const method of ['onModeChanged','setCarrierState','setBartender','onSearchButtonSelect','closeSearch',
  'updateMarketSearch','setDefaultState','applySearchText','processSearchCharacter','onSearchFrame']) screen[method] = bind(method, content);
screen.onModeChanged(mode);
assert.equal(screen.searchButton.includeInLayoutAndVisible,true);
screen.onSearchButtonSelect({});
screen.setBartender(false);
assert.equal(focus.instance.current,screen.searchInput,'unchanged bartender flag must not move focus');
function pasteGold() {
  screen._keyboardBridge = screen._searchEditing = true;
  Object.assign(screen.searchInput,{text:'G--D',skin:{textField:field},__validateNow(){field.text=this.text;}});
  field.setSelection(1,3);
  pending.push(514,111,108); // replace -- with "ol"
  screen.onSearchFrame({});
  assert.equal(field.text,'GOLD');
  assert.equal(field.selectionBeginIndex,3);
  assert.equal(pending.length,0);
  screen._keyboardBridge = screen._searchEditing = false;
}
pasteGold();
assert.equal(provider.source[1],carrier.source[3]);
screen.setBartender(true);
assert.equal(screen.searchButton.includeInLayoutAndVisible,false);
assert.equal(screen.searchInput.text,'');
assert.equal(provider,carrier);
screen.setBartender(false);
assert.equal(screen.searchButton.includeInLayoutAndVisible,true);
assert.equal(focus.instance.current,screen.filterButton);
screen.onSearchButtonSelect({});
screen.searchInput.text = 'GOLD';
screen.updateMarketSearch();
screen.onSearchButtonSelect({});
assert.equal(focus.instance.current,screen.searchButton);
assert.equal(provider,carrier);
screen.onSearchButtonSelect({});
mode = modes.UI_MODE_REGULAR;
screen.onModeChanged(mode);
assert.equal(screen.searchRow.includeInLayoutAndVisible,false);
host._state = ids.MARKET_STATE_SELLTO;
screen.onSearchButtonSelect({});
pasteGold();
assert.equal(provider.source[1],localized);
assert.deepEqual(selections,[[ids.MARKET_STATE_MANAGE,124]],'pasting must not select a commodity');
console.log('PASS market readback: BUY/SELL, carrier IDs and refresh, paste, translations, empty/clear, bartender bypass');
