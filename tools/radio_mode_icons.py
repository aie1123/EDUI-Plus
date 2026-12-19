"""Original vector symbols for the native mode button's Asset slot."""

# 24 x 22 design grid. The two repeat modes share the same return arrows.
_turn = [(0, 13), (0, 6.5), (4, 2.5), (17, 2.5), (17, 0), (24, 4),
         (17, 8), (17, 5.5), (5, 5.5), (3, 7.5), (3, 13)]
_repeat = [_turn, [(24 - x, 22 - y) for x, y in _turn]]
_one = [(9, 8.5), (11.5, 7), (13.5, 7), (13.5, 15), (11, 15), (11, 10), (9, 11)]

ICONS = {
    # Asset centers the 18-unit drawing by height, so start at y=0.
    "InOrderIcon": [
        [(0, y), (14, y), (14, y + 3), (0, y + 3)] for y in (0, 7.5, 15)
    ] + [[(17, 3.5), (24, 9), (17, 14.5)]],
    # Leave a gap in the rising path where the two shuffle arrows cross.
    "ShuffleIcon": [
        [(0, 3.5), (6, 3.5), (15, 15.5), (18, 15.5), (18, 12), (24, 17),
         (18, 22), (18, 18.5), (13.5, 18.5), (4.5, 6.5), (0, 6.5)],
        [(0, 15.5), (4.5, 15.5), (6.75, 12.5), (8.75, 15), (6, 18.5), (0, 18.5)],
        [(11, 7), (13.5, 3.5), (18, 3.5), (18, 0), (24, 5), (18, 10),
         (18, 6.5), (15, 6.5), (13, 9.5)],
    ],
    "RepeatAllIcon": _repeat,
    "RepeatOneIcon": [*_repeat, _one],
}


def icon_scripts():
    # Compile the public linkage classes with AudioPanel. ButtonSkin resolves
    # them just like stock symbols and supplies scaling and the focus tint.
    scripts = []
    for name, paths in ICONS.items():
        commands = []
        for path in paths:
            x, y = path[0]
            commands.append(f"graphics.beginFill(0xFF6600);\n         graphics.moveTo({x},{y});")
            commands.extend(f"graphics.lineTo({x},{y});" for x, y in path[1:])
            commands.append("graphics.endFill();")
        drawing = "\n         ".join(commands)
        scripts.append(f"""package eduiplus.radio
{{
   import flash.display.Sprite;
   public class {name} extends Sprite
   {{
      public function {name}()
      {{
         super();
         {drawing}
      }}
   }}
}}""")
    return "\n".join(scripts)
