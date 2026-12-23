"""Register native market search and explicit station and carrier numeric controls."""
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
CONTENT = Path("components/Content.as")
MARKET = Path("components/MarketItemsContainer.as")
SKIN = Path("elite/skins/InputFieldSkin.as")
FEATURE = ROOT / "src/features/market_search"
QUANTITY = ROOT / "src/features/quantity_input/quantity_editor.as.inc"


def replace(code, old, new):
    if code.count(old) != 1:
        raise ValueError(f"Expected one market source anchor: {old[:90]!r}")
    return code.replace(old, new, 1)


def patch_content(code):
    def edit(old, new):
        nonlocal code
        code = replace(code, old, new)

    for anchor, imports in {
        "core.applications.UIApplication": ("core.MovieGlobals",),
        "core.components.Label": ("core.components.InputField", "core.components.NumericStepper"),
        "core.events.ButtonInputEvent": ("core.events.InputFieldEvent", "core.events.RadioButtonEvent"),
        "core.input.InputButton": ("core.input.InputManager",),
        "flash.events.Event": (
            "elite.skins.InputFieldSkin", "flash.events.KeyboardEvent",
            "flash.events.TextEvent", "flash.ui.Keyboard", "flash.events.MouseEvent",
        ),
    }.items():
        statement = f"   import {anchor};"
        edit(statement, statement + "".join(f"\n   import {name};" for name in imports))

    edit("      public var filterButton:Button;", """      public var filterButton:Button;
      public var searchButton:Button;
      public var searchButtonLabel:Label;
      public var searchRow:HBox;
      public var searchInput:InputField;
      public var searchKeys:HBox;
      public var marketColumn:VBox;
      private var searchKeyButtons:Array = [];
      private var _searchPage:int;
      private var _searchAction:String;
      private var _keyboardBridge:Boolean;
      private var _searchConfirmed:Boolean;
      private var _searching:Boolean;
      private var _searchEditing:Boolean;""")

    filter_status = next(line for line in code.splitlines() if '<Label id="filterApplied"' in line)
    rail = (filter_status + '\n'
            '                            <Label id="searchButtonLabel" text="SEARCH" notranslate="true" style.textStyle="labelTextWhiteSmallMinor" style.fontSize="18" width="100%" height="auto"/>\n'
            '                            <Button id="searchButton" icon="icons.Search_16px" style.iconWidth="100%" style.iconHeight="100%" style.iconPaddingTop="20" style.iconPaddingBottom="20" style.iconPaddingLeft="50" style.iconPaddingRight="50" width="100%" height="80"/>')
    edit(filter_status, rail)
    edit('<MarketItemsContainer id="marketContainer"/>', '''<VBox id="marketColumn" width="1064" height="100%" style.spacing="3">
                            <HBox id="searchRow" width="100%" height="46">
                                <InputField id="searchInput" width="100%" height="100%"/>
                            </HBox>
                            <HBox id="searchKeys" width="100%" height="42" style.spacing="3"/>
                            <MarketItemsContainer id="marketContainer"/>
                        </VBox>''')
    # Waiting for the item selection animation disables the native input
    # manager and loses a quick Space release. Keep the animation nonblocking.
    edit('         this.buySellPopup = new BuySellPopup();', '''         StyleManager.instance.setStyle(MarketItem,"waitForSelectAnimation",false);
         StyleManager.instance.setStyle(ManagementItem,"waitForSelectAnimation",false);
         this.searchRow.includeInLayoutAndVisible = false;
         this.searchKeys.includeInLayoutAndVisible = false;
         this.searchKeys.wrapFocus = true;
         this.createSearchKeys();
         this.searchInput.notranslate = true;
         this.searchInput.multiline = false;
         this.searchInput.defaultText = "Search commodities";
         this.searchButton.addEventListener(ButtonEvent.SELECT,this.onSearchButtonSelect);
         this.searchInput.addEventListener(InputFieldEvent.TEXT_CHANGED,this.onSearchTextChanged);
         this.searchInput.addEventListener(InputFieldEvent.TEXT_INPUT_BEGIN,this.onSearchInputMode);
         this.searchInput.addEventListener(InputFieldEvent.TEXT_INPUT_END,this.onSearchInputMode);
         this.searchInput.addEventListener(InputFieldEvent.SOFT_KEYBOARD_MODE_ENTER,this.onSearchInputMode);
         this.searchInput.addEventListener(InputFieldEvent.SOFT_KEYBOARD_MODE_EXIT,this.onSearchInputMode);
         this.buySellPopup = new BuySellPopup();''')

    # Keep keyboard and controller editing consistent with cockpit Navigation.
    editor = (ROOT / "src/features/navigation_search/search_panel.as.inc").read_text(encoding="utf-8")
    editor = editor.split("      private function onSearchTextChanged", 1)[1]
    editor = ("      private function onSearchTextChanged" +
              editor.split("      private function filteredDestinations", 1)[0])
    editor = replace(editor, """         this.updateLocationList();
         if(this._dataProvider.length > 0)
         {
            this.locationList.moveFocusToIndex(0);
         }""", "         this.updateMarketSearch();")
    editor = editor.replace("this.locationContainer", "this.marketColumn")
    editor = editor.replace("this.locationList", "this.marketContainer.marketList")
    editor = replace(editor, "this._dataProvider.length == 0", "!this.marketContainer.hasSearchResults")
    editor = replace(editor, "            this.closeSearch(false);",
                     "            this.finishSearchEditing(false);")
    editor = replace(editor,
        "      private function handleNativeSearchInput(param1:*, param2:Event, param3:IFocusElement) : Boolean",
        "      private function handleMarketSearchInput(param2:Event, param3:IFocusElement) : Boolean")
    editor = replace(editor, "         if(this.isSearchBack(input.buttonID))", """         if(param3 == this.searchInput && input.buttonID == InputButton.CONFIRM)
         {
            this.beginMarketEditing();
            return true;
         }
         if(this.isSearchBack(input.buttonID))""")
    edit("      private function tintBlackMarket() : void",
         (FEATURE / "market_search.as.inc").read_text(encoding="utf-8") + "\n" +
         editor + QUANTITY.read_text(encoding="utf-8") + "\n      private function tintBlackMarket() : void")
    edit("         var _loc3_:ButtonInputEvent = param1 as ButtonInputEvent;",
         """         if(this.handleMarketSearchInput(param1,param2))
         {
            return true;
         }
         var _loc3_:ButtonInputEvent = param1 as ButtonInputEvent;""")

    edit("            visible = false;\n         }\n      }\n      \n      public function setStationState",
         "            this.closeSearch(false);\n            visible = false;\n         }\n      }\n      \n      public function setStationState")
    edit("      private function onHideComplete() : void\n      {",
         "      private function onHideComplete() : void\n      {\n         this.closeSearch(false);")
    edit("         this._isBlackMarket = param1;", """         if(this._isBlackMarket != param1)
         {
            this.closeSearch(false);
         }
         this._isBlackMarket = param1;""")
    edit('         this.filterButton.style = "purpleButtonStyle";',
         '         this.filterButton.style = this.searchButton.style = "purpleButtonStyle";')
    edit('         this.heading.setHeadingAndIcon("$STATION_SERVICES_MARKET;","icons.Cargo");',
         '''         this.heading.setHeadingAndIcon("$STATION_SERVICES_MARKET;","icons.Cargo");
         this.searchButton.style = this._isBlackMarket ? "purpleButtonStyle" : "";
         this.searchButton.includeInLayoutAndVisible = this.searchButtonLabel.includeInLayoutAndVisible = true;''')
    anchor = "      private function onModeChanged(param1:uint) : void\n      {"
    edit(anchor, anchor + "\n         this.closeSearch(false);")
    anchor = "      private function setCarrierState() : void\n      {"
    edit(anchor, anchor + """
         if(this._isBartender)
         {
            this.closeSearch(false);
         }
         this.searchButton.style = "";
         this.searchButton.includeInLayoutAndVisible = this.searchButtonLabel.includeInLayoutAndVisible = !this._isBartender;""")
    # Restore the rail on exit from the bartender, without moving focus or
    # emitting another navigation event for repeated commodity-mode updates.
    edit("         this._isBartender = param1;", """         var wasBartender:Boolean = this._isBartender;
         if(wasBartender != param1)
         {
            this.endQuantity(false);
         }
         this._isBartender = param1;""")
    edit("if(this._isBartender && UIModes.getCurrentMode() == UIModes.UI_MODE_MANAGE_CARRIER)",
         "if((this._isBartender || wasBartender) && UIModes.getCurrentMode() == UIModes.UI_MODE_MANAGE_CARRIER)")
    for selector in ("onFiltersSelect", "onCompareSelect", "onExitSelect", "onHelpSelect"):
        anchor = f"      private function {selector}(param1:ButtonEvent) : void\n      {{"
        edit(anchor, anchor + "\n         this.finishSearchEditing(false);")
    for method in ("showSellBuyPopup(param1:Object)", "showFiltersPopup()", "showCompareMarketsPopup()"):
        anchor = f"      public function {method} : void\n      {{"
        edit(anchor, anchor + "\n         this.finishSearchEditing(false);\n         this.searchKeys.includeInLayoutAndVisible = false;")
    # Carrier changes go through the original stepper. Only infoBtn applies them.
    edit("         this.buySellPopup.setData(param1);", """         this.endQuantity(false);
         this.carrierOrder = null;
         this.buySellPopup.setData(param1);
         if(UIModes.getCurrentMode() == UIModes.UI_MODE_REGULAR && !this._isBartender)
         {
            var trade:GeneralBuySellData = this.buySellPopup.generalBuySellData;
            this.bindQuantity(trade,trade.stockStepper,trade.buySellButton,this.buySellPopup);
         }
         else if(UIModes.getCurrentMode() == UIModes.UI_MODE_MANAGE_CARRIER && !this._isBartender)
         {
            this.carrierOrder = param1;
            var carrier:FleetCarrierBuySellData = this.buySellPopup.carrierBuySellData;
            this.bindQuantity(carrier.controlsContainer,carrier.buySellPriceStepper,this.buySellPopup.infoBtn,this.buySellPopup);
            this.bindQuantity(carrier.controlsContainer,carrier.minMaxStockStepper,this.buySellPopup.infoBtn,this.buySellPopup);
            carrier.buySellToggle.addEventListener(ButtonEvent.TOGGLED,this.cancelCarrierQuantity,false,1000);
            carrier.buySellGroup.addEventListener(RadioButtonEvent.CHANGED,this.cancelCarrierQuantity,false,1000);
         }""")
    edit("         this.buySellPopup.hide();", "         this.carrierOrder = null;\n         this.buySellPopup.hide();")
    anchor = "         FocusManager.instance.lockFocus(this.buySellPopup);"
    edit(anchor, anchor + "\n         this.focusQuantity();")
    for method in ("hideBuySellPopup()", "showFiltersPopup()", "showCompareMarketsPopup()",
                   "setUIMode(param1:uint)",
                   "setBlackMarket(param1:Boolean, param2:Boolean, param3:Boolean)"):
        anchor = f"      public function {method} : void\n      {{"
        edit(anchor, anchor + "\n         this.endQuantity(false);")
    edit("            this.closeSearch(false);\n            visible = false;",
         "            this.endQuantity(false);\n            this.closeSearch(false);\n            visible = false;")
    edit("      private function onHideComplete() : void\n      {",
         "      private function onHideComplete() : void\n      {\n         this.endQuantity(false);")
    return code


