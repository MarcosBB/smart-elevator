/* WARNING if type checker is not performed, translation could contain errors ! */

#include "ElevatorSystem.h"

/* Clause SEES */
#include "ElevatorContext.h"

/* Clause CONCRETE_CONSTANTS */
/* Basic constants */

/* Array and record constants */
/* Clause CONCRETE_VARIABLES */

static int32_t ElevatorSystem__current_floor_i[ElevatorContext__ELEVATOR_COUNT+1];
static ElevatorContext__DIRECTION ElevatorSystem__travel_direction_i[ElevatorContext__ELEVATOR_COUNT+1];
static bool ElevatorSystem__doors_open_i[ElevatorContext__ELEVATOR_COUNT+1];
static bool ElevatorSystem__pending_up_i[ElevatorContext__MAX_FLOOR+1];
static bool ElevatorSystem__pending_down_i[ElevatorContext__MAX_FLOOR+1];
static int32_t ElevatorSystem__assigned_up_i[ElevatorContext__MAX_FLOOR+1];
static int32_t ElevatorSystem__assigned_down_i[ElevatorContext__MAX_FLOOR+1];
static bool ElevatorSystem__cabin_req_i[ElevatorContext__ELEVATOR_COUNT+1][ElevatorContext__MAX_FLOOR+1];
/* Clause INITIALISATION */
void ElevatorSystem__INITIALISATION(void)
{
    
    unsigned int i = 0, j= 0;
    for(i = 0; i <= ElevatorContext__ELEVATOR_COUNT;i++)
    {
        ElevatorSystem__current_floor_i[i] = 0;
    }
    for(i = 0; i <= ElevatorContext__ELEVATOR_COUNT;i++)
    {
        ElevatorSystem__travel_direction_i[i] = ElevatorContext__idle;
    }
    for(i = 0; i <= ElevatorContext__ELEVATOR_COUNT;i++)
    {
        ElevatorSystem__doors_open_i[i] = false;
    }
    for(i = 0; i <= ElevatorContext__MAX_FLOOR;i++)
    {
        ElevatorSystem__pending_up_i[i] = false;
    }
    for(i = 0; i <= ElevatorContext__MAX_FLOOR;i++)
    {
        ElevatorSystem__pending_down_i[i] = false;
    }
    for(i = 0; i <= ElevatorContext__MAX_FLOOR;i++)
    {
        ElevatorSystem__assigned_up_i[i] = 0;
    }
    for(i = 0; i <= ElevatorContext__MAX_FLOOR;i++)
    {
        ElevatorSystem__assigned_down_i[i] = 0;
    }
    for(i = 0; i <= ElevatorContext__ELEVATOR_COUNT;i++)
    {
        for(j = 0; j <= ElevatorContext__MAX_FLOOR;j++)
        {
            ElevatorSystem__cabin_req_i[i][j] = false;
        }
    }
}

/* Clause OPERATIONS */

void ElevatorSystem__RequestHallUp(int32_t requested_floor)
{
    ElevatorSystem__pending_up_i[requested_floor] = true;
}

void ElevatorSystem__RequestHallUp_OK(int32_t requested_floor, bool *is_valid)
{
    if(((requested_floor) >= (0)) &&
    ((requested_floor) < (ElevatorContext__MAX_FLOOR)))
    {
        {
            bool pending;
            int32_t assigned;
            
            pending = ElevatorSystem__pending_up_i[requested_floor];
            assigned = ElevatorSystem__assigned_up_i[requested_floor];
            (*is_valid) = (((pending == false) &&(assigned == 0)) ? true : false);
        }
    }
    else
    {
        (*is_valid) = false;
    }
}

void ElevatorSystem__RequestHallDown(int32_t requested_floor)
{
    ElevatorSystem__pending_down_i[requested_floor] = true;
}

void ElevatorSystem__RequestHallDown_OK(int32_t requested_floor, bool *is_valid)
{
    if(((requested_floor) > (0)) &&
    ((requested_floor) <= (ElevatorContext__MAX_FLOOR)))
    {
        {
            bool pending;
            int32_t assigned;
            
            pending = ElevatorSystem__pending_down_i[requested_floor];
            assigned = ElevatorSystem__assigned_down_i[requested_floor];
            (*is_valid) = (((pending == false) &&(assigned == 0)) ? true : false);
        }
    }
    else
    {
        (*is_valid) = false;
    }
}

void ElevatorSystem__AssignElevatorUp(int32_t call_floor)
{
    int32_t elevator;
    int32_t chosen;
    int32_t best_cost;
    int32_t floor_here;
    ElevatorContext__DIRECTION dir_here;
    int32_t cost;
    
    chosen = 1;
    best_cost = 2 * ElevatorContext__MAX_FLOOR+1;
    floor_here = 0;
    dir_here = ElevatorContext__idle;
    cost = 0;
    elevator = 1;
    while((elevator) <= (ElevatorContext__ELEVATOR_COUNT))
    {
        floor_here = ElevatorSystem__current_floor_i[elevator];
        if((floor_here) <= (call_floor))
        {
            cost = call_floor-floor_here;
        }
        else
        {
            cost = floor_here-call_floor;
        }
        dir_here = ElevatorSystem__travel_direction_i[elevator];
        if(!((dir_here == ElevatorContext__idle) ||
            (((dir_here == ElevatorContext__up) &&
                    ((call_floor) >= (floor_here))))))
        {
            cost = cost+ElevatorContext__MAX_FLOOR;
        }
        if((cost) < (best_cost))
        {
            chosen = elevator;
            best_cost = cost;
        }
        elevator = elevator+1;
    }
    ElevatorSystem__pending_up_i[call_floor] = false;
    ElevatorSystem__assigned_up_i[call_floor] = chosen;
}

