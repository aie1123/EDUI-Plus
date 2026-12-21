// Replay the actual ActionScript exported from the packed market. Only the
// Scaleform widgets, focus manager and native keyboard bridge are fixtures.
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { dirname, join } from 'node:path';
import { fileURLToPath } from 'node:url';

const source = readFileSync(process.argv[2] ||
  new URL('../build/native-package/verified_market_content.as', import.meta.url), 'utf8');
const managerSource = readFileSync(process.argv[3] || join(dirname(process.argv[2] ||
  fileURLToPath(new URL('../build/native-package/verified_market_content.as', import.meta.url))),
  'verified_market_input.as'), 'utf8');
const keyboard = { ENTER:13, ESCAPE:27, BACKSPACE:8, DELETE:46, LEFT:37, RIGHT:39, HOME:36, END:35 };
const input = { CONFIRM:'UI_Confirm', SELECT:'UI_Select', CANCEL:'UI_Cancel' };

class Widget {
  listeners = new Map();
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
  addChild(child) { this.children.push(child); }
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
      if (name === 'TextInputBegin') assert.deepEqual(args, [String(step.current), false, false]);
      session.events.push(name);
    },
  };
  const scope = {
    MovieGlobals:{ stage }, InputManager:{ instance:manager }, FocusManager:{ instance:focus },
    UIApplication:{ communicationManager:bridge }, UIModes:{ UI_MODE_REGULAR:0, getCurrentMode:() => session.mode },
    HBox:Widget, InputField, Label:Widget, InputFieldSkin:x => x, int:Math.trunc,
    Align:{ CENTER:'center' }, EliteColors:{ HIGHLIGHT_WHITE:1, NEGATIVE_RED:2 },
    ButtonInputEvent:{ BUTTON_DOWN:'down', BUTTON_UP:'up' }, ButtonEvent:{ PRE_SELECT:'pre' },
    MouseEvent:{ CLICK:'click' }, Event:{ ENTER_FRAME:'frame' }, TextEvent:{ TEXT_INPUT:'text' },
    Keyboard:keyboard, InputButton:input,
  };
  const host = { _searchEditing:false, _isBartender:false, searchInput:{text:'GOLD'} };
  for (const match of source.matchAll(/private function (\w*[Qq]uantity\w*)\(([^)]*)\)\s*:\s*\w+\s*\{/g)) {
    const start = match.index + match[0].length;
    const body = source.slice(start, source.indexOf('\n      }', start))
      .replace(/\s+as \w+/g, '').replace(/var (\w+):[\w*]+/g, 'let $1');
    const params = match[2].replace(/:[\w*]+/g, '');
    host[match[1]] = new Function(...Object.keys(scope), 'return function(' + params + '){' + body + '}')(...Object.values(scope)).bind(host);
  }
  const box = new Widget(), confirm = new Widget(), owner = new Widget();
  const step = Object.assign(new Widget(), { max:256, min:0, current:0, decimalPlaces:0, focusable:true, width:515, height:64,
    skin:{ textBackground:{ x:64, width:387 }, mouseX:250 } });
  box.children = [step,confirm];
  const register = () => host.bindQuantity(box,step,confirm,owner);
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
function replaySelection(id, releaseDuringAnimation) {
  const { host, step, confirm, focus, manager, register, frame, closed } = fixture();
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
  const waitsForSelection = !source.includes('StyleManager.instance.setStyle(MarketItem,"waitForSelectAnimation",false)');
  manager._enabled = !waitsForSelection;
  if (releaseDuringAnimation) send(id,'up');
  assert.equal(routed.length,releaseDuringAnimation && !waitsForSelection ? 2 : 1);
  manager._enabled = true;
  register();
  focus.setFocus(confirm); // a previously opened popup can remember this row
  host.focusQuantity();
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
  closed(125);
}
for (const id of [input.SELECT,input.CONFIRM]) {
  replaySelection(id,true);
  replaySelection(id,false);
}
for (const initial of [0, 256]) {
  const { host, step, box, confirm, register, press, action, frame, closed, session, stage } = fixture();
  step.current = initial; // BUY starts empty, SELL defaults to all cargo
  register(); register();
  assert.deepEqual(box.children,[step,host.quantityRow,confirm]);
  assert.equal(host.quantityRow.visible,false);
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
  step.listeners.get('click')({});
  step.skin.mouseX = 460;
  step.listeners.get('click')({});
  assert.equal(session.open,false);
  step.skin.mouseX = 260;
  step.listeners.get('click')({});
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
const body = name => source.split('function '+name+'(')[1].split('\n      }')[0];
assert.match(body('showSellBuyPopup'),/UI_MODE_REGULAR && !this\._isBartender[\s\S]*bindQuantity\(trade,trade\.stockStepper,trade\.buySellButton,this\.buySellPopup\)/);
assert.match(body('showSellBuyPopup'),/lockFocus\(this\.buySellPopup\);\s+this\.focusQuantity\(\);/);
for (const method of ['showSellBuyPopup','hideBuySellPopup','setShowing','setUIMode','onHideComplete']) {
  assert.match(body(method), /this\.endQuantity\(false\)/);
}
assert.doesNotMatch(source,/onConfirmTransactionSelect|BuyCommodityFromMarketSelected|SellCommodityToMarketSelected/);
console.log('PASS quantity readback: stepper opt-in, BUY/SELL, edit, range, mouse, controller, input lease, no transaction');
