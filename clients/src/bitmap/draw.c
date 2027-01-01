#include <string.h>
#include "propfont.h"
#include "screen.h"

#define GAP             4       /* between a name and what is next to it */
#define ASCENT          8       /* of the tallest font, Helvetica: the others begin lower */
#define KEYS_TEXT       (KEYS_TOP + KEYS_HEIGHT - ROW_HEIGHT)
#define MOST_SEATS      8       /* to draw */
#define SEAT_WIDTH      7
#define LABEL_GAP       2       /* from a key to what it does */
#ifdef HOURGLASS
#define KEYS_END        (WIDTH - 8)
#else
#define KEYS_END        (WIDTH - 16)
#endif
#define ELLIPSIS        "..."
#define LIST_LINES      (ROWS * ROW_HEIGHT - 1)

/* in cc65/scroll.s and cmoc/scroll.asm */
#ifndef __CC65__
#define __fastcall__
#endif
void __fastcall__ copy_lines(unsigned char to, unsigned char from, unsigned char lines,
                             unsigned char column, unsigned char bytes);

static const unsigned char columns[2] = { 0, SPLIT_BYTE };
static const unsigned char widths[2] = { SPLIT_BYTE, LINE_BYTES - SPLIT_BYTE };
static const int starts[2] = { MARGIN, SPLIT + MARGIN };
static const int ends[2] = { SPLIT - 8, WIDTH - 8 };      /* the scroll bars' */
static const unsigned char bars[2] = { BAR_LEFT, BAR_RIGHT };
static const unsigned char no_bars[2] = { NO_BAR_LEFT, NO_BAR_RIGHT };

unsigned char mono;

static const unsigned char *current;    /* font */
static unsigned char drop;              /* lines from the top of Helvetica to that of this one */
static unsigned char count_width;       /* of "8/8", and a space */
static unsigned char rows_used[2];     /* the others are empty already */
static unsigned char bar_first[2], bar_last[2];
static int key_x;
static int name_end;            /* of the last text() */

void use_font(void) {
    if (mono)
        current = font_bold;
    else
        current = font;
    pf_set_font(current);
    drop = ASCENT - current[FONT_ASCENT];
    count_width = (unsigned char)pf_text_width("8/8") + 4;
}

static void put(int x, unsigned char y, const char *string) {
    pf_draw(x, y + drop, string);
}

#if COLUMN_STEP == 1
void fill_lines(unsigned char column, unsigned char top, unsigned char bytes, unsigned char lines,
                unsigned char value) {
    for (; lines; --lines) {
        memset(pf_line(top) + column, value, bytes);
        ++top;
    }
}
#endif

void clear_lines(unsigned char column, unsigned char top, unsigned char bytes,
                 unsigned char lines) {
    fill_lines(column, top, bytes, lines, PAPER);
}

void text(int x, unsigned char y, const char *string, unsigned room) {
    static char cut[66];
    unsigned char length;

    if (pf_text_width(string) > room) {
        strncpy(cut, string, sizeof cut - sizeof ELLIPSIS);
        length = (unsigned char)strlen(cut);
        do {
            strcpy(cut + --length, ELLIPSIS);
        } while (length && pf_text_width(cut) > room);
        string = cut;
    }
    put(x, y, string);
    name_end = x + pf_text_width(string);
}

void text_right(int end, unsigned char y, const char *string) {
    put(end - pf_text_width(string), y, string);
}

void key(const char *name, const char *does) {
    unsigned char width;

    draw_in(KEYS_ZONE, LEFT);
    if (!name) {
        clear_lines(0, KEYS_TOP, LINE_BYTES, KEYS_HEIGHT);
        key_x = MARGIN;
        return;
    }
    width = (unsigned char)(pf_text_width(name) + 1) & 0xFE;    /* even, for mono */
    if (key_x + width + LABEL_GAP + pf_text_width(does) > KEYS_END)
        return;
    pf_set_mode(PF_INVERT);
    /* The keycap is a line higher than Helvetica. That takes two lines of spaces. */
    pf_set_clip(key_x, KEYS_TOP, key_x + width, KEYS_TEXT + ROW_HEIGHT - 1);
    pf_draw(key_x, KEYS_TEXT - 1, "                    ");
    pf_draw(key_x, KEYS_TEXT + 2, "                    ");
    put(key_x, KEYS_TEXT, name);
    pf_set_clip(0, 0, WIDTH, PF_SCREEN_HEIGHT);
    pf_set_mode(PF_COPY);
    key_x += width + LABEL_GAP;
    put(key_x, KEYS_TEXT, does);
    key_x += pf_text_width(does) + KEY_GAP;
}