void ElevatorSystem__AssignElevatorUp_OK(int32_t call_floor, bool *is_valid)
{
    if(((call_floor) >= (0)) &&
    ((call_floor) <= (ElevatorContext__MAX_FLOOR)))
    {
        (*is_valid) = ElevatorSystem__pending_up_i[call_floor];
    }
    else
    {
        (*is_valid) = false;
    }
}

void ElevatorSystem__AssignElevatorDown(int32_t call_floor)
{
    int32_t elevator;
    int32_t chosen;
    int32_t best_cost;
    int32_t floor_here;
    ElevatorContext__DIRECTION dir_here;
    int32_t cost;
    
    chosen = 1;
    best_cost = 2 * ElevatorContext__MAX_FLOOR+1;
    floor_here = 0;
    dir_here = ElevatorContext__idle;
    cost = 0;
    elevator = 1;
    while((elevator) <= (ElevatorContext__ELEVATOR_COUNT))
    {
        floor_here = ElevatorSystem__current_floor_i[elevator];
        if((floor_here) <= (call_floor))
        {
            cost = call_floor-floor_here;
        }
        else
        {
            cost = floor_here-call_floor;
        }
        dir_here = ElevatorSystem__travel_direction_i[elevator];
        if(!((dir_here == ElevatorContext__idle) ||
            (((dir_here == ElevatorContext__down) &&
                    ((call_floor) <= (floor_here))))))
        {
            cost = cost+ElevatorContext__MAX_FLOOR;
        }
        if((cost) < (best_cost))
        {
            chosen = elevator;
            best_cost = cost;
        }
        elevator = elevator+1;
    }
    ElevatorSystem__pending_down_i[call_floor] = false;
    ElevatorSystem__assigned_down_i[call_floor] = chosen;
}

void ElevatorSystem__AssignElevatorDown_OK(int32_t call_floor, bool *is_valid)
{
    if(((call_floor) >= (0)) &&
    ((call_floor) <= (ElevatorContext__MAX_FLOOR)))
    {
        (*is_valid) = ElevatorSystem__pending_down_i[call_floor];
    }
    else
    {
        (*is_valid) = false;
    }
}

void ElevatorSystem__RequestCabin(int32_t elevator, int32_t destination_floor)
{
    ElevatorSystem__cabin_req_i[elevator][destination_floor] = true;
}

void ElevatorSystem__RequestCabin_OK(int32_t elevator, int32_t destination_floor, bool *is_valid)
{
    if(((((elevator) >= (1)) &&
            ((elevator) <= (ElevatorContext__ELEVATOR_COUNT))) &&
        ((destination_floor) >= (0))) &&
    ((destination_floor) <= (ElevatorContext__MAX_FLOOR)))
    {
        {
            int32_t floor_here;
            bool requested;
            
            floor_here = ElevatorSystem__current_floor_i[elevator];
            requested = ElevatorSystem__cabin_req_i[elevator][destination_floor];
            (*is_valid) = ((((destination_floor) != (floor_here)) &&(requested == false)) ? true : false);
        }
    }
    else
    {
        (*is_valid) = false;
    }
}

void ElevatorSystem__MoveOneStep(int32_t elevator)
{
    int32_t floor_here;
    int32_t target_floor;
    bool found;
    int32_t best;
    int32_t best_dist;
    int32_t dist;
    bool cabin_here;
    int32_t up_here;
    int32_t down_here;
    
    floor_here = ElevatorSystem__current_floor_i[elevator];
    found = false;
    best = floor_here;
    best_dist = ElevatorContext__MAX_FLOOR+1;
    dist = 0;
    cabin_here = false;
    up_here = 0;
    down_here = 0;
    target_floor = 0;
    while((target_floor) <= (ElevatorContext__MAX_FLOOR))
    {
        cabin_here = ElevatorSystem__cabin_req_i[elevator][target_floor];
        up_here = ElevatorSystem__assigned_up_i[target_floor];
        down_here = ElevatorSystem__assigned_down_i[target_floor];
        if(((cabin_here == true) ||
            (up_here == elevator)) ||
        (down_here == elevator))
        {
            if((floor_here) <= (target_floor))
            {
                dist = target_floor-floor_here;
            }
            else
            {
                dist = floor_here-target_floor;
            }
            if((dist) < (best_dist))
            {
                found = true;
                best = target_floor;
                best_dist = dist;
            }
        }
        target_floor = target_floor+1;
    }
    if(found == true)
    {
        if((best) > (floor_here))
        {
            ElevatorSystem__current_floor_i[elevator] = floor_here+1;
            ElevatorSystem__travel_direction_i[elevator] = ElevatorContext__up;
        }
        else if((best) < (floor_here))
        {
            ElevatorSystem__current_floor_i[elevator] = floor_here-1;
            ElevatorSystem__travel_direction_i[elevator] = ElevatorContext__down;
        }
    }
}

