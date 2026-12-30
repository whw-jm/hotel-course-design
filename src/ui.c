#include "ui.h"
#include "fileio.h"
#include "hotel.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#endif
void ui_init_console(void)
{
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
}

static int input_int(const char *p, int lo, int hi){
    int x;

    for (;;) {
        printf("%s", p);
        if (scanf("%d", &x) == 1 && x >= lo && x <= hi) {
            getchar();
            return x;
        }
        while (getchar() != '\n') {
        }
        puts("输入错误。");
    }
}

static void input_str(const char *p, const char *fmt, char *buf){
    printf("%s", p);
    if (scanf(fmt, buf) != 1) {
        exit(0);
    }
}

static double input_double(const char *p)
{
    double x;

    for (;;) {
        printf("%s", p);
        if (scanf("%lf", &x) == 1 && x > 0) {
            getchar();
            return x;
        }
        while (getchar() != '\n') {
        }
        puts("输入错误。");
    }
}

static void input_date(const char *p, char *buf){
    for (;;) {
        input_str(p, "%10s", buf);
        if (is_valid_date(buf)) {
            return;
        }
        puts("日期错误。");
    }
}

static void input_opt_date(const char *p, char *buf){
    for (;;) {
        input_str(p, "%10s", buf);
        if (strcmp(buf, "*") == 0 || is_valid_date(buf)) {
            return;
        }
        puts("日期错误。");
    }
}

static void room_menu(void){
    int c;

    for (;;) {
        puts("\n1添加 2修改 3删除 4查询 0返回");
        c = input_int("客房管理: ", 0, 4);
        if (c == 0) return;
        if (c == 1) {
            Room r;
            input_str("房间编号: ", "%7s", r.roomNo);
            r.type = input_int("类型(1单 2双 3套): ", 1, 3);
            r.floor = input_int("楼层: ", 1, 20);
            r.price = input_double("价格: ");
            r.status = input_int("状态(1空闲 2维修): ", 1, 2) == 1 ? 0 : 2;
            hotel_add_room(&r);
        } else if (c == 2) {
            char no[ROOM_NO_LEN];
            int type, floor;
            double price;
            input_str("房间编号: ", "%7s", no);
            type = input_int("新类型(1单 2双 3套): ", 1, 3);
            floor = input_int("新楼层: ", 1, 20);
            price = input_double("新价格: ");
            hotel_modify_room(no, type, floor, price);
        } else if (c == 3) {
            char no[ROOM_NO_LEN];
            input_str("房间编号: ", "%7s", no);
            hotel_delete_room(no);
        } else {
            char no[ROOM_NO_LEN];
            input_str("房间编号: ", "%7s", no);
            hotel_show_room(no);
        }
    }
}

static void customer_menu(void)
{
    int c;

    for (;;) {
        puts("\n1添加 2修改 3删除 4查询 5全部 0返回");
        c = input_int("客户管理: ", 0, 5);
        if (c == 0) return;
        if (c == 1) {
            Customer x;
            input_str("客户编号: ", "%11s", x.customerNo);
            input_str("身份证号: ", "%18s", x.idCard);
            input_str("姓名: ", "%31s", x.name);
            x.gender = input_int("性别(1男 2女): ", 1, 2);
            input_str("电话: ", "%19s", x.phone);
            hotel_add_customer(&x);
        } else if (c == 2) {
            char no[CUSTOMER_NO_LEN], id[ID_CARD_LEN], name[NAME_LEN], phone[PHONE_LEN];
            int gender;
            input_str("客户编号: ", "%11s", no);
            input_str("新身份证号: ", "%18s", id);
            input_str("新姓名: ", "%31s", name);
            gender = input_int("新性别(1男 2女): ", 1, 2);
            input_str("新电话: ", "%19s", phone);
            hotel_modify_customer(no, id, name, gender, phone);
        } else if (c == 3) {
            char no[CUSTOMER_NO_LEN];
            input_str("客户编号: ", "%11s", no);
            hotel_delete_customer(no);
        } else if (c == 4) {
            char key[ID_CARD_LEN + CUSTOMER_NO_LEN];
            input_str("客户编号或身份证号: ", "%30s", key);
            hotel_show_customer(key);
        } else {
            hotel_list_customers();
        }
    }
}

