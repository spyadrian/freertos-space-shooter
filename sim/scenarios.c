/*
 * Scenarios: scripted inputs for both players, plus checks.
 *
 * Players are simple bots that read the game state (like a human looking at
 * the screen) and act only through the board inputs: joystick and button A
 * for the master, Ethernet messages for the slave. They use their own random
 * generator so they never change the game's random sequence.
 */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "sim.h"
#include "display.h"

/* ---- failures ------------------------------------------------------------ */
static char failure[512];

void sim_scenario_fail(const char *fmt, ...)
{
    va_list ap;

    if (failure[0] != '\0')
        return;                 /* keep the first failure */
    va_start(ap, fmt);
    vsnprintf(failure, sizeof(failure), fmt, ap);
    va_end(ap);
}

const char *sim_scenario_failure(void)
{
    return failure[0] ? failure : NULL;
}

/* ---- bots ------------------------------------------------------------------ */
static uint32_t bot_seed = 0x9E3779B9;

static uint32_t bot_rand(void)
{
    bot_seed ^= bot_seed << 13;
    bot_seed ^= bot_seed >> 17;
    bot_seed ^= bot_seed << 5;
    return bot_seed;
}

static int sign(int v) { return (v > 0) - (v < 0); }
static int centre_x(const sprite_t *s) { return s->pos.x + s->width / 2; }

typedef struct {
    int me, bullet, opponent;   /* sprite indexes */
    uint32_t reaction_ms;       /* time between two decisions */
    int aim_error;              /* +/- pixels */
    uint32_t next_decision;
    int target_x;
    int dir;
    bool fire;
} bot_t;

static void bot_play(bot_t *b, uint32_t now)
{
    const sprite_t *me = &sprite[b->me];

    if (now >= b->next_decision) {
        int best = -1, best_dist = 1 << 30;

        b->next_decision = now + b->reaction_ms;
        for (int i = SPACESHIP1_IDX; i < SPACESHIP1_IDX + SPACESHIP_NB; i++) {
            int dist = abs(centre_x(&sprite[i]) - centre_x(me));
            if (sprite[i].active && dist < best_dist) {
                best = i;
                best_dist = dist;
            }
        }
        b->target_x = centre_x(&sprite[best >= 0 ? best : b->opponent])
                    + (int)(bot_rand() % (2 * b->aim_error + 1)) - b->aim_error;
    }

    int diff = b->target_x - centre_x(me);
    b->dir = abs(diff) > VESSEL_SPEED ? sign(diff) : 0;
    b->fire = me->active && !sprite[b->bullet].active && abs(diff) < 12;
}

static bot_t master_bot = { 0, VESSEL1_BALL_IDX, 1, 120, 6, 0, 0, 0, false };
static bot_t slave_bot = { 1, VESSEL2_BALL_IDX, 0, 200, 14, 0, 0, 0, false };

/* Both bots play; when the game is paused, button A is pressed briefly 2 s
 * after the pause started (the first game starts at t = 2 s). */
static void bots_step(uint32_t now, slave_action_t *slave)
{
    static game_state_t previous = PAUSED;
    static uint32_t paused_since;

    memset(slave, 0, sizeof(*slave));
    if (game_state == PAUSED) {
        if (previous == RUNNING)
            paused_since = now;
        uint32_t paused_for = now - paused_since;
        sim_set_master_input(0, paused_for >= 2000 && paused_for < 2100);
    } else {
        bot_play(&master_bot, now);
        bot_play(&slave_bot, now);
        sim_set_master_input(master_bot.dir, master_bot.fire);
        slave->shoot = slave_bot.fire;
        slave->vessel2_dir = slave_bot.dir * VESSEL_SPEED;
    }
    previous = game_state;
}

static const char *no_failure(void)
{
    return sim_scenario_failure();
}

/* ---- test: enemy bullets move at SPACESHIP_BALL_SPEED in every direction -- */
static void bullet_speed_step(uint32_t now, slave_action_t *slave)
{
    bots_step(now, slave);

    for (int i = SPACESHIP1_BALL_IDX; i < SPACESHIP1_BALL_IDX + SPACESHIP_NB; i++) {
        const sprite_t *b = &sprite[i];
        if (b->active && ((b->speed.x != 0 && abs(b->speed.x) != SPACESHIP_BALL_SPEED) ||
                          (b->speed.y != 0 && abs(b->speed.y) != SPACESHIP_BALL_SPEED)))
            sim_scenario_fail("t=%u ms: enemy bullet %d moves by (%d,%d) px per step, "
                              "expected components of 0 or +/-%d",
                              now, i, b->speed.x, b->speed.y, SPACESHIP_BALL_SPEED);
    }
}

