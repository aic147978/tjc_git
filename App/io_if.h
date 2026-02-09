#ifndef IO_IF_H
#define IO_IF_H

/*
 * IO interface stub: maintains valve states in memory only.
 */

#include <stdint.h>
#include <stdbool.h>
#include "config.h"

void IO_Init(void);
void IO_SetValve(uint8_t valve_id, bool on);
bool IO_GetValve(uint8_t valve_id);
void IO_GetAll(bool *states, uint8_t max_count);

#endif /* IO_IF_H */
