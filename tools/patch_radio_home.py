"""Attach the EDUI radio to the existing cockpit home player."""
from pathlib import Path

HOME = Path(__file__).resolve().parents[1] / "src/features/radio/radio_home.as.inc"


def patch_home(source: str, labels: dict) -> str:
    if "EDUI-Plus.Radio." in source:
        raise ValueError("AudioPlayer already includes the radio")

    def edit(old, new):
        nonlocal source
        if source.count(old) != 1:
            raise ValueError(f"Expected one AudioPlayer anchor {old!r}")
        source = source.replace(old, new, 1)

    extra = HOME.read_text(encoding="utf-8")
    for key in ("live", "connecting"):
        extra = extra.replace(f"@{key}@", labels[key])

    edit("   import flash.events.Event;", """   import flash.display.DisplayObject;
   import flash.events.Event;
   import flash.utils.getTimer;""")
    init = "         this._dataHelper.forceGetValueAll();"
    edit(init, init + """
         this._radioReady = true;
         this.addEventListener(Event.ENTER_FRAME,this.radioFrame);""")
    anchor = "      private function validateProgressBar() : void\n      {"
    edit(anchor, extra + "\n" + anchor + """
         if(this._radioState)
         {
            return;
         }""")
    # The stock DataHelper synchronously sends an initial state, not a play event.
    edit("         this._state = param1;", """         if(this._radioReady && this._state != param1 &&
            param1 == AudioPlayerData.eAudioGalnetState_Playing)
         {
            this.radioAction("Stop");
            if(this._radioState)
            {
               this.radioMode(0);
            }
         }
         this._state = param1;""")
    edit('         this.nowPlayingLabel.text = param1 || "";', """         this._nativeTitle = param1 || "";
         if(!this._radioState)
         {
            this.nowPlayingLabel.text = this._nativeTitle;
         }""")
    for op, event in (("Toggle", "PLAY_PAUSE_TOGGLE"), ("Prev", "ON_PREVIOUS"), ("Next", "ON_NEXT")):
        send = f"         UIApplication.communicationManager.SendEventToGame(AudioPlayerData.EVENT_{event});"
        edit(send, f'         if(this.radioAction("{op}"))\n         {{\n            return;\n         }}\n' + send)
    return source
