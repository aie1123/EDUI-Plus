// Replay the actual ActionScript exported from the packed market. Only the
// Scaleform widgets, focus manager and native keyboard bridge are fixtures.
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { dirname, join } from 'node:path';
import { fileURLToPath } from 'node:url';

const contentPath = process.argv[2] || fileURLToPath(new URL('../build/native-package/verified_market_content.as', import.meta.url));
const source = readFileSync(contentPath, 'utf8');
const readback = name => readFileSync(join(dirname(contentPath),'verified_market_' + name + '.as'), 'utf8');
const managerSource = process.argv[3] ? readFileSync(process.argv[3], 'utf8') : readback('input');
const originals = Object.fromEntries(['stepper','carrier','popup','comm'].map(name => [name, readback(name)]));
const keyboard = { ENTER:13, ESCAPE:27, BACKSPACE:8, DELETE:46, LEFT:37, RIGHT:39, HOME:36, END:35 };
const input = { CONFIRM:'UI_Confirm', SELECT:'UI_Select', CANCEL:'UI_Cancel',
  UP:'UI_Up', DOWN:'UI_Down', LEFT:'UI_Left', RIGHT:'UI_Right' };

class Widget {
  listeners = new Map();
  properties = new Map();
  setAttachedProperty(child, key, value) { this.properties.set(child, { [key]:value }); }
  getAttachedProperty(child, key) { return this.properties.get(child)?.[key]; }
  enabled = true;
  visible = true;
  stage = true;
  children = [];
  styles = {};
  text = '';
  set includeInLayoutAndVisible(value) { this.visible = value; }
  setStyle(key, value) { this.styles[key] = value; }
  setWidth(value) { this.width = value; }
  setHeight(value) { this.height = value; }
  getChildIndex(child) { return this.children.indexOf(child); }
  addChildAt(child, index) { this.children.splice(index, 0, child); }
  addChild(child) { child.parentFocusElement = this; this.children.push(child); }
  addEventListener(key, handler) { this.listeners.set(key, handler); }
  removeEventListener(key, handler) {
    if (this.listeners.get(key) === handler) this.listeners.delete(key);
  }
  __validateNow() {}
}

