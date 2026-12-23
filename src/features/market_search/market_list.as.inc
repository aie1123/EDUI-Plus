      public function setSearchQuery(value:String) : void
      {
         this._searchQuery = value.replace(/[^\x20-\x7e]/g,"").toUpperCase().replace(/^\s+|\s+$/g,"");
         var source:ArrayCollection = this.activeSearchSource();
         if(source != null)
         {
            this.bindMarketSearch(source);
         }
      }

      public function get hasSearchResults() : Boolean
      {
         return this._hasSearchResults;
      }

      private function activeSearchSource() : ArrayCollection
      {
         // SetCarrierMarketData feeds the BUY provider, including sell orders.
         if(UIModes.getCurrentMode() == UIModes.UI_MODE_MANAGE_CARRIER)
         {
            return this._state == MarketStates.MARKET_STATE_MANAGE && !this._isBartender ? this._buyDataProvider : null;
         }
         if(UIModes.getCurrentMode() != UIModes.UI_MODE_REGULAR)
         {
            return null;
         }
         if(this._state == MarketStates.MARKET_STATE_BUYFROM)
         {
            return this._buyDataProvider;
         }
         if(this._state == MarketStates.MARKET_STATE_SELLTO)
         {
            return this._sellDataProvider;
         }
         return null;
      }

      private function bindMarketSearch(source:ArrayCollection) : void
      {
         if(this._searchQuery == "" || source != this.activeSearchSource())
         {
            this.marketList.setDataProvider(source);
            this._hasSearchResults = focusable = source.length > 1;
            return;
         }
         var rows:Array = [];
         var heading:Object = null;
         for each(var item:Object in source.source)
         {
            if(item == null)
            {
               continue;
            }
            if(item.isHeading)
            {
               heading = item;
               continue;
            }
            var label:String = String(item.label || "");
            var match:int = UIApplication.communicationManager.GetGenericParam("EDUI-Plus.Search.MarketMatch." + label + "|" + this._searchQuery);
            if(match == 1 || match == 2 && label.toUpperCase().indexOf(this._searchQuery) >= 0)
            {
               if(heading != null)
               {
                  rows.push(heading);
                  heading = null;
               }
               rows.push(item);
            }
         }
         this._dataProvider.source = rows;
         this.marketList.setDataProvider(this._dataProvider);
         this._hasSearchResults = focusable = rows.length > 0;
      }
