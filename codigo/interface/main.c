/*
 * Smart Elevator - interface de terminal (ncurses)
 *
 * Interface "burra": não tem nenhuma regra do sistema. Ela só desenha o
 * estado lido pelas operações de consulta e, para cada comando, chama a
 * operação de verificação (*_OK) e, se ela devolver TRUE, a operação real.
 *
 * Só inclui os headers gerados pelo Atelier B (ElevatorSystem.h, que
 * inclui ElevatorContext.h) e bibliotecas padrão.
 */
#include <ncurses.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "ElevatorSystem.h"

#define FLOOR_COUNT (ElevatorContext__MAX_FLOOR + 1)
#define ELEVATOR_COUNT ElevatorContext__ELEVATOR_COUNT

#define LOG_SIZE 6
#define CELL_WIDTH 7
#define BUILDING_TOP 3
#define COL_FLOOR 1
#define COL_UP 8
#define COL_DOWN 15
#define COL_SHAFTS 23

enum { COR_PADRAO = 1, COR_PENDENTE, COR_ATRIBUIDA, COR_FECHADO, COR_ABERTO, COR_DESTINO, COR_ERRO };

static char log_lines[LOG_SIZE][128];
static int log_errors[LOG_SIZE];
static int log_count = 0;

static int selected_floor = 0;
static int selected_elevator = 1;
static bool auto_mode = false;

/* ------------------------------------------------------------------ */
/* registro de mensagens                                               */
/* ------------------------------------------------------------------ */

static void log_message(bool is_error, const char *format, ...)
{
    if (log_count == LOG_SIZE) {
        memmove(log_lines[0], log_lines[1], sizeof(log_lines[0]) * (LOG_SIZE - 1));
        memmove(&log_errors[0], &log_errors[1], sizeof(log_errors[0]) * (LOG_SIZE - 1));
        log_count--;
    }
    va_list args;
    va_start(args, format);
    vsnprintf(log_lines[log_count], sizeof(log_lines[0]), format, args);
    va_end(args);
    log_errors[log_count] = is_error;
    log_count++;
}

/* ------------------------------------------------------------------ */
/* comandos: sempre *_OK antes da operação                             */
/* ------------------------------------------------------------------ */

static void command_hall_up(int floor)
{
    bool ok;
    ElevatorSystem__RequestHallUp_OK(floor, &ok);
    if (ok) {
        ElevatorSystem__RequestHallUp(floor);
        log_message(false, "RequestHallUp(%d)", floor);
    } else {
        log_message(true, "RequestHallUp_OK(%d) = FALSE: recusada", floor);
    }
}

static void command_hall_down(int floor)
{
    bool ok;
    ElevatorSystem__RequestHallDown_OK(floor, &ok);
    if (ok) {
        ElevatorSystem__RequestHallDown(floor);
        log_message(false, "RequestHallDown(%d)", floor);
    } else {
        log_message(true, "RequestHallDown_OK(%d) = FALSE: recusada", floor);
    }
}

static void command_cabin(int elevator, int floor)
{
    bool ok;
    ElevatorSystem__RequestCabin_OK(elevator, floor, &ok);
    if (ok) {
        ElevatorSystem__RequestCabin(elevator, floor);
        log_message(false, "RequestCabin(E%d, %d)", elevator, floor);
    } else {
        log_message(true, "RequestCabin_OK(E%d, %d) = FALSE: recusada", elevator, floor);
    }
}

/* despacha todas as chamadas de corredor que o sistema aceitar */
static void command_dispatch_all(bool quiet)
{
    int dispatched = 0;
    for (int floor = 0; floor < FLOOR_COUNT; floor++) {
        bool ok;
        int32_t elevator;
        ElevatorSystem__AssignElevatorUp_OK(floor, &ok);
        if (ok) {
            ElevatorSystem__AssignElevatorUp(floor);
            ElevatorSystem__QueryAssignedUp(floor, &elevator);
            log_message(false, "AssignElevatorUp(%d) -> E%d", floor, elevator);
            dispatched++;
        }
        ElevatorSystem__AssignElevatorDown_OK(floor, &ok);
        if (ok) {
            ElevatorSystem__AssignElevatorDown(floor);
            ElevatorSystem__QueryAssignedDown(floor, &elevator);
            log_message(false, "AssignElevatorDown(%d) -> E%d", floor, elevator);
            dispatched++;
        }
    }
    if (dispatched == 0 && !quiet) {
        log_message(true, "AssignElevator*_OK = FALSE em todos os andares: nada a despachar");
    }
}