function fixture() {
  const stage = new Widget();
  const manager = Object.assign(new Widget(), { resetInputRepeaters() {}, isEnabled: () => true });
  const focus = {
    canFocus: () => true,
    setFocus(next) {
      if (this.current) this.current.isFocused = false;
      this.current = next;
      next.isFocused = true;
    },
    lockFocus(target) { this.owner = target; },
    unlockFocus() { this.owner = null; },
  };
  class InputField extends Widget {
    skin = {
      textField: Object.assign(new Widget(), {
        setSelection(start, end) { this.selectionBeginIndex = start; this.selectionEndIndex = end; },
      }),
      beginSearchEditing() { stage.focus = this.textField; },
      endSearchEditing() { stage.focus = null; },
    };
  }
  const session = { keys:[], opening:true, events:[], mode:0, open:false };
  const bridge = {
    GetGenericParam(name) {
      if (name === 'EDUI-Plus.Search.Open') {
        assert.equal(session.open, false);
        session.open = session.opening;
        return Number(session.open);
      }
      if (name === 'EDUI-Plus.Search.Read') return session.keys.shift() ?? 0;
      assert.equal(name, 'EDUI-Plus.Search.Close');
      session.keys = [];
      session.open = false;
    },
    SendEventToGame(name, args) {
      assert.ok(['TextInputBegin', 'TextInputEnd'].includes(name), 'editor cannot submit a trade');
      if (name === 'TextInputBegin') assert.deepEqual(args, [String(host.quantityStep.current), false, false]);
      session.events.push(name);
    },
  };
  const scope = {
    MovieGlobals:{ stage }, InputManager:{ instance:manager }, FocusManager:{ instance:focus },
    UIApplication:{ communicationManager:bridge }, UIModes:{ UI_MODE_REGULAR:0, UI_MODE_MANAGE_CARRIER:1, getCurrentMode:() => session.mode },
    PopUpManager:{ instance:{ addPopUp() {}, removePopUp() {} } },
    HBox:Widget, InputField, Label:Widget, InputFieldSkin:x => x, int:Math.trunc,
    Align:{ CENTER:'center' }, EliteColors:{ HIGHLIGHT_WHITE:1, NEGATIVE_RED:2 },
    ButtonInputEvent:{ BUTTON_DOWN:'down', BUTTON_UP:'up' }, ButtonEvent:{ PRE_SELECT:'pre', TOGGLE:'toggle', TOGGLED:'toggled' },
    MouseEvent:{ CLICK:'click' }, Event:{ ENTER_FRAME:'frame' }, TextEvent:{ TEXT_INPUT:'text' },
    RadioButtonEvent:{ CHANGED:'side' },
    Keyboard:keyboard, InputButton:input,
  };
  const host = { _searchEditing:false, _isBartender:false, searchInput:{text:'GOLD'}, searchKeys:new Widget(),
    marketContainer:new Widget(), finishSearchEditing() { this._searchEditing = false; } };
  for (const match of source.matchAll(/function (\w*[Qq]uantity\w*|showSellBuyPopup|hideBuySellPopup)\(([^)]*)\)\s*:\s*\w+\s*\{/g)) {
    const start = match.index + match[0].length;
    const body = source.slice(start, source.indexOf('\n      }', start))
      .replace(/\s+as \w+/g, '').replace(/var (\w+):[\w*]+/g, 'let $1');
    const params = match[2].replace(/:[\w*]+/g, '');
    host[match[1]] = new Function(...Object.keys(scope), 'return function(' + params + '){' + body + '}')(...Object.values(scope)).bind(host);
  }
  const box = new Widget(), confirm = new Widget(), owner = new Widget();
  const step = Object.assign(new Widget(), { max:256, min:0, current:0, decimalPlaces:0, focusable:true, width:515, height:64,
    skin:{ textBackground:{ x:64, width:387 }, mouseX:250 } });
  box.addChild(step);
  box.addChild(confirm);
  owner.generalBuySellData = Object.assign(box, { stockStepper:step, buySellButton:confirm });
  owner.setData = () => {};
  owner.hide = () => {};
  host.buySellPopup = owner;
  const register = () => host.showSellBuyPopup({});
  const press = (buttonID, isRepeat=false) => step.handleInputFunc(step,{type:'down',buttonID,isRepeat},null);
  const action = (buttonID, isRepeat=false) => {
    let stopped = 0;
    host.guardQuantityInput({ type:'down', buttonID, isRepeat, preventDefault(){stopped++;}, stopImmediatePropagation(){stopped++;} });
    assert.equal(stopped,2);
  };
  const frame = (...keys) => {
    session.keys.push(...keys.flatMap(k => typeof k === 'number' ? [k] : [...k].map(c => c.charCodeAt(0))));
    host.quantityFrame({});
  };
  const closed = expected => {
    assert.equal(step.current, expected);
    assert.equal(host.quantityActive,false);
    assert.equal(step.visible,true);
    assert.equal(confirm.enabled,true);
    assert.equal(host.quantityRow.visible,false);
    assert.equal(host.quantityField.text,'');
    assert.equal(host.searchInput.text,'GOLD');
    assert.equal(session.open,false);
    assert.equal(manager.listeners.size + stage.listeners.size + host.quantityField.skin.textField.listeners.size,0);
    assert.equal(focus.current,step);
    assert.equal(focus.owner,owner);
    assert.deepEqual(session.events.slice(-2),['TextInputBegin','TextInputEnd']);
  };
  return { host, step, box, owner, confirm, register, press, action, frame, closed, session, stage, focus, manager };
}

const enter = 256 + keyboard.ENTER, esc = 256 + keyboard.ESCAPE, back = 256 + keyboard.BACKSPACE;

