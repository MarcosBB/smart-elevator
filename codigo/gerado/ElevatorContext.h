#ifndef _ElevatorContext_h
#define _ElevatorContext_h

#include <stdint.h>
#include <stdbool.h>
#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */


/* Clause SETS */
typedef enum
{
    ElevatorContext__up,
    ElevatorContext__down,
    ElevatorContext__idle
    
} ElevatorContext__DIRECTION;
#define ElevatorContext__DIRECTION__max 3

/* Clause CONCRETE_CONSTANTS */
/* Basic constants */
#define ElevatorContext__MAX_FLOOR 29
#define ElevatorContext__ELEVATOR_COUNT 4
/* Array and record constants */



/* Clause CONCRETE_VARIABLES */

extern void ElevatorContext__INITIALISATION(void);


#ifdef __cplusplus
}
#endif /* __cplusplus */


#endif /* _ElevatorContext_h */
