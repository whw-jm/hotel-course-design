# 课程设计设计说明

## 1. 题目

酒店客房入住信息查询系统（题目6，学号尾号为6）。

## 2. 功能要求

系统管理三类信息：

- 客房：房间编号、房间类型、所在楼层、房间价格、房间状态。
- 客户：客户编号、身份证号、姓名、性别、联系电话。
- 入住记录：入住序号、客户编号、房间编号、入住日期、退房日期、入住状态。

功能包括：三类信息的录入、修改、删除；按房间编号查询客房；按客户编号或身份证号查询客户；按客户查询全部入住记录；按客户编号、房间编号、入住日期组合查询；按入住日期、房间编号、客户编号排序查询；每日入住人数统计、日期区间统计、按房型统计入住次数和营业收入；三个文件保存数据。

## 3. 数据结构

### 3.1 客房

```c
typedef struct {
    char roomNo[8];
    int type;        /* 1单人间 2双人间 3套房 */
    int floor;
    double price;
    int status;      /* 0空闲 1入住 2维修 */
} Room;
```

客房最多80间，用 `Room g_rooms[80]` 保存。

### 3.2 客户

```c
typedef struct {
    char customerNo[12];
    char idCard[19];
    char name[32];
    int gender;      /* 1男 2女 */
    char phone[20];
} Customer;
```

客户数量没有上限，用动态数组保存。程序开始时申请8个单元，不够时用 `realloc` 把容量扩大一倍；程序退出时用 `free` 释放。

### 3.3 入住记录

```c
typedef struct {
    int recordNo;
    char customerNo[12];
    char roomNo[8];
    char checkIn[11];
    char checkOut[11];
    int status;      /* 0在住 1已退房 */
} Stay;
```

入住记录也用动态数组保存，初始容量8，不够时用 `realloc` 扩大。入住序号由程序自动生成，取当前最大序号加1。

## 4. 模块划分

| 文件 | 作用 |
| --- | --- |
| main.c | 程序入口：初始化、读文件、运行菜单、保存、释放内存 |
| ui.c / ui.h | 菜单、输入检查、结果显示 |
| hotel.c / hotel.h | 结构体、动态数组、增删改、入住冲突、房间状态、查询、排序、统计 |
| fileio.c / fileio.h | 三个数据文件的读写 |

模块结构图：

![系统模块结构图](module_structure.png)

### 4.1 主要函数接口

| 模块 | 主要函数 | 作用 |
| --- | --- | --- |
| 初始化 | hotel_init、hotel_free、hotel_reserve_customers、hotel_reserve_stays | 申请、扩大和释放动态数组 |
| 客房 | hotel_add_room、hotel_modify_room、hotel_delete_room、hotel_show_room | 客房增删改查 |
| 客户 | hotel_add_customer、hotel_modify_customer、hotel_delete_customer、hotel_show_customer、hotel_list_customers | 客户增删改查 |
| 入住 | hotel_checkin、hotel_modify_stay、hotel_delete_stay、hotel_checkout | 入住、修改、删除、退房、显示 |
| 查询 | hotel_query_by_customer、hotel_query_combined、hotel_query_sorted | 按客户、组合、排序查询 |
| 统计 | hotel_daily_stats、hotel_range_stats、hotel_type_stats | 每日、日期区间、房型统计 |
| 文件 | fileio_load、fileio_save | 读取、保存三个文件 |
| 界面 | ui_init_console、ui_run | 控制台初始化和主菜单 |

## 5. 文件格式

三个文件都是文本文件，第一行是以 `#` 开头的说明，每条记录一行，字段用 `|` 分隔。房间类型、状态、性别和入住状态在文件里用数字保存。

```text
# HOTEL_ROOM_DATA v1
ROOM|101|1|1|199.00|0

# HOTEL_CUSTOMER_DATA v1
CUSTOMER|C001|350102199001011234|张三|1|13800138001

# HOTEL_STAY_DATA v1
STAY|1|C001|101|2025-10-01|2025-10-03|1
```

程序启动时按客房、客户、入住记录的顺序读取；文件不存在时自动创建。每次添加、修改、删除、入住、退房后都调用 `fileio_save` 保存。格式不对、日期不合法、客户或房间不存在的记录会跳过。

## 6. 主要处理规则

1. 房间编号、客户编号、身份证号不能重复。
2. 客户和入住记录的数量不设固定上限，容量不够时用 `realloc` 扩大。
3. 日期必须是真实日期，退房日期不能早于入住日期。
4. 同一房间的时间冲突按闭区间判断，退房当天也算占用。
5. 维修中的房间不能办理入住。
6. 有在住记录的房间状态为“入住”，没有在住记录时自动变为“空闲”；维修状态保留。
7. 有入住记录的客房或客户不能删除。
8. 营业收入按房间当前价格乘住宿天数计算，同一天入住和退房按1天计算。
9. 程序退出时调用 `hotel_free` 释放客户和入住记录数组。

## 7. 编译和运行

```bat
gcc -std=c11 -Wall -Wextra -O2 -static -finput-charset=UTF-8 -fexec-charset=UTF-8 src\hotel.c src\fileio.c src\ui.c src\main.c -o hotel_system.exe
```

也可以直接双击 `编译.bat` 或 `运行.bat`。`hotel_system_single.c` 是合并成一个文件的单文件版，方便在小熊猫C++里运行。
