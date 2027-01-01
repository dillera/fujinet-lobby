#!/usr/bin/env python3
"""Make a font for composite monitors and TVs: mono.py IN.pf OUT.pf

Two pixels are as long as NTSC's color signal takes for a cycle, so a stroke of one pixel looks like
color, whatever its own color is. One of two pixels has none, nor has any other even number. So here
all strokes, from left to right, get an even length. Letters become a pixel wider."""
import sys


def unpack(font):
    """First character, ascent, and each glyph's rows of pixels"""
    height, first, count, ascent = font[0] & 127, *font[1:4]
    head, columns = (5, count + font[4]) if font[0] & 128 else (4, count)
    widths, rows = font[head:head + columns], font[head + columns:]
    glyphs = []
    for column in range(count):
        pixels = [[] for _ in range(height)]
        while True:
            width = widths[column]
            for row in range(height):
                byte = rows[row * columns + column]
                pixels[row] += [byte >> 7 - bit & 1 for bit in range(min(width, 8))]
            if width < 128:
                break
            column = count + width - 136
        glyphs.append(pixels)
    return first, ascent, glyphs


def pack(first, ascent, glyphs):
    """The font as bytes, 8 pixels to a piece"""
    height = len(glyphs[0])
    widths, more_widths = [], []
    rows, more_rows = [[] for _ in range(height)], [[] for _ in range(height)]
    for pixels in glyphs:
        width = len(pixels[0])
        pieces = max(1, (width + 7) // 8)
        sizes = [136 + len(more_widths) + piece for piece in range(pieces - 1)]
        sizes.append(width - 8 * (pieces - 1))
        widths.append(sizes[0])
        more_widths += sizes[1:]
        for row in range(height):
            data = [sum(pixel << 7 - bit for bit, pixel in enumerate(pixels[row][at:at + 8]))
                    for at in range(0, 8 * pieces, 8)]
            rows[row].append(data[0])
            more_rows[row] += data[1:]
    extra = len(more_widths)
    head = [height | (128 if extra else 0), first, len(glyphs), ascent] + [extra] * bool(extra)
    return bytes(head + widths + more_widths + sum((a + b for a, b in zip(rows, more_rows)), []))


def even(row):
    row = row + [0]
    at = 0
    while at < len(row):
        end = at
        while end < len(row) and row[end]:
            end += 1
        if (end - at) % 2:
            row[end] = 1
            end += 1
        at = max(end, at + 1)
    return row


if __name__ == '__main__':
    with open(sys.argv[1], 'rb') as source:
        data = source.read()
    first, ascent, glyphs = unpack(data)
    assert pack(first, ascent, glyphs) == data
    # The space stays as it is
    glyphs = [[even(row) for row in rows] if any(map(any, rows)) else rows for rows in glyphs]
    with open(sys.argv[2], 'wb') as target:
        target.write(pack(first, ascent, glyphs))
