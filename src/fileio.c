#include "fileio.h"
#include "hotel.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <direct.h>
#define MAKE_DIR(p) _mkdir(p)
#else
#include <sys/stat.h>
#define MAKE_DIR(p) mkdir(p, 0755)
#endif

static int create_file(const char *path, const char *head)
{
    FILE *fp = fopen(path, "w");

    if (fp == NULL) {
        return -1;
    }
    fprintf(fp, "%s\n", head);
    fclose(fp);
    return 0;
}

static void cut_line(char *s)
{
    s[strcspn(s, "\r\n")] = '\0';
}

static int load_rooms(void)
{
    FILE *fp = fopen(DATA_DIR "/rooms.txt", "r");
    char line[256];

    if (fp == NULL) {
        return create_file(DATA_DIR "/rooms.txt", "# HOTEL_ROOM_DATA v1");
    }
    fgets(line, sizeof(line), fp);
    while (fgets(line, sizeof(line), fp) != NULL) {
        Room r;
        cut_line(line);
        if (line[0] == '#') {
            continue;
        }
        if (sscanf(line, "ROOM|%7[^|]|%d|%d|%lf|%d",
                   r.roomNo, &r.type, &r.floor, &r.price, &r.status) != 5) {
            continue;
        }
        if (find_room(r.roomNo) >= 0 || g_roomCount >= MAX_ROOMS ||
            r.type < 1 || r.type > 3 || r.floor < 1 || r.floor > 20 ||
            r.price <= 0 || r.status < 0 || r.status > 2) {
            continue;
        }
        g_rooms[g_roomCount++] = r;
    }
    fclose(fp);
    return 0;
}

static int load_customers(void)
{
    FILE *fp = fopen(DATA_DIR "/customers.txt", "r");
    char line[256];

    if (fp == NULL) {
        return create_file(DATA_DIR "/customers.txt", "# HOTEL_CUSTOMER_DATA v1");
    }
    fgets(line, sizeof(line), fp);
    while (fgets(line, sizeof(line), fp) != NULL) {
        Customer c;
        int i, used = 0;
        cut_line(line);
        if (line[0] == '#') {
            continue;
        }
        if (sscanf(line, "CUSTOMER|%11[^|]|%18[^|]|%31[^|]|%d|%19s",
                   c.customerNo, c.idCard, c.name, &c.gender, c.phone) != 5) {
            continue;
        }
        if (strlen(c.idCard) != 18 || (c.gender != 1 && c.gender != 2) ||
            find_customer_by_no(c.customerNo) >= 0) {
            continue;
        }
        for (i = 0; i < g_customerCount; i++) {
            if (strcmp(g_customers[i].idCard, c.idCard) == 0) {
                used = 1;
            }
        }
        if (used || hotel_reserve_customers(g_customerCount + 1) != 0) {
            continue;
        }
        g_customers[g_customerCount++] = c;
    }
    fclose(fp);
    return 0;
}

static int load_stays(void)
{
    FILE *fp = fopen(DATA_DIR "/stays.txt", "r");
    char line[256];

    if (fp == NULL) {
        return create_file(DATA_DIR "/stays.txt", "# HOTEL_STAY_DATA v1");
    }
    fgets(line, sizeof(line), fp);
    while (fgets(line, sizeof(line), fp) != NULL) {
        Stay s;
        cut_line(line);
        if (line[0] == '#') {
            continue;
        }
        if (sscanf(line, "STAY|%d|%11[^|]|%7[^|]|%10[^|]|%10[^|]|%d",
                   &s.recordNo, s.customerNo, s.roomNo, s.checkIn,
                   s.checkOut, &s.status) != 6) {
            continue;
        }
        if (find_stay(s.recordNo) >= 0 ||
            find_customer_by_no(s.customerNo) < 0 ||
            find_room(s.roomNo) < 0 || !is_valid_date(s.checkIn) ||
            !is_valid_date(s.checkOut) || strcmp(s.checkOut, s.checkIn) < 0 ||
            (s.status != 0 && s.status != 1) ||
            stay_room_conflict(s.roomNo, s.checkIn, s.checkOut, 0) ||
            hotel_reserve_stays(g_stayCount + 1) != 0) {
            continue;
        }
        g_stays[g_stayCount++] = s;
        if (s.recordNo >= g_nextRecordNo) {
            g_nextRecordNo = s.recordNo + 1;
        }
    }
    fclose(fp);
    return 0;
}

int fileio_load(void)
{
    int i;

    MAKE_DIR(DATA_DIR);
    if (load_rooms() != 0 || load_customers() != 0 || load_stays() != 0) {
        return -1;
    }
    for (i = 0; i < g_roomCount; i++) {
        hotel_sync_room_status(g_rooms[i].roomNo);
    }
    return 0;
}

static int save_rooms(void)
{
    FILE *fp = fopen(DATA_DIR "/rooms.txt", "w");
    int i;

    if (fp == NULL) return -1;
    fprintf(fp, "# HOTEL_ROOM_DATA v1\n");
    for (i = 0; i < g_roomCount; i++) {
        fprintf(fp, "ROOM|%s|%d|%d|%.2f|%d\n", g_rooms[i].roomNo,
                g_rooms[i].type, g_rooms[i].floor, g_rooms[i].price,
                g_rooms[i].status);
    }
    fclose(fp);
    return 0;
}

static int save_customers(void)
{
    FILE *fp = fopen(DATA_DIR "/customers.txt", "w");
    int i;

    if (fp == NULL) return -1;
    fprintf(fp, "# HOTEL_CUSTOMER_DATA v1\n");
    for (i = 0; i < g_customerCount; i++) {
        fprintf(fp, "CUSTOMER|%s|%s|%s|%d|%s\n", g_customers[i].customerNo,
                g_customers[i].idCard, g_customers[i].name,
                g_customers[i].gender, g_customers[i].phone);
    }
    fclose(fp);
    return 0;
}

static int save_stays(void)
{
    FILE *fp = fopen(DATA_DIR "/stays.txt", "w");
    int i;

    if (fp == NULL) return -1;
    fprintf(fp, "# HOTEL_STAY_DATA v1\n");
    for (i = 0; i < g_stayCount; i++) {
        fprintf(fp, "STAY|%d|%s|%s|%s|%s|%d\n", g_stays[i].recordNo,
                g_stays[i].customerNo, g_stays[i].roomNo,
                g_stays[i].checkIn, g_stays[i].checkOut,
                g_stays[i].status);
    }
    fclose(fp);
    return 0;
}

int fileio_save(void)
{
    MAKE_DIR(DATA_DIR);
    if (save_rooms() != 0 || save_customers() != 0 || save_stays() != 0) {
        return -1;
    }
    return 0;
}
