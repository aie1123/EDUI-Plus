"""Apply the EDUI-Plus native search controls to extracted game AS3 sources."""
from pathlib import Path
import sys

search_panel = Path(__file__).resolve().parents[1] / "src/features/navigation_search/search_panel.as.inc"
root = Path(sys.argv[1])
if not (root / "components/panels/LocationPanelNew.as").is_file() and (root / "scripts/components/panels/LocationPanelNew.as").is_file():
    root = root / "scripts"
panel_path = root / "components/panels/LocationPanelNew.as"
source = panel_path.read_text(encoding="utf-8")
original = source

def replace(old, new):
    global source
    if source.count(old) != 1:
        raise ValueError(f"Expected one source anchor: {old[:72]!r}")
    source = source.replace(old, new, 1)

replace("   import core.applications.UIApplication;", "   import core.MovieGlobals;\n   import core.applications.UIApplication;")
replace("   import core.components.Label;", "   import core.components.InputField;\n   import core.components.Label;")
replace("   import core.events.ButtonEvent;", "   import core.events.ButtonEvent;\n   import core.events.ButtonInputEvent;\n   import core.events.InputFieldEvent;")
replace("   import core.focus.FocusManager;", "   import core.focus.FocusManager;\n   import core.focus.IFocusElement;")
replace("   import core.style.Align;", """   import core.input.InputButton;
   import core.input.InputManager;
   import core.style.Align;
   import elite.skins.InputFieldSkin;
   import flash.events.KeyboardEvent;
   import flash.events.TextEvent;
   import flash.ui.Keyboard;""")
replace("   import flash.display.MovieClip;", "   import flash.display.MovieClip;\n   import flash.events.Event;")
replace("""      public var filtersLabel:Label;
      
      public var filtersbtn:Button;""", """      public var filtersLabel:Label;
      
      public var filtersbtn:Button;

      public var searchLabel:Label;

      public var searchButton:Button;

      public var searchInput:InputField;

      private var searchKeys:HBox;
      private var searchKeyButtons:Array = [];
      private var _searchPage:int;
      private var _searchAction:String;
      private var _keyboardBridge:Boolean;
      private var _searchConfirmed:Boolean;""")
replace("""      private var _dataProvider:ArrayCollection;
      
      private var _savedUID""", """      private var _dataProvider:ArrayCollection;

      private var _searching:Boolean = false;

      private var _searchEditing:Boolean = false;
      
      private var _savedUID""")
replace("""         this.filtersLabel.text = "$EXT_PANEL_location_filters;";
         this.filtersbtn.icon = "icons.FilterIcon";""", """         this.filtersLabel.text = "$EXT_PANEL_location_filters;";
         this.filtersbtn.icon = "icons.FilterIcon";
         this.searchLabel.text = "SEARCH";
         this.searchLabel.notranslate = true;
         this.searchButton.icon = "icons.Search_16px";""")
replace("""         this.filtersbtn.addEventListener(ButtonEvent.SELECT,this.onFilterButtonSelect);
         this.clearbtn.addEventListener(ButtonEvent.SELECT,this.onClearFiltersSelect);""", """         this.filtersbtn.addEventListener(ButtonEvent.SELECT,this.onFilterButtonSelect);
         this.searchButton.addEventListener(ButtonEvent.SELECT,this.onSearchButtonSelect);
         this.searchInput.addEventListener(InputFieldEvent.TEXT_CHANGED,this.onSearchTextChanged);
         this.searchInput.addEventListener(InputFieldEvent.TEXT_INPUT_BEGIN,this.onSearchInputMode);
         this.searchInput.addEventListener(InputFieldEvent.TEXT_INPUT_END,this.onSearchInputMode);
         this.searchInput.addEventListener(InputFieldEvent.SOFT_KEYBOARD_MODE_ENTER,this.onSearchInputMode);
         this.searchInput.addEventListener(InputFieldEvent.SOFT_KEYBOARD_MODE_EXIT,this.onSearchInputMode);
         this.handleInputFunc = this.handleNativeSearchInput;
         this.clearbtn.addEventListener(ButtonEvent.SELECT,this.onClearFiltersSelect);""")
replace("""         this.filtersLabel = new Label();
         this.filtersbtn = new Button();
         this.clearbtn = new Button();""", """         this.filtersLabel = new Label();
         this.filtersbtn = new Button();
         this.searchLabel = new Label();
         this.searchButton = new Button();
         this.searchInput = new InputField();
         this.searchKeys = new HBox();
         this.searchKeys.wrapFocus = true;
         this.searchKeys.setStyle("spacing",3);
         this.createSearchKeys();
         this.searchKeys.visible = this.searchKeys.includeInLayout = false;
         this.clearbtn = new Button();""")
replace("""         this.navContainer.addChild(this.filtersLabel);
         this.navContainer.addChild(this.filtersbtn);
         this.navContainer.addChild(this.clearbtn);""", """         this.navContainer.addChild(this.filtersLabel);
         this.navContainer.addChild(this.filtersbtn);
         this.navContainer.addChild(this.clearbtn);
         this.navContainer.addChild(this.searchLabel);
         this.navContainer.addChild(this.searchButton);""")
replace("""         this._dataProvider = new ArrayCollection();
         this.locationList.setDataProvider(this._dataProvider);""", """         this._dataProvider = new ArrayCollection();
         this.locationList.setDataProvider(this._dataProvider);
         this.searchInput.visible = this.searchInput.includeInLayout = false;
         this.searchInput.notranslate = true;
         this.searchInput.multiline = false;
         this.searchInput.defaultText = "Search locations";
         this.searchInput.restrict = null;
         this.searchInput.maxChars = 80;""")
