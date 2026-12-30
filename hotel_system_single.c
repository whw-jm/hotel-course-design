/*
 * 文件名称：hotel_system_single.c（合并版）
 * 课程设计：酒店客房入住信息查询系统（题目6）
 * 说明：本文件已把 hotel.h、fileio.h、ui.h、hotel.c、fileio.c、ui.c、main.c 全部合并。
 * 主菜单：1客房管理 2客户管理 3入住管理 4信息查询 5数据统计 6客户信息 0退出
 */

/* ===== 1. hotel.h（结构体、宏和函数声明） ===== */
#ifndef HOTEL_H
#define HOTEL_H
#include <stddef.h>
#define MAX_ROOMS 80
#define ROOM_NO_LEN 8
#define CUSTOMER_NO_LEN 12
#define ID_CARD_LEN 19
#define NAME_LEN 32
#define PHONE_LEN 20
#define DATE_LEN 11
#define DATA_DIR "data"
typedef struct {
    char roomNo[ROOM_NO_LEN];
    int type;
    int floor;
    double price;
    int status;
} Room;
typedef struct {
    char customerNo[CUSTOMER_NO_LEN];
    char idCard[ID_CARD_LEN];
    char name[NAME_LEN];
    int gender;
    char phone[PHONE_LEN];
} Customer;
typedef struct {
    int recordNo;
    char customerNo[CUSTOMER_NO_LEN];
    char roomNo[ROOM_NO_LEN];
    char checkIn[DATE_LEN];
    char checkOut[DATE_LEN];
    int status;
} Stay;
extern Room g_rooms[MAX_ROOMS];
extern int g_roomCount;
extern Customer *g_customers;
extern int g_customerCount;
extern int g_customerCap;
extern Stay *g_stays;
extern int g_stayCount;
extern int g_stayCap;
extern int g_nextRecordNo;
int hotel_init(void);
void hotel_free(void);
int hotel_reserve_customers(int need);
int hotel_reserve_stays(int need);
int find_room(const char *roomNo);
int find_customer_by_no(const char *customerNo);
int find_customer_by_key(const char *key);
int find_stay(int recordNo);
int stay_room_conflict(const char *roomNo, const char *checkIn,
                       const char *checkOut, int excludeRecordNo);
void hotel_sync_room_status(const char *roomNo);
int hotel_add_room(Room *room);
int hotel_modify_room(const char *roomNo, int type, int floor, double price);
int hotel_delete_room(const char *roomNo);
void hotel_show_room(const char *roomNo);
int hotel_add_customer(Customer *customer);
int hotel_modify_customer(const char *customerNo, const char *idCard,
                          const char *name, int gender, const char *phone);
int hotel_delete_customer(const char *customerNo);
void hotel_show_customer(const char *key);
void hotel_list_customers(void);
int hotel_checkin(const char *customerNo, const char *roomNo,
                  const char *checkIn, const char *checkOut,
                  int *recordNo);
int hotel_modify_stay(int recordNo, const char *customerNo, const char *roomNo,
                      const char *checkIn, const char *checkOut);
int hotel_delete_stay(int recordNo);
int hotel_checkout(int recordNo);
void hotel_query_by_customer(const char *customerNo);
void hotel_query_combined(const char *customerNo, const char *roomNo,
                          const char *from, const char *to);
void hotel_query_sorted(int field);
void hotel_daily_stats(void);
void hotel_range_stats(const char *from, const char *to);
void hotel_type_stats(void);
int is_valid_date(const char *s);
int billable_nights(const char *checkIn, const char *checkOut);
const char *room_type_name(int type);
const char *room_status_name(int status);
const char *gender_name(int gender);
const char *stay_status_name(int status);
#endif

/* ===== 2. fileio.h（文件读写函数声明） ===== */
#ifndef FILEIO_H
#define FILEIO_H
int fileio_load(void);
int fileio_save(void);
#endif

/* ===== 3. ui.h（界面函数声明） ===== */
#ifndef UI_H
#define UI_H
void ui_init_console(void);
void ui_run(void);
#endif

/* ===== 4. hotel.c（客房、客户、入住记录的业务、查询、排序、统计） ===== */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
Room g_rooms[MAX_ROOMS]; int g_roomCount = 0; Customer *g_customers = NULL; int g_customerCount = 0;
int g_customerCap = 0; Stay *g_stays = NULL; int g_stayCount = 0; int g_stayCap = 0;
int g_nextRecordNo = 1;

int hotel_reserve_customers(int need)
{
    int cap;     Customer *p;     if (need <= g_customerCap) {         return 0;
    }
    cap = g_customerCap > 0 ? g_customerCap : 8;     while (cap < need) {         cap *= 2;
    }
    p = (Customer *)realloc(g_customers, (size_t)cap * sizeof(Customer));     if (p == NULL) {
        return -1;
    }
    g_customers = p;     g_customerCap = cap;     return 0;
}