static void command_move(int elevator, bool quiet)
{
    bool ok;
    ElevatorSystem__MoveOneStep_OK(elevator, &ok);
    if (ok) {
        int32_t before, after;
        ElevatorSystem__GetElevatorPosition(elevator, &before);
        ElevatorSystem__MoveOneStep(elevator);
        ElevatorSystem__GetElevatorPosition(elevator, &after);
        if (!quiet || before != after) {
            log_message(false, "MoveOneStep(E%d): andar %d -> %d", elevator, before, after);
        }
    } else if (!quiet) {
        log_message(true, "MoveOneStep_OK(E%d) = FALSE: recusada", elevator);
    }
}

static bool command_open(int elevator, bool quiet)
{
    bool ok;
    ElevatorSystem__OpenDoors_OK(elevator, &ok);
    if (ok) {
        ElevatorSystem__OpenDoors(elevator);
        log_message(false, "OpenDoors(E%d)", elevator);
    } else if (!quiet) {
        log_message(true, "OpenDoors_OK(E%d) = FALSE: recusada", elevator);
    }
    return ok;
}

static bool command_close(int elevator, bool quiet)
{
    bool ok;
    ElevatorSystem__CloseDoors_OK(elevator, &ok);
    if (ok) {
        ElevatorSystem__CloseDoors(elevator);
        log_message(false, "CloseDoors(E%d)", elevator);
    } else if (!quiet) {
        log_message(true, "CloseDoors_OK(E%d) = FALSE: recusada", elevator);
    }
    return ok;
}

/* um passo da simulação automática: despacha as chamadas e, para cada
   elevador, tenta fechar, depois abrir, depois mover (o sistema decide
   pelas *_OK qual dessas é permitida) */
static void simulation_step(void)
{
    command_dispatch_all(true);
    for (int elevator = 1; elevator <= ELEVATOR_COUNT; elevator++) {
        if (command_close(elevator, true)) {
            continue;
        }
        if (command_open(elevator, true)) {
            continue;
        }
        command_move(elevator, true);
    }
}

/* ------------------------------------------------------------------ */
/* desenho                                                             */
/* ------------------------------------------------------------------ */

static int floor_row(int floor)
{
    return BUILDING_TOP + 1 + (ElevatorContext__MAX_FLOOR - floor);
}

static char direction_char(ElevatorContext__DIRECTION direction)
{
    switch (direction) {
    case ElevatorContext__up:
        return '^';
    case ElevatorContext__down:
        return 'v';
    default:
        return '-';
    }
}

static const char *direction_name(ElevatorContext__DIRECTION direction)
{
    switch (direction) {
    case ElevatorContext__up:
        return "subindo";
    case ElevatorContext__down:
        return "descendo";
    default:
        return "parado";
    }
}

static void draw_hall_call(int row, int col, bool pending, int32_t assigned)
{
    if (assigned != 0) {
        attron(COLOR_PAIR(COR_ATRIBUIDA) | A_BOLD);
        mvprintw(row, col, " E%d ", assigned);
        attroff(COLOR_PAIR(COR_ATRIBUIDA) | A_BOLD);
    } else if (pending) {
        attron(COLOR_PAIR(COR_PENDENTE) | A_BOLD);
        mvprintw(row, col, " ?? ");
        attroff(COLOR_PAIR(COR_PENDENTE) | A_BOLD);
    } else {
        mvprintw(row, col, "  . ");
    }
}

