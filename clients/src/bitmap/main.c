/* The FujiNet game lobby in proportional type, on a bitmap: the games, and next to them the
   tables of the one that is selected.
   After the text client (../main.c) by Thomas Cherryhomes and Eric Carr. GPL v3, as that is. */
#include <stdlib.h>
#include <string.h>
#include <fujinet-fuji.h>
#include "propfont.h"
#include "input.h"
#include "lobby.h"
#include "screen.h"

/* Frames that a game or table is selected before the network is asked about it, so that going
   past it doesn't take time */
#define SHOW_DELAY      8       /* for what is loaded already: drawing it takes a while too */
#define TABLES_DELAY    15
#define URLS_DELAY      30

#define NOTHING         0xFF

static struct {
    uint8_t count;
    uint8_t top;                /* the first on the screen */
    uint8_t selected;
} lists[2];
#define game            (lists[LEFT].selected)
#define table           (lists[RIGHT].selected)

static uint8_t shown;           /* the game whose tables are in the right list */
static bool about_old;          /* what is selected has changed since it was drawn */
static uint8_t focus;
static uint8_t idle;
static uint8_t urls_of;         /* the table they are for, or NOTHING */
static char line[80];

static char *add(const char *string) {
    return strcat(line, string);
}

static void add_number(uint8_t number) {
    itoa(number, line + strlen(line), 10);
}

static void add_count(unsigned number, const char *what) {
    itoa(number, line + strlen(line), 10);
    add(what);
    if (number != 1)
        add("s");
}

static void add_seats(const Table *t) {
    add_number(t->players);
    add("/");
    add_number(t->seats);
}

/* Colors */

/* Of a game or a table, by how many are playing there. A game has no seats. */
static uint8_t row_style(uint8_t side, uint8_t number, const uint8_t *players,
                         const uint8_t *seats) {
    uint8_t item = lists[side].top + number;
    uint8_t count = lists[side].count;  /* cmoc 0.1.97 compares this wrong where it is */

    if (item < count) {
        if (item == lists[side].selected && (side == LEFT || focus == RIGHT))
            return side == focus ? STYLE_PICKED : STYLE_MARKED;
        if (*players)
            return seats && *players >= *seats ? STYLE_FULL : STYLE_LIVE;
    }
    return number & 1 ? STYLE_ROW2 : STYLE_ROW;
}

static void color_rows(void) {
    const Game *g = games + lists[LEFT].top;
    const Table *t = tables_of(shown) + lists[RIGHT].top;
    uint8_t number;

    for (number = 0; number != ROWS; ++number) {
        restyle(LIST_ZONE + number, row_style(LEFT, number, &g->players, 0),
                row_style(RIGHT, number, &t->players, &t->seats));
        ++g;
        ++t;
    }
}

static void color_about(uint8_t style) {
    restyle(ABOUT_ZONE, style, style);
    restyle(ABOUT_ZONE + 1, style, style);
}

/* What is where */

static void show_header(void) {
    uint8_t i, length, style = qa_mode ? STYLE_QA_HEADER : STYLE_HEADER;
    const char *title = qa_mode ? "QA TEST LOBBY" : TITLE;
    unsigned players = 0, x = pf_text_width(title) + 2 * MARGIN;

    if (x < TOTALS_X)
        x = TOTALS_X;
    restyle(HEADER_ZONE, style, style);
    draw_in(HEADER_ZONE, LEFT);
    clear_lines(0, 0, LINE_BYTES, BAR_HEIGHT);
    text(MARGIN, 2, title, WIDTH);
    if (game_count) {
        for (i = 0; i != game_count; ++i)
            players += games[i].players;
        *line = 0;
        add_count(game_count, " game");
        length = (uint8_t)strlen(line);
        add(", ");
        add_count(players, " player");
        if (pf_text_width(line) + pf_text_width(username) > WIDTH - x - 2 * MARGIN)
            line[length] = 0;
        text(x, 2, line, WIDTH);
    }
    text_right(WIDTH - MARGIN, 2, username);
}

static void show_keys(void) {
    key(0, 0);
    if (lists[focus].count)
        key(" " SELECT_KEY " ", focus == LEFT ? "tables" : "play");
    key(" " BACK_KEY " ", focus == LEFT ? "exit" : "games");
    key(" M ", mono ? "color" : "mono");
    key(" R ", "refresh");
    key(" Q ", qa_mode ? "live" : "QA");
    key(" C ", "name");
}

static void show_row(uint8_t side, uint8_t number) {
    uint8_t item = lists[side].top + number;
    const Game *g;
    const Table *t;

    *line = 0;
    if (side == LEFT) {
        g = games + item;
        if (g->players)
            add_number(g->players);
        row(LEFT, number, g->name, line);
    } else {
        t = tables_of(shown) + item;
        add_seats(t);
        row(RIGHT, number, t->name, line);
        seats(number, t->players, t->seats);
    }
}