int hotel_reserve_stays(int need)
{
    int cap;     Stay *p;     if (need <= g_stayCap) {         return 0;
    }
    cap = g_stayCap > 0 ? g_stayCap : 8;     while (cap < need) {         cap *= 2;
    }
    p = (Stay *)realloc(g_stays, (size_t)cap * sizeof(Stay));     if (p == NULL) {
        return -1;
    }
    g_stays = p;     g_stayCap = cap;     return 0;
}

int hotel_init(void)
{
    if (hotel_reserve_customers(8) != 0) {         return -1;
    }
    if (hotel_reserve_stays(8) != 0) {         free(g_customers);         g_customers = NULL;
        g_customerCap = 0;         return -1;
    }
    return 0;
}

void hotel_free(void)
{
    free(g_customers);     free(g_stays);     g_customers = NULL;     g_stays = NULL;
    g_customerCount = 0;     g_stayCount = 0;     g_customerCap = 0;     g_stayCap = 0;
}

static int valid_text(const char *s)
{
    return s != NULL && s[0] != '\0' && strchr(s, '|') == NULL;
}

static int valid_id(const char *s)
{
    int i;     if (s == NULL || strlen(s) != 18) {         return 0;
    }
    for (i = 0; i < 17; i++) {         if (!isdigit((unsigned char)s[i])) {             return 0;
        }
    }
    return isdigit((unsigned char)s[17]) || s[17] == 'X' || s[17] == 'x';
}

const char *room_type_name(int type)
{
    if (type == 1) return "单人间";     if (type == 2) return "双人间";     return "套房";
}

const char *room_status_name(int status)
{
    if (status == 1) return "入住";     if (status == 2) return "维修";     return "空闲";
}

const char *gender_name(int gender)
{
    return gender == 2 ? "女" : "男";
}

const char *stay_status_name(int status)
{
    return status == 1 ? "已退房" : "在住";
}

