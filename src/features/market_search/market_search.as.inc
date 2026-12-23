      private var carrierOrder:Object;

      private function focusQuantity() : void
      {
         // Station trades start on the arrows. Keep the native carrier toggle and side selection.
         if(UIModes.getCurrentMode() == UIModes.UI_MODE_REGULAR)
         {
            var step:NumericStepper = this.buySellPopup.generalBuySellData.stockStepper;
            if(step && step.handleInputFunc == this.quantityInput && this.canEditQuantity(step) && step.stage && step.visible)
            {
               FocusManager.instance.setFocus(step,"button");
            }
         }
      }

      private function cancelCarrierQuantity(event:Event) : void
      {
         // Release the old field before native code swaps its context and visibility.
         this.endQuantity(false,false);
      }

      private function canEditQuantity(step:NumericStepper) : Boolean
      {
         if(this._searchEditing || this._isBartender || !step.enabled || !step.focusable || step.decimalPlaces != 0)
         {
            return false;
         }
         if(UIModes.getCurrentMode() == UIModes.UI_MODE_REGULAR)
         {
            return step == this.buySellPopup.generalBuySellData.stockStepper;
         }
         var carrier:FleetCarrierBuySellData = this.buySellPopup.carrierBuySellData;
         if(UIModes.getCurrentMode() != UIModes.UI_MODE_MANAGE_CARRIER || !this.carrierOrder ||
            !carrier.buySellToggle.toggled || !carrier.controlsContainer.visible || !carrier.controlsContainer.focusable)
         {
            return false;
         }
         var side:int = carrier.buySellGroup.selectedIndex;
         var order:Object = side == 0 ? this.carrierOrder.buyData : this.carrierOrder.sellData;
         if(!order || (side != 0 && side != 1))
         {
            return false;
         }
         if(step == carrier.buySellPriceStepper)
         {
            return order.priceContext != null;
         }
         // The game hides the minimum stock stepper on SELL. Stock there is a label.
         return side == 0 && step == carrier.minMaxStockStepper && order.stockContext != null;
      }

      private function onSearchButtonSelect(event:ButtonEvent) : void
      {
         if(this._searching)
         {
            this.closeSearch(true);
            return;
         }
         this._searching = true;
         UIApplication.communicationManager.GetGenericParam("EDUI-Plus.Search.MarketRefresh");
         this.searchButtonLabel.text = "CLEAR SEARCH";
         this.searchRow.includeInLayoutAndVisible = true;
         this._searchPage = 0;
         this.updateSearchKeys(false);
         this.beginMarketEditing();
      }

      private function beginMarketEditing() : void
      {
         if(!this._searching || this._searchEditing)
         {
            return;
         }
         FocusManager.instance.setFocus(this.searchInput);
         this.searchInput.__validateNow();
         var editor:InputFieldSkin = this.searchInput.skin as InputFieldSkin;
         if(editor)
         {
            editor.beginSearchEditing();
         }
      }

      private function updateMarketSearch() : void
      {
         this._commodityFocusIndex = -1;
         this._currentFocus = null;
         this.marketInfo.setInfoVisible(false);
         this.marketContainer.setSearchQuery(this.searchInput.text);
      }

      private function closeSearch(returnToButton:Boolean) : void
      {
         if(!this._searching)
         {
            return;
         }
         this.finishSearchEditing(false);
         this._searching = false;
         this.searchKeys.includeInLayoutAndVisible = false;
         this.searchRow.includeInLayoutAndVisible = false;
         this.searchInput.text = "";
         this.searchButtonLabel.text = "SEARCH";
         this.updateMarketSearch();
         if(returnToButton && this.searchButton.includeInLayoutAndVisible)
         {
            FocusManager.instance.setFocus(this.searchButton,"button");
         }
      }
