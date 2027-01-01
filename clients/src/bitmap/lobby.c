#include <stdlib.h>
#include <string.h>
#include <fujinet-fuji.h>
#include <fujinet-network.h>
#include "lobby.h"
#include "screen.h"

#define CREATOR_ID      0x0001  /* FUJINET */
#define APP_ID          0x01    /* LOBBY */
#define USERNAME_KEY    0x00    /* the other keys are the games' types, with their server's url */

#ifndef LOBBY_ENDPOINT          /* -DLOBBY_ENDPOINT=... points a test build at another lobby */
#define LOBBY_ENDPOINT  "N:https://lobby.fujinet.online/games"
#endif
#ifndef LOBBY_QA_ENDPOINT
#define LOBBY_QA_ENDPOINT "N:https://qalobby.fujinet.online/games"
#endif

#define HOST_SLOTS      8
#ifndef DEVICE_SLOTS
#define DEVICE_SLOTS    8
#endif
#define BOOT_SLOT       0
#define TRIES           2

struct header {
    uint8_t count;
    uint8_t reserved[2];
};

Game games[MAX_GAMES];
uint8_t game_count;
uint8_t table_count[MAX_GAMES];
Urls urls;
uint8_t qa_mode;
uint8_t fetch_error;
char username[66];

/* Tables stay here once they are loaded, one game's after another's, until it is full */
static Table pool[POOL];
static uint8_t pool_used;
static uint8_t first_table[MAX_GAMES];

typedef union {                 /* one after the other */
    HostSlot hosts[HOST_SLOTS];
    DeviceSlot devices[DEVICE_SLOTS];
} Slots;
#ifdef SPARE_MEMORY
#define slots           (*(Slots *)SPARE_MEMORY)
#define url             ((char *)SPARE_MEMORY + sizeof(Slots))
#else
static Slots slots;
static char url[128];
#endif

static void add_number(const char *before, uint8_t number) {
    strcat(url, before);
    itoa(number, url + strlen(url), 10);
}

static void start_url(void) {
    strcpy(url, qa_mode ? LOBBY_QA_ENDPOINT : LOBBY_ENDPOINT);
}

static void finish_url(uint8_t most) {
    strcat(url, "?bin=1&platform=" LOBBY_PLATFORM);
    if (most)
        add_number("&pagesize=", most);
}

/* Open url and read the first bytes of the answer. It stays open only if that went well. */
static bool open_url(void *to, uint16_t size) {
    uint8_t tries;

    busy(1);
#ifdef encode_url
    encode_url(url);
#endif
    for (tries = TRIES; tries; --tries) {
        if (network_open(url, OPEN_MODE_HTTP_GET_H, OPEN_TRANS_NONE) == FN_ERR_OK
                && network_read(url, to, size) == (int16_t)size)
            return true;
        fetch_error = fn_network_error;
        network_close(url);
        if (fetch_error == NOTHING_THERE)
            break;
    }
    busy(0);
    return false;
}

static void close_url(void) {
    network_close(url);
    busy(0);
}

/* The records after the header. Returns how many there were. */
static uint8_t read_records(void *to, uint8_t count, uint8_t size) {
    int16_t length = network_read(url, to, (uint16_t)count * size);

    close_url();
    if (length <= 0)
        return 0;
    return (uint8_t)((uint16_t)length / size);
}

static void forget_tables(void) {
    memset(table_count, NOT_LOADED, sizeof table_count);
    pool_used = 0;
}

bool fetch_games(void) {
    struct header header;

    forget_tables();
    game_count = 0;
    start_url();
    finish_url(MAX_GAMES);
    if (!open_url(&header, sizeof header))
        return false;
    if (header.count > MAX_GAMES)
        header.count = MAX_GAMES;
    game_count = read_records(games, header.count, sizeof(Game));
    return true;
}

bool fetch_tables(uint8_t game) {
    struct header header;

    table_count[game] = 0;
    start_url();
    add_number("/", games[game].type);
    finish_url(MAX_TABLES);
    if (!open_url(&header, sizeof header))
        return false;
    if (header.count > MAX_TABLES)
        header.count = MAX_TABLES;
    if (header.count > POOL - pool_used)
        forget_tables();
    first_table[game] = pool_used;
    table_count[game] = read_records(pool + pool_used, header.count, sizeof(Table));
    pool_used += table_count[game];
    return true;
}

Table *tables_of(uint8_t game) {
    return pool + first_table[game];
}

bool fetch_urls(uint8_t game, const Table *table) {
    start_url();
    add_number("/", games[game].type);
    add_number("/", table->id);
    finish_url(0);
    if (!open_url(&urls, sizeof urls))
        return false;
    close_url();
    return true;
}

const char *client_path(void) {
    const char *path = strstr(urls.client, "://");

    return path ? path + 3 : (const char *)urls.client;
}

static uint8_t host_slot(const char *host) {
    uint8_t slot;

    fuji_get_host_slots(slots.hosts, HOST_SLOTS);
    for (slot = 0; slot != HOST_SLOTS; ++slot) {
        if (stricmp(host, (char *)slots.hosts[slot]) == 0)
            return slot;
    }
    /* It isn't there, so it takes the place of the last */
    --slot;
    strcpy((char *)slots.hosts[slot], host);
    fuji_put_host_slots(slots.hosts, HOST_SLOTS);
    return slot;
}

static const char *try_mount(uint8_t type) {
    const char *path = client_path();
    char *file = strchr(path, '/');
    DeviceSlot *boot = &slots.devices[BOOT_SLOT];
    uint8_t slot;

    if (!file || file == path || !file[1] || file - path >= sizeof(HostSlot))
        return "The address of this game's program is not valid.";

    strcpy(url, path);
    file = url + (file - path);
    *file++ = 0;

    slot = host_slot(url);
    if (!fuji_mount_host_slot(slot))
        return "The host with this game's program does not answer.";

    /* Read the slots first: the firmware keeps each slot's file name on a write, so zeroed
       entries would point the other slots' files at host slot 0 instead of emptying them. */
    fuji_get_device_slots(slots.devices, DEVICE_SLOTS);
    boot->hostSlot = slot;
    boot->mode = 0;
    strncpy((char *)boot->file, file, sizeof boot->file - 1);
    boot->file[sizeof boot->file - 1] = 0;
    fuji_put_device_slots(slots.devices, DEVICE_SLOTS);
    fuji_set_device_filename(0, slot, BOOT_SLOT, file);
    if (!fuji_mount_disk_image(BOOT_SLOT, FUJI_DISK_MODE_READ))
        return "This game's program can't be opened.";

    fuji_set_appkey_details(CREATOR_ID, APP_ID, DEFAULT);
    fuji_write_appkey(type, strlen(urls.server), (uint8_t *)urls.server);
    return 0;
}

const char *mount_client(uint8_t type) {
    const char *problem;

    busy(1);
    problem = try_mount(type);
    busy(0);
    return problem;
}

void load_username(void) {
    uint16_t length;

    fuji_set_appkey_details(CREATOR_ID, APP_ID, DEFAULT);
    if (!fuji_read_appkey(USERNAME_KEY, &length, (uint8_t *)username))
        length = 0;
    username[length] = 0;
}

void save_username(void) {
    fuji_set_appkey_details(CREATOR_ID, APP_ID, DEFAULT);
    fuji_write_appkey(USERNAME_KEY, strlen(username), (uint8_t *)username);
}