int is_valid_date(const char *s)
{
    int y, m, d, maxDay;     char extra;
    static const int days[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (s == NULL || strlen(s) != 10) {         return 0;
    }
    if (sscanf(s, "%4d-%2d-%2d%c", &y, &m, &d, &extra) != 3) {         return 0;
    }
    if (y < 1900 || y > 2100 || m < 1 || m > 12) {         return 0;
    }
    maxDay = days[m - 1];     if (m == 2 && ((y % 4 == 0 && y % 100 != 0) || y % 400 == 0)) {
        maxDay = 29;
    }
    return d >= 1 && d <= maxDay;
}

int billable_nights(const char *in, const char *out)
{
    struct tm a, b;     time_t ta, tb;     int y, m, d, n;     if (strcmp(in, out) == 0) {
        return 1;
    }
    memset(&a, 0, sizeof(a));     memset(&b, 0, sizeof(b));     sscanf(in, "%d-%d-%d", &y, &m, &d);
    a.tm_year = y - 1900;     a.tm_mon = m - 1;     a.tm_mday = d;     a.tm_hour = 12;
    sscanf(out, "%d-%d-%d", &y, &m, &d);     b.tm_year = y - 1900;     b.tm_mon = m - 1;
    b.tm_mday = d;     b.tm_hour = 12;     ta = mktime(&a);     tb = mktime(&b);
    n = (int)((tb - ta) / 86400);     return n > 0 ? n : 1;
}

int find_room(const char *roomNo)
{
    int i;     for (i = 0; i < g_roomCount; i++) {
        if (strcmp(g_rooms[i].roomNo, roomNo) == 0) {             return i;
        }
    }
    return -1;
}

int find_customer_by_no(const char *customerNo)
{
    int i;     for (i = 0; i < g_customerCount; i++) {
        if (strcmp(g_customers[i].customerNo, customerNo) == 0) {             return i;
        }
    }
    return -1;
}

int find_customer_by_key(const char *key)
{
    int i;     for (i = 0; i < g_customerCount; i++) {
        if (strcmp(g_customers[i].customerNo, key) == 0 ||
            strcmp(g_customers[i].idCard, key) == 0) {             return i;
        }
    }
    return -1;
}

int find_stay(int recordNo)
{
    int i;     for (i = 0; i < g_stayCount; i++) {         if (g_stays[i].recordNo == recordNo) {
            return i;
        }
    }
    return -1;
}

static int room_has_stay(const char *roomNo)
{
    int i;     for (i = 0; i < g_stayCount; i++) {
        if (strcmp(g_stays[i].roomNo, roomNo) == 0) {             return 1;
        }
    }
    return 0;
}

static int customer_has_stay(const char *customerNo)
{
    int i;     for (i = 0; i < g_stayCount; i++) {
        if (strcmp(g_stays[i].customerNo, customerNo) == 0) {             return 1;
        }
    }
    return 0;
}

static int active_room_count(const char *roomNo)
{
    int i, n = 0;     for (i = 0; i < g_stayCount; i++) {
        if (g_stays[i].status == 0 && strcmp(g_stays[i].roomNo, roomNo) == 0) {             n++;
        }
    }
    return n;
}

int stay_room_conflict(const char *roomNo, const char *in,
                       const char *out, int exclude)
{
    int i;     for (i = 0; i < g_stayCount; i++) {         if (g_stays[i].recordNo == exclude) {
            continue;
        }
        if (strcmp(g_stays[i].roomNo, roomNo) != 0) {             continue;
        }
        if (strcmp(in, g_stays[i].checkOut) <= 0 &&
            strcmp(out, g_stays[i].checkIn) >= 0) {             return 1;
        }
    }
    return 0;
}

void hotel_sync_room_status(const char *roomNo)
{
    int i = find_room(roomNo);     if (i < 0) {         return;
    }
    if (active_room_count(roomNo) > 0) {         g_rooms[i].status = 1;
    } else if (g_rooms[i].status == 1) {
        g_rooms[i].status = 0;
    }
}

int hotel_add_room(Room *room)
{
    if (g_roomCount >= MAX_ROOMS) {         puts("客房数量已达到上限。");         return -1;
    }
    if (!valid_text(room->roomNo)) {         puts("房间编号不能为空或包含|。");         return -1;
    }
    if (find_room(room->roomNo) >= 0) {         puts("房间编号已经存在。");         return -1;
    }
    if (room->type < 1 || room->type > 3 || room->floor < 1 || room->floor > 20 ||
        room->price <= 0 || (room->status != 0 && room->status != 2)) {         puts("客房数据不合法。");
        return -1;
    }
    g_rooms[g_roomCount++] = *room;     return 0;
}

int hotel_modify_room(const char *roomNo, int type, int floor, double price)
{
    int i = find_room(roomNo);     if (i < 0) {         puts("没有找到这个房间。");         return -1;
    }
    if (type < 1 || type > 3 || floor < 1 || floor > 20 || price <= 0) {         puts("客房数据不合法。");
        return -1;
    }
    g_rooms[i].type = type;     g_rooms[i].floor = floor;     g_rooms[i].price = price;
    return 0;
}

int hotel_delete_room(const char *roomNo)
{
    int i = find_room(roomNo), j;     if (i < 0) {         puts("没有找到这个房间。");         return -1;
    }
    if (room_has_stay(roomNo)) {         puts("这个房间有入住记录，不能删除。");         return -1;
    }
    for (j = i; j < g_roomCount - 1; j++) {         g_rooms[j] = g_rooms[j + 1];
    }
    g_roomCount--;     return 0;
}

void hotel_show_room(const char *roomNo)
{
    int i = find_room(roomNo);     if (i < 0) {         printf("没有找到房间%s。\n", roomNo);
        return;
    }
    printf("%s %s %d楼 %.2f元 %s\n", g_rooms[i].roomNo,
           room_type_name(g_rooms[i].type), g_rooms[i].floor,
           g_rooms[i].price, room_status_name(g_rooms[i].status));
}

int hotel_add_customer(Customer *customer)
{
    int i, used = 0;     if (!valid_text(customer->customerNo) || !valid_id(customer->idCard) ||
        !valid_text(customer->name) || !valid_text(customer->phone) ||
        (customer->gender != 1 && customer->gender != 2)) {         puts("客户数据不合法。");
        return -1;
    }
    if (find_customer_by_no(customer->customerNo) >= 0) {         puts("客户编号已经存在。");
        return -1;
    }
    for (i = 0; i < g_customerCount; i++) {
        if (strcmp(g_customers[i].idCard, customer->idCard) == 0) {             used = 1;
        }
    }
    if (used) {         puts("身份证号已经登记过。");         return -1;
    }
    if (hotel_reserve_customers(g_customerCount + 1) != 0) {         puts("内存不够。");
        return -1;
    }
    g_customers[g_customerCount++] = *customer;     return 0;
}

int hotel_modify_customer(const char *customerNo, const char *idCard,
                          const char *name, int gender, const char *phone)
{
    int i = find_customer_by_no(customerNo), j;     if (i < 0) {         puts("没有找到这个客户。");
        return -1;
    }
    if (!valid_id(idCard) || !valid_text(name) || !valid_text(phone) ||
        (gender != 1 && gender != 2)) {         puts("客户数据不合法。");         return -1;
    }
    for (j = 0; j < g_customerCount; j++) {
        if (j != i && strcmp(g_customers[j].idCard, idCard) == 0) {
            puts("身份证号已经被别的客户使用。");             return -1;
        }
    }
    strcpy(g_customers[i].idCard, idCard);     strcpy(g_customers[i].name, name);
    g_customers[i].gender = gender;     strcpy(g_customers[i].phone, phone);     return 0;
}

int hotel_delete_customer(const char *customerNo)
{
    int i = find_customer_by_no(customerNo), j;     if (i < 0) {         puts("没有找到这个客户。");
        return -1;
    }
    if (customer_has_stay(customerNo)) {         puts("这个客户有入住记录，不能删除。");         return -1;
    }
    for (j = i; j < g_customerCount - 1; j++) {         g_customers[j] = g_customers[j + 1];
    }
    g_customerCount--;     return 0;
}

void hotel_show_customer(const char *key)
{
    int i = find_customer_by_key(key);     if (i < 0) {         printf("没有找到客户%s。\n", key);
        return;
    }
    printf("%s %s %s %s %s\n", g_customers[i].customerNo,
           g_customers[i].idCard, g_customers[i].name,
           gender_name(g_customers[i].gender), g_customers[i].phone);
}

void hotel_list_customers(void)
{
    int i;     if (g_customerCount == 0) {         puts("还没有客户。");         return;
    }
    puts("客户编号 身份证号 姓名 性别 电话");     for (i = 0; i < g_customerCount; i++) {
        printf("%s %s %s %s %s\n", g_customers[i].customerNo,
               g_customers[i].idCard, g_customers[i].name,
               gender_name(g_customers[i].gender), g_customers[i].phone);
    }
}

static void print_stay(const Stay *s)
{
    printf("%d %s %s %s %s %s\n", s->recordNo, s->customerNo, s->roomNo,
           s->checkIn, s->checkOut, stay_status_name(s->status));
}

static void print_stay_header(void)
{
    puts("序号 客户编号 房间号 入住日期 退房日期 状态");
}

int hotel_checkin(const char *customerNo, const char *roomNo,
                  const char *in, const char *out, int *recordNo)
{
    Stay s;     int roomIndex;     if (find_customer_by_no(customerNo) < 0) {
        puts("客户编号不存在。");         return -1;
    }
    roomIndex = find_room(roomNo);     if (roomIndex < 0) {         puts("房间编号不存在。");
        return -1;
    }
    if (g_rooms[roomIndex].status == 2) {         puts("这个房间在维修。");         return -1;
    }
    if (!is_valid_date(in) || !is_valid_date(out) || strcmp(out, in) < 0) {
        puts("入住日期或退房日期不正确。");         return -1;
    }
    if (stay_room_conflict(roomNo, in, out, 0)) {         puts("这个房间在所选日期内已经有入住记录。");
        return -1;
    }
    if (hotel_reserve_stays(g_stayCount + 1) != 0) {         puts("内存不够。");         return -1;
    }
    memset(&s, 0, sizeof(s));     s.recordNo = g_nextRecordNo++;
    strcpy(s.customerNo, customerNo);     strcpy(s.roomNo, roomNo);     strcpy(s.checkIn, in);
    strcpy(s.checkOut, out);     s.status = 0;     g_stays[g_stayCount++] = s;
    if (recordNo != NULL) {         *recordNo = s.recordNo;
    }
    hotel_sync_room_status(roomNo);     return 0;
}

int hotel_modify_stay(int recordNo, const char *customerNo, const char *roomNo,
                      const char *in, const char *out)
{
    int i = find_stay(recordNo), roomIndex;     char oldRoom[ROOM_NO_LEN];     if (i < 0) {
        puts("没有找到这条入住记录。");         return -1;
    }
    roomIndex = find_room(roomNo);     if (find_customer_by_no(customerNo) < 0 || roomIndex < 0 ||
        g_rooms[roomIndex].status == 2) {         puts("客户、房间或房间状态不正确。");         return -1;
    }
    if (!is_valid_date(in) || !is_valid_date(out) || strcmp(out, in) < 0) {         puts("日期不正确。");
        return -1;
    }
    if (stay_room_conflict(roomNo, in, out, recordNo)) {         puts("这个房间在所选日期内已经有入住记录。");
        return -1;
    }
    strcpy(oldRoom, g_stays[i].roomNo);     strcpy(g_stays[i].customerNo, customerNo);
    strcpy(g_stays[i].roomNo, roomNo);     strcpy(g_stays[i].checkIn, in);
    strcpy(g_stays[i].checkOut, out);     hotel_sync_room_status(oldRoom);
    hotel_sync_room_status(roomNo);     return 0;
}

int hotel_delete_stay(int recordNo)
{
    int i = find_stay(recordNo), j;     char roomNo[ROOM_NO_LEN];     if (i < 0) {
        puts("没有找到这条入住记录。");         return -1;
    }
    strcpy(roomNo, g_stays[i].roomNo);     for (j = i; j < g_stayCount - 1; j++) {
        g_stays[j] = g_stays[j + 1];
    }
    g_stayCount--;     hotel_sync_room_status(roomNo);     return 0;
}

int hotel_checkout(int recordNo)
{
    int i = find_stay(recordNo);     if (i < 0 || g_stays[i].status == 1) {
        puts("记录不存在或已经退房。");         return -1;
    }
    g_stays[i].status = 1;     hotel_sync_room_status(g_stays[i].roomNo);     return 0;
}

void hotel_query_by_customer(const char *customerNo)
{
    int i, n = 0;     print_stay_header();     for (i = 0; i < g_stayCount; i++) {
        if (strcmp(g_stays[i].customerNo, customerNo) == 0) {             print_stay(&g_stays[i]);
            n++;
        }
    }
    printf("共%d条记录。\n", n);
}

void hotel_query_combined(const char *customerNo, const char *roomNo,
                          const char *from, const char *to)
{
    int i, n = 0;     print_stay_header();     for (i = 0; i < g_stayCount; i++) {
        if (customerNo[0] && strcmp(g_stays[i].customerNo, customerNo) != 0) {             continue;
        }
        if (roomNo[0] && strcmp(g_stays[i].roomNo, roomNo) != 0) {             continue;
        }
        if (from[0] && strcmp(g_stays[i].checkIn, from) < 0) {             continue;
        }
        if (to[0] && strcmp(g_stays[i].checkIn, to) > 0) {             continue;
        }
        print_stay(&g_stays[i]);         n++;
    }
    printf("共%d条记录。\n", n);
}
static int sortField = 1;

static int cmpStay(const void *a, const void *b)
{
    const Stay *x = *(const Stay * const *)a;     const Stay *y = *(const Stay * const *)b;
    if (sortField == 2) return strcmp(x->roomNo, y->roomNo);
    if (sortField == 3) return strcmp(x->customerNo, y->customerNo);
    return strcmp(x->checkIn, y->checkIn);
}

void hotel_query_sorted(int field)
{
    const Stay **rows;     int i;     if (g_stayCount == 0) {         puts("还没有入住记录。");
        return;
    }
    rows = (const Stay **)malloc((size_t)g_stayCount * sizeof(*rows));     if (rows == NULL) {
        puts("内存不够。");         return;
    }
    for (i = 0; i < g_stayCount; i++) {         rows[i] = &g_stays[i];
    }
    sortField = field;     qsort(rows, (size_t)g_stayCount, sizeof(*rows), cmpStay);
    print_stay_header();     for (i = 0; i < g_stayCount; i++) {         print_stay(rows[i]);
    }
    free(rows);
}

void hotel_daily_stats(void)
{
    char (*dates)[DATE_LEN];     int *counts;     int n = 0, i, j;     if (g_stayCount == 0) {
        puts("还没有入住记录。");         return;
    }
    dates = (char (*)[DATE_LEN])malloc((size_t)g_stayCount * sizeof(*dates));
    counts = (int *)malloc((size_t)g_stayCount * sizeof(*counts));
    if (dates == NULL || counts == NULL) {         free(dates);         free(counts);
        puts("内存不够。");         return;
    }
    for (i = 0; i < g_stayCount; i++) {         for (j = 0; j < n; j++) {
            if (strcmp(dates[j], g_stays[i].checkIn) == 0) {                 counts[j]++;
                break;
            }
        }
        if (j == n) {             strcpy(dates[n], g_stays[i].checkIn);             counts[n++] = 1;
        }
    }
    for (i = 0; i < n - 1; i++) {         for (j = 0; j < n - 1 - i; j++) {
            if (strcmp(dates[j], dates[j + 1]) > 0) {                 char t[DATE_LEN];
                int c;                 strcpy(t, dates[j]);
                strcpy(dates[j], dates[j + 1]);                 strcpy(dates[j + 1], t);
                c = counts[j];                 counts[j] = counts[j + 1];
                counts[j + 1] = c;
            }
        }
    }
    puts("入住日期 入住人数");     for (i = 0; i < n; i++) {         printf("%s %d\n", dates[i], counts[i]);
    }
    free(dates);     free(counts);
}

void hotel_range_stats(const char *from, const char *to)
{
    int i, n = 0, nights = 0;     for (i = 0; i < g_stayCount; i++) {
        if (strcmp(g_stays[i].checkIn, from) >= 0 &&
            strcmp(g_stays[i].checkIn, to) <= 0) {             n++;
            nights += billable_nights(g_stays[i].checkIn, g_stays[i].checkOut);
        }
    }
    printf("入住记录%d条，总间夜%d间夜。\n", n, nights);
}

void hotel_type_stats(void)
{
    int n[3] = {0, 0, 0}, i, total = 0;     double money[3] = {0, 0, 0}, sum = 0;
    for (i = 0; i < g_stayCount; i++) {         int r = find_room(g_stays[i].roomNo);
        if (r >= 0 && g_rooms[r].type >= 1 && g_rooms[r].type <= 3) {
            int t = g_rooms[r].type - 1;
            int nights = billable_nights(g_stays[i].checkIn, g_stays[i].checkOut);
            n[t]++;             money[t] += g_rooms[r].price * nights;
        }
    }
    puts("房型 入住次数 营业收入");     for (i = 0; i < 3; i++) {
        printf("%s %d %.2f\n", room_type_name(i + 1), n[i], money[i]);         total += n[i];
        sum += money[i];
    }
    printf("合计 %d %.2f\n", total, sum);
}

/* ===== 5. fileio.c（三个数据文件的读写） ===== */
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
    FILE *fp = fopen(path, "w");     if (fp == NULL) {         return -1;
    }
    fprintf(fp, "%s\n", head);     fclose(fp);     return 0;
}

