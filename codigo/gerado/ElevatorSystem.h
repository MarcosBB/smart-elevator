#ifndef _ElevatorSystem_h
#define _ElevatorSystem_h

#include <stdint.h>
#include <stdbool.h>
/* Clause SEES */
#include "ElevatorContext.h"

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */


/* Clause SETS */

/* Clause CONCRETE_CONSTANTS */
/* Basic constants */
/* Array and record constants */

/* Clause CONCRETE_VARIABLES */

extern void ElevatorSystem__INITIALISATION(void);

/* Clause OPERATIONS */

extern void ElevatorSystem__RequestHallUp(int32_t requested_floor);
extern void ElevatorSystem__RequestHallUp_OK(int32_t requested_floor, bool *is_valid);
extern void ElevatorSystem__RequestHallDown(int32_t requested_floor);
extern void ElevatorSystem__RequestHallDown_OK(int32_t requested_floor, bool *is_valid);
extern void ElevatorSystem__AssignElevatorUp(int32_t call_floor);
extern void ElevatorSystem__AssignElevatorUp_OK(int32_t call_floor, bool *is_valid);
extern void ElevatorSystem__AssignElevatorDown(int32_t call_floor);
extern void ElevatorSystem__AssignElevatorDown_OK(int32_t call_floor, bool *is_valid);
extern void ElevatorSystem__RequestCabin(int32_t elevator, int32_t destination_floor);
extern void ElevatorSystem__RequestCabin_OK(int32_t elevator, int32_t destination_floor, bool *is_valid);
extern void ElevatorSystem__MoveOneStep(int32_t elevator);
extern void ElevatorSystem__MoveOneStep_OK(int32_t elevator, bool *is_valid);
extern void ElevatorSystem__OpenDoors(int32_t elevator);
extern void ElevatorSystem__OpenDoors_OK(int32_t elevator, bool *is_valid);
extern void ElevatorSystem__CloseDoors(int32_t elevator);
extern void ElevatorSystem__CloseDoors_OK(int32_t elevator, bool *is_valid);
extern void ElevatorSystem__GetElevatorState(int32_t elevator, int32_t *position, ElevatorContext__DIRECTION *direction, bool *doors_status);
extern void ElevatorSystem__GetElevatorPosition(int32_t elevator, int32_t *position);
extern void ElevatorSystem__GetElevatorDirection(int32_t elevator, ElevatorContext__DIRECTION *direction);
extern void ElevatorSystem__GetElevatorDoorsStatus(int32_t elevator, bool *doors_status);
extern void ElevatorSystem__QueryCabinRequest(int32_t elevator, int32_t query_floor, bool *has_cabin_request);
extern void ElevatorSystem__QueryPendingUp(int32_t query_floor, bool *is_pending);
extern void ElevatorSystem__QueryPendingDown(int32_t query_floor, bool *is_pending);
extern void ElevatorSystem__QueryAssignedUp(int32_t query_floor, int32_t *assigned_elevator);
extern void ElevatorSystem__QueryAssignedDown(int32_t query_floor, int32_t *assigned_elevator);

#ifdef __cplusplus
}
#endif /* __cplusplus */


#endif /* _ElevatorSystem_h */