// Replay the real dispatcher. Calling step.handleInputFunc directly would miss
// the key-up that arrives while the stock market row plays its selection animation.
function replaySelection(id, releaseDuringAnimation, management) {
  const popup = management ? carrierFixture(0) : fixture();
  const { host, focus, manager, frame } = popup;
  const step = management ? popup.price : popup.step;
  const body = managerSource.split('function onInputButton(')[1].split('\n      }')[0]
    .split(/\)\s*:\s*void\s*\{/)[1]
    .replace(/var (\w+):[\w*]+/g, 'let $1')
    .replace(/\s+as DisplayObject/g, '');
  class ButtonInputEvent {
    static BUTTON_DOWN = 'down';
    static BUTTON_UP = 'up';
    constructor(type, buttonID, analog, isRepeat) { Object.assign(this,{type, buttonID, isRepeat}); }
    preventDefault() { this.prevented = true; }
    stopImmediatePropagation() {}
    isDefaultPrevented() { return this.prevented; }
  }
  const routed = [];
  focus.bubbleInputThroughFocusChain = e => {
    routed.push([e.type,e.isRepeat]);
    if (focus.current === step) step.handleInputFunc(step,e,null);
  };
  Object.assign(manager, { _enabled:true, _mostRecentInputMethod:1, _inputRepeaters:{}, _buttonDownTable:{} });
  const send = new Function('InputButton','InputMethod','MovieGlobals','ButtonInputEvent','FocusManager','dispatchEvent',
    'return function(param1,param2,param3=0){'+body+'}')(input,{BUTTON:1},{verboseTrace:false},ButtonInputEvent,
    {instance:focus},e => manager.listeners.get(e.type)?.(e)).bind(manager);
  send(id,'down');
  // AbstractButtonSkin disables InputManager until the selection animation ends
  // unless this specific renderer opts out of waiting. No global input patch.
  const renderer = management ? 'ManagementItem' : 'MarketItem';
  const waitsForSelection = !source.includes('StyleManager.instance.setStyle(' + renderer + ',"waitForSelectAnimation",false)');
  manager._enabled = !waitsForSelection;
  if (releaseDuringAnimation) send(id,'up');
  assert.equal(routed.length,releaseDuringAnimation && !waitsForSelection ? 2 : 1);
  manager._enabled = true;
  if (management) {
    popup.open();
    assert.equal(focus.current,popup.owner);
    focus.setFocus(step); // user navigates from the native order options
  } else {
    popup.register();
    focus.setFocus(popup.confirm); // a previously opened popup can remember this row
    host.focusQuantity();
  }
  assert.equal(focus.current,step);
  send(id,'down');
  if (!releaseDuringAnimation) {
    assert.ok(!host.quantityActive,'holding the selection key must not open the editor');
    send(id,'up');
    send(id,'down');
  }
  assert.equal(host.quantityActive,true,'first new Space after opening the popup must start editing');
  send(id,'down');
  frame(' ');
  send(id,'up');
  assert.equal(host.quantityActive,true,'repeat and release must not accept the draft');
  frame('125',enter);
  if (management) {
    assert.deepEqual(popup.events,[['OnFleetCarrierManagementPopupPriceChange',[1,125]]]);
    assert.equal(popup.session.open,false);
    assert.equal(focus.current,step);
  } else {
    popup.closed(125);
  }
}
for (const id of [input.SELECT,input.CONFIRM]) {
  for (const management of [false,true]) {
    replaySelection(id,true,management);
    replaySelection(id,false,management);
  }
}
for (const initial of [0, 256]) {
  const { host, step, box, confirm, register, press, action, frame, closed, session, stage } = fixture();
  step.current = initial; // BUY starts empty, SELL defaults to all cargo
  register(); register();
  assert.equal(box.children.length,3);
  assert.equal(box.children[1].visible,false);
  assert.equal(press('UI_Right'),false);
  assert.equal(press('UI_Left'),false);
  assert.equal(press(input.SELECT),true);
  assert.equal(host.quantityActive,true);
  assert.equal(confirm.enabled,false);
  assert.equal(host.quantityRow.height,64);
  let prevented = false;
  confirm.listeners.get('pre')({preventDefault(){prevented=true;}});
  assert.ok(prevented);
  frame('1x-2.6',back,'5');
  assert.equal(host.quantityField.text,'125');
  assert.equal(step.current,initial);
  frame(enter,enter);
  closed(125);
  press(input.SELECT,true);
  assert.equal(host.quantityActive,false);
  press(input.CONFIRM);
  frame('999',enter);
  assert.equal(host.quantityActive,true);
  assert.equal(host.quantityLimit.styles.color,2);
  assert.equal(step.current,125);
  frame(esc);
  closed(125);
  press(input.SELECT);
  frame(back,enter);
  assert.equal(host.quantityField.text,'');
  assert.equal(host.quantityActive,true);
  frame('256');
  step.max = 200;
  frame(enter);
  assert.equal(host.quantityLimit.text, '/ 200');
  assert.equal(host.quantityActive,true);
  frame(256+41,'200',enter);
  closed(200);
  step.skin.mouseX = 40;
  step.listeners.get('click')({currentTarget:step});
  step.skin.mouseX = 460;
  step.listeners.get('click')({currentTarget:step});
  assert.equal(session.open,false);
  step.skin.mouseX = 260;
  step.listeners.get('click')({currentTarget:step});
  action('UI_Back');
  frame('124',back);
  assert.equal(host.quantityField.text,'12');
  action(input.CANCEL);
  frame();
  closed(200);
  press(input.SELECT);
  frame('25',256+keyboard.HOME,'1',256+keyboard.END,back,'3');
  action(input.CONFIRM);
  frame();
  closed(123);
  press(input.SELECT);
  frame('49');
  stage.focus = null;
  frame();
  closed(123);
  press(input.SELECT);
  frame('3',-1);
  closed(123);
  press(input.SELECT);
  frame('0',enter);
  closed(0);
  session.opening = false;
  press(input.SELECT);
  closed(0);
  session.opening = true;
  host._searchEditing = true;
  assert.equal(press(input.SELECT),false);
  host._searchEditing = false;
  host._isBartender = true;
  assert.equal(press(input.CONFIRM),false);
  host._isBartender = false;
  session.mode = 1;
  assert.equal(press(input.CONFIRM),false);
  assert.equal(session.open,false);
}
// Follow the unmodified NumericStepper setter, carrier CHANGE handlers and
// popup Apply path to the actual game event boundary in the packed movie.
function nativeMethod(script, name, scope) {
  const method = originals[script].split('function ' + name + '(')[1].split('\n      }')[0];
  const params = method.split(')')[0].replace(/:\w+/g, '');
  const code = method.slice(method.indexOf('{')+1).replace(/var (\w+):\w+/g, 'let $1').replace('super.validate();','');
  return new Function(...Object.keys(scope), 'return function(' + params + '){' + code + '}')(...Object.values(scope));
}