static void cut_line(char *s)
{
    s[strcspn(s, "\r\n")] = '\0';
}

static int load_rooms(void)
{
    FILE *fp = fopen(DATA_DIR "/rooms.txt", "r");     char line[256];     if (fp == NULL) {
        return create_file(DATA_DIR "/rooms.txt", "# HOTEL_ROOM_DATA v1");
    }
    fgets(line, sizeof(line), fp);     while (fgets(line, sizeof(line), fp) != NULL) {
        Room r;         cut_line(line);         if (line[0] == '#') {             continue;
        }
        if (sscanf(line, "ROOM|%7[^|]|%d|%d|%lf|%d",
                   r.roomNo, &r.type, &r.floor, &r.price, &r.status) != 5) {             continue;
        }
        if (find_room(r.roomNo) >= 0 || g_roomCount >= MAX_ROOMS ||
            r.type < 1 || r.type > 3 || r.floor < 1 || r.floor > 20 ||
            r.price <= 0 || r.status < 0 || r.status > 2) {             continue;
        }
        g_rooms[g_roomCount++] = r;
    }
    fclose(fp);     return 0;
}

static int load_customers(void)
{
    FILE *fp = fopen(DATA_DIR "/customers.txt", "r");     char line[256];     if (fp == NULL) {
        return create_file(DATA_DIR "/customers.txt", "# HOTEL_CUSTOMER_DATA v1");
    }
    fgets(line, sizeof(line), fp);     while (fgets(line, sizeof(line), fp) != NULL) {
        Customer c;         int i, used = 0;         cut_line(line);         if (line[0] == '#') {
            continue;
        }
        if (sscanf(line, "CUSTOMER|%11[^|]|%18[^|]|%31[^|]|%d|%19s",
                   c.customerNo, c.idCard, c.name, &c.gender, c.phone) != 5) {             continue;
        }
        if (strlen(c.idCard) != 18 || (c.gender != 1 && c.gender != 2) ||
            find_customer_by_no(c.customerNo) >= 0) {             continue;
        }
        for (i = 0; i < g_customerCount; i++) {
            if (strcmp(g_customers[i].idCard, c.idCard) == 0) {                 used = 1;
            }
        }
        if (used || hotel_reserve_customers(g_customerCount + 1) != 0) {             continue;
        }
        g_customers[g_customerCount++] = c;
    }
    fclose(fp);     return 0;
}

