// Offline replay of the AudioPanel exported by FFDec. All names, rows and events are synthetic.
import assert from "node:assert/strict";
import {readFileSync} from "node:fs";

const filename = process.argv[2] || "build/native-package/locales/en-GB/radio/verified_playlist.as";
const src = readFileSync(filename, "utf8").replaceAll("\r", "");
assert.equal(src.match(/this\.radioInit\(\);/g)?.length, 1);
// Verify the re-export, including the native XML style overrides. The glyphs
// share a center and the original text column regardless of the cockpit FOV.
const sourceStyle = src.match(/setStyles\("radioSourceBtn",([^)]+)\)/)?.[1].replace(/\s/g, "");
assert(sourceStyle?.includes('"iconHeight","100%"') && sourceStyle.includes('"iconVAlign",Align.CENTER'));
assert(sourceStyle.includes('"iconHAlign",Align.CENTER'));
const width = Number(sourceStyle.match(/"iconWidth",(\d+)/)[1]);
assert.equal(width + Number(sourceStyle.match(/"labelPaddingLeft",(\d+)/)[1]), 36);
for (const [id, glyphWidth] of [["radioNews",24],["radioWeb",32],["radioFiles",22]]) {
  const row = src.match(new RegExp('<Button id="' + id + '"[^>]+>'))[0];
  assert(row.includes('style="radioSourceBtn"') && row.includes('width="100%"'));
  const left = Number(row.match(/style\.iconPaddingLeft="(\d+)"/)[1]);
  const right = Number(row.match(/style\.iconPaddingRight="(\d+)"/)[1]);
  assert.equal(left, right);
  assert.equal(width - left - right, glyphWidth);
}
// Check the actual re-exported control tree. Transport buttons use the same
// native font. Settings use a shared caption column, never padded translations.
function tag(id) {
  const item = src.match(new RegExp('<\\w+ id="' + id + '"[^>]*>'))?.[0];
  assert(item, "missing " + id);
  return item;
}
for (const id of ["clearBtn","radioRestart"]) {
  assert(tag(id).includes('width="100%"'));
  assert(!/style[.=]/.test(tag(id)), id + " must inherit the centered transport style");
}
for (const id of ["radioVolumeCaption","radioModeCaption"]) {
  assert(tag(id).includes('width="90"') && tag(id).includes('autoShrink="true"'));
}
for (const id of ["radioMinus","radioPlus","radioResume"]) {
  assert(tag(id).includes('width="36"'));
}
const modeIcons = ["InOrder", "Shuffle", "RepeatAll", "RepeatOne"].map(name => "eduiplus.radio." + name + "Icon");
assert(tag("radioMode").includes('icon="' + modeIcons[0] + '"'));
const modeStyle = src.match(/setStyles\("radioModeBtn",([^)]+)\)/)?.[1].replace(/\s/g, "");
assert(modeStyle.includes('"layoutOrder",ButtonLayoutOrder.LABEL_FIRST'));
assert(modeStyle.includes('"iconWidth",36,"iconHeight","100%","iconPaddingLeft",6,"iconPaddingRight",6'));
assert(tag("radioPlaybackHeading").includes('height="24"'));
assert(tag("radioOnFoot").startsWith("<CheckBox "));
assert.equal(src.match(/<HRule width="100%" style.fillAlpha="0.33"/g)?.length, 2);
// Native Box navigation skips invisible and non-focusable siblings. A heading
// HBox can consume a step even though its label has no focus highlight.
const sources = src.slice(src.indexOf(tag("radioSources")), src.indexOf(tag("radioLocalOptions")));
const stops = [...sources.matchAll(/<HBox\b[^>]*>[\s\S]*?<\/HBox>|<(?:Button|Spacer)\b[^>]*\/>/g)]
  .map(([row]) => row.slice(0, row.indexOf(">") + 1))
  .filter(row => !row.includes('focusable="false"'))
  .map(row => row.match(/ id="(\w+)"/)?.[1] ?? row.split(" ")[0]);
assert.deepEqual(stops, ["radioNews", "radioWeb", "radioFiles", "radioVolume"],
  "Down from Restart must enter GalNet directly and Down from Local Music must enter volume directly");