static void draw_building(void)
{
    attron(A_BOLD);
    mvprintw(BUILDING_TOP, COL_FLOOR, "Andar");
    mvprintw(BUILDING_TOP, COL_UP, "Sobe");
    mvprintw(BUILDING_TOP, COL_DOWN, "Desce");
    attroff(A_BOLD);
    for (int elevator = 1; elevator <= ELEVATOR_COUNT; elevator++) {
        int col = COL_SHAFTS + (elevator - 1) * CELL_WIDTH;
        if (elevator == selected_elevator) {
            attron(A_REVERSE);
        }
        mvprintw(BUILDING_TOP, col, "  E%d  ", elevator);
        if (elevator == selected_elevator) {
            attroff(A_REVERSE);
        }
    }

    for (int floor = ElevatorContext__MAX_FLOOR; floor >= 0; floor--) {
        int row = floor_row(floor);
        bool pending;
        int32_t assigned;

        if (floor == selected_floor) {
            attron(A_REVERSE);
        }
        mvprintw(row, COL_FLOOR, " %3d ", floor);
        if (floor == selected_floor) {
            attroff(A_REVERSE);
        }

        ElevatorSystem__QueryPendingUp(floor, &pending);
        ElevatorSystem__QueryAssignedUp(floor, &assigned);
        draw_hall_call(row, COL_UP, pending, assigned);

        ElevatorSystem__QueryPendingDown(floor, &pending);
        ElevatorSystem__QueryAssignedDown(floor, &assigned);
        draw_hall_call(row, COL_DOWN, pending, assigned);

        mvaddch(row, COL_SHAFTS - 2, ACS_VLINE);

        for (int elevator = 1; elevator <= ELEVATOR_COUNT; elevator++) {
            int col = COL_SHAFTS + (elevator - 1) * CELL_WIDTH;
            int32_t position;
            ElevatorContext__DIRECTION direction;
            bool doors_open, cabin_request;

            ElevatorSystem__GetElevatorState(elevator, &position, &direction, &doors_open);
            ElevatorSystem__QueryCabinRequest(elevator, floor, &cabin_request);

            if (position == floor) {
                int color = doors_open ? COR_ABERTO : COR_FECHADO;
                attron(COLOR_PAIR(color) | A_BOLD);
                if (doors_open) {
                    mvprintw(row, col, "[<  >]");
                } else {
                    mvprintw(row, col, "[ %c%c ]", direction_char(direction), cabin_request ? '*' : ' ');
                }
                attroff(COLOR_PAIR(color) | A_BOLD);
            } else if (cabin_request) {
                attron(COLOR_PAIR(COR_DESTINO) | A_BOLD);
                mvprintw(row, col, "  **  ");
                attroff(COLOR_PAIR(COR_DESTINO) | A_BOLD);
            } else {
                mvprintw(row, col, "  :   ");
            }
        }
    }
}

static int draw_side_panel(int col)
{
    int row = BUILDING_TOP;
    int32_t position;
    ElevatorContext__DIRECTION direction;
    bool doors_open;

    ElevatorSystem__GetElevatorState(selected_elevator, &position, &direction, &doors_open);

    attron(A_BOLD);
    mvprintw(row++, col, "Elevador selecionado: E%d", selected_elevator);
    attroff(A_BOLD);
    mvprintw(row++, col, "  andar %d, %s, portas %s", position, direction_name(direction),
             doors_open ? "abertas" : "fechadas");
    row++;

    attron(A_BOLD);
    mvprintw(row++, col, "Teclas");
    attroff(A_BOLD);
    mvprintw(row++, col, "  setas  escolher andar / elevador");
    mvprintw(row++, col, "  s / d  chamar para subir / descer");
    mvprintw(row++, col, "  c      destino na cabine (E, andar)");
    mvprintw(row++, col, "  a      despachar chamadas");
    mvprintw(row++, col, "  m      mover um andar");
    mvprintw(row++, col, "  o / f  abrir / fechar portas");
    mvprintw(row++, col, "  espaco um passo da simulacao");
    mvprintw(row++, col, "  p      simulacao automatica: %s", auto_mode ? "LIGADA" : "desligada");
    mvprintw(row++, col, "  q      sair");
    row++;

    attron(A_BOLD);
    mvprintw(row++, col, "Legenda");
    attroff(A_BOLD);
    attron(COLOR_PAIR(COR_PENDENTE) | A_BOLD);
    mvprintw(row, col + 2, "??");
    attroff(COLOR_PAIR(COR_PENDENTE) | A_BOLD);
    mvprintw(row++, col + 5, "chamada sem elevador");
    attron(COLOR_PAIR(COR_ATRIBUIDA) | A_BOLD);
    mvprintw(row, col + 2, "E2");
    attroff(COLOR_PAIR(COR_ATRIBUIDA) | A_BOLD);
    mvprintw(row++, col + 5, "chamada atribuida ao E2");
    attron(COLOR_PAIR(COR_DESTINO) | A_BOLD);
    mvprintw(row, col + 2, "**");
    attroff(COLOR_PAIR(COR_DESTINO) | A_BOLD);
    mvprintw(row++, col + 5, "destino pedido na cabine");
    mvprintw(row++, col + 2, "[ ^ ] fechado (^ v - direcao)");
    mvprintw(row++, col + 2, "[<  >] portas abertas");
    return row + 1;
}

