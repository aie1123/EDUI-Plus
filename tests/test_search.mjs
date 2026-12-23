// Test the callbacks read back from packed GFx. This cannot prove which events Elite sends.
import fs from "node:fs";
import assert from "node:assert/strict";
const src = fs.readFileSync(process.argv[2] || "build/native-package/verified.as", "utf8").replaceAll("\r", "");
const partner = process.argv.includes("--partner");
const calls=[], listeners=new Map();
const keyboard={confirmed:0, available:true, active:false, pending:[], controllerUp:false, lost:false};
function dispatcher(){
   const handlers=new Map();
   return {handlers,
      addEventListener(k,fn){assert(!handlers.has(k),k);handlers.set(k,fn)},
      removeEventListener(k,fn){assert.equal(handlers.get(k),fn,k);handlers.delete(k)},
      emit(type,fields={}){
         const event={type,preventDefault(){this.prevented=true},stopImmediatePropagation(){this.stopped=true},...fields};
         assert(handlers.has(type),type);
         handlers.get(type)(event);
         return event;
      }};
}
const rows=[{label:"Kali 2",id:5},{label:"[WASD] ABC-42 / #1",id:21},{label:"KALI 2",id:8}];
const keyStrip={visible:false, isChildFocused:false, children:[], addChild(button){this.children.push(button)}};
const panel={...dispatcher(),jumpingBox:{visible:false}, searchInput:{text:"",__validateNow(){field.text=this.text}}, searchKeys:keyStrip,
   searchKeyButtons:[], locationContainer:{},
   locationsHeader:{visible:true,includeInLayout:true},headerLocationsLabel:{visible:true},headerDistanceLabel:{visible:true},searchButton:{},
   _dataModel:{destinationData:{jumping:false}},locationList:{moveFocusToIndex(i){assert.equal(i,0)}},
   updateLocationList(){this._dataProvider=this.filteredDestinations(rows)},_dataProvider:rows};
const FocusManager={instance:{
   setFocus(x){
      if(panel.focus===panel.searchInput && x!==panel.searchInput && MovieGlobals.stage.focus===field){
         skin.endSearchEditing();
      }
      panel.focus=x;
      keyStrip.isChildFocused=keyStrip.children.includes(x);
   },
   getFocus(){return panel.focus},
   lockFocus(element){this.locked=element}
}};
const Align={CENTER:"center"};
const ButtonEvent={SELECT:"select"};
function Button(button){return button}
Object.assign(Button.prototype,{
   setWidth(){},setHeight(){},setStyle(){},
   addEventListener(event,fn){assert.equal(event,"select");this.onSelect=fn},
   select(){this.onSelect({currentTarget:this})}
});
const UIApplication={instance:{},communicationManager:{
    GetGenericParam(name){
       switch(name){
          case "EDUI-Plus.Search.PanelVersion": return keyboard.version;
          case "EDUI-Plus.Search.OpenQuery":
             assert(!keyboard.active);
             return (keyboard.active=keyboard.available)?1:0;
          case "EDUI-Plus.Search.Read":
             assert(keyboard.active);
             return keyboard.lost ? -1 : (keyboard.pending.shift() ?? 0);
          case "EDUI-Plus.Search.Close":
             assert(keyboard.active);
             keyboard.active=false;
             keyboard.pending=[];
             return 0;
          case "EDUI-Plus.Search.Applied":
             assert(keyboard.active && field.text.length > 0);
             assert.equal(field.text,panel.searchInput.text);
             assert.deepEqual(panel._dataProvider,panel.filteredDestinations(rows));
             keyboard.confirmed++;
             return 0;
          case "EDUI-Plus.Search.ControllerUp": return +keyboard.controllerUp;
          default: assert.fail(name);
       }
    },
    SendEventToGame(name,params){
       // The cockpit reads all three slots on activation. Galaxy Map's two arguments crashed 0.3.3.
       if(name==="TextInputBegin"){
          assert.equal(params?.length,3,"SEARCH: cockpit TextInputBegin requires three arguments");
          assert.equal(typeof params[0],"string");
          assert.equal(typeof params[1],"boolean");
          assert.equal(typeof params[2],"boolean");
       }
       calls.push([name,params]);
    },
    AddListener(name,fn){assert(!listeners.has(name));listeners.set(name,fn)},
    RemoveListener(name,fn){assert.equal(listeners.get(name),fn);listeners.delete(name)}
}};
const InputManager={instance:{...dispatcher(),isEnabled(){return this.enabled!==false},resetInputRepeaters(){}}};
const InputFieldEvent={TEXT_INPUT_BEGIN:"begin",TEXT_INPUT_END:"end",SOFT_KEYBOARD_MODE_ENTER:"enter",SOFT_KEYBOARD_MODE_EXIT:"exit"};
const ButtonInputEvent={BUTTON_DOWN:"down",BUTTON_UP:"up"};
const InputButton={CANCEL:"UI_Cancel",SELECT:"UI_Select",CONFIRM:"UI_Confirm",LEFT:"UI_Left",RIGHT:"UI_Right",UP:"UI_Up",DOWN:"UI_Down"};
const MovieGlobals={stage:{...dispatcher(),focus:null}};
const InputFieldSkin=x=>x;
const KeyboardEvent={KEY_DOWN:"keyDown"},TextEvent={TEXT_INPUT:"textInput"},Event={ENTER_FRAME:"frame"};
const Keyboard={ENTER:13,ESCAPE:27,BACKSPACE:8,DELETE:46,HOME:36,END:35,LEFT:37,RIGHT:39,UP:38,DOWN:40,SPACE:32};
const field={...dispatcher(),setSelection(a,b){
   this.selectionBeginIndex=a;this.selectionEndIndex=b;this.caretIndex=b;
}};
const skin=panel.searchInput.skin={textField:field,
   beginSearchEditing(){
     FocusManager.instance.lockFocus(panel.searchInput);
     MovieGlobals.stage.focus=field;
     field.setSelection(0,panel.searchInput.text.length);
     for(const type of ["begin","enter"])panel.onSearchInputMode({type});
   },
   endSearchEditing(){
     FocusManager.instance.lockFocus(null);
     MovieGlobals.stage.focus=null;
     for(const type of ["end","exit"])panel.onSearchInputMode({type});
   }};