static void stay_menu(void)
{
    int c;

    for (;;) {
        puts("\n1入住 2修改 3删除 4退房 0返回");
        c = input_int("入住管理: ", 0, 4);
        if (c == 0) return;
        if (c == 1) {
            char no[CUSTOMER_NO_LEN], room[ROOM_NO_LEN], in[DATE_LEN], out[DATE_LEN];
            int rec;
            input_str("客户编号: ", "%11s", no);
            input_str("房间编号: ", "%7s", room);
            input_date("入住日期: ", in);
            input_date("退房日期: ", out);
            if (hotel_checkin(no, room, in, out, &rec) == 0) {
                printf("入住成功，序号%d。\n", rec);
            }
        } else if (c == 2) {
            char no[CUSTOMER_NO_LEN], room[ROOM_NO_LEN], in[DATE_LEN], out[DATE_LEN];
            int rec = input_int("入住序号: ", 1, 999999);
            input_str("新客户编号: ", "%11s", no);
            input_str("新房间编号: ", "%7s", room);
            input_date("新入住日期: ", in);
            input_date("新退房日期: ", out);
            hotel_modify_stay(rec, no, room, in, out);
        } else if (c == 3) {
            hotel_delete_stay(input_int("入住序号: ", 1, 999999));
        } else {
            hotel_checkout(input_int("入住序号: ", 1, 999999));
        }
    }
}

static void query_menu(void)
{
    int c;

    hotel_list_customers();
    for (;;) {
        puts("\n1按客户查询 2组合查询 3排序查询 0返回");
        c = input_int("信息查询: ", 0, 3);
        if (c == 0) return;
        if (c == 1) {
            char key[ID_CARD_LEN + CUSTOMER_NO_LEN];
            int i;
            input_str("客户编号或身份证号: ", "%30s", key);
            i = find_customer_by_key(key);
            if (i < 0) {
                puts("没有找到客户。");
            } else {
                hotel_show_customer(key);
                hotel_query_by_customer(g_customers[i].customerNo);
            }
        } else if (c == 2) {
            char no[CUSTOMER_NO_LEN], room[ROOM_NO_LEN], from[DATE_LEN], to[DATE_LEN];
            input_str("客户编号(*不限): ", "%11s", no);
            input_str("房间编号(*不限): ", "%7s", room);
            input_opt_date("入住日期起(*不限): ", from);
            input_opt_date("入住日期止(*不限): ", to);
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
    int c;

    for (;;) {
        puts("\n1每日入住 2日期区间 3房型统计 0返回");
        c = input_int("数据统计: ", 0, 3);
        if (c == 0) return;
        if (c == 1) {
            hotel_daily_stats();
        } else if (c == 2) {
            char from[DATE_LEN], to[DATE_LEN];
            input_date("起始日期: ", from);
            input_date("结束日期: ", to);
            if (strcmp(from, to) > 0) {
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
    int c;

    for (;;) {
        printf("\n酒店客房入住信息查询系统  客房%d 客户%d 入住%d\n",
               g_roomCount, g_customerCount, g_stayCount);
        puts("1客房管理 2客户管理 3入住管理 4信息查询 5数据统计 6客户信息 0退出");
        c = input_int("请选择: ", 0, 6);
        if (c == 0) {
            fileio_save();
            return;
        }
        if (c == 1) {
            room_menu();
            fileio_save();
        } 
        else if (c == 2) {
            customer_menu();
            fileio_save();
        }
        else if (c == 3) {
            stay_menu();
            fileio_save();
        } 
        else if (c == 4) {
            query_menu();
        } 
        else if (c == 5) {
            stats_menu();
        }
        else {
            hotel_list_customers();
        }
    }
}