static int load_stays(void)
{
    FILE *fp = fopen(DATA_DIR "/stays.txt", "r");     char line[256];     if (fp == NULL) {
        return create_file(DATA_DIR "/stays.txt", "# HOTEL_STAY_DATA v1");
    }
    fgets(line, sizeof(line), fp);     while (fgets(line, sizeof(line), fp) != NULL) {
        Stay s;         cut_line(line);         if (line[0] == '#') {             continue;
        }
        if (sscanf(line, "STAY|%d|%11[^|]|%7[^|]|%10[^|]|%10[^|]|%d",
                   &s.recordNo, s.customerNo, s.roomNo, s.checkIn,
                   s.checkOut, &s.status) != 6) {             continue;
        }
        if (find_stay(s.recordNo) >= 0 ||             find_customer_by_no(s.customerNo) < 0 ||
            find_room(s.roomNo) < 0 || !is_valid_date(s.checkIn) ||
            !is_valid_date(s.checkOut) || strcmp(s.checkOut, s.checkIn) < 0 ||
            (s.status != 0 && s.status != 1) ||
            stay_room_conflict(s.roomNo, s.checkIn, s.checkOut, 0) ||
            hotel_reserve_stays(g_stayCount + 1) != 0) {             continue;
        }
        g_stays[g_stayCount++] = s;         if (s.recordNo >= g_nextRecordNo) {
            g_nextRecordNo = s.recordNo + 1;
        }
    }
    fclose(fp);     return 0;
}

