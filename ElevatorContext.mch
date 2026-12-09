MACHINE ElevatorContext

/* =====================================================================
   Máquina de contexto - Sistema de Elevador Inteligente
   -----------------------------------------------------------------
   CONCRETE_CONSTANTS com tipos inteiros delimitados permitem que o
   B0 Check do Atelier-B aceite as constantes ao verificar a cadeia
   de implementação. Os valores são fixados em ElevatorContext_i.imp.

   ===================================================================== */

SETS
    /* idle = elevador parado (sem direção de movimento) */
    DIRECTION = {up, down, idle}

CONCRETE_CONSTANTS
    MAX_FLOOR,
    ELEVATOR_COUNT

ABSTRACT_CONSTANTS
    BOOL_TO_NAT

PROPERTIES
    MAX_FLOOR      : 1..MAXINT          &
    ELEVATOR_COUNT : 1..MAXINT          &
    MAX_FLOOR      = 29                 &
    ELEVATOR_COUNT = 4                  &
    BOOL_TO_NAT    : BOOL --> {0, 1}    &
    BOOL_TO_NAT    = {FALSE |-> 0, TRUE |-> 1}

END