for(const match of src.matchAll(/^      private function (\w+)\((.*)\) : \w+\n      \{\n([\s\S]*?)^      \}/gm)){
   const [,name,args,body]=match;
   if(!/Search|filteredDestinations|handeLocationListChanged|onClearFiltersSelect|onPartnerSelect/.test(name))continue;
   const js=body.replace(/(var \w+):[\w*]+/g,"$1").replace(/ as \w+/g,"").replace(/\bint\(/g,"Math.trunc(").replace("for each(var item in items)","for(const item of items)");
   panel[name]=eval("(function("+args.replace(/:[*\w]+/g,"")+"){"+js+"})").bind(panel);
}

// Use the order from the packed movie and run its real filter visibility callbacks.
const nav = Array.from(src.matchAll(/this\.navContainer\.addChild\(this\.(\w+)\);/g), m=>m[1]);
if(partner){
   assert.deepEqual(nav.slice(nav.indexOf("navSpacer")),["navSpacer","galaxymapLabel","galaxyMapbtn",
      "systemmapLabel","systemMapbtn","partnerLabel","partnerButton","planetmapLabel","planetMapbtn"]);
   panel.searchLabel={};
   const original=()=>true;
   for(const v of [undefined,0,2,1]){
      keyboard.version=v;
      panel.handleInputFunc=original;
      panel.configureSharedSearch();
      assert.equal(panel.searchButton.includeInLayoutAndVisible,v===1);
      assert.equal(panel.searchLabel.includeInLayoutAndVisible,v===1);
      if(v===1)assert(panel.handleInputFunc(null,{type:"down",buttonID:"other"},null));
      else assert.equal(panel.handleInputFunc,original);
      assert(!keyboard.active);
   }
}
Object.assign(panel,{clearbtn:{},filtersbtn:{},destinationTracker:{setData(){}}});
function checkFilterLayout(active) {
   assert.equal(panel.clearbtn.includeInLayout,active);
   assert.equal(panel.clearbtn.visible,active);
   const visible=nav.filter(name=>name!=="clearbtn" || panel.clearbtn.includeInLayout);
   const top=["filtersLabel","filtersbtn",...(active?["clearbtn"]:[]),"searchLabel","searchButton","navSpacer"];
   assert.deepEqual(visible.slice(0,top.length),top);
}
for(const active of [false,true,false,true]){
   panel._dataModel.destinationData.filtersActive=active;
   panel.handeLocationListChanged();
   checkFilterLayout(active);
}
panel.onClearFiltersSelect({});
checkFilterLayout(false);
assert.equal(panel.focus,panel.filtersbtn);
assert.deepEqual(calls.splice(0),[["ResetFilters",[]]]);
console.log("PASS SET FILTERS, optional clear, SEARCH, spacer and reset focus");
panel.createSearchKeys();
function start(){
   calls.length=0;
   keyboard.confirmed=0;
   panel.onSearchButtonSelect({});
   assert.deepEqual(calls.splice(0),[["TextInputBegin",["",false,false]]]);
   assert(panel.locationsHeader.visible && panel.headerDistanceLabel.visible);
   assert(!panel.headerLocationsLabel.visible && panel.searchInput.visible);
   assert.equal(panel.focus,panel.searchInput);
   assert.equal(MovieGlobals.stage.focus,field);
   assert.equal(FocusManager.instance.locked,panel.locationContainer);
   assert(!panel.searchKeys.visible,"keyboard and mouse open a plain search field");
}
function frame(){if(MovieGlobals.stage.handlers.has("frame"))MovieGlobals.stage.emit("frame")}
function button(buttonID){
   const event=InputManager.instance.emit("down",{buttonID,isRepeat:false});
   assert(event.stopped && event.prevented);
}
function type(text){
   keyboard.pending.push(...Array.from(text,c=>c.charCodeAt(0)));
   frame();
}
function command(key, action){
   keyboard.pending.push(256+key);
   if(action)button(action);
   frame();
}
function cleaned(){
   assert.deepEqual(calls,[["TextInputEnd",undefined]]);
   assert(!keyboard.active);
   assert.equal(listeners.size+field.handlers.size+MovieGlobals.stage.handlers.size+InputManager.instance.handlers.size,0);
   assert.equal(FocusManager.instance.locked,null);
}
function returned(){
   cleaned();
   assert.equal(panel.focus,panel.searchButton);
   assert(!panel.searchKeys.visible && !panel.searchInput.visible);
   assert(panel.headerLocationsLabel.visible && panel.headerDistanceLabel.visible);
   assert.equal(panel._dataProvider,rows);
}

if(partner){
   let opened=0;
   function dispatchEvent(event){
      assert.equal(event.type,"FixturePartnerSelected");
      assert(!keyboard.active && !panel._searching && !panel.searchInput.visible);
      opened++;
   }
   // Run the re-exported handler with a local event sink.
   const body=src.match(/private function onPartnerSelect\([^)]*\) : void\n      \{\n([\s\S]*?)^      \}/m)[1];
   const select=new Function("dispatchEvent","Event",body).bind(panel,dispatchEvent,class{constructor(type){this.type=type}});
   start();type("KALI");select();cleaned();
   assert.equal(opened,1);
   assert.equal(panel._dataProvider,rows);
   select();assert.equal(opened,2);
   console.log("PASS shared Navigation: companion action once, input released first, missing bridge hidden");
}

