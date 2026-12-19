      public var radioSources:VBox;
      public var radioNews:Button;
      public var radioWeb:Button;
      public var radioFiles:Button;
      public var radioActionGap:Spacer;
      public var radioPlaybackHeading:HBox;
      public var radioVolumeCaption:Label;
      public var radioModeCaption:Label;
      public var radioVolume:HBox;
      public var radioMinus:Button;
      public var radioPlus:Button;
      public var radioLevel:Label;
      public var radioAutoRow:HBox;
      public var radioRestart:Button;
      public var radioLocalOptions:VBox;
      public var radioMode:Button;
      public var radioResume:CheckBox;
      public var radioOnFootRow:HBox;
      public var radioOnFoot:CheckBox;
      public var radioMenu:VMenu;
      public var radioEmpty:Label;
      private var _browse:int = 0;
      private var _radioVersion:int = -1;
      private var _radioCount:int = 0;
      private var _radioState:int = 0;
      private var _radioFailed:Boolean = false;
      private var _radioReady:Boolean = false;
      private var _radioOpen:Boolean = false;
      private var _radioInitial:Boolean = true;
      private var _radioTick:int = -200;
      private var _newsTitle:String = " ";
      private var _newsClear:String;

      private function radioValue(op:String) : Number
      {
         return Number(UIApplication.communicationManager.GetGenericParam("EDUI-Plus.Radio." + op));
      }

      private function radioInit() : void
      {
         this._radioReady = this.radioValue("Version") == 1;
         this.radioSources.includeInLayoutAndVisible = this._radioReady;
         if(!this._radioReady) return;
         // The native entrance animation restores visible=true when it ends.
         // The selected source owns visibility for these mutually exclusive rows.
         _showEffect.addIgnore(this.emptyLabel);
         _showEffect.addIgnore(this.menu);
         _showEffect.addIgnore(this.radioAutoRow);
         _showEffect.addIgnore(this.radioEmpty);
         _showEffect.addIgnore(this.radioMenu);
         _showEffect.addIgnore(this.radioVolume);
         _showEffect.addIgnore(this.radioLocalOptions);
         _showEffect.addIgnore(this.radioOnFootRow);
         _showEffect.addIgnore(this.radioRestart);
         _showEffect.addIgnore(this.radioActionGap);
         _showEffect.addIgnore(this.radioPlaybackHeading);
         _showEffect.addIgnore(this.radioVolumeCaption);
         this._newsClear = this.clearBtn.label;
         this.radioFiles.iconFrame = "play";
         this.radioNews.toggleable = true;
         this.radioWeb.toggleable = true;
         this.radioFiles.toggleable = true;
         this.radioNews.addEventListener(ButtonEvent.TOGGLE,this.radioSourceSelect);
         this.radioWeb.addEventListener(ButtonEvent.TOGGLE,this.radioSourceSelect);
         this.radioFiles.addEventListener(ButtonEvent.TOGGLE,this.radioSourceSelect);
         this.radioFiles.focusedOn.add(this.radioFilesFocused);
         this.radioPlus.addEventListener(ButtonEvent.SELECT,this.radioAdjust);
         this.radioMinus.addEventListener(ButtonEvent.SELECT,this.radioAdjust);
         this.radioRestart.addEventListener(ButtonEvent.SELECT,this.radioLocalAction);
         this.radioMode.addEventListener(ButtonEvent.SELECT,this.radioLocalAction);
         this.radioResume.addEventListener(ButtonEvent.TOGGLE,this.radioLocalAction);
         this.radioOnFoot.addEventListener(ButtonEvent.TOGGLE,this.radioOnFootToggle);
         this.radioMenu.setStyle("itemRendererClass",Button);
         this.radioMenu.setStyle("itemRendererStyle","radioTrackBtn");
         this.radioMenu.setStyle("itemRendererHeight",36);
         this.radioMenu.setStyle("itemRendererSpacing",2);
         this.radioMenu.addEventListener(ButtonEvent.SELECT,this.radioPick);
         this.radioVolume.includeInLayoutAndVisible = false;
         this.addEventListener(Event.ENTER_FRAME,this.radioFrame);
      }

      private function radioText(prefix:String) : String
      {
         var result:String = "";
         for(var i:int = 0; i < 34; i++)
         {
            var part:Number = this.radioValue(prefix + i);
            for(var j:int = 0; j < 3; j++)
            {
               var unit:int = int(part % 65536);
               if(!unit || result.length == 100 || (result.length == 99 && unit >= 55296 && unit <= 56319)) return result;
               result += String.fromCharCode(unit);
               part = Math.floor(part / 65536);
            }
         }
         return result;
      }

      private function radioFilesFocused(button:Button) : void
      {
         // HBox remembers the last horizontal selection. Only reset its entry
         // column when coming from the sources, never during volume adjustment.
         this.radioVolume.defaultChildToFocus = this.radioMinus;
      }

      private function radioSourceSelect(event:Event) : void
      {
         event.preventDefault();
         this._radioInitial = false;
         this.radioBrowse(event.currentTarget == this.radioNews ? 0 : event.currentTarget == this.radioWeb ? 1 : 2);
         this.radioValue("Browse." + this._browse);
      }

      private function radioBrowse(source:int) : void
      {
         if(this.radioMenu.isChildFocused) FocusManager.instance.setFocus(this.radioSource(),"button");
         this._browse = source;
         this.radioNews.toggled = source == 0;
         this.radioWeb.toggled = source == 1;
         this.radioFiles.toggled = source == 2;
         this.radioAutoRow.includeInLayoutAndVisible = source == 0;
         this.radioVolume.includeInLayoutAndVisible = source != 0;
         this.radioOnFootRow.includeInLayoutAndVisible = source != 0;
         this.radioRestart.includeInLayoutAndVisible = source == 2;
         this.radioLocalOptions.includeInLayoutAndVisible = source == 2;
         this.radioPlaybackHeading.includeInLayoutAndVisible = source == 2;
         this.radioVolumeCaption.includeInLayoutAndVisible = source == 2;
         this.radioActionGap.includeInLayoutAndVisible = source != 2;
         this._radioVersion = int(this.radioValue("Revision"));
         this._radioTick = -200;
         if(!source)
         {
            this.radioMenu.includeInLayoutAndVisible = false;
            this.radioEmpty.includeInLayoutAndVisible = false;
            this.clearBtn.label = this._newsClear;
            this.playlistChangeHandler(null);
            return;
         }
         this.menu.includeInLayoutAndVisible = false;
         this.emptyLabel.includeInLayoutAndVisible = false;
         this._radioCount = int(this.radioValue("Count." + source));
         this.numPlaylistItemsLabel.text = String(this._radioCount);
         this.radioEmpty.includeInLayoutAndVisible = this._radioCount == 0;
         this.radioMenu.includeInLayoutAndVisible = this._radioCount > 0;
         var rows:Array = [];
         for(var i:int = 0; i < this._radioCount; i++)
         {
            rows.push({"id":"radio" + source + "." + i,"row":i,"source":source,"version":this._radioVersion,"label":String(i + 1)});
         }
         this.radioMenu.setDataProvider(new ArrayCollection(rows));
         if(rows.length)
         {
            var last:int = int(this.radioValue("Last." + source));
            this.radioMenu.moveFocusToIndex(last >= 0 && last < rows.length ? last : 0);
         }
         this.radioRefresh();
      }

      private function radioSource() : Button
      {
         return this._browse == 1 ? this.radioWeb : this._browse == 2 ? this.radioFiles : this.radioNews;
      }

      override public function handleInput(event:Event, target:IFocusElement) : Boolean
      {
         var key:ButtonInputEvent = event as ButtonInputEvent;
         if(this._browse && key && key.type == ButtonInputEvent.BUTTON_DOWN && key.buttonID == InputButton.CANCEL && this.radioMenu.isChildFocused)
         {
            FocusManager.instance.setFocus(this.radioSource(),"button");
            return true;
         }
         return super.handleInput(event,target);
      }

      private function radioPick(event:Event) : void
      {
         var button:Button = event.target as Button;
         if(!button || !this._browse) return;
         var row:Object = button.getData();
         if(row.source != this._browse || row.version != this._radioVersion) return;
         this.radioStart(int(row.row));
      }

      private function radioStart(index:int) : void
      {
         if(!this._browse || index < 0 || index >= this._radioCount || this.radioValue("Revision") != this._radioVersion) return;
         if(this._state == AudioPlayerData.eAudioGalnetState_Playing && !this.radioValue("State"))
         {
            UIApplication.communicationManager.SendEventToGame(AudioPlayerData.EVENT_PLAY_PAUSE_TOGGLE);
         }
         this.radioValue("Play." + this._browse + "." + index + "." + this._radioVersion);
         this._radioTick = -200;
      }

      private function radioTransport(op:String) : Boolean
      {
         if(!this._radioReady) return false;
         if(this.radioValue("State"))
         {
            this.radioValue(op);
         }
         else
         {
            if(!this._browse || this._state == AudioPlayerData.eAudioGalnetState_Playing) return false;
            if(!this._radioCount) return true;
            var cursor:int = Math.max(0,this.radioMenu.getFocusedIndex());
            if(op != "Toggle") cursor = (cursor + this._radioCount + (op == "Next" ? 1 : -1)) % this._radioCount;
            this.radioMenu.moveFocusToIndex(cursor);
            this.radioStart(cursor);
         }
         this._radioTick = -200;
         return true;
      }

      private function radioAuxiliary() : Boolean
      {
         if(!this._browse) return false;
         var active:int = int(this.radioValue("Source"));
         if(this._browse == 2 || this.radioValue("State") == 3)
         {
            this.radioValue("Stop");
         }
         else if(active)
         {
            if(active != this._browse)
            {
               this.radioBrowse(active);
               this.radioValue("Browse." + active);
            }
            var index:int = int(this.radioValue("Index"));
            if(index >= 0 && index < this._radioCount)
            {
               this.radioMenu.moveFocusToIndex(index);
               FocusManager.instance.setFocus(this.radioMenu,"button");
            }
         }
         this._radioTick = -200;
         return true;
      }

      private function radioAdjust(event:Event) : void
      {
         this.radioValue(event.currentTarget == this.radioPlus ? "VolumeUp" : "VolumeDown");
         this._radioTick = -200;
      }

      private function radioOnFootToggle(event:Event) : void
      {
         event.preventDefault();
         if(!this._browse) return;
         this.radioValue("ToggleOnFoot");
         this.radioRefresh();
      }

      private function radioLocalAction(event:Event) : void
      {
         if(event.currentTarget == this.radioResume) event.preventDefault();
         if(this._browse != 2) return;
         if(event.currentTarget == this.radioMode) this.radioValue("NextMode");
         else if(event.currentTarget == this.radioResume) this.radioValue("ToggleResume");
         else if(this.radioRestart.enabled) this.radioValue("Restart");
         this.radioRefresh();
      }

      private function radioFrame(event:Event) : void
      {
         if(!this.stage || !this.visible)
         {
            this._radioOpen = false;
            return;
         }
         var tick:int = getTimer();
         if(this._radioOpen && uint(tick - this._radioTick) < 200) return;
         this._radioTick = tick;
         for(var node:DisplayObject = this.parent; node != null && node != this.stage; node = node.parent)
         {
            if(!node.visible)
            {
               this._radioOpen = false;
               return;
            }
         }
         if(!this._radioOpen)
         {
            this._radioOpen = true;
            this.radioValue("Refresh");
         }
         if(this._radioInitial && !this.radioValue("Loading"))
         {
            this._radioInitial = false;
            if(!this._state && !this.radioValue("State")) this.radioBrowse(int(this.radioValue("Default")));
            else this.radioBrowse(int(this.radioValue("Source")));
         }
         else if(this._browse && this.radioValue("Revision") != this._radioVersion)
         {
            this.radioBrowse(this._browse);
         }
         else this.radioRefresh();
      }

      private function radioRefresh() : void
      {
         var state:int = int(this.radioValue("State"));
         var source:int = int(this.radioValue("Source"));
         var failed:Boolean = this.radioValue("Failed") == 1;
         if(this._browse)
         {
            this.clearBtn.label = this._browse == 2 || state == 3 ? "@stop@" : "@now@";
            this.radioOnFoot.toggled = this.radioValue("PlayOnFoot") == 1;
            if(this._browse == 2)
            {
               this.radioRestart.enabled = source == 2 && (state == 1 || state == 2) && this.radioValue("Index") >= 0;
               var mode:int = int(this.radioValue("LocalMode"));
               var modeName:String = mode == 1 ? "@shuffle@" : mode == 2 ? "@repeat_all@" : mode == 3 ? "@repeat_one@" : "@sequential@";
               var modeIcon:String = mode == 1 ? "eduiplus.radio.ShuffleIcon" : mode == 2 ? "eduiplus.radio.RepeatAllIcon" : mode == 3 ? "eduiplus.radio.RepeatOneIcon" : "eduiplus.radio.InOrderIcon";
               if(this.radioMode.label != modeName) this.radioMode.label = modeName;
               if(this.radioMode.icon != modeIcon) this.radioMode.icon = modeIcon;
               this.radioResume.toggled = this.radioValue("ResumeLocal") == 1;
            }
            var level:String = (this._browse == 2 ? "" : "@volume@ ") + this.radioValue("Volume") + "%";
            if(this.radioLevel.text != level) this.radioLevel.text = level;
            if(!this._radioCount)
            {
               var hint:String = this.radioValue("Loading") ? "@loading@" : this._browse == 1 ? "@empty_network@" : "@empty_local@";
               if(this.radioEmpty.text != hint) this.radioEmpty.text = hint;
            }
            else this.radioRows(source);
         }
         if(this._radioState != state || this._radioFailed != failed)
         {
            this._radioState = state;
            this._radioFailed = failed;
            this.nowPlayingLabel.notranslate = state > 0 || failed;
            this.nowPlayingLabel.html = !state && !failed;
            this.nowPlayingLabel.multiline = !state && !failed;
            this.nowPlayingLabel.autoShrink = state > 0 || failed;
            if(!state)
            {
               this.nowPlayingLabel.text = failed ? "@failed@" : this._newsTitle;
               invalidate(InvalidationType.DATA);
            }
         }
         if(!state) return;
         var title:String = (failed ? "@failed@  " : "") + this.radioText("Now.");
         if(this.nowPlayingLabel.text != title) this.nowPlayingLabel.text = title;
         var label:String = "@connecting@";
         var fraction:Number = 0;
         if(state != 3)
         {
            if(source == 1) label = "@live@";
            else
            {
               var left:Number = Math.max(0,this.radioValue("Remaining"));
               var duration:Number = this.radioValue("Duration");
               label = TimeDisplayUtil.GetTimeLeftString(left);
               fraction = duration > 0 ? Math.max(0,1 - left / duration) : 0;
            }
         }
         var data:Object = this.progressBar.getData();
         var frame:String = state == 2 ? "play" : "playing";
         if(data.iconFrame != frame || data.progress != fraction || this.progressBar.label != label)
         {
            data.icon = "PlayPauseIcon";
            data.iconFrame = frame;
            data.progress = fraction;
            this.progressBar.label = label;
            this.progressBar.setData(data);
            this.progressBar.focusable = false;
            this.playBtn.setData({"icon":"PlayPauseIcon","iconFrame":state == 2 ? "playAlt" : "pauseAlt"});
         }
      }

      private function radioRows(source:int) : void
      {
         var active:int = source == this._browse ? int(this.radioValue("Index")) : -1;
         var visibleRows:Object = this.radioMenu.getVisibleItemRenderers();
         for(var i:int = 0; i < visibleRows.length; i++)
         {
            var button:Button = visibleRows[i] as Button;
            if(!button) continue;
            var row:Object = button.getData();
            if(row.title == null) row.title = this.radioText("Title." + this._browse + "." + row.row + ".");
            button.label = (row.row == active ? ">  " : "") + (row.row + 1) + "    " + row.title + (this._browse == 1 ? "    @live@" : "");
         }
      }