void ElevatorSystem__MoveOneStep_OK(int32_t elevator, bool *is_valid)
{
    if(((elevator) >= (1)) &&
    ((elevator) <= (ElevatorContext__ELEVATOR_COUNT)))
    {
        {
            bool open_here;
            
            open_here = ElevatorSystem__doors_open_i[elevator];
            (*is_valid) = ((open_here == false) ? true : false);
        }
    }
    else
    {
        (*is_valid) = false;
    }
}

void ElevatorSystem__OpenDoors(int32_t elevator)
{
    int32_t floor_here;
    int32_t up_here;
    int32_t down_here;
    
    floor_here = ElevatorSystem__current_floor_i[elevator];
    ElevatorSystem__doors_open_i[elevator] = true;
    ElevatorSystem__travel_direction_i[elevator] = ElevatorContext__idle;
    ElevatorSystem__cabin_req_i[elevator][floor_here] = false;
    up_here = ElevatorSystem__assigned_up_i[floor_here];
    if(up_here == elevator)
    {
        ElevatorSystem__assigned_up_i[floor_here] = 0;
    }
    down_here = ElevatorSystem__assigned_down_i[floor_here];
    if(down_here == elevator)
    {
        ElevatorSystem__assigned_down_i[floor_here] = 0;
    }
}

void ElevatorSystem__OpenDoors_OK(int32_t elevator, bool *is_valid)
{
    if(((elevator) >= (1)) &&
    ((elevator) <= (ElevatorContext__ELEVATOR_COUNT)))
    {
        {
            int32_t floor_here;
            bool open_here;
            bool cabin_here;
            int32_t up_here;
            int32_t down_here;
            
            floor_here = ElevatorSystem__current_floor_i[elevator];
            open_here = ElevatorSystem__doors_open_i[elevator];
            cabin_here = ElevatorSystem__cabin_req_i[elevator][floor_here];
            up_here = ElevatorSystem__assigned_up_i[floor_here];
            down_here = ElevatorSystem__assigned_down_i[floor_here];
            (*is_valid) = (((open_here == false) &&((((cabin_here == true) ||(up_here == elevator)) ||(down_here == elevator)))) ? true : false);
        }
    }
    else
    {
        (*is_valid) = false;
    }
}

void ElevatorSystem__CloseDoors(int32_t elevator)
{
    ElevatorSystem__doors_open_i[elevator] = false;
}

void ElevatorSystem__CloseDoors_OK(int32_t elevator, bool *is_valid)
{
    if(((elevator) >= (1)) &&
    ((elevator) <= (ElevatorContext__ELEVATOR_COUNT)))
    {
        (*is_valid) = ElevatorSystem__doors_open_i[elevator];
    }
    else
    {
        (*is_valid) = false;
    }
}

void ElevatorSystem__GetElevatorState(int32_t elevator, int32_t *position, ElevatorContext__DIRECTION *direction, bool *doors_status)
{
    (*position) = ElevatorSystem__current_floor_i[elevator];
    (*direction) = ElevatorSystem__travel_direction_i[elevator];
    (*doors_status) = ElevatorSystem__doors_open_i[elevator];
}

void ElevatorSystem__GetElevatorPosition(int32_t elevator, int32_t *position)
{
    (*position) = ElevatorSystem__current_floor_i[elevator];
}

void ElevatorSystem__GetElevatorDirection(int32_t elevator, ElevatorContext__DIRECTION *direction)
{
    (*direction) = ElevatorSystem__travel_direction_i[elevator];
}

void ElevatorSystem__GetElevatorDoorsStatus(int32_t elevator, bool *doors_status)
{
    (*doors_status) = ElevatorSystem__doors_open_i[elevator];
}

void ElevatorSystem__QueryCabinRequest(int32_t elevator, int32_t query_floor, bool *has_cabin_request)
{
    (*has_cabin_request) = ElevatorSystem__cabin_req_i[elevator][query_floor];
}

void ElevatorSystem__QueryPendingUp(int32_t query_floor, bool *is_pending)
{
    (*is_pending) = ElevatorSystem__pending_up_i[query_floor];
}

void ElevatorSystem__QueryPendingDown(int32_t query_floor, bool *is_pending)
{
    (*is_pending) = ElevatorSystem__pending_down_i[query_floor];
}

void ElevatorSystem__QueryAssignedUp(int32_t query_floor, int32_t *assigned_elevator)
{
    (*assigned_elevator) = ElevatorSystem__assigned_up_i[query_floor];
}

void ElevatorSystem__QueryAssignedDown(int32_t query_floor, int32_t *assigned_elevator)
{
    (*assigned_elevator) = ElevatorSystem__assigned_down_i[query_floor];
}

