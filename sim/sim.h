/*
 * Host simulator of the master board: shared declarations.
 */
#ifndef SIM_H
#define SIM_H

#include <stdbool.h>
#include <stdint.h>

#include "game.h"
#include "lcd.h"

/* --- simulated clock (1 tick = 1 ms, advanced by the idle hook) --- */
uint32_t sim_now(void);

/* --- LCD model (hw_lcd.c) --- */
extern uint16_t sim_fb[LCD_MAX_HEIGHT][LCD_MAX_WIDTH];
void sim_lcd_reset(void);

/* --- board model (hw_board.c) --- */
#define SIM_SLAVE_PERIOD 10     /* the slave board sends its actions every 10 ms */

void sim_board_reset(void);
void sim_set_master_input(int joystick_dir, bool button_a);   /* dir: -1 left, 0, +1 right */
void sim_ethernet_rx(const slave_action_t *action);         /* "Ethernet interrupt" */
const master_t *sim_last_master_frame(void);                 /* last frame sent to the slave */
uint32_t sim_frames_sent(void);
void sim_rnd_override(bool enabled, uint32_t seed);

/* --- run fingerprint: hash of every LCD access and Ethernet frame --- */
void sim_trace(uint32_t tag, const void *data, uint32_t len);
uint64_t sim_trace_hash(void);

/* --- scenarios (scenarios.c) --- */
typedef struct {
    const char *name;
    const char *description;
    uint32_t duration_ms;
    /* called once per simulated millisecond, before the tick is incremented;
     * fill *slave with the slave board's input (sent every SIM_SLAVE_PERIOD) */
    void (*step)(uint32_t now, slave_action_t *slave);
    /* called at the end; returns NULL on success or a failure message */
    const char *(*verdict)(void);
} scenario_t;

const scenario_t *sim_find_scenario(const char *name);
void sim_list_scenarios(void);
void sim_scenario_fail(const char *fmt, ...);   /* record a failure, keep running */
const char *sim_scenario_failure(void);

/* game entry point (firmware main() renamed at build time) */
int game_main(void);

/* the game's Ethernet reception callback (firmware/src/main.c) */
void slave_info_rx(void *data, int len);

#endif /* SIM_H */
