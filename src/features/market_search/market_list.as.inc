      public function setSearchQuery(value:String) : void
      {
         this._searchQuery = value.toUpperCase().replace(/^\s+|\s+$/g,"");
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
         if(this._searchQuery == "" || source != this.activeSearchSource() ||
            UIModes.getCurrentMode() != UIModes.UI_MODE_REGULAR)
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
            var display:String = UIApplication.communicationManager.Translate(label);
            if((display || label).charAt(0) != "$" && (display || label).toUpperCase().indexOf(this._searchQuery) >= 0 ||
               UIApplication.communicationManager.GetGenericParam("EDUI-Plus.Search.MarketMatch." + label + "|" + this._searchQuery) == 1)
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
