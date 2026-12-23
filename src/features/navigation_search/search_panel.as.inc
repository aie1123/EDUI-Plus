      private function onSearchButtonSelect(param1:ButtonEvent) : void
      {
         if(this.jumpingBox.visible)
         {
            return;
         }
         if(!this._searching)
         {
            this._searching = true;
            this.searchInput.visible = this.searchInput.includeInLayout = true;
            this.searchInput.text = "";
            this.headerLocationsLabel.visible = this.headerLocationsLabel.includeInLayout = false;
            this.locationsHeader.focusable = true;
            this._searchPage = 0;
            this.updateSearchKeys(false);
         }
         FocusManager.instance.setFocus(this.searchInput);
         this.searchInput.__validateNow();
         var editor:InputFieldSkin = this.searchInput.skin as InputFieldSkin;
         if(editor && !this._searchEditing)
         {
            editor.beginSearchEditing();
         }
      }

      private function onSearchTextChanged(event:InputFieldEvent) : void
      {
         if(this._searchEditing && !this._keyboardBridge)
         {
            this.applySearchText(this.searchInput.text);
         }
      }

      private function onSearchInputMode(event:InputFieldEvent) : void
      {
         if(event.type == InputFieldEvent.TEXT_INPUT_END || event.type == InputFieldEvent.SOFT_KEYBOARD_MODE_EXIT)
         {
            this.endSearchCapture();
            return;
         }
         if(!this._searching)
         {
            return;
         }
         if(event.type == InputFieldEvent.SOFT_KEYBOARD_MODE_ENTER)
         {
            FocusManager.instance.lockFocus(this.locationContainer);
         }
         if(this._searchEditing)
         {
            return;
         }
         this._searchEditing = true;
         this._searchAction = "";
         this.searchKeys.visible = this.searchKeys.includeInLayout = false;
         this._searchConfirmed = false;
         this._keyboardBridge = UIApplication.communicationManager.GetGenericParam("EDUI-Plus.Search.OpenQuery") == 1;

         InputManager.instance.resetInputRepeaters();
         InputManager.instance.addEventListener(ButtonInputEvent.BUTTON_DOWN,this.guardSearchInput,false,1000);
         InputManager.instance.addEventListener(ButtonInputEvent.BUTTON_UP,this.guardSearchInput,false,1000);
         MovieGlobals.stage.addEventListener(Event.ENTER_FRAME,this.onSearchFrame);

         var editor:InputFieldSkin = InputFieldSkin(this.searchInput.skin);
         editor.textField.addEventListener(TextEvent.TEXT_INPUT,this.onSearchCharacters,false,1000);
         if(!this._keyboardBridge)
         {
            editor.textField.addEventListener(KeyboardEvent.KEY_DOWN,this.onSearchKey,false,1000);
            UIApplication.communicationManager.AddListener("SetInputText",this.setSearchText);
         }
         // Keep the game's own text input context active while the bridge supplies characters.
         UIApplication.communicationManager.SendEventToGame("TextInputBegin",[this.searchInput.text,false,false]);
      }

      private function endSearchCapture() : void
      {
         if(!this._searchEditing)
         {
            return;
         }
         this._searchEditing = false;
         this._searchAction = "";

         InputManager.instance.removeEventListener(ButtonInputEvent.BUTTON_DOWN,this.guardSearchInput);
         InputManager.instance.removeEventListener(ButtonInputEvent.BUTTON_UP,this.guardSearchInput);
         MovieGlobals.stage.removeEventListener(Event.ENTER_FRAME,this.onSearchFrame);
         var editor:InputFieldSkin = InputFieldSkin(this.searchInput.skin);
         editor.textField.removeEventListener(TextEvent.TEXT_INPUT,this.onSearchCharacters);
         if(this._keyboardBridge)
         {
            UIApplication.communicationManager.GetGenericParam("EDUI-Plus.Search.Close");
            this._keyboardBridge = false;
         }
         else
         {
            editor.textField.removeEventListener(KeyboardEvent.KEY_DOWN,this.onSearchKey);
            UIApplication.communicationManager.RemoveListener("SetInputText",this.setSearchText);
         }
         UIApplication.communicationManager.SendEventToGame("TextInputEnd");
      }

      private function setSearchText(value:String) : void
      {
         if(this._searchEditing && value != null)
         {
            this.applySearchText(value);
         }
      }

      private function applySearchText(value:String, caret:int = -1) : void
      {
         var next:String = value.replace(/[^\x20-\x7e]/g,"").toUpperCase().substr(0,80);
         if(caret < 0)
         {
            caret = next.length;
         }
         caret = Math.min(caret,next.length);
         this.searchInput.text = next;
         this.searchInput.__validateNow();
         InputFieldSkin(this.searchInput.skin).textField.setSelection(caret,caret);
         this.updateLocationList();
         if(this._dataProvider.length > 0)
         {
            this.locationList.moveFocusToIndex(0);
         }
      }

      private function onSearchCharacters(input:TextEvent) : void
      {
         input.preventDefault();
         input.stopImmediatePropagation();
         if(!this._keyboardBridge)
         {
            this.processSearchCharacter(input.text);
         }
      }

      private function processSearchCharacter(value:String) : void
      {
         var field:* = InputFieldSkin(this.searchInput.skin).textField;
         var start:int = field.selectionBeginIndex;
         var end:int = field.selectionEndIndex;
         var text:String = this.searchInput.text;
         // Clip the insertion, keeping the unselected suffix and the caret intact.
         value = value.replace(/[^\x20-\x7e]/g,"").substr(0,80 - text.length + end - start);
         if(value.length > 0)
         {
            this.applySearchText(text.slice(0,start) + value + text.slice(end),start + value.length);
         }
      }

      private function onSearchKey(event:KeyboardEvent) : void
      {
         if(this.processSearchCommand(event.keyCode))
         {
            event.preventDefault();
            event.stopImmediatePropagation();
         }
      }

      private function processSearchCommand(code:uint) : Boolean
      {
         var field:* = InputFieldSkin(this.searchInput.skin).textField;
         var start:int = field.selectionBeginIndex;
         var end:int = field.selectionEndIndex;
         var length:int = this.searchInput.text.length;
         var caret:int = field.caretIndex;
         if(code == Keyboard.BACKSPACE || code == Keyboard.DELETE)
         {
            if(code == Keyboard.BACKSPACE && length == 0)
            {
               this.closeSearch(true);
               return true;
            }
            if(start == end)
            {
               if(code == Keyboard.BACKSPACE)
               {
                  start = Math.max(0,start - 1);
               }
               else
               {
                  end = Math.min(length,end + 1);
               }
            }
            this.applySearchText(this.searchInput.text.slice(0,start) + this.searchInput.text.slice(end),start);
         }
         else if(code == Keyboard.ENTER || code == Keyboard.DOWN)
         {
            this.finishSearchEditing(true);
         }
         else if(code == Keyboard.ESCAPE)
         {
            this.closeSearch(true);
         }
         else if(code == Keyboard.LEFT || code == Keyboard.RIGHT)
         {
            caret = code == Keyboard.LEFT ? Math.max(0,caret - 1) : Math.min(length,caret + 1);
            field.setSelection(caret,caret);
         }
         else if(code == Keyboard.HOME || code == Keyboard.END)
         {
            caret = code == Keyboard.HOME ? 0 : length;
            field.setSelection(caret,caret);
         }
         else if(code == 41) // Win32 VK_SELECT marks Ctrl+A from the bridge.
         {
            field.setSelection(0,length);
         }
         else
         {
            return code == Keyboard.UP;
         }
         return true;
      }

      private function isSearchBack(action:String) : Boolean
      {
         return action == InputButton.CANCEL || action == "UI_Back" || action == "CancelTextInput";
      }

      private function guardSearchInput(input:ButtonInputEvent) : void
      {
         if(!this._searchEditing)
         {
            return;
         }
         input.preventDefault();
         input.stopImmediatePropagation();
         if(input.type == ButtonInputEvent.BUTTON_DOWN && !input.isRepeat)
         {
            this._searchAction = input.buttonID;
         }
      }

      private function onSearchFrame(event:Event) : void
      {
         if(!InputManager.instance.isEnabled() ||
            MovieGlobals.stage.focus != InputFieldSkin(this.searchInput.skin).textField)
         {
            this.closeSearch(false);
            return;
         }
         var read:int = 0;
         if(this._keyboardBridge)
         {
            for(var count:int = 0; count < 32 && this._searchEditing; count++)
            {
               var value:int = UIApplication.communicationManager.GetGenericParam("EDUI-Plus.Search.Read");
               if(value < 0)
               {
                  this.closeSearch(true);
                  return;
               }
               if(value == 0)
               {
                  break;
               }
               read++;
               if(value >= 256 && value < 512)
               {
                  this.processSearchCommand(value - 256);
               }
               else
               {
                  // The bridge frames a paste as 512 + byte count, then printable ASCII.
                  // Drain it together so the list is filtered only once.
                  var insert:String = "";
                  if(value >= 512)
                  {
                     var length:int = value - 512;
                     for(var index:int = 0; index < length && index < 80; index++)
                     {
                        var ch:int = UIApplication.communicationManager.GetGenericParam("EDUI-Plus.Search.Read");
                        if(ch < 32 || ch > 126)
                        {
                           this.closeSearch(true);
                           return;
                        }
                        insert += String.fromCharCode(ch);
                     }
                  }
                  else
                  {
                     insert = String.fromCharCode(value);
                  }
                  this.processSearchCharacter(insert);
                  if(!this._searchConfirmed && this.searchInput.text.length > 0 &&
                     InputFieldSkin(this.searchInput.skin).textField.text == this.searchInput.text)
                  {
                     this._searchConfirmed = true;
                     UIApplication.communicationManager.GetGenericParam("EDUI-Plus.Search.Applied");
                  }
               }
            }
         }
         var action:String = this._searchAction;
         this._searchAction = "";
         if(read > 0 || !this._searchEditing)
         {
            return;
         }
         if(action == InputButton.UP && UIApplication.communicationManager.GetGenericParam("EDUI-Plus.Search.ControllerUp") == 1)
         {
            this.finishSearchEditing(false);
            this.searchKeys.visible = this.searchKeys.includeInLayout = true;
            FocusManager.instance.setFocus(this.searchKeyButtons[0],"button");
         }
         else if(action == InputButton.DOWN)
         {
            this.finishSearchEditing(true);
         }
         else if(this.isSearchBack(action))
         {
            this.processSearchCommand(action == "CancelTextInput" ? Keyboard.ESCAPE : Keyboard.BACKSPACE);
         }
      }

      private function createSearchKeys() : void
      {
         var actionWidths:Array = ["8%","7%","8%","12%","8%"];
         for(var index:int = 0; index < 13 + actionWidths.length; index++)
         {
            var key:Button = new Button();
            key.setWidth(index < 13 ? "4%" : actionWidths[index - 13]);
            key.setHeight("100%");
            key.setStyle("labelHAlign",Align.CENTER);
            key.setStyle("labelPaddingLeft",0);
            key.setStyle("labelPaddingRight",0);
            key.setStyle("noTranslate",true);
            key.setStyle("html",false);
            key.setStyle("selectAnimationEnabled",false);
            key.addEventListener(ButtonEvent.SELECT,this.onSearchKeySelect);
            this.searchKeyButtons.push(key);
            this.searchKeys.addChild(key);
         }
      }

      private function updateSearchKeys(nextPage:Boolean) : void
      {
         var pages:Array = ["ABCDEFGHIJKLM","NOPQRSTUVWXYZ","0123456789-._","[]()/+':,#&!?","@%=$*;<>^{}|~","\\`" + '"' + "          "];
         if(nextPage)
         {
            this._searchPage = (this._searchPage + 1) % pages.length;
         }
         var labels:Array = String(pages[this._searchPage]).split("");
         labels.push("SPACE","DEL","NEXT","RESULTS","BACK");
         for(var index:int = 0; index < labels.length; index++)
         {
            var key:Button = this.searchKeyButtons[index];
            key.label = labels[index];
            key.enabled = key.focusable = labels[index] != " ";
         }
      }

      private function onSearchKeySelect(event:ButtonEvent) : void
      {
         if(!this._searching)
         {
            return;
         }
         // The first 13 buttons type characters. Actions keep fixed positions in every locale.
         var index:int = this.searchKeyButtons.indexOf(event.currentTarget);
         if(index == 17)
         {
            this.closeSearch(true);
         }
         else if(index == 16)
         {
            this.finishSearchEditing(true);
         }
         else if(index == 15)
         {
            this.updateSearchKeys(true);
         }
         else if(index == 14)
         {
            this.applySearchText(this.searchInput.text.slice(0,-1));
         }
         else if(index >= 0 && index <= 13)
         {
            this.applySearchText(this.searchInput.text + (index == 13 ? " " : Button(event.currentTarget).label));
         }
      }

      private function finishSearchEditing(results:Boolean) : void
      {
         if(results && this._dataProvider.length == 0)
         {
            return;
         }
         if(this._searchEditing)
         {
            InputFieldSkin(this.searchInput.skin).endSearchEditing();
            this.endSearchCapture();
         }
         if(results && this._searching)
         {
            this.searchKeys.visible = this.searchKeys.includeInLayout = false;
            FocusManager.instance.setFocus(this.locationList,"button");
         }
      }

      private function handleNativeSearchInput(param1:*, param2:Event, param3:IFocusElement) : Boolean
      {
         var input:ButtonInputEvent = param2 as ButtonInputEvent;
         if(!this._searching || this._searchEditing || !input || input.type != ButtonInputEvent.BUTTON_DOWN)
         {
            return false;
         }
         if(this.isSearchBack(input.buttonID))
         {
            if(this.searchKeys.isChildFocused && this.searchInput.text.length > 0 &&
               input.buttonID != "CancelTextInput")
            {
               this.applySearchText(this.searchInput.text.slice(0,-1));
            }
            else
            {
               this.closeSearch(true);
            }
            return true;
         }
         if(this.searchKeys.isChildFocused && input.buttonID == InputButton.UP)
         {
            this.updateSearchKeys(true);
            FocusManager.instance.setFocus(this.searchKeyButtons[0],"button");
            return true;
         }
         if(this.searchKeys.isChildFocused && input.buttonID == InputButton.DOWN)
         {
            this.finishSearchEditing(true);
            return true;
         }
         if(this.searchKeys.isChildFocused && input.buttonID == InputButton.CONFIRM)
         {
            var key:Button = FocusManager.instance.getFocus() as Button;
            if(key && key.enabled)
            {
               key.select();
               return true;
            }
         }
         return false;
      }


      private function filteredDestinations(items:Array) : Array
      {
         if(!this._searching)
         {
            return items;
         }
         var query:String = this.searchInput.text.replace(/[^\x20-\x7e]/g,"").replace(/^\s+|\s+$/g,"").toLowerCase();
         if(!query)
         {
            return items;
         }
         var matches:Array = [];
         for each(var item:Object in items)
         {
            if(item.label && String(item.label).toLowerCase().indexOf(query) >= 0)
            {
               matches.push(item);
            }
         }
         return matches;
      }

      override public function hide() : void
      {
         this.closeSearch(false);
         super.hide();
      }

      private function closeSearch(returnToButton:Boolean) : void
      {
         if(!this._searching)
         {
            return;
         }
         this._searching = false;
         if(this._searchEditing)
         {
            this.finishSearchEditing(false);
         }
         this.searchInput.text = "";
         this.searchKeys.visible = this.searchKeys.includeInLayout = false;
         this.searchInput.visible = this.searchInput.includeInLayout = false;
         this.headerLocationsLabel.visible = this.headerLocationsLabel.includeInLayout = true;
         this.locationsHeader.focusable = false;
         if(!this._dataModel.destinationData.jumping)
         {
            this.updateLocationList();
         }
         if(returnToButton)
         {
            FocusManager.instance.setFocus(this.searchButton);
         }
      }