/* ---- test: a held button A does not skip the end-of-game screen ---------- */
static uint32_t over_at;

static void restart_step(uint32_t now, slave_action_t *slave)
{
    memset(slave, 0, sizeof(*slave));

    if (now < 200)
        sim_set_master_input(0, false);
    else if (over_at == 0 || now < over_at + 1000)
        sim_set_master_input(0, true);              /* player keeps firing */
    else if (now < over_at + 1200)
        sim_set_master_input(0, false);             /* releases A... */
    else
        sim_set_master_input(0, now < over_at + 1300); /* ...and presses it again */

    if (now == 3000) {
        if (game_state != RUNNING)
            sim_scenario_fail("the game did not start when button A was pressed");
        sprite[1].sprite_hit = MAX_LIFE;            /* the slave loses its last life */
    }
    /* game over = reset_sprite() gave the slave its lives back (the state may
     * already be RUNNING again by the time this hook looks at it) */
    if (now > 3000 && over_at == 0 && sprite[1].sprite_hit != MAX_LIFE)
        over_at = now;
    if (over_at != 0 && now < over_at + 1000 && game_state == RUNNING)
        sim_scenario_fail("a new game started %u ms after the end of the game, "
                          "because button A was still held", now - over_at);
    if (over_at != 0 && now == over_at + 1500 && game_state != RUNNING)
        sim_scenario_fail("a new press of button A did not start a new game");
}

static const char *restart_verdict(void)
{
    if (over_at == 0)
        sim_scenario_fail("the game never ended");
    return sim_scenario_failure();
}

/* ---- test: both ships come back after VESSEL_FADING_DELAY ---------------- */
static uint32_t killed_at, back_at[VESSEL_NB];

static void respawn_step(uint32_t now, slave_action_t *slave)
{
    memset(slave, 0, sizeof(*slave));
    sim_set_master_input(0, now >= 200 && now < 300);

    if (killed_at == 0 && now >= 3000 && sprite[0].active && sprite[1].active) {
        for (int k = 0; k < VESSEL_NB; k++) {      /* what thread_bullet does on a hit */
            sprite[k].sprite_hit += 1;
            sprite[k].active = false;
            erase_sprite(&sprite[k]);
        }
        killed_at = now;
    }
    for (int k = 0; killed_at != 0 && k < VESSEL_NB; k++)
        if (back_at[k] == 0 && sprite[k].active)
            back_at[k] = now;
}

static const char *respawn_verdict(void)
{
    static const char *who[VESSEL_NB] = { "master", "slave" };
    /* the ship tasks only look at the time once per period (12 ms for the
     * master, one Ethernet frame = 10 ms for the slave) */
    const uint32_t tolerance = VESSEL_DELAY;

    if (killed_at == 0)
        return "the ships were never both alive";
    for (int k = 0; k < VESSEL_NB; k++) {
        uint32_t delay = back_at[k] ? back_at[k] - killed_at : 0;
        fprintf(stderr, "  %s ship back after %u ms (VESSEL_FADING_DELAY = %d ms)\n",
                who[k], delay, VESSEL_FADING_DELAY);
        if (back_at[k] == 0)
            sim_scenario_fail("the %s ship never came back", who[k]);
        else if (delay + tolerance < VESSEL_FADING_DELAY || delay > VESSEL_FADING_DELAY + tolerance)
            sim_scenario_fail("the %s ship came back after %u ms instead of %d ms",
                              who[k], delay, VESSEL_FADING_DELAY);
    }
    return sim_scenario_failure();
}

/* ---- registry -------------------------------------------------------------- */
static const scenario_t scenarios[] = {
    { "demo", "both bots play (use with --video)", 60000, bots_step, no_failure },
    { "soak", "both bots play for 10 minutes: must not stop or hang", 600000, bots_step, no_failure },
    { "bullet_speed", "enemy bullets move at +/-SPACESHIP_BALL_SPEED", 120000, bullet_speed_step, no_failure },
    { "restart_hold_fire", "holding A at the end of a game does not restart it", 6000, restart_step, restart_verdict },
    { "respawn_delay", "both ships reappear after VESSEL_FADING_DELAY", 15000, respawn_step, respawn_verdict },
};

const scenario_t *sim_find_scenario(const char *name)
{
    for (size_t i = 0; i < sizeof(scenarios) / sizeof(scenarios[0]); i++)
        if (strcmp(scenarios[i].name, name) == 0)
            return &scenarios[i];
    return NULL;
}

void sim_list_scenarios(void)
{
    for (size_t i = 0; i < sizeof(scenarios) / sizeof(scenarios[0]); i++)
        fprintf(stderr, "  %-18s %s\n", scenarios[i].name, scenarios[i].description);
}