start();
assert(keyboard.active);
type("k");
assert.equal(field.text,"K");
assert.equal(keyboard.confirmed,1);
assert.deepEqual(panel._dataProvider,[rows[0],rows[2]]);
frame();assert.equal(field.text,"K");
command(8,"UI_Back");assert.equal(field.text,"");
command(8,"UI_Back");returned();
start();
button("UI_Up");frame();
assert(!panel.searchKeys.visible,"keyboard Up action cannot open the controller keypad");
button("UI_Right");frame();
assert(!panel.searchKeys.visible,"keyboard Right action cannot open the controller keypad");
type("kali 2");
assert.equal(panel.searchInput.text,"KALI 2");
assert.equal(keyboard.confirmed,1);
assert.deepEqual(panel._dataProvider,[rows[0],rows[2]]);
field.emit("textInput",{text:"x"});frame();
assert.equal(panel.searchInput.text,"KALI 2","game text events cannot duplicate bridge characters");
command(8,"UI_Back");assert.equal(panel.searchInput.text,"KALI ");
command(37);type("X");assert.equal(panel.searchInput.text,"KALIX ");
command(36);command(46);assert.equal(panel.searchInput.text,"ALIX ");
command(41);type("[wasd] abc-42 / #1");
assert.equal(panel.searchInput.text,rows[1].label);
assert.deepEqual(panel._dataProvider,[rows[1]]);
command(27);returned();

