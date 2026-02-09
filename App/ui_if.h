#ifndef UI_IF_H
#define UI_IF_H

/*
 * UI interface stub: placeholder for serial screen communications.
 */

#include <stdbool.h>
#include "app_types.h"

bool UI_ReadCommand(FeedCommand *cmd_out);
void UI_SendStatus(const FeedStatus *status);

#endif /* UI_IF_H */
