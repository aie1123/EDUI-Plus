"""Run against local A and B RGBA8 captures. Requires Pillow. No game files are changed."""
from pathlib import Path
import subprocess
import sys
import tempfile

from PIL import Image


def replay(image, extra_pitch=0):
    w, h = image.size
    pitch = w * 4 + extra_pitch
    with tempfile.TemporaryDirectory() as directory:
        path = Path(directory) / f"test_c0001_{w}x{h}_f27_pitch{pitch}.raw"
        path.write_bytes(image.tobytes("raw", "RGBA", pitch))
        output = subprocess.check_output([exe, path], text=True).strip().split("  ", 1)[1]
    status, _, rest = output.partition(" filters=")
    if not rest:
        return status, []
    fields = rest.replace(" search=", " ").replace(" label=", " ").split()
    return status, [tuple(map(int, field.split(","))) for field in fields]


def check(frame, expected):
    layouts = []
    # Fixture coordinates only. The recognizer receives no display settings.
    for w, h, left, top in [
        (2048, 1173, 0, 0), (1024, 587, 0, 0), (1536, 880, 50, 17),
        (1280, 960, 13, 15), (1920, 1080, 0, 0), (2560, 1440, 0, 0),
        (3440, 1440, 0, 0), (3840, 2160, 0, 0), (5120, 1440, 0, 0),
    ]:
        canvas = Image.new("RGBA", (w + left * 2, h + top * 2))
        canvas.paste(frame.resize((w, h), Image.Resampling.BILINEAR), (left, top))
        state, boxes = replay(canvas, 44)
        assert state == expected, (w, h, state, expected)
        filters, search, label = boxes
        sx, sy = w / frame.width, h / frame.height
        assert filters[0] == search[0] and filters[2:] == search[2:]
        assert abs(filters[0] - left - sx * 27) <= 1 and abs(filters[1] - top - sy * 336) <= 1
        assert abs(search[1] - filters[1] - sy * 165) <= 1
        assert filters[1] + filters[3] < label[1] < label[1] + label[3] < search[1]
        print(w, h, state, search)
        layouts.append(boxes)
    return layouts


if __name__ == "__main__":
    exe, a, b = sys.argv[1:]
    normal, focused = [Image.frombytes("RGBA", (2048, 1173), Path(f).read_bytes()) for f in (a, b)]
    assert check(normal, "Navigation") == check(focused, "Navigation / Set Filters focused")
    assert replay(normal)[1] == replay(focused)[1]
    for area in [(30, 550, 32, 553), (37, 470, 39, 472), (76, 355, 159, 423),
                 (5, 32, 1010, 99), (25, 1040, 206, 1153)]:
        altered = normal.copy()
        altered.paste((0, 0, 0, 255) if area[1] in (550, 470) else (0, 0, 0, 0), area)
        assert replay(altered) == ("Unknown", []), area
    assert replay(Image.new("RGBA", normal.size)) == ("Unknown", [])
    # Move the lower native map button. SEARCH must move by exactly the same delta.
    moved = normal.copy()
    moved.paste((0, 0, 0, 0), (25, 1000, 206, 1153))
    moved.paste(normal.crop((25, 1000, 206, 1153)), (25, 994))
    assert replay(moved)[1][1][1] == 495
    print("Panel layout checks passed")
