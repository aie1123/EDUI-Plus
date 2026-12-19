// Run with a re-export of components.audio.AudioPlayer. No live game calls.
import assert from "node:assert/strict";
import {readFileSync} from "node:fs";

const src = readFileSync(process.argv[2], "utf8").replaceAll("\r", "");
assert(src.includes("this.addEventListener(Event.ENTER_FRAME,this.radioFrame)"));
assert(src.indexOf("forceGetValueAll()") < src.indexOf("this._radioReady = true;"));
const state = {Version: 1, State: 1, Source: 1, Remaining: 30, Duration: 120};
const native = [], commands = [], calls = [];
let clock = 0, title = "电台🚀 <raw> & $Title;";
const UIApplication = {communicationManager: {
  GetGenericParam(key) {
    assert(key.startsWith("EDUI-Plus.Radio."));
    const op = key.slice("EDUI-Plus.Radio.".length);
    calls.push(op);
    if (op.startsWith("Now.")) {
      const start = Number(op.slice(4)) * 3;
      return [0, 1, 2].reduce((n, i) => n + (title.charCodeAt(start + i) || 0) * 65536 ** i, 0);
    }
    if (op in state) return state[op];
    assert(["Toggle", "Next", "Prev", "Stop"].includes(op));
    commands.push(op);
    if (op === "Stop") state.State = 0;
    return 1;
  },
  SendEventToGame(name) { native.push(name); },
}};
const AudioPlayerData = {
  eAudioGalnetState_Playing: 1, EVENT_PLAY_PAUSE_TOGGLE: "play", EVENT_ON_NEXT: "next", EVENT_ON_PREVIOUS: "prev"
};
const InvalidationType = {DATA: 1}, TimeDisplayUtil = {GetTimeLeftString: n => "seconds " + n};
const invalidate = () => {}, getTimer = () => clock, int = n => n | 0, uint = n => n >>> 0;
const button = {data: {}, getData() {return this.data;}, setData(data) {this.data = data;}};
const panel = {
  visible: true, stage: {}, parent: {visible: true}, playBtn: button, nowPlayingLabel: {},
  _radioReady: false, _radioState: 0, _radioTick: -250, _state: 0,
};
panel.parent.parent = panel.stage;
for (const [, name, args, body] of src.matchAll(/^      private function (\w+)\((.*)\) : \w+\n      \{\n([\s\S]*?)^      \}/gm)) {
  const js = body.replace(/(var \w+):[\w*]+/g, "$1");
  panel[name] = eval("(function(" + args.replace(/:[*\w]+/g, "") + "){" + js + "})").bind(panel);
}
function frame(ms = 250) {clock += ms; panel.radioFrame(null);}
function buttons() {panel.selectPlayHandler(); panel.selectPrevHandler(); panel.selectNextHandler();}
panel.onCurrentlyPlayingTitleChanged("original");
panel.onStateChanged(1);
panel._radioReady = true;
panel.onStateChanged(1);
assert.deepEqual(commands, []);
panel.onStateChanged(2);
panel.parent.visible = false;
frame();
assert.equal(calls.length, 0);
panel.parent.visible = true;
frame(249);
assert.equal(calls.length, 0);
frame(1);
assert.equal(panel.nowPlayingLabel.text, title);
assert.equal(panel.nowPlayingLabel.html, false);
assert.equal(panel.nowPlayingLabel.notranslate, true);
const live = button.label;
assert(live && !live.includes("seconds") && !live.includes("@"));
assert.equal(button.data.progress, 0);
buttons();
assert.deepEqual(commands, ["Toggle", "Prev", "Next"]);
assert.deepEqual(native, []);
state.State = 3;
frame();
assert.equal(panel.nowPlayingLabel.text, title);
assert(button.label && button.label !== live);
title = "A".repeat(99) + "🚀extra";
state.Source = 2;
state.State = 1;
frame();
assert.equal(panel.nowPlayingLabel.text, "A".repeat(99));
assert.equal(button.data.progress, 0.75);
assert.equal(button.label, "seconds 30");
state.State = 2;
title = "下".repeat(110);
frame();
assert.equal(panel.nowPlayingLabel.text, "下".repeat(100));
assert.equal(button.data.iconFrame, "play");
assert.equal(button.data.progress, 0.75);
panel.onCurrentlyPlayingTitleChanged("GalNet");
panel.validateProgressBar();
assert.equal(button.data.progress, 0.75);
assert.equal(panel.nowPlayingLabel.text.length, 100);
panel.parent.visible = false;
panel.onStateChanged(1);
panel.onStateChanged(1);
assert.deepEqual(commands, ["Toggle", "Prev", "Next", "Stop"]);
panel.onDurationChanged(100);
panel.onPositionChanged(15);
panel.validateProgressBar();
assert.equal(panel.nowPlayingLabel.text, "GalNet");
assert.equal(panel.nowPlayingLabel.html, true);
assert.equal(panel.nowPlayingLabel.notranslate, false);
assert.equal(button.data.progress, 0.15);
assert.equal(button.label, "seconds 85");
buttons();
assert.deepEqual(native.splice(0), ["play", "prev", "next"]);
state.Version = 0;
state.State = 1;
panel.parent.visible = true;
frame();
buttons();
assert.deepEqual(native.splice(0), ["play", "prev", "next"]);
assert.equal(panel.nowPlayingLabel.text, "GalNet");
console.log("PASS home controls, numeric UTF-16, live, connecting, local progress, throttling and GalNet handoff");