replace("""         this.filtersbtn.height = 60;
         this.filtersbtn.width = 100;
         this.clearbtn.height = 30;""", """         this.filtersbtn.height = 60;
         this.filtersbtn.width = 100;
         this.searchLabel.width = 100;
         this.searchLabel.setHeight("auto");
         this.searchButton.height = 60;
         this.searchButton.width = 100;
         this.searchInput.setWidth("70%");
         this.searchInput.height = 36;
         this.searchKeys.setWidth("100%");
         this.searchKeys.height = 32;
         this.clearbtn.height = 30;""")
replace("""         this.filtersbtn.style = "locationPanelNavButtonStyle";
         this.clearbtn.style = "locationPanelNavButtonStyleSmall";
         this.filtersLabel.setStyle("textStyle","labelTextMinor");
         this.filtersLabel.setStyle("fontSize",18);""", """         this.filtersbtn.style = "locationPanelNavButtonStyle";
         this.searchButton.style = "locationPanelNavButtonStyle";
         this.searchButton.setStyle("iconPaddingLeft",20);
         this.searchButton.setStyle("iconPaddingRight",20);
         this.searchLabel.setStyle("textStyle","labelTextMinor");
         this.searchLabel.setStyle("fontSize",18);
         this.clearbtn.style = "locationPanelNavButtonStyleSmall";
         this.filtersLabel.setStyle("textStyle","labelTextMinor");
         this.filtersLabel.setStyle("fontSize",18);""")
replace("""      private function onFilterButtonSelect(param1:ButtonEvent) : void
      {
         UIApplication.communicationManager.SendEventToGame("SelectFilters",[]);
      }""", search_panel.read_text(encoding="utf-8") + """
      private function onFilterButtonSelect(param1:ButtonEvent) : void
      {
         this.closeSearch(false);
         UIApplication.communicationManager.SendEventToGame("SelectFilters",[]);
      }""")
replace("""      private function onClearFiltersSelect(param1:ButtonEvent) : void
      {
         this.clearbtn.visible = this.clearbtn.includeInLayout = false;
         FocusManager.instance.setFocus(this.filtersbtn);""", """      private function onClearFiltersSelect(param1:ButtonEvent) : void
      {
         this.closeSearch(false);
         this.clearbtn.visible = this.clearbtn.includeInLayout = false;
         FocusManager.instance.setFocus(this.filtersbtn);""")
replace("         this.locationContainer.addChild(this.headerHRule);",
        """         this.locationContainer.addChild(this.searchKeys);
         this.locationContainer.addChild(this.headerHRule);""")
replace("         this.locationsHeader.addChild(this.headerLocationsLabel);",
        """         this.locationsHeader.addChild(this.headerLocationsLabel);
         this.locationsHeader.addChild(this.searchInput);""")
replace('         this.locationsHeader.setAttachedProperty(this.headerLocationsLabel,"left",0);',
        """         this.locationsHeader.setAttachedProperty(this.headerLocationsLabel,"left",0);
         this.locationsHeader.setAttachedProperty(this.searchInput,"left",0);
         this.locationsHeader.setAttachedProperty(this.searchInput,"top",-10);""")
replace("         this._dataProvider.source = this._dataModel.destinationData.destinationList;",
        "         this._dataProvider.source = this.filteredDestinations(this._dataModel.destinationData.destinationList);")
replace("            this.locationList.visible = this.locationList.includeInLayout = true;",
        "            this.locationList.includeInLayout = true;\n            this.locationList.visible = this._dataProvider.length > 0;")
replace("         this.locationContainer.visible = this.locationContainer.includeInLayout = false;",
        "         this.closeSearch(false);\n         this.locationContainer.visible = this.locationContainer.includeInLayout = false;")
for action in ("PlanetMap", "GalaxyMap", "SystemMap"):
    signature = f"      private function on{action}ButtonSelect(param1:ButtonEvent) : void\n      {{"
    replace(signature, signature + "\n         this.closeSearch(false);")
replace("""      private function onLocationSelectHandler(param1:ButtonEvent) : void
      {
         var _loc2_:Object = LocationRow(param1.target).getData();
         UIApplication.communicationManager.SendEventToGame("LocationSelected",[_loc2_.id]);
      }""", """      private function onLocationSelectHandler(param1:ButtonEvent) : void
      {
         var _loc2_:Object = LocationRow(param1.target).getData();
         if(this._searching)
         {
            var selectedId:* = _loc2_.id;
            this.closeSearch(false);
            var index:int = 0;
            while(index < this._dataProvider.length && this._dataProvider.getItemAt(index).id != selectedId)
            {
               index++;
            }
            if(index < this._dataProvider.length)
            {
               this.locationList.moveFocusToIndex(index);
            }
         }
         UIApplication.communicationManager.SendEventToGame("LocationSelected",[_loc2_.id]);
      }""")
if source == original:
    raise ValueError("No native UI changes were made")
panel_path.write_text(source, encoding="utf-8")
print("Patched native LocationPanelNew Button, Label, InputField and location list.")
# Expose the native editor's existing focus lock and release to the search control.
# All frame scripts and the original symbol mapping stay in the cockpit movie.
skin_path = root / "elite/skins/InputFieldSkin.as"
source = skin_path.read_text(encoding="utf-8")
replace('   [Embed(source="/_assets/assets.swf", symbol="symbol2988")]','')
replace("      internal function frame10() : *", """      public function beginSearchEditing() : void
      {
         enterSoftKeyboardMode();
      }

      public function endSearchEditing() : void
      {
         exitSoftKeyboardMode();
      }

      internal function frame10() : *""")
skin_path.write_text(source, encoding="utf-8")
