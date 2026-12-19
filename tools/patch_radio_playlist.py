"""Extend the existing AudioPanel without modifying GalNet's collection or renderer."""
from pathlib import Path
import re
from radio_mode_icons import icon_scripts

RADIO = Path(__file__).resolve().parents[1] / "src/features/radio"


def patch_playlist(source: str, labels: dict) -> str:
    if "EDUI-Plus.Radio." in source:
        raise ValueError("AudioPanel already includes the radio")

    def edit(old, new):
        nonlocal source
        if source.count(old) != 1:
            raise ValueError(f"Expected one AudioPanel anchor {old!r}")
        source = source.replace(old, new, 1)

    def after(anchor, extra):
        edit(anchor, anchor + "\n" + extra)

    def guard(method, code):
        after("      private function " + method + " : void\n      {", "         " + code)

    after("   import core.components.Button;", """   import core.components.HBox;
   import core.components.Spacer;
   import core.style.ButtonLayoutOrder;
   import core.dataStructures.ArrayCollection;
   import core.events.ButtonInputEvent;
   import core.focus.FocusManager;
   import core.input.InputButton;
   import flash.display.DisplayObject;
   import flash.utils.getTimer;""")
    # The spacer and the auto-remove row remain at the bottom of the original VBox.
    edit('<Spacer height="8"/>', '<Spacer id="radioActionGap" height="8" focusable="false"/>')
    edit('<HBox height="auto" verticalAlign=', '<HBox id="radioAutoRow" height="auto" verticalAlign=')
    anchor = '<Button id="clearBtn" label="$INT_PANEL_audio_clear_playlist;" width="100%"/>'
    # Match AudioPanel's title row. Box navigation considers the heading
    # container itself even when all its contents are decorative.
    edit(anchor, """<HBox height="auto" width="100%" style.spacing="3">
                                """ + anchor + """
                                <Button id="radioRestart" label="@restart@" width="100%" visible="false" includeInLayout="false"/>
                            </HBox>
                            <VBox id="radioSources" width="100%" height="auto" style.spacing="2">
                                <HBox width="100%" height="24" focusable="false" verticalAlign={Align.CENTER} style.spacing="10">
                                    <Label text="@source@" style.textStyle="paragraphTextSmallMinor" width="auto"/>
                                    <HRule width="100%" style.fillAlpha="0.33"/>
                                </HBox>
                                <Button id="radioNews" icon="GalnetNewsIcon" label="@galnet@" style="radioSourceBtn" style.iconPaddingLeft="5" style.iconPaddingRight="5" width="100%" height="36"/>
                                <Button id="radioWeb" icon="AudioIcon" label="@network@" style="radioSourceBtn" style.iconPaddingLeft="1" style.iconPaddingRight="1" width="100%" height="36"/>
                                <Button id="radioFiles" icon="PlayPauseIcon" label="@local@" style="radioSourceBtn" style.iconPaddingLeft="6" style.iconPaddingRight="6" width="100%" height="36"/>
                                <HBox id="radioPlaybackHeading" width="100%" height="24" focusable="false" verticalAlign={Align.CENTER} style.spacing="10" visible="false" includeInLayout="false">
                                    <Label text="@playback@" style.textStyle="paragraphTextSmallMinor" width="auto"/>
                                    <HRule width="100%" style.fillAlpha="0.33"/>
                                </HBox>
                                <HBox id="radioVolume" height="36" width="100%" style.spacing="3">
                                    <Label id="radioVolumeCaption" text="@volume@" style="radioSettingCaption" width="90" height="100%" autoShrink="true" multiline="false" visible="false" includeInLayout="false"/>
                                    <Button id="radioMinus" label="-" width="36" height="100%"/>
                                    <Label id="radioLevel" style.textStyle="paragraphTextSmall" style.hAlign={Align.CENTER} style.labelVAlign={Align.CENTER} width="100%" height="100%"/>
                                    <Button id="radioPlus" label="+" width="36" height="100%"/>
                                </HBox>
                                <VBox id="radioLocalOptions" height="auto" width="100%" style.spacing="3" visible="false" includeInLayout="false">
                                    <HBox height="36" width="100%" style.spacing="3">
                                        <Label id="radioModeCaption" text="@mode@" style="radioSettingCaption" width="90" height="100%" autoShrink="true" multiline="false"/>
                                        <Button id="radioMode" label="@sequential@" icon="eduiplus.radio.InOrderIcon" width="100%" height="100%" style="radioModeBtn"/>
                                    </HBox>
                                    <HBox height="32" width="100%" style.spacing="3">
                                        <Label text="@resume@" style="radioSettingCaption" width="100%" height="100%" autoShrink="true" multiline="false"/>
                                        <CheckBox id="radioResume" width="36" height="100%"/>
                                    </HBox>
                                </VBox>
                                <HBox id="radioOnFootRow" height="32" width="100%" style.spacing="3" visible="false" includeInLayout="false">
                                    <Label text="@on_foot@" style="radioSettingCaption" width="100%" height="100%" autoShrink="true" multiline="false"/>
                                    <CheckBox id="radioOnFoot" width="36" height="100%"/>
                                </HBox>
                            </VBox>""")
    after('<VMenu id="menu" width="100%" height="100%"/>',
          """                        <VMenu id="radioMenu" width="100%" height="100%" visible="false" includeInLayout="false"/>
                        <Label id="radioEmpty" style.multiline="true" style.textStyle="paragraphTextMinor" height="100%" width="100%" style.labelVAlign={Align.CENTER} style.hAlign={Align.CENTER} visible="false" includeInLayout="false"/>""")
    anchor = "         var _loc1_:XML = <AudioPanel>"
    # ButtonSkin anchors a fixed-height icon box to the top of its row. Center
    # within the full row instead. Keep the label origin at 36 (34 + 2).
    # AudioIcon has more whitespace in its symbol than the other two icons.
    edit(anchor, """         StyleManager.instance.setStyles("radioSourceBtn","iconWidth",34,"iconHeight","100%","iconHAlign",Align.CENTER,"iconVAlign",Align.CENTER,"labelPaddingLeft",2,"labelHAlign",Align.LEFT,"labelTextStyle","paragraphTextSmall","noTranslate",true);
         StyleManager.instance.setStyles("radioSettingCaption","textStyle","paragraphTextSmall","hAlign",Align.LEFT,"labelVAlign",Align.CENTER,"paddingLeft",4);
         StyleManager.instance.setStyles("radioModeBtn","layoutOrder",ButtonLayoutOrder.LABEL_FIRST,"iconWidth",36,"iconHeight","100%","iconPaddingLeft",6,"iconPaddingRight",6,"iconVAlign",Align.CENTER,"labelHAlign",Align.CENTER,"labelTextStyle","paragraphTextSmall","labelPaddingLeft",4,"labelPaddingRight",0,"noTranslate",true);
         StyleManager.instance.setStyles("radioTrackBtn","labelHAlign",Align.LEFT,"labelPaddingLeft",12,"noTranslate",true,"html",false);
""" + anchor)
    after("         this.playlistChangeHandler(null);", "         this.radioInit();")
    guard("playlistChangeHandler(param1:CollectionEvent)", "if(this._browse > 0) return;")
    guard("validateProgressBar()", "if(this._radioState > 0) return;")
    guard("onCurrentlyTitleChanged(param1:String)", """this._newsTitle = param1 || " ";
         if(this._radioState > 0 || this._radioFailed) return;""")
    for kind, command in (("Play", "Toggle"), ("Prev", "Prev"), ("Next", "Next")):
        guard(f"select{kind}Handler(param1:Event)", f'if(this.radioTransport("{command}")) return;')
    guard("selectClearHandler(param1:Event)", "if(this.radioAuxiliary()) return;")
    guard("onAutoRemoveToggle(param1:Event)", "if(this._browse > 0) return;")
    anchor = "      public function AudioPanel()"
    edit(anchor, (RADIO / "radio_playlist.as.inc").read_text(encoding="utf-8") + "\n\n" + anchor)
    return re.sub(r"@([a-z_]+)@", lambda match: labels[match[1]], source) + "\n" + icon_scripts()