assert(tag("radioActionGap").includes('focusable="false"'));
assert(!tag("radioMinus").includes('focusable="false"'));
assert(!tag("radioPlus").includes('focusable="false"'));
const ButtonEvent = {SELECT: "select", TOGGLE: "toggle"}, Event = {ENTER_FRAME: "frame", SELECT: "select"};
const ButtonInputEvent = {BUTTON_DOWN: "down"}, InputButton = {CANCEL: "cancel"};
const InvalidationType = {DATA: 1}, TimeDisplayUtil = {GetTimeLeftString: value => "time " + value};
const AudioPlayerData = {
  eAudioGalnetState_Playing: 1, EVENT_PLAY_PAUSE_TOGGLE: "play", EVENT_ON_NEXT: "next",
  EVENT_ON_PREVIOUS: "prev", EVENT_CLEAR_PLAYLIST: "clear", EVENT_TOGGLE_AUTO_REMOVE: "auto",
};
const invalidate = () => {}, int = n => n | 0, uint = n => n >>> 0;
const inherited = {handleInput: () => false};
class Button {
  focusedOn = {add: fn => {this.onFocus = fn;}};
  constructor(data = {}) {this.data = data;}
  get label() {return this.data.label;}
  set label(value) {this.data.label = value;}
  get includeInLayoutAndVisible() {return this.includeInLayout && this.visible;}
  set includeInLayoutAndVisible(value) {this.includeInLayout = this.visible = value;}
  getData() {return this.data;}
  setData(value) {this.data = value;}
  addEventListener(type, handler) {assert(!this[type]); this[type] = handler;}
  click(target = this) {
    if (!this.toggleable) return this.select({type: "select", currentTarget: this, target});
    let prevented = false;
    this.toggle({type: "toggle", currentTarget: this, target, preventDefault(){prevented = true;}});
    if (!prevented) this.toggled = !this.toggled;
  }
}
class ArrayCollection {
  constructor(source) {this.source = source;}
  get length() {return this.source.length;}
}
class Menu extends Button {
  styles = {};
  renderers = [new Button(), new Button()];
  setStyle(key, value) {this.styles[key] = value;}
  setDataProvider(items) {this.items = items; this.focused = -1; this.scroll = 0;}
  moveFocusToIndex(index) {
    assert(index >= 0 && index < this.items.length);
    this.focused = index;
  }
  getFocusedIndex() {return this.focused;}
  getVisibleItemRenderers() {
    // Reuse the same two buttons when the viewport scrolls to new rows.
    const rows = this.items.source.slice(this.scroll, this.scroll + this.renderers.length);
    return rows.map((data, i) => {
      this.renderers[i].setData(data);
      return this.renderers[i];
    });
  }
}
function chunk(text, index) {
  return [0,1,2].reduce((out, j) => out + (text.charCodeAt(index * 3 + j) || 0) * 65536 ** j, 0);
}
const name = (source, index) => (source === 1 ? "电台🚀" : "Music") + " #" + index;
const cancel = {buttonID: InputButton.CANCEL, type: ButtonInputEvent.BUTTON_DOWN};
function setup(overrides = {}) {
  const status = {Version: 1, Loading: 0, Default: 1, Revision: 5, State: 0, Source: 0, Index: -1,
    Failed: 0, Volume: 35, Remaining: 12, Duration: 48, "Count.1": 1000, "Count.2": 3,
    "Last.1": -1, "Last.2": -1, LocalMode: 0, ResumeLocal: 1, PlayOnFoot: 0, ...overrides};
  const calls = [], actions = [];
  let clock = 0;
  const getTimer = () => clock;
  const panel = new Button();
  const ignored = new Set();
  const _showEffect = {addIgnore: node => {assert(node); ignored.add(node);}};
  Object.assign(panel, {stage: {visible: true}, parent: {visible: true}, visible: true,
    _dp: {length: 6}, _state: 0, radioMenu: new Menu(), _showEffect});
  panel.parent.parent = panel.stage;
  for (const [, id] of src.matchAll(/ id="(\w+)"/g)) panel[id] ??= new Button();
  panel.clearBtn.label = "native clear";
  if (panel.radioResume) panel.radioResume.toggleable = true;
  panel.radioOnFoot.toggleable = true;
  panel.radioAutoRow.includeInLayoutAndVisible = true;
  for (const [, id, value] of src.matchAll(/private var (_\w+):\w+ = ("[^"]*"|-?\d+|true|false);/g))
    panel[id] = JSON.parse(value);
  const FocusManager = {instance: {setFocus: item => {
    panel.focus = item;
    panel.radioMenu.isChildFocused = item === panel.radioMenu;
  }}};
  const UIApplication = {communicationManager: {
    GetGenericParam(key) {
      assert(key.startsWith("EDUI-Plus.Radio."));
      const op = key.slice("EDUI-Plus.Radio.".length);
      calls.push(op);
      if (op in status) return status[op];
      if (/^Browse\.[012]$/.test(op)) {status.Default = Number(op.at(-1)); return 1;}
      if (op === "Refresh") return 1;
      if (op.startsWith("Title.")) {
        const [,source,index,block] = op.split(".").map(Number);
        return chunk(name(source, index), block);
      }
      if (op.startsWith("Now.")) return chunk(name(status.Source, status.Index), +op.split(".")[1]);
      actions.push(op);
      if (op === "VolumeUp") status.Volume += 5;
      else if (op === "VolumeDown") status.Volume -= 5;
      else if (op === "NextMode") status.LocalMode = (status.LocalMode + 1) % 4;
      else if (op === "ToggleResume") status.ResumeLocal = 1 - status.ResumeLocal;
      else if (op === "ToggleOnFoot") status.PlayOnFoot = 1 - status.PlayOnFoot;
      else if (op === "Restart") {
        assert.equal(status.Source, 2);
        Object.assign(status, {State: 1, Remaining: status.Duration});
      }
      else if (op === "Stop") Object.assign(status, {State: 0, Source: 0, Index: -1});
      else if (op === "Toggle") status.State = status.State === 1 ? 2 : 1;
      else if (op.startsWith("Play.")) {
        const [,Source,Index,Revision] = op.split(".").map(Number);
        assert.equal(Revision, status.Revision);
        assert(Index >= 0 && Index < status["Count." + Source]);
        Object.assign(status, {State: 1, Source, Index});
      } else assert(["Next","Prev"].includes(op));
      return 1;
    },
    SendEventToGame(op) {actions.push("native." + op);},
  }};
  // Strip AS3 types, retaining the control flow and UI operations of the compiled script.
  for (const [, id, args, body] of src.matchAll(/^      (?:private|override public) function (\w+)\((.*)\) : \w+\n      \{\n([\s\S]*?)^      \}/gm)) {
    const code = body.replace(/(var \w+):[\w*]+/g,"$1").replace(/ as \w+/g,"").replace("super.handleInput", "inherited.handleInput");
    panel[id] = eval("(function(" + args.replace(/:[*\w]+/g,"") + "){" + code + "})").bind(panel);
  }
  for (const [, btn, type, method] of src.matchAll(/this\.(\w+)\.addEventListener\((?:Button)?Event\.(SELECT|TOGGLE),this\.(select\w+Handler|onAutoRemoveToggle)\);/g))
    panel[btn].addEventListener(ButtonEvent[type], panel[method]);
  panel.playlistChangeHandler(null);
  panel.radioInit();
  // FlickerShowEffect captures visible targets when the panel opens. Both
  // stopping and completing the animation set each captured target visible.
  function beginShow() {
    const targets = [panel.emptyLabel, panel.menu, panel.radioAutoRow, panel.radioMenu, panel.radioEmpty,
      panel.radioRestart, panel.radioLocalOptions, panel.radioVolume, panel.radioPlaybackHeading,
      panel.radioVolumeCaption, panel.radioActionGap, panel.radioOnFootRow]
      .filter(node => node?.visible && !ignored.has(node));
    for (const node of targets) node.visible = false;
    return () => { for (const node of targets) node.visible = true; };
  }
  return {panel, status, calls, actions, beginShow, frame(ms = 250) {clock += ms; panel.frame(null);}};
}

{
  const {panel:p, frame, actions, beginShow, status} = setup({Default: 1});
  frame();
  assert(p.radioOnFootRow.visible && !p.radioOnFoot.toggled);
  p.radioOnFoot.click();
  assert(p.radioOnFoot.toggled && status.PlayOnFoot);
  p.radioFiles.click();
  assert(p.radioOnFootRow.visible && p.radioOnFoot.toggled);
  p.radioOnFoot.click();
  assert(!p.radioOnFoot.toggled && !status.PlayOnFoot);
  const finish = beginShow();
  p.radioNews.click();
  finish();
  assert(!p.radioOnFootRow.visible);
  p.radioOnFoot.click();
  assert.deepEqual(actions, ["ToggleOnFoot", "ToggleOnFoot"]);
}

for (const length of [0, 6]) {
  const {panel: p, frame, beginShow} = setup({"Count.1": 7, "Count.2": 0});
  p._dp.length = length;
  p.playlistChangeHandler(null);
  const finish = beginShow();
  frame(); // The network list arrives before the opening animation ends.
  finish();
  assert(!p.emptyLabel.visible && !p.menu.visible, "GalNet still visible behind radio rows");
  assert(!p.radioAutoRow.visible && p.radioMenu.visible);
  const stop = beginShow();
  p.radioFiles.click();
  stop();
  assert(!p.radioMenu.visible && p.radioEmpty.visible);
  const close = beginShow();
  p.radioNews.click();
  close();
  assert(!p.radioEmpty.visible && !p.radioMenu.visible && p.radioAutoRow.visible);
  assert(!p.radioRestart.visible && !p.radioLocalOptions.visible && !p.radioVolume.visible);
  assert(p.radioActionGap.visible && !p.radioVolumeCaption.visible && !p.radioPlaybackHeading.visible);
  assert.equal(p.emptyLabel.visible, length === 0);
  assert.equal(p.menu.visible, length > 0);
}

{
  const {panel: p, actions, frame, status} = setup({Default: 2, State: 2, Source: 2, Index: 1});
  frame();
  assert(p.radioLocalOptions.visible && p.radioRestart.visible && p.radioRestart.enabled);
  assert(p.radioPlaybackHeading.visible && p.radioVolumeCaption.visible && !p.radioActionGap.visible);
  // Horizontal boxes remember their previous column on vertical entry.
  // Browsing back up to Local Music must prepare minus, without pressing it.
  p.radioVolume.defaultChildToFocus = p.radioPlus;
  p.radioFiles.onFocus(p.radioFiles);
  assert.equal(p.radioVolume.defaultChildToFocus, p.radioMinus);
  assert.deepEqual(actions, []);
  assert.equal(p.radioLevel.text, "35%");
  assert(p.radioResume.toggled && !p.radioAutoRow.visible);
  const labels = new Set();
  const initial = p.radioMode.label;
  for (let i = 0; i < 4; ++i) {
    assert.equal(p.radioMode.icon, modeIcons[i]);
    labels.add(p.radioMode.label);
    assert(!p.radioMode.label.includes("  "));
    p.radioMode.click();
    assert.equal(p.radioMode.icon, modeIcons[(i+1)%4], "mode icon must update on the same click");
    frame();
  }
  assert.equal(labels.size, 4);
  assert.equal(p.radioMode.label, initial);
  assert.equal(p.radioMode.icon, modeIcons[0]);
  p.radioResume.click();
  frame();
  assert(!p.radioResume.toggled);
  assert.equal(status.State, 2);
  p.radioRestart.click();
  frame();
  assert.equal(p.progressBar.data.progress, 0);
  assert.deepEqual(actions.splice(0), ["NextMode","NextMode","NextMode","NextMode","ToggleResume","Restart"]);
  p.clearBtn.click(); frame();
  assert(!p.radioRestart.enabled);
  p.radioRestart.click();
  p.radioWeb.click();
  assert(!p.radioLocalOptions.visible && !p.radioRestart.visible);
  assert(!p.radioPlaybackHeading.visible && !p.radioVolumeCaption.visible && p.radioActionGap.visible);
  assert(p.radioLevel.text.length > 3 && p.radioLevel.text.endsWith("35%"));
  p.radioMode.click(); p.radioResume.click(); p.radioRestart.click();
  p.radioFiles.click();
  assert(!p.radioResume.toggled);
  Object.assign(status, {Source: 1, State: 1});
  frame();
  assert(!p.radioRestart.enabled);
  assert.deepEqual(actions, ["Stop"]);
}

{
  const {panel: p, actions, calls} = setup({Version: 2});
  assert.equal(p.radioSources.visible, false);
  assert.equal(p.frame, undefined);
  p.playBtn.click(); p.prevBtn.click(); p.nextBtn.click(); p.clearBtn.click();
  p.autoRemoveToggle.toggle({preventDefault() {}});
  assert.deepEqual(actions, ["native.play", "native.prev", "native.next", "native.clear", "native.auto"]);
  assert.deepEqual(calls, ["Version"]);
}
{
  const {panel: p, status, actions, frame} = setup({Default: 2, Loading: 1});
  frame();
  assert.equal(p._browse, 0);
  status.Loading = 0;
  frame();
  assert.equal(p._browse, 2);
  assert.deepEqual(actions, []);
  assert(p.radioFiles.toggled && !p.radioWeb.toggled && !p.radioNews.toggled);
  p.prevBtn.click();
  assert.deepEqual(actions, ["Play.2.2.5"]);
}
{
  const {panel: p, status, actions, calls, frame} = setup();
  const list = p.radioMenu;
  frame();
  assert.equal(p._browse, 1);
  assert(p.radioWeb.toggled && !p.radioFiles.toggled && !p.radioNews.toggled);
  assert.equal(p.numPlaylistItemsLabel.text, "1000");
  assert.equal(p.menu.visible, false);
  assert.equal(list.styles.itemRendererClass, Button);
  assert.equal(list.items.length, 1000);
  assert(!calls.some(op => op.startsWith("Title.1.2.")));
  const first = list.renderers[0];
  assert(first.label.includes(name(1,0)));
  calls.length = 0;
  frame();
  assert(!calls.some(op => op.startsWith("Title.")), "visible titles should be cached");
  list.scroll = 996;
  frame();
  assert(first.label.includes(name(1,996)) && !first.label.includes(name(1,0)));
  const old = new Button(first.getData());
  p.radioFiles.click();
  assert.equal(status.Default, 2);
  assert(p.radioFiles.toggled && !p.radioWeb.toggled && !p.radioNews.toggled);
  list.click(old);
  assert.deepEqual(actions, []);
  p.radioWeb.click();
  status.Revision++;
  list.click(first); // Refresh happened after the user saw the row.
  assert.deepEqual(actions, []);
  frame();
  list.click(old); // Old revision, same source.
  assert.deepEqual(actions, []);
  p.onStateChanged(1);
  list.click(list.renderers[1]);
  assert.deepEqual(actions.splice(0), ["native.play", "Play.1.1.6"]);
  p.onStateChanged(2);
  frame();
  assert.equal(p.nowPlayingLabel.text, name(1,1));
  assert(list.renderers[1].label.startsWith(">"));
  assert.equal(p.progressBar.getData().progress, 0);
  assert(p.progressBar.label);
  p.clearBtn.click();
  assert.equal(p.focus, list);
  assert.equal(list.getFocusedIndex(), 1);
  assert.equal(p.handleInput(cancel, first), true);
  assert.equal(p.focus, p.radioWeb);
  assert.equal(p.handleInput(cancel, p.focus), false);
  p.radioFiles.click();
  p.playlistChangeHandler(null);
  assert.equal(p.numPlaylistItemsLabel.text, "3");
  assert.equal(p.nowPlayingLabel.text, name(1,1));
  p.radioNews.click();
  assert.equal(status.Default, 0);
  assert(p.radioNews.toggled && !p.radioWeb.toggled && !p.radioFiles.toggled);
  assert.equal(p.menu.visible, true);
  assert.equal(p.clearBtn.label, "native clear");
  assert.equal(p.numPlaylistItemsLabel.text, "6");
  p.radioFiles.click();
  assert.deepEqual(actions, []);
  p.radioPlus.click(); frame();
  assert(p.radioLevel.text.endsWith("40%"));
  p.radioMinus.click(); frame();
  assert(p.radioLevel.text.endsWith("35%"));
  assert.deepEqual(actions.splice(0), ["VolumeUp", "VolumeDown"]);
  list.click(first);
  frame();
  assert(p.radioFiles.toggled && !p.radioNews.toggled && !p.radioWeb.toggled);
  assert.equal(p.nowPlayingLabel.text, name(2,0));
  assert.equal(p.progressBar.label, "time 12");
  assert.equal(p.progressBar.data.progress, 0.75);
  assert.equal(p.progressBar.focusable, false);
  status.Failed = 1; // Failed switch preserves the actual item and progress.
  frame();
  assert(p.nowPlayingLabel.text.endsWith(name(2,0)));
  assert.notEqual(p.nowPlayingLabel.text, name(2,0));
  assert.equal(p.progressBar.data.progress, 0.75);
  status.Failed = 0;
  p.playBtn.click(); frame();
  assert.equal(p.nowPlayingLabel.text, name(2,0));
  assert.equal(p.progressBar.data.iconFrame, "play");
  assert.equal(p.playBtn.data.iconFrame, "playAlt");
  p.validateProgressBar();
  assert.equal(p.progressBar.data.progress, 0.75);
  p.playBtn.click(); frame();
  assert.equal(p.playBtn.data.iconFrame, "pauseAlt");
  p.prevBtn.click(); p.nextBtn.click();
  p.onCurrentlyTitleChanged("GalNet");
  p.clearBtn.click(); frame();
  assert.deepEqual(actions.splice(0), ["Play.2.0.6", "Toggle", "Toggle", "Prev", "Next", "Stop"]);
  assert.equal(p.nowPlayingLabel.text, "GalNet");
  p.visible = false;
  calls.length = 0;
  frame();
  assert.deepEqual(calls, []);
  p.visible = true; frame();
  assert.equal(calls.filter(op => op === "Refresh").length, 1);
  assert.equal(p._browse, 2);
  assert.deepEqual(actions, []);
  calls.length = 0;
  frame(50);
  assert.deepEqual(calls, []);
  p.parent.visible = false;
  frame();
  assert.deepEqual(calls, []);
  p.parent.visible = true;
  frame();
  assert.equal(calls.filter(op => op === "Refresh").length, 1);
  p.radioNews.click();
  p.clearBtn.click();
  assert.deepEqual(actions, ["native.clear"]);
}
{
  const {panel: p, status, actions, frame} = setup({"Count.1": 0, "Count.2": 0});
  frame();
  assert(p.radioEmpty.visible && p.radioEmpty.text.includes("EDUI-Plus.ini"));
  p.playBtn.click(); p.prevBtn.click(); p.nextBtn.click();
  p.radioFiles.click();
  assert(p.radioEmpty.visible && /MP3.*WAV/.test(p.radioEmpty.text));
  assert.deepEqual(actions, []);
  Object.assign(status, {State: 3, Source: 1, Index: 0});
  p.radioWeb.click();
  p.clearBtn.click();
  assert.deepEqual(actions, ["Stop"]);
}
{
  const {panel: p, actions, frame} = setup({State: 2, Source: 2, Index: 1});
  frame();
  assert.equal(p._browse, 2);
  assert.equal(p.nowPlayingLabel.text, name(2,1));
  p.radioWeb.click();
  p.clearBtn.click(); // Locate the actual track even while browsing the other source.
  assert.equal(p._browse, 2);
  assert.equal(p.radioMenu.getFocusedIndex(), 1);
  assert.equal(p.focus, p.radioMenu);
  assert.deepEqual(actions, []);
}
{
  const {panel: p, actions, frame} = setup({Default: 2, "Count.2": 412, "Last.2": 119});
  frame();
  assert.equal(p.radioMenu.getFocusedIndex(),119);
  p.radioFiles.click();
  p.radioMenu.isChildFocused = true;
  frame();
  assert(p.radioFiles.toggled && !p.radioNews.toggled && !p.radioWeb.toggled);
  assert.deepEqual(actions, []);
  p.playBtn.click();
  assert.deepEqual(actions, ["Play.2.119.5"]);
}
for (const [mode, icon] of modeIcons.entries()) {
  const {panel: p, frame, actions} = setup({Default: 2, LocalMode: mode});
  frame();
  assert.equal(p.radioMode.icon, icon, "restore saved mode");
  p.radioWeb.click();
  p.radioFiles.click();
  assert.equal(p.radioMode.icon, icon, "changing source must preserve mode");
  assert.deepEqual(actions, []);
}
console.log("PASS native playlist, mode icons, selected source, restored row, virtual rows, stale clicks, paging, volume, pause, stop and GalNet");
