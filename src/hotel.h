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
