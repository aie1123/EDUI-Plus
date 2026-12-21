      private function canEditQuantity() : Boolean
      {
         return !this._searchEditing && !this._isBartender && UIModes.getCurrentMode() == UIModes.UI_MODE_REGULAR;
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