int fileio_load(void)
{
    int i;     MAKE_DIR(DATA_DIR);
    if (load_rooms() != 0 || load_customers() != 0 || load_stays() != 0) {         return -1;
    }
    for (i = 0; i < g_roomCount; i++) {         hotel_sync_room_status(g_rooms[i].roomNo);
    }
    return 0;
}

static int save_rooms(void)
{
    FILE *fp = fopen(DATA_DIR "/rooms.txt", "w");     int i;     if (fp == NULL) return -1;
    fprintf(fp, "# HOTEL_ROOM_DATA v1\n");     for (i = 0; i < g_roomCount; i++) {
        fprintf(fp, "ROOM|%s|%d|%d|%.2f|%d\n", g_rooms[i].roomNo,
                g_rooms[i].type, g_rooms[i].floor, g_rooms[i].price,
                g_rooms[i].status);
    }
    fclose(fp);     return 0;
}

static int save_customers(void)
{
    FILE *fp = fopen(DATA_DIR "/customers.txt", "w");     int i;     if (fp == NULL) return -1;
    fprintf(fp, "# HOTEL_CUSTOMER_DATA v1\n");     for (i = 0; i < g_customerCount; i++) {
        fprintf(fp, "CUSTOMER|%s|%s|%s|%d|%s\n", g_customers[i].customerNo,
                g_customers[i].idCard, g_customers[i].name,
                g_customers[i].gender, g_customers[i].phone);
    }
    fclose(fp);     return 0;
}