def patch_market(code):
    code = replace(code, "   import core.components.Asset;",
                   "   import core.applications.UIApplication;\n   import core.components.Asset;")
    code = replace(code, "      private var _dataProvider:ArrayCollection;", """      private var _dataProvider:ArrayCollection;
      private var _searchQuery:String = "";
      private var _hasSearchResults:Boolean;""")
    code = replace(code, "      private function validateState() : void",
                   (FEATURE / "market_list.as.inc").read_text(encoding="utf-8") +
                   "\n      private function validateState() : void")
    code = replace(code, "         this.marketList.setDataProvider(_loc1_);\n         focusable = _loc1_.length > 1;",
                   "         this.bindMarketSearch(_loc1_);")
    code = replace(code, "      }\n      \n      private function onModeChanged", """         if(_loc2_ == this.activeSearchSource())
         {
            if(this._searchQuery != "")
            {
               this.bindMarketSearch(_loc2_);
            }
            else
            {
               this._hasSearchResults = _loc2_.length > 1;
            }
         }
      }

      private function onModeChanged""")
    return code


def patch_skin(code):
    code, count = re.subn(r"(?m)^   \[Embed\(source=.*\)\]\n", "", code)
    if count != 1:
        raise ValueError("Expected the stock market InputFieldSkin symbol")
    return replace(code, "      internal function frame10() : *", """      public function beginSearchEditing() : void
      {
         enterSoftKeyboardMode();
      }

      public function endSearchEditing() : void
      {
         exitSoftKeyboardMode();
      }

      internal function frame10() : *""")


def patch_scripts(directory):
    for path, transform in ((CONTENT, patch_content), (MARKET, patch_market), (SKIN, patch_skin)):
        target = directory / path
        target.write_text(transform(target.read_text(encoding="utf-8")), encoding="utf-8")
