      private var _radioState:int = 0;
      private var _radioTick:int = -250;
      private var _radioReady:Boolean = false;
      private var _nativeTitle:String = "";

      private function radioValue(op:String) : Number
      {
         return Number(UIApplication.communicationManager.GetGenericParam("EDUI-Plus.Radio." + op));
      }

      private function radioState() : int
      {
         if(this.radioValue("Version") != 1)
         {
            return 0;
         }
         var value:int = int(this.radioValue("State"));
         return value > 0 && value <= 3 ? value : 0;
      }

      private function radioAction(op:String) : Boolean
      {
         if(!this.radioState())
         {
            return false;
         }
         this.radioValue(op);
         this._radioTick = -250;
         return true;
      }

      private function radioTitle() : String
      {
         var title:String = "";
         for(var i:int = 0; i < 34; i++)
         {
            var block:Number = this.radioValue("Now." + i);
            for(var j:int = 0; j < 3; j++)
            {
               var unit:int = int(block % 65536);
               if(!unit || title.length == 100)
               {
                  return title;
               }
               if(title.length == 99 && unit >= 55296 && unit <= 56319)
               {
                  return title;
               }
               title += String.fromCharCode(unit);
               block = Math.floor(block / 65536);
            }
         }
         return title;
      }

      private function radioMode(state:int) : void
      {
         this._radioState = state;
         this.nowPlayingLabel.notranslate = state > 0;
         this.nowPlayingLabel.html = state == 0;
         this.nowPlayingLabel.multiline = state == 0;
         this.nowPlayingLabel.autoShrink = state > 0;
         if(!state)
         {
            this.nowPlayingLabel.text = this._nativeTitle;
            invalidate(InvalidationType.DATA);
         }
      }

      private function radioFrame(event:Event) : void
      {
         var tick:int = getTimer();
         if(uint(tick - this._radioTick) < 250)
         {
            return;
         }
         this._radioTick = tick;
         if(!this.stage)
         {
            return;
         }
         for(var node:DisplayObject = this; node != null && node != this.stage; node = node.parent)
         {
            if(!node.visible)
            {
               return;
            }
         }
         var state:int = this.radioState();
         if(this._radioState != state)
         {
            this.radioMode(state);
         }
         if(!state)
         {
            return;
         }
         var title:String = this.radioTitle();
         if(this.nowPlayingLabel.text != title)
         {
            this.nowPlayingLabel.text = title;
         }
         var label:String = "@connecting@";
         var fraction:Number = 0;
         if(state != 3)
         {
            if(this.radioValue("Source") == 1)
            {
               label = "@live@";
            }
            else
            {
               var left:Number = Math.max(0,this.radioValue("Remaining"));
               var duration:Number = this.radioValue("Duration");
               label = TimeDisplayUtil.GetTimeLeftString(left);
               fraction = duration > 0 ? Math.max(0,1 - left / duration) : 0;
            }
         }
         var data:Object = this.playBtn.getData();
         var frame:String = state == 2 ? "play" : "playing";
         if(data.iconFrame != frame || data.progress != fraction || this.playBtn.label != label)
         {
            data.icon = "PlayPauseIcon";
            data.iconFrame = frame;
            data.progress = fraction;
            this.playBtn.label = label;
            this.playBtn.setData(data);
         }
      }
