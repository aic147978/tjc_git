#ifndef SAFETY_IF_H
#define SAFETY_IF_H

/*
 * Safety interface stub: emergency stop & interlock inputs.
 */

#include <stdbool.h>

bool Safety_GetEStop(void);
bool Safety_GetInterlock(void);

#endif /* SAFETY_IF_H */