/* A name on the left and a count on the right */
static void pair(unsigned char side, unsigned char zone, unsigned char y, const char *name,
                 const char *count) {
    int start = starts[side], end = ends[side];

    draw_in(zone, side);
    clear_lines(columns[side], y, widths[side] - 1, ROW_HEIGHT);
    text_right(end, y + 1, count);
    text(start, y + 1, name, end - start - GAP - pf_text_width(count));
}

void row(unsigned char side, unsigned char number, const char *name, const char *count) {
    pair(side, LIST_ZONE + number, LIST_TOP + number * ROW_HEIGHT, name, count);
    if (number >= rows_used[side])
        rows_used[side] = number + 1;
}

void heading(unsigned char side, const char *name, const char *count) {
    pair(side, HEADING_ZONE, HEADING_TOP, name, count);
}

void seats(unsigned char number, unsigned char taken, unsigned char all) {
    static char shown[MOST_SEATS + 1];
    int x = ends[RIGHT] - count_width - all * SEAT_WIDTH;

    /* Only next to a name that leaves room, and after row() */
    if (all > MOST_SEATS || x < name_end + GAP)
        return;
    memset(shown, '0', all);
    memset(shown, '1', taken < all ? taken : all);
    shown[all] = 0;
    pf_set_font(font_seats);
    pf_draw(x, LIST_TOP + number * ROW_HEIGHT + 2, shown);
    pf_set_font(current);
}

void clear_rows(unsigned char side, unsigned char from) {
    while (rows_used[side] > from) {
        --rows_used[side];
        draw_in(LIST_ZONE + rows_used[side], side);
        clear_lines(columns[side], LIST_TOP + rows_used[side] * ROW_HEIGHT, widths[side] - 1,
                    ROW_HEIGHT);
    }
}

void scroll_rows(unsigned char side, signed char by) {
    unsigned char upper = LIST_TOP, lower = LIST_TOP + ROW_HEIGHT;

    copy_lines(by > 0 ? upper : lower, by > 0 ? lower : upper, (ROWS - 1) * ROW_HEIGHT,
               columns[side], widths[side] - 1);
    styles_scrolled(side, by);
}

/* Which part of the list is on the screen, if not all of it is */
void scroll_bar(unsigned char side, unsigned char top, unsigned char count) {
    unsigned char column = columns[side] + widths[side] - 1;
    unsigned char first = 0, last = 0, line;

    if (count > ROWS) {
        first = (unsigned char)((unsigned)LIST_LINES * top / count);
        last = (unsigned char)((unsigned)LIST_LINES * (top + ROWS) / count);
    }
    if (first == bar_first[side] && last == bar_last[side])
        return;
    bar_first[side] = first;
    bar_last[side] = last;
    for (line = 0; line != LIST_LINES; ++line)
        pf_line(LIST_TOP + line)[column * COLUMN_STEP] =
            line >= first && line < last ? bars[side] : no_bars[side];
    bar_changed(side);
}

void about(unsigned char line, const char *label, const char *string) {
    unsigned char y = ABOUT_TOP + line * ROW_HEIGHT;
    unsigned char width = (unsigned char)pf_text_width(label);

    draw_in(ABOUT_ZONE + line, LEFT);
    clear_lines(0, y, LINE_BYTES, ROW_HEIGHT);
    put(MARGIN, y + 1, label);
    text(MARGIN + width, y + 1, string, WIDTH - 2 * MARGIN - width);
}

#ifdef HOURGLASS
#define BUSY_LINES      9

void draw_hourglass(unsigned char on) {
    /* The same from left to right, so the order of the pixels doesn't matter */
    static const unsigned char hourglass[BUSY_LINES] = {
        0x7F, 0x22, 0x3E, 0x1C, 0x08, 0x14, 0x2A, 0x3E, 0x7F
    };
    unsigned char line;

    draw_in(KEYS_ZONE, LEFT);
    for (line = 0; line != BUSY_LINES; ++line)
        pf_line(KEYS_TOP + 2 + line)[(LINE_BYTES - 1) * COLUMN_STEP] = on ? hourglass[line] : 0;
}
#endif