function carrierFixture(side) {
  const base = fixture();
  const { session, owner, host, step } = base;
  session.mode = 1;
  const box = new Widget(), apply = new Widget();
  const events = [], comm = {};
  const scope = {
    UIApplication:{ communicationManager:{ SendEventToGame:(name, args) => events.push([name, args]) } },
    GameComm:{ instance:comm }, UIModes:{ UI_MODE_REGULAR:0, UI_MODE_MANAGE_CARRIER:1, getCurrentMode:() => session.mode },
    ManagementItem:{ MANAGEMENT_ITEM_STATE_NONE:0, MANAGEMENT_ITEM_STATE_BUYING:1, MANAGEMENT_ITEM_STATE_SELLING:2 },
    invalidate() {}, isInvalid:() => true, InvalidationType:{ DATA:1 },
  };
  for (const name of ['onFleetCarrierManagementPopupPriceChange', 'onFleetCarrierManagementPopupStockChange',
    'onApplyFleetCarrierManagementPopupChanges', 'onFleetCarrierManagerPopupStateSwitch']) {
    comm[name] = nativeMethod('comm', name, scope);
  }
  function makeStep(min, max, value, change) {
    const widget = Object.assign(new Widget(), { min, max, _currValue:value, decimalPlaces:0, focusable:true,
      width:515, height:64, skin:step.skin, invalidate() {}, setContext(context) { this.context = context; } });
    return Object.defineProperties(widget, {
      _minValue:{ get:() => widget.min }, _maxValue:{ get:() => widget.max },
      current:{ get:() => widget._currValue, set:nativeMethod('stepper', 'set current', {
        Event:class { static CHANGE = 'change'; }, _dataChanged:{ dispatch() {} },
        dispatchEvent:event => carrier[change](event),
      }) },
    });
  }
  const price = makeStep(50, 5000000, 8120, 'onPriceStepperValueChange');
  const stock = makeStep(0, 20000, 42, 'onStockValueChange');
  box.addChild(price);
  box.addChild(stock);
  const carrier = owner.carrierBuySellData = {
    buySellToggle:new Widget(), buySellGroup:new Widget(),
    commodityLabelContainer:new Widget(), returnLabelContainer:new Widget(),
    controlsContainer:box, buySellPriceStepper:price, minMaxStockStepper:stock,
  };
  for (const name of ['setData','validate','validateRadioButtonData','onTradeToggle','onPriceStepperValueChange',
    'onStockValueChange','applyChanges']) carrier[name] = nativeMethod('carrier', name, scope);
  owner.setData = data => { carrier.setData(data); carrier.validate(); };
  owner.infoBtn = apply;
  owner.updateApply = nativeMethod('popup', 'updateApply', scope);
  owner.onInfoButtonSelectHandler = nativeMethod('popup', 'onInfoButtonSelectHandler', scope);
  const data = { selectedItemID:123, managementState:side + 1, buyData:{ priceContext:['buy'], stockContext:['max'] },
    sellData:{ priceContext:['sell'], stockContext:['min'] } };
  const open = () => host.showSellBuyPopup(data);
  const select = target => target.handleInputFunc(target,{ type:'down', buttonID:input.SELECT },null);
  return { ...base, open, select, price, stock, apply, carrier, box, data, events };
}
for (const side of [0, 1]) {
  const { open, select, price, stock, apply, session, frame, focus, owner, events } = carrierFixture(side);
  open();
  assert.equal(stock.visible,side === 0);
  assert.equal(stock.focusable,side === 0);
  assert.deepEqual(price.context,[side === 0 ? 'buy' : 'sell']);
  assert.equal(focus.current, owner, 'keep native focus on the trading options');
  assert.equal(typeof price.handleInputFunc, 'function', 'native price entry on both sides');
  select(price);
  frame('4333333');
  assert.deepEqual(events,[]);
  owner.updateApply({ label:'Apply', selectable:false });
  assert.equal(price.current,8120);
  assert.equal(apply.enabled,false);
  frame(enter);
  assert.equal(price.current,4333333);
  assert.equal(stock.current,42);
  assert.equal(apply.enabled,true);
  assert.equal(apply.selectable,false);
  assert.equal(focus.current,price);
  assert.equal(session.open,false);
  price.listeners.get('click')({currentTarget:price});
  frame('49',enter);
  assert.equal(session.open,true);
  frame(esc);
  assert.equal(price.current,4333333);
  assert.deepEqual(events,[['OnFleetCarrierManagementPopupPriceChange',[side+1,4333333]]]);
  owner.updateApply({ label:'Apply', selectable:true });
  owner.onInfoButtonSelectHandler({});
  assert.deepEqual(events[1],['OnApplyFleetCarrierManagementPopupChanges',[123,side+1,4333333,42]]);
}
{
  const { open, select, box, price, stock, apply, session, host, carrier, frame, action, focus, data, events } = carrierFixture(0);
  open();
  open();
  assert.equal(box.children.length,4, 'one sibling per carrier stepper after reopening');
  assert.equal(select(stock), true);
  frame('15000');
  let prevented = false;
  apply.listeners.get('pre')({preventDefault() { prevented = true; }});
  assert.ok(prevented);
  stock.max = 12000;
  action(input.CONFIRM);
  frame();
  assert.equal(session.open,true);
  assert.equal(stock.current,42);
  assert.deepEqual(events,[]);
  frame(256+41,'777');
  action(input.CONFIRM);
  frame();
  assert.equal(stock.current,777);
  assert.deepEqual(events,[['OnFleetCarrierManagementPopupStockChange',[1,777]]]);
  assert.equal(price.current,8120);
  assert.equal(focus.current,stock);
  select(stock);
  frame('300');
  carrier.buySellGroup.selectedIndex = 1;
  carrier.buySellGroup.listeners.get('side')({});
  carrier.validateRadioButtonData();
  assert.equal(stock.visible,false);
  assert.equal(session.open,false);
  assert.equal(stock.current,777);
  assert.equal(select(stock),false);
  select(price);
  frame('3210');
  carrier.buySellToggle.toggled = false;
  carrier.buySellToggle.listeners.get('toggled')({});
  carrier.onTradeToggle({});
  assert.equal(session.open,false);
  assert.equal(select(price),false);
  carrier.buySellToggle.toggled = true;
  carrier.onTradeToggle({});
  select(price);
  frame('4321');
  host.hideBuySellPopup();
  assert.equal(session.open,false);
  assert.equal(price.current,8120);
  assert.equal(apply.enabled,true);
  assert.equal(host.searchInput.text,'GOLD');
  data.managementState = 2;
  open();
  select(price);
  frame('5678');
  open();
  assert.equal(session.open,false);
  assert.equal(price.current,8120);
  data.sellData.priceContext = null;
  assert.equal(select(price),false);
  stock.visible = stock.focusable = true; // No SELL stock input, even during a layout transition.
  assert.equal(select(stock),false);
  host._isBartender = true;
  carrier.buySellGroup.selectedIndex = 0;
  assert.equal(select(price),false);
  assert.equal(select(stock),false);
}
{
  const { open, select, price, stock, frame, action, events } = carrierFixture(0);
  open();
  assert.equal(price.handleInputFunc(price,{ type:'down', buttonID:input.LEFT },null),false);
  assert.equal(stock.handleInputFunc(stock,{ type:'down', buttonID:input.RIGHT },null),false);
  select(price);
  const pad = id => { action(id); frame(); };
  pad(input.UP); // Replace the selected value with 1.
  pad(input.RIGHT); // Append a zero.
  pad(input.DOWN); // Cycle the final digit to 9.
  pad(input.RIGHT);
  pad(input.RIGHT);
  pad(input.LEFT); // Remove the final zero.
  pad(input.UP);
  assert.deepEqual(events,[]);
  pad(input.CONFIRM);
  assert.equal(price.current,191);
  assert.deepEqual(events,[['OnFleetCarrierManagementPopupPriceChange',[1,191]]]);
  select(stock);
  pad(input.DOWN);
  pad(input.CANCEL);
  assert.equal(stock.current,42);
  assert.equal(events.length,1);
}
const body = name => source.split('function '+name+'(')[1].split('\n      }')[0];
assert.match(body('showSellBuyPopup'),/UI_MODE_REGULAR && !this\._isBartender[\s\S]*bindQuantity\(trade,trade\.stockStepper,trade\.buySellButton,this\.buySellPopup\)/);
assert.match(body('showSellBuyPopup'),/lockFocus\(this\.buySellPopup\);\s+this\.focusQuantity\(\);/);
for (const method of ['showSellBuyPopup','hideBuySellPopup','setShowing','setUIMode','onHideComplete']) {
  assert.match(body(method), /this\.endQuantity\(false\)/);
}
assert.doesNotMatch(source,/onConfirmTransactionSelect|BuyCommodityFromMarketSelected|SellCommodityToMarketSelected|applyChanges\(|onApplyFleetCarrierManagementPopupChanges/i);
console.log('PASS market entry: station trades, carrier BUY/SELL prices, BUY stock, context changes, keyboard, mouse, controller and manual Apply');
