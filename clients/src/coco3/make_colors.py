#!/usr/bin/env python3
"""Make colors.h: python3 make_colors.py > colors.h

A color is red, green and blue, from 0 to 3 each. That is what the GIME takes for an RGB monitor. On
a TV or a composite monitor the same numbers are other colors, so this also finds the ones there
that are the most like it, by the voltages that XRoar's author measured (src/coco3.c there).

After it is the grey for mono, from 0 to 3."""
from math import cos, pi, sin

COLORS = [
    ("BLACK", "000", 0), ("WHITE", "333", 3), ("PALE", "233", 3), ("GREY", "222", 3),
    ("HEADER", "013", 1), ("QA_HEADER", "310", 1), ("HEADING", "001", 0),
    ("LEFT_ROW", "002", 0), ("LEFT_ROW_2", "001", 0), ("RIGHT_ROW", "000", 0), ("RIGHT_ROW_2", "001", 0),
    ("LIVE", "020", 1), ("FULL", "200", 1), ("PICKED", "320", 3), ("MARKED", "222", 2), ("ABOUT", "012", 1),
]
LEVELS = (0, .46, .736, .92)


def gime(rgb):
    """The bits are RGBRGB, the high ones first"""
    return sum((value >> 1) << (place + 3) | (value & 1) << place
               for place, value in zip((2, 1, 0), rgb))


def composite(number):
    """Y, and two parts of the color"""
    grey = (0, .17, .38, .75)[number >> 4]
    low, high = ((-.21, .38), (0, .58), (.17, .75), (.38, .75))[number >> 4]
    hue = number & 15
    if hue == 0 or number == 63:
        return grey, 0, 0
    angle = 2 * pi * ((hue + (hue >= 12) + 9) % 16) / 16 + 2 * pi * 15 / 1600
    size = (high - low) / 2 / 1.414
    return (high + low) / 2, size * sin(angle), size * cos(angle)


def nearest(rgb):
    red, green, blue = (LEVELS[value] * .75 / .92 for value in rgb)
    light = .299 * red + .587 * green + .114 * blue
    wanted = light, (blue - light) * .492, (red - light) * .877
    return min(range(64), key=lambda number: sum(
        weight * (a - b) ** 2 for weight, a, b in zip((1, 1.5, 1.5), wanted, composite(number))))


if __name__ == "__main__":
    print("/* Made by make_colors.py */")
    print("enum {\n    %s\n};\n" % ",\n    ".join(
        ", ".join(name for name, _, _ in COLORS[at:at + 8]) for at in range(0, len(COLORS), 8)))
    for array, index in ("palettes", 1), ("greys", 2):
        print("static const unsigned char %s[2][%d] = {" % (array, len(COLORS)))
        for name, function in ("for an RGB monitor", gime), ("for a TV", nearest):
            values = [color[index] for color in COLORS]
            if array == "palettes":
                values = [function([int(digit) for digit in rgb]) for rgb in values]
            elif function is gime:
                values = [gime([grey] * 3) for grey in values]
            else:
                values = [grey << 4 for grey in values]
            values = ["0x%02X" % value for value in values]
            print("    /* %s */\n    { %s,\n      %s }," % (
                name, ", ".join(values[:8]), ", ".join(values[8:])))
        print("};")