static int save_stays(void)
{
    FILE *fp = fopen(DATA_DIR "/stays.txt", "w");     int i;     if (fp == NULL) return -1;
    fprintf(fp, "# HOTEL_STAY_DATA v1\n");     for (i = 0; i < g_stayCount; i++) {
        fprintf(fp, "STAY|%d|%s|%s|%s|%s|%d\n", g_stays[i].recordNo,
                g_stays[i].customerNo, g_stays[i].roomNo,
                g_stays[i].checkIn, g_stays[i].checkOut,                 g_stays[i].status);
    }
    fclose(fp);     return 0;
}

int fileio_save(void)
{
    MAKE_DIR(DATA_DIR);     if (save_rooms() != 0 || save_customers() != 0 || save_stays() != 0) {
        return -1;
    }
    return 0;
}

/* ===== 6. ui.c（菜单、输入输出） ===== */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#endif

void ui_init_console(void)
{
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);     SetConsoleCP(CP_UTF8);
#endif
}

static int input_int(const char *p, int lo, int hi)
{
    int x;     for (;;) {         printf("%s", p);
        if (scanf("%d", &x) == 1 && x >= lo && x <= hi) {             getchar();
            return x;
        }
        while (getchar() != '\n') {
        }
        puts("输入错误。");
    }
}

static void input_str(const char *p, const char *fmt, char *buf)
{
    printf("%s", p);     if (scanf(fmt, buf) != 1) {         exit(0);
    }
}

static double input_double(const char *p)
{
    double x;     for (;;) {         printf("%s", p);         if (scanf("%lf", &x) == 1 && x > 0) {
            getchar();             return x;
        }
        while (getchar() != '\n') {
        }
        puts("输入错误。");
    }
}

static void input_date(const char *p, char *buf)
{
    for (;;) {         input_str(p, "%10s", buf);         if (is_valid_date(buf)) {
            return;
        }
        puts("日期错误。");
    }
}

static void input_opt_date(const char *p, char *buf)
{
    for (;;) {         input_str(p, "%10s", buf);
        if (strcmp(buf, "*") == 0 || is_valid_date(buf)) {             return;
        }
        puts("日期错误。");
    }
}

static void room_menu(void)
{
    int c;     for (;;) {         puts("\n1添加 2修改 3删除 4查询 0返回");
        c = input_int("客房管理: ", 0, 4);         if (c == 0) return;         if (c == 1) {
            Room r;             input_str("房间编号: ", "%7s", r.roomNo);
            r.type = input_int("类型(1单 2双 3套): ", 1, 3);
            r.floor = input_int("楼层: ", 1, 20);             r.price = input_double("价格: ");
            r.status = input_int("状态(1空闲 2维修): ", 1, 2) == 1 ? 0 : 2;
            hotel_add_room(&r);
        } else if (c == 2) {
            char no[ROOM_NO_LEN];             int type, floor;             double price;
            input_str("房间编号: ", "%7s", no);             type = input_int("新类型(1单 2双 3套): ", 1, 3);
            floor = input_int("新楼层: ", 1, 20);             price = input_double("新价格: ");
            hotel_modify_room(no, type, floor, price);
        } else if (c == 3) {
            char no[ROOM_NO_LEN];             input_str("房间编号: ", "%7s", no);
            hotel_delete_room(no);
        } else {
            char no[ROOM_NO_LEN];             input_str("房间编号: ", "%7s", no);
            hotel_show_room(no);
        }
    }
}

static void customer_menu(void)
{
    int c;     for (;;) {         puts("\n1添加 2修改 3删除 4查询 5全部 0返回");
        c = input_int("客户管理: ", 0, 5);         if (c == 0) return;         if (c == 1) {
            Customer x;             input_str("客户编号: ", "%11s", x.customerNo);
            input_str("身份证号: ", "%18s", x.idCard);             input_str("姓名: ", "%31s", x.name);
            x.gender = input_int("性别(1男 2女): ", 1, 2);
            input_str("电话: ", "%19s", x.phone);             hotel_add_customer(&x);
        } else if (c == 2) {
            char no[CUSTOMER_NO_LEN], id[ID_CARD_LEN], name[NAME_LEN], phone[PHONE_LEN];
            int gender;             input_str("客户编号: ", "%11s", no);
            input_str("新身份证号: ", "%18s", id);             input_str("新姓名: ", "%31s", name);
            gender = input_int("新性别(1男 2女): ", 1, 2);             input_str("新电话: ", "%19s", phone);
            hotel_modify_customer(no, id, name, gender, phone);
        } else if (c == 3) {
            char no[CUSTOMER_NO_LEN];             input_str("客户编号: ", "%11s", no);
            hotel_delete_customer(no);
        } else if (c == 4) {
            char key[ID_CARD_LEN + CUSTOMER_NO_LEN];
            input_str("客户编号或身份证号: ", "%30s", key);             hotel_show_customer(key);
        } else {
            hotel_list_customers();
        }
    }
}