static void show_list(uint8_t side) {
    uint8_t number, count = lists[side].count;

    if (count > ROWS)
        count = ROWS;
    for (number = 0; number != count; ++number)
        show_row(side, number);
    clear_rows(side, count);
    scroll_bar(side, lists[side].top, lists[side].count);
}

/* A message in place of a list */
static void show_message(uint8_t side, const char *message) {
    lists[side].count = 0;
    clear_rows(side, 0);
    scroll_bar(side, 0, 0);
    row(side, 0, message, "");
}

static const char *failure(const char *nothing) {
    if (fetch_error == NOTHING_THERE)
        return nothing;
    strcpy(line, "No answer: error ");
    add_number(fetch_error);
    return line;
}

static void about_game(void) {
    const Table *t = tables_of(game);
    unsigned seats = 0, players = 0;
    uint8_t i;

    if (!lists[RIGHT].count) {
        about(0, "", "");
        about(1, "", "");
        return;
    }
    for (i = lists[RIGHT].count; i; --i) {
        seats += t->seats;
        players += t->players;
        ++t;
    }
    *line = 0;
    add_count(lists[RIGHT].count, " table");
    add(", ");
    itoa(players, line + strlen(line), 10);
    add(" of ");
    add_count(seats, " seat");
    about(0, "", add(" taken"));

    /* The server puts those with the most players first */
    t = tables_of(game);
    if (t->players) {
        *line = 0;
        add(t->name);
        add("  ");
        add_seats(t);
        about(1, "Busiest: ", line);
    } else {
        about(1, "", "Nobody is playing yet. Be the first!");
    }
}

/* The server's name in line, without the rest of its url */
static void get_host(void) {
    const char *from = strstr(urls.server, "://");
    char *to = line;

    from = from ? from + 3 : (const char *)urls.server;
    while (*from && *from != ':' && *from != '/' && *from != '?')
        *to++ = *from++;
    *to = 0;
}

static void about_table(void) {
    if (urls_of == table) {
        get_host();
        about(0, "Server:  ", line);
        about(1, "Program:  ", client_path());
    } else {
        about(0, "", tables_of(game)[table].name);
        about(1, "", "");
    }
}

static void show_about(void) {
    about_old = false;
    if (focus == LEFT)
        about_game();
    else
        about_table();
}

/* The tables of the selected game, if they are loaded */
static void show_tables(void) {
    shown = game;
    lists[RIGHT].top = table = 0;
    urls_of = NOTHING;
    lists[RIGHT].count = 0;
    if (game_count) {
        heading(RIGHT, games[game].name, "SEATS");
        if (table_count[game] != NOT_LOADED)
            lists[RIGHT].count = table_count[game];
    } else {
        heading(RIGHT, "", "");
    }
    show_list(RIGHT);
    show_about();
    color_rows();
}

static void load_tables(void) {
    bool fine = fetch_tables(game);

    show_tables();
    if (!lists[RIGHT].count) {
        show_message(RIGHT, fine ? "No tables are open." : failure("No tables are open."));
        color_rows();
    }
}

static void load_urls(void) {
    if (fetch_urls(game, tables_of(game) + table)) {
        urls_of = table;
        about_table();
    } else {
        about(1, "", failure("This table has closed. Press R to refresh."));
    }
}

static void set_focus(uint8_t side) {
    focus = side;
    idle = 0;
    color_rows();
    show_keys();
    show_about();
}

/* All of it again from the lobby, with the same game selected if it is still there */
static void load_games(void) {
    uint8_t type = game_count ? games[game].type : 0;
    bool fine;

    focus = LEFT;
    lists[LEFT].top = game = 0;
    fine = fetch_games();
    lists[LEFT].count = game_count;
    while (game < game_count && games[game].type != type)
        ++game;
    if (game == game_count)
        game = 0;
    else if (game >= ROWS)
        lists[LEFT].top = game - ROWS + 1;

    show_header();
    heading(LEFT, "GAMES", "PLAYING");
    if (game_count)
        show_list(LEFT);
    else
        show_message(LEFT, fine || fetch_error == NOTHING_THERE ? "No games." : "No answer.");
    show_tables();
    show_keys();
    if (game_count) {
        load_tables();
    } else {
        about(0, "", fine ? "" : failure(""));
        about(1, "", "Press R to try again.");
    }
    idle = 0;
}

static void move(int8_t by) {
    uint8_t count = lists[focus].count;
    uint8_t *selected = &lists[focus].selected, *top = &lists[focus].top;
    uint8_t old_top = *top;
    bool scrolls;

    if (count < 2)
        return;
    *selected += by;
    if (*selected == NOTHING)
        *selected = count - 1;
    else if (*selected == count)
        *selected = 0;

    if (*selected < *top)
        *top = *selected;
    else if (*selected >= *top + ROWS)
        *top = *selected - ROWS + 1;

    about_old = true;
    scrolls = count > ROWS + 1 && (*top == old_top + 1 || *top + 1 == old_top);
    if (scrolls)
        scroll_rows(focus, by);
    color_rows();
    if (scrolls) {
        show_row(focus, by > 0 ? ROWS - 1 : 0);
        scroll_bar(focus, *top, count);
    } else if (*top != old_top) {
        show_list(focus);
    }
}

