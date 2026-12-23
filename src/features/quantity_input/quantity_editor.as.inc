      // Each opted-in stepper owns a sibling editor. Only one can capture input.
      private var quantityStep:NumericStepper;
      private var quantityOwner:IFocusElement;
      private var quantityConfirm:Button;
      private var quantityRow:HBox;
      private var quantityField:InputField;
      private var quantityLimit:Label;
      private var quantityActive:Boolean;
      private var quantityAction:String;

      private function bindQuantity(box:VBox, step:NumericStepper, confirm:Button, owner:IFocusElement) : void
      {
         if(!box || !step || !confirm || step.handleInputFunc != null || step.decimalPlaces != 0 ||
            step.parentFocusElement != box)
         {
            return;
         }
         var row:HBox = new HBox();
         row.setWidth("100%");
         row.focusable = row.includeInLayoutAndVisible = false;
         var field:InputField = new InputField();
         field.restrict = "0-9";
         field.setWidth("60%");
         field.setHeight("100%");
         field.setStyle("fontSize",36);
         field.setStyle("hAlign",Align.CENTER);
         var limit:Label = new Label();
         limit.notranslate = true;
         limit.setWidth("40%");
         limit.setHeight("100%");
         limit.setStyle("textStyle","labelTextWhiteCenter");
         row.addChild(field);
         row.addChild(limit);
         box.addChildAt(row,box.getChildIndex(step) + 1);
         box.setAttachedProperty(step,"eduiQuantity",{"row":row,"field":field,"limit":limit,"owner":owner,"confirm":confirm});
         step.handleInputFunc = this.quantityInput;
         step.addEventListener(MouseEvent.CLICK,this.quantityClick);
         confirm.addEventListener(ButtonEvent.PRE_SELECT,this.guardQuantityConfirm,false,1000);
      }

      private function quantityClick(event:MouseEvent) : void
      {
         // The skin places the centre between the two independently clickable arrows.
         var step:NumericStepper = event.currentTarget as NumericStepper;
         var face:* = step.skin;
         if(face && face.textBackground && face.mouseX >= face.textBackground.x &&
            face.mouseX < face.textBackground.x + face.textBackground.width)
         {
            this.beginQuantity(step);
         }
      }

      private function quantityInput(step:*, event:Event, child:IFocusElement) : Boolean
      {
         var key:ButtonInputEvent = event as ButtonInputEvent;
         if(!key || !this.canEditQuantity(step) ||
            (key.buttonID != InputButton.CONFIRM && key.buttonID != InputButton.SELECT))
         {
            return false;
         }
         if(key.type == ButtonInputEvent.BUTTON_DOWN && !key.isRepeat)
         {
            this.beginQuantity(step);
         }
         return true;
      }

      private function beginQuantity(step:NumericStepper) : void
      {
         if(this.quantityActive || !this.canEditQuantity(step) || step.max <= 0 ||
            !step.stage || !step.visible || !step.focusable || !step.enabled || !FocusManager.instance.canFocus(step))
         {
            return;
         }
         var box:VBox = step.parentFocusElement as VBox;
         var entry:Object = box ? box.getAttachedProperty(step,"eduiQuantity") : null;
         if(!entry || !entry.confirm.enabled)
         {
            return;
         }
         this.quantityStep = step;
         this.quantityOwner = entry.owner;
         this.quantityConfirm = entry.confirm;
         this.quantityRow = entry.row;
         this.quantityField = entry.field;
         this.quantityLimit = entry.limit;
         var editor:InputFieldSkin = this.quantityField.skin as InputFieldSkin;
         if(!editor || UIApplication.communicationManager.GetGenericParam("EDUI-Plus.Search.Open") != 1)
         {
            return;
         }
         this.quantityActive = true;
         this.quantityAction = "";
         this.quantityConfirm.enabled = false;
         this.quantityRow.setHeight(this.quantityStep.height);
         this.quantityRow.width = this.quantityStep.width;
         this.quantityStep.includeInLayoutAndVisible = false;
         this.quantityRow.focusable = this.quantityRow.includeInLayoutAndVisible = true;
         this.quantityField.text = String(this.quantityStep.current);
         this.quantityRow.__validateNow();
         FocusManager.instance.setFocus(this.quantityField);
         // The native stepper releases the focus lock on its next blur validation.
         // Flush it before the input field takes its own lock.
         this.quantityStep.__validateNow();
         this.quantityField.__validateNow();
         UIApplication.communicationManager.SendEventToGame("TextInputBegin",[this.quantityField.text,false,false]);
         if(!this.quantityField.isFocused)
         {
            this.endQuantity(false);
            return;
         }
         editor.beginSearchEditing();
         editor.textField.setSelection(0,this.quantityField.text.length);
         editor.textField.addEventListener(TextEvent.TEXT_INPUT,this.blockQuantityText,false,1000);
         InputManager.instance.resetInputRepeaters();
         InputManager.instance.addEventListener(ButtonInputEvent.BUTTON_DOWN,this.guardQuantityInput,false,1000);
         InputManager.instance.addEventListener(ButtonInputEvent.BUTTON_UP,this.guardQuantityInput,false,1000);
         MovieGlobals.stage.addEventListener(Event.ENTER_FRAME,this.quantityFrame);
         this.showQuantityLimit();
      }

      private function blockQuantityText(event:TextEvent) : void
      {
         event.preventDefault();
         event.stopImmediatePropagation();
      }

      private function guardQuantityConfirm(event:ButtonEvent) : void
      {
         if(this.quantityActive)
         {
            event.preventDefault();
         }
      }

      private function guardQuantityInput(key:ButtonInputEvent) : void
      {
         key.preventDefault();
         key.stopImmediatePropagation();
         if(key.type == ButtonInputEvent.BUTTON_DOWN && !key.isRepeat)
         {
            this.quantityAction = key.buttonID;
         }
      }

      private function validQuantity() : Boolean
      {
         var value:String = this.quantityField.text;
         return value.length > 0 && !/[^0-9]/.test(value) &&
            Number(value) >= this.quantityStep.min && Number(value) <= this.quantityStep.max;
      }

      private function quantityRange() : String
      {
         return (this.quantityStep.min > 0 ? this.quantityStep.min + "-" : "/ ") + this.quantityStep.max;
      }

      private function showQuantityLimit() : void
      {
         this.quantityLimit.text = this.quantityRange();
         var size:int = Math.floor(this.quantityStep.width * 0.6 / this.quantityLimit.text.length);
         this.quantityLimit.setStyle("fontSize",Math.max(14,Math.min(32,size)));
         this.quantityLimit.setStyle("color",this.validQuantity() ? EliteColors.HIGHLIGHT_WHITE : EliteColors.NEGATIVE_RED);
      }

      private function quantityKey(value:int) : void
      {
         var field:* = InputFieldSkin(this.quantityField.skin).textField;
         var text:String = this.quantityField.text;
         var start:int = field.selectionBeginIndex;
         var end:int = field.selectionEndIndex;
         var digit:String = "";
         // The existing keyboard bridge returns printable ASCII or 256 + VK.
         var code:int = value - 256;
         if(value >= 48 && value <= 57)
         {
            digit = String.fromCharCode(value);
         }
         else if(code == Keyboard.BACKSPACE || code == Keyboard.DELETE)
         {
            if(start == end)
            {
               if(code == Keyboard.BACKSPACE)
               {
                  start = Math.max(0,start - 1);
               }
               else
               {
                  end++;
               }
            }
         }
         else
         {
            if(code == Keyboard.ENTER || code == Keyboard.ESCAPE)
            {
               this.endQuantity(code == Keyboard.ENTER);
            }
            else if(code == 41)
            {
               field.setSelection(0,text.length);
            }
            else if(code == Keyboard.LEFT || code == Keyboard.RIGHT || code == Keyboard.HOME || code == Keyboard.END)
            {
               var cursor:int = code == Keyboard.LEFT ? start - 1 : end + 1;
               if(code == Keyboard.HOME || code == Keyboard.END)
               {
                  cursor = code == Keyboard.HOME ? 0 : text.length;
               }
               cursor = Math.max(0,Math.min(cursor,text.length));
               field.setSelection(cursor,cursor);
            }
            return;
         }
         this.replaceQuantityDigits(start,end,digit);
      }

      // Inside the editor only, UI directions edit the draft without a keyboard.
      private function quantityDirection(action:String) : void
      {
         var field:* = InputFieldSkin(this.quantityField.skin).textField;
         var start:int = field.selectionBeginIndex;
         var end:int = field.selectionEndIndex;
         var digit:String = "";
         if(action == InputButton.RIGHT)
         {
            digit = "0";
         }
         else
         {
            var value:int = 0;
            if(start == end && start > 0)
            {
               start--;
               value = int(this.quantityField.text.charAt(start));
            }
            if(action != InputButton.LEFT)
            {
               digit = String((value + (action == InputButton.UP ? 1 : 9)) % 10);
            }
         }
         this.replaceQuantityDigits(start,end,digit);
      }

      private function replaceQuantityDigits(start:int, end:int, digit:String) : void
      {
         var text:String = this.quantityField.text;
         var next:String = text.slice(0,start) + digit + text.slice(end);
         if(next.length <= 10)
         {
            this.quantityField.text = next;
            this.quantityField.__validateNow();
            InputFieldSkin(this.quantityField.skin).textField.setSelection(start + digit.length,start + digit.length);
            this.showQuantityLimit();
         }
      }

      private function quantityFrame(event:Event) : void
      {
         if(!this.quantityActive)
         {
            return;
         }
         if(!this.canEditQuantity(this.quantityStep) || !InputManager.instance.isEnabled() || !this.quantityRow.stage ||
            !this.quantityField.isFocused || !this.quantityField.skin ||
            MovieGlobals.stage.focus != InputFieldSkin(this.quantityField.skin).textField)
         {
            this.endQuantity(false);
            return;
         }
         var action:String = this.quantityAction;
         this.quantityAction = "";
         if(this.quantityLimit.text != this.quantityRange())
         {
            this.showQuantityLimit();
         }
         for(var count:int = 0; count < 32 && this.quantityActive; count++)
         {
            var value:int = UIApplication.communicationManager.GetGenericParam("EDUI-Plus.Search.Read");
            if(value < 0)
            {
               this.endQuantity(false);
               return;
            }
            if(value == 0)
            {
               break;
            }
            this.quantityKey(value);
         }
         // One physical key may also produce a UI action. Prefer its actual character.
         if(count == 0 && this.quantityActive)
         {
            if(action == InputButton.CONFIRM || action == InputButton.SELECT)
            {
               this.endQuantity(true);
            }
            else if(action == InputButton.CANCEL || action == "UI_Back" || action == "CancelTextInput")
            {
               this.endQuantity(false);
            }
            else if(action == InputButton.UP || action == InputButton.DOWN ||
                    action == InputButton.LEFT || action == InputButton.RIGHT)
            {
               this.quantityDirection(action);
            }
         }
      }

      private function endQuantity(apply:Boolean, restoreFocus:Boolean = true) : void
      {
         if(!this.quantityActive)
         {
            return;
         }
         if(apply && !this.validQuantity())
         {
            this.showQuantityLimit();
            return;
         }
         this.quantityActive = false;
         var amount:Number = Number(this.quantityField.text);
         MovieGlobals.stage.removeEventListener(Event.ENTER_FRAME,this.quantityFrame);
         InputManager.instance.removeEventListener(ButtonInputEvent.BUTTON_DOWN,this.guardQuantityInput);
         InputManager.instance.removeEventListener(ButtonInputEvent.BUTTON_UP,this.guardQuantityInput);
         InputManager.instance.resetInputRepeaters();
         var editor:InputFieldSkin = this.quantityField.skin as InputFieldSkin;
         if(editor)
         {
            editor.textField.removeEventListener(TextEvent.TEXT_INPUT,this.blockQuantityText);
            editor.endSearchEditing();
         }
         UIApplication.communicationManager.GetGenericParam("EDUI-Plus.Search.Close");
         UIApplication.communicationManager.SendEventToGame("TextInputEnd");
         this.quantityRow.focusable = this.quantityRow.includeInLayoutAndVisible = false;
         this.quantityStep.includeInLayoutAndVisible = this.quantityStep.focusable;
         this.quantityConfirm.enabled = true;
         this.quantityField.text = "";
         if(apply)
         {
            this.quantityStep.current = amount;
         }
         if(this.quantityStep.stage)
         {
            FocusManager.instance.lockFocus(this.quantityOwner);
            if(restoreFocus && this.quantityStep.focusable)
            {
               FocusManager.instance.setFocus(this.quantityStep,"button");
            }
         }
      }