static void stay_menu(void)
{
    int c;     for (;;) {         puts("\n1入住 2修改 3删除 4退房 0返回");
        c = input_int("入住管理: ", 0, 4);         if (c == 0) return;         if (c == 1) {
            char no[CUSTOMER_NO_LEN], room[ROOM_NO_LEN], in[DATE_LEN], out[DATE_LEN];
            int rec;             input_str("客户编号: ", "%11s", no);
            input_str("房间编号: ", "%7s", room);             input_date("入住日期: ", in);
            input_date("退房日期: ", out);
            if (hotel_checkin(no, room, in, out, &rec) == 0) {
                printf("入住成功，序号%d。\n", rec);
            }
        } else if (c == 2) {
            char no[CUSTOMER_NO_LEN], room[ROOM_NO_LEN], in[DATE_LEN], out[DATE_LEN];
            int rec = input_int("入住序号: ", 1, 999999);             input_str("新客户编号: ", "%11s", no);
            input_str("新房间编号: ", "%7s", room);             input_date("新入住日期: ", in);
            input_date("新退房日期: ", out);             hotel_modify_stay(rec, no, room, in, out);
        } else if (c == 3) {
            hotel_delete_stay(input_int("入住序号: ", 1, 999999));
        } else {
            hotel_checkout(input_int("入住序号: ", 1, 999999));
        }
    }
}

static void query_menu(void)
{
    int c;     hotel_list_customers();     for (;;) {         puts("\n1按客户查询 2组合查询 3排序查询 0返回");
        c = input_int("信息查询: ", 0, 3);         if (c == 0) return;         if (c == 1) {
            char key[ID_CARD_LEN + CUSTOMER_NO_LEN];             int i;
            input_str("客户编号或身份证号: ", "%30s", key);             i = find_customer_by_key(key);
            if (i < 0) {                 puts("没有找到客户。");
            } else {
                hotel_show_customer(key);
                hotel_query_by_customer(g_customers[i].customerNo);
            }
        } else if (c == 2) {
            char no[CUSTOMER_NO_LEN], room[ROOM_NO_LEN], from[DATE_LEN], to[DATE_LEN];
            input_str("客户编号(*不限): ", "%11s", no);             input_str("房间编号(*不限): ", "%7s", room);
            input_opt_date("入住日期起(*不限): ", from);             input_opt_date("入住日期止(*不限): ", to);
            if (strcmp(no, "*") == 0) no[0] = 0;
            if (strcmp(room, "*") == 0) room[0] = 0;
            if (strcmp(from, "*") == 0) from[0] = 0;
            if (strcmp(to, "*") == 0) to[0] = 0;
            hotel_query_combined(no, room, from, to);
        } else {
            hotel_query_sorted(input_int("排序字段(1日期 2房间 3客户): ", 1, 3));
        }
    }
}

static void stats_menu(void)
{
    int c;     for (;;) {         puts("\n1每日入住 2日期区间 3房型统计 0返回");
        c = input_int("数据统计: ", 0, 3);         if (c == 0) return;         if (c == 1) {
            hotel_daily_stats();
        } else if (c == 2) {
            char from[DATE_LEN], to[DATE_LEN];             input_date("起始日期: ", from);
            input_date("结束日期: ", to);             if (strcmp(from, to) > 0) {
                puts("起始日期不能晚于结束日期。");
            } else {
                hotel_range_stats(from, to);
            }
        } else {
            hotel_type_stats();
        }
    }
}

void ui_run(void)
{
    int c;     for (;;) {         printf("\n酒店客房入住信息查询系统  客房%d 客户%d 入住%d\n",
               g_roomCount, g_customerCount, g_stayCount);
        puts("1客房管理 2客户管理 3入住管理 4信息查询 5数据统计 6客户信息 0退出");         c = input_int("请选择: ", 0, 6);
        if (c == 0) {             fileio_save();             return;
        }
        if (c == 1) {             room_menu();             fileio_save();
        } else if (c == 2) {
            customer_menu();             fileio_save();
        } else if (c == 3) {
            stay_menu();             fileio_save();
        } else if (c == 4) {
            query_menu();
        } else if (c == 5) {
            stats_menu();
        } else {
            hotel_list_customers();
        }
    }
}

/* ===== 7. main.c（程序入口） ===== */
#include <stdlib.h>

int main(void)
{
    ui_init_console();     if (hotel_init() != 0) {         return 1;
    }
    atexit(hotel_free);     fileio_load();     ui_run();     fileio_save();     hotel_free();
    return 0;
}