// A paste is a single edit even if it exceeds the per-frame keystroke budget.
function paste(text){
   keyboard.pending.push(512+text.length,...Array.from(text,c=>c.charCodeAt(0)));
   frame();
}
start();
type("K2");
field.setSelection(1,1);
paste("ali ");
assert.equal(field.text,"KALI 2");
assert.equal(field.caretIndex,5);
assert.deepEqual(panel._dataProvider,[rows[0],rows[2]]);
command(41);
paste("");
assert.equal(field.text,"KALI 2");
paste("[wasd] abc-42 / #1");
assert.deepEqual(panel._dataProvider,[rows[1]]);
field.setSelection(1,5);
paste("z".repeat(80));
assert.equal(field.text,"["+"Z".repeat(66)+"] ABC-42 / #1");
assert.equal(field.caretIndex,67);
assert.equal(keyboard.pending.length,0);
assert.equal(panel.focus,panel.searchInput);
command(27);returned();

start();
paste("kali 2");
assert.equal(keyboard.confirmed,1);
assert.equal(panel.focus,panel.searchInput);
keyboard.pending.push(515, 65, -1);
frame();
returned();

start();type("kali");command(13);
cleaned();assert.equal(panel.focus,panel.locationList);
assert(panel.handleNativeSearchInput(null,{type:"down",buttonID:"UI_Back"},null));returned();

start();command(8);returned();
start();keyboard.lost=true;frame();returned();keyboard.lost=false;
start();InputManager.instance.enabled=false;frame();cleaned();
assert(!panel._searching);
InputManager.instance.enabled=true;

start();
keyboard.controllerUp=true;
button("UI_Up");frame();
keyboard.controllerUp=false;
cleaned();
assert(panel.searchKeys.visible);assert.equal(panel.focus.label,"A");
panel.focus.select();assert.equal(panel.searchInput.text,"A");
assert(panel.handleNativeSearchInput(null,{type:"down",buttonID:"UI_Up"},null));
assert.equal(panel.focus.label,"N");
panel.focus.select();assert.equal(panel.searchInput.text,"AN");
assert(panel.handleNativeSearchInput(null,{type:"down",buttonID:"UI_Down"},null));
assert(panel.searchKeys.visible,"keep keys available with no results");
assert.equal(panel.searchKeyButtons.length,18);
// Action indices stay fixed even if a translation shares a label with a typed key.
panel.searchKeyButtons[13].select();assert.equal(panel.searchInput.text,"AN ");
panel.searchKeyButtons[14].select();assert.equal(panel.searchInput.text,"AN");
panel.searchKeyButtons[15].select();assert.equal(panel.searchKeyButtons[0].label,"0");
panel.searchKeyButtons[17].select();returned();
start();type("kali");
keyboard.controllerUp=true;button("UI_Up");frame();keyboard.controllerUp=false;
panel.searchKeyButtons[16].select();assert.equal(panel.focus,panel.locationList);
assert(panel.handleNativeSearchInput(null,{type:"down",buttonID:"UI_Back"},null));returned();

keyboard.available=false;
start();
listeners.get("SetInputText")("黄金ÉßД");assert.equal(panel.searchInput.text,"");
field.emit("textInput",{text:"氢AЖ-1"});assert.equal(panel.searchInput.text,"A-1");
listeners.get("SetInputText")("kali");assert.equal(panel.searchInput.text,"KALI");
field.emit("textInput",{text:" 2"});assert.equal(panel.searchInput.text,"KALI 2");
field.emit("keyDown",{keyCode:8});assert.equal(panel.searchInput.text,"KALI ");
field.emit("keyDown",{keyCode:27});returned();

assert(src.includes("this.locationsHeader.addChild(this.searchInput);"));
assert(src.includes('this.locationsHeader.setAttachedProperty(this.headerDistanceLabel,"right",0);'));
assert(src.includes('this.headerDistanceLabel.text = "$EXT_PANEL_location_distance_header;";'));
assert(src.includes('this.searchInput.setWidth("70%");'));
assert(src.includes("this.searchButton.width = 100;") && src.includes("this.searchButton.height = 60;"));
for(const side of ["Left","Right"])assert(src.includes('searchButton.setStyle("iconPadding'+side+'",20)'));
console.log("PASS window input bridge, caret and editing, plain keyboard UI, controller keypad, search results, cleanup and game fallback");
