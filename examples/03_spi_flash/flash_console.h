#ifndef FLASH_CONSOLE_H
#define FLASH_CONSOLE_H

#include <stdbool.h>
#include "sst26.h"

bool flash_console_boot_test(sst26_dev_t *flash);
void flash_console_poll(sst26_dev_t *flash);

#endif /* FLASH_CONSOLE_H */