static void draw_log(int row, int col)
{
    attron(A_BOLD);
    mvprintw(row++, col, "Operacoes chamadas");
    attroff(A_BOLD);
    for (int i = 0; i < log_count; i++) {
        if (log_errors[i]) {
            attron(COLOR_PAIR(COR_ERRO));
        }
        mvprintw(row + i, col, "  %s", log_lines[i]);
        if (log_errors[i]) {
            attroff(COLOR_PAIR(COR_ERRO));
        }
    }
}

static void draw(void)
{
    erase();
    attron(A_BOLD);
    mvprintw(0, COL_FLOOR, "Smart Elevator  (%d elevadores, andares 0 a %d)  codigo gerado pelo Atelier B",
             ELEVATOR_COUNT, ElevatorContext__MAX_FLOOR);
    attroff(A_BOLD);
    mvhline(1, 0, ACS_HLINE, COLS);

    draw_building();
    int panel_col = COL_SHAFTS + ELEVATOR_COUNT * CELL_WIDTH + 2;
    int log_row = draw_side_panel(panel_col);
    draw_log(log_row, panel_col);
    refresh();
}

/* ------------------------------------------------------------------ */
/* laço principal                                                      */
/* ------------------------------------------------------------------ */

int main(void)
{
    ElevatorContext__INITIALISATION();
    ElevatorSystem__INITIALISATION();

    initscr();
    cbreak();
    noecho();
    keypad(stdscr, TRUE);
    curs_set(0);
    if (has_colors()) {
        start_color();
        use_default_colors();
        init_pair(COR_PADRAO, -1, -1);
        init_pair(COR_PENDENTE, COLOR_YELLOW, -1);
        init_pair(COR_ATRIBUIDA, COLOR_GREEN, -1);
        init_pair(COR_FECHADO, COLOR_CYAN, -1);
        init_pair(COR_ABERTO, COLOR_BLACK, COLOR_GREEN);
        init_pair(COR_DESTINO, COLOR_MAGENTA, -1);
        init_pair(COR_ERRO, COLOR_RED, -1);
    }

    log_message(false, "INITIALISATION: todos os elevadores no andar 0, parados, portas fechadas");

    bool running = true;
    while (running) {
        draw();
        timeout(auto_mode ? 700 : -1);
        int key = getch();
        switch (key) {
        case ERR:
            if (auto_mode) {
                simulation_step();
            }
            break;
        case KEY_UP:
            if (selected_floor < ElevatorContext__MAX_FLOOR) {
                selected_floor++;
            }
            break;
        case KEY_DOWN:
            if (selected_floor > 0) {
                selected_floor--;
            }
            break;
        case KEY_LEFT:
            if (selected_elevator > 1) {
                selected_elevator--;
            }
            break;
        case KEY_RIGHT:
            if (selected_elevator < ELEVATOR_COUNT) {
                selected_elevator++;
            }
            break;
        case 's':
            command_hall_up(selected_floor);
            break;
        case 'd':
            command_hall_down(selected_floor);
            break;
        case 'c':
            command_cabin(selected_elevator, selected_floor);
            break;
        case 'a':
            command_dispatch_all(false);
            break;
        case 'm':
            command_move(selected_elevator, false);
            break;
        case 'o':
            command_open(selected_elevator, false);
            break;
        case 'f':
            command_close(selected_elevator, false);
            break;
        case ' ':
            simulation_step();
            break;
        case 'p':
            auto_mode = !auto_mode;
            break;
        case 'q':
            running = false;
            break;
        default:
            break;
        }
    }

    endwin();
    return 0;
}