/* What move() left for later */
static void catch_up(void) {
    if (!about_old)
        return;
    if (focus == LEFT)
        show_tables();
    else
        show_about();
}

static void wait_for_input(void) {
    do {
        waitvsync();
    } while (get_input() == I_NONE);
}

static void play(void) {
    const char *problem;

    if (urls_of != table)
        load_urls();
    if (urls_of != table)
        return;
    strcpy(line, games[game].name);
    add(", ");
    about(0, "Loading ", add(tables_of(game)[table].name));
    about(1, "", client_path());
    color_about(STYLE_INPUT);
    problem = mount_client(games[game].type);
    if (!problem)
        restart(client_path());
    about(0, "", problem);
    about(1, "", "Press a key.");
    wait_for_input();
    color_about(STYLE_ABOUT);
    about_table();
}

/* In ASCII, which isalnum() doesn't have on a C64 */
static bool is_alnum(char c) {
    return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
}

static void ask_name(void) {
    static char name[NAME_MOST + 2];        /* and the cursor */
    uint8_t length;
    char c = 0;

    strncpy(name, username, NAME_MOST);
    length = (uint8_t)strlen(name);
    color_about(STYLE_INPUT);
    about(1, "", "2 to 8 letters and digits, then " SELECT_KEY);
    for (;;) {
        name[length] = '_';
        name[length + 1] = 0;
        about(0, "What is your name?  ", name);
        c = get_char();
        if (c == CHAR_ENTER && length >= NAME_LEAST) {
            name[length] = 0;
            strcpy(username, name);
            save_username();
            break;
        }
        if (c == CHAR_ESCAPE && *username)
            break;
        if (c == CHAR_DELETE) {
            if (length)
                --length;
        } else if (is_alnum(c) && length < NAME_MOST) {
            name[length++] = c;
        }
    }
    color_about(STYLE_ABOUT);
    show_header();
}

static void change_mono(void) {
    mono = !mono;
    set_mono(mono);
    use_font();
    if (!game_count) {
        load_games();
        return;
    }
    show_header();
    heading(LEFT, "GAMES", "PLAYING");
    show_list(LEFT);
    heading(RIGHT, games[game].name, "SEATS");
    show_list(RIGHT);
    if (!lists[RIGHT].count && table_count[game] != NOT_LOADED)
        show_message(RIGHT, "No tables are open.");
    show_keys();
    restyle(HEADING_ZONE, STYLE_HEADING, STYLE_HEADING);
    restyle(KEYS_ZONE, STYLE_KEYS, STYLE_KEYS);
    color_about(STYLE_ABOUT);
    color_rows();
    show_about();
}

static void act(uint8_t input) {
    if (input != I_UP && input != I_DOWN)
        catch_up();
    switch (input) {
        case I_UP:
            move(-1);
            break;
        case I_DOWN:
            move(1);
            break;
        case I_SELECT:
            if (focus == RIGHT) {
                play();
                break;
            }
            /* fall through */
        case I_RIGHT:
            if (focus == RIGHT || !game_count)
                break;
            if (table_count[game] == NOT_LOADED)
                load_tables();
            if (lists[RIGHT].count)
                set_focus(RIGHT);
            break;
        case I_BACK:
            if (focus == LEFT) {
                fuji_set_boot_mode(0);      /* CONFIG */
                restart(0);
            }
            /* fall through */
        case I_LEFT:
            if (focus == RIGHT)
                set_focus(LEFT);
            break;
        case I_QA:
            qa_mode = !qa_mode;
            /* fall through */
        case I_REFRESH:
            load_games();
            break;
        case I_NAME:
            ask_name();
            show_about();
            break;
        case I_MONO:
            change_mono();
            break;
#ifdef next_colors
        case I_COLORS:
            next_colors();
            break;
#endif
    }
}

/* Nothing was pressed for a while: get what isn't there yet */
static void rest(void) {
    if (idle != 255)
        ++idle;
    if (idle == SHOW_DELAY)
        catch_up();
    if (focus == LEFT) {
        if (idle == TABLES_DELAY && game_count && table_count[game] == NOT_LOADED)
            load_tables();
    } else if (idle == URLS_DELAY && urls_of != table) {
        load_urls();
    }
}

void main(void) {
    uint8_t input;

    screen_on();
    use_font();
    pf_set_mode(PF_COPY);
    restyle(HEADING_ZONE, STYLE_HEADING, STYLE_HEADING);
    restyle(KEYS_ZONE, STYLE_KEYS, STYLE_KEYS);
    color_about(STYLE_ABOUT);
    color_rows();

    load_username();
    show_header();
    if (!*username)
        ask_name();
    about(0, "Welcome, ", username);
    about(1, "", "Asking the lobby what is on...");
    load_games();

    for (;;) {
        waitvsync();
        input = get_input();
        if (input == I_NONE) {
            rest();
        } else {
            idle = 0;
            act(input);
        }
    }
}
