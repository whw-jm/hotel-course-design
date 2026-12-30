#include "fileio.h"
#include "hotel.h"
#include "ui.h"

#include <stdlib.h>

int main(void)
{
    ui_init_console();
    if (hotel_init() != 0) {
        return 1;
    }
    atexit(hotel_free);
    fileio_load();
    ui_run();
    fileio_save();
    hotel_free();
    return 0;
}
