/* The lobby server: its games, their tables, and joining one */
#ifndef LOBBY_H
#define LOBBY_H

#include <stdbool.h>
#include <stdint.h>

#include "platform.h"

#ifndef MAX_GAMES
#define MAX_GAMES       64
#endif
#define MAX_TABLES      32      /* of one game */
#define NOT_LOADED      0xFF

/* As the server sends them with bin=1: see server/README.md */
typedef struct {
    uint8_t type;               /* the app key it finds its server's url in */
    char name[17];
    uint8_t players;
} Game;

typedef struct {
    uint8_t id;
    char name[33];
    uint8_t seats;
    uint8_t players;
} Table;

typedef struct {
    char server[65];
    char client[65];
} Urls;

extern Game games[MAX_GAMES];
extern uint8_t game_count;
extern uint8_t table_count[MAX_GAMES];  /* NOT_LOADED until fetch_tables */
extern Urls urls;
extern uint8_t qa_mode;                 /* use the lobby for games that are being tested */

/* Why the last fetch failed: the FujiNet's error number */
#define NOTHING_THERE   170             /* there are none for this machine */
extern uint8_t fetch_error;

/* These wait for the network, and return false if it failed. fetch_games forgets all tables. */
bool fetch_games(void);
bool fetch_tables(uint8_t game);
bool fetch_urls(uint8_t game, const Table *table);

Table *tables_of(uint8_t game);

/* urls.client without its protocol, which is always TNFS */
const char *client_path(void);

/* Mount the client in urls and give it the server's url. Returns what went wrong, or 0. */
const char *mount_client(uint8_t type);

#define NAME_LEAST      2
#define NAME_MOST       8
extern char username[66];
void load_username(void);
void save_username(void);

#endif
