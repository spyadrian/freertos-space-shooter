/*
 * Host simulator of the master board.
 *
 * Runs the firmware's game code and the firmware's FreeRTOS kernel on a PC.
 * Time is simulated: the idle hook advances the tick, so 1 tick = 1 ms of game
 * time and a run is deterministic and much faster than real time. Code runs
 * in zero simulated time, which the cooperative scheduler makes harmless for
 * the game logic (a task is never interrupted) but means CPU load and real
 * timing are not modelled.
 *
 * Usage: sim <scenario> [--seed N] [--duration MS] [--video FILE|-] [--fps N]
 *        sim list
 */
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>
#include <unistd.h>

#include "sim.h"

static const scenario_t *scenario;
static uint32_t duration_ms;
static FILE *video;
static uint32_t frame_period_ms = 40;
static volatile uint32_t ticks_done;

uint32_t sim_now(void)
{
    return xTaskGetTickCount();
}

/* ---- run fingerprint (FNV-1a 64) ---------------------------------------- */
static uint64_t trace_hash = 1469598103934665603ULL;

static void hash_bytes(const void *data, uint32_t len)
{
    const uint8_t *p = data;
    for (uint32_t i = 0; i < len; i++) {
        trace_hash ^= p[i];
        trace_hash *= 1099511628211ULL;
    }
}

void sim_trace(uint32_t tag, const void *data, uint32_t len)
{
    uint32_t now = sim_now();
    hash_bytes(&now, sizeof(now));
    hash_bytes(&tag, sizeof(tag));
    hash_bytes(data, len);
}

uint64_t sim_trace_hash(void)
{
    return trace_hash;
}

/* ---- video: LCD + a strip showing the lives sent to the slave board ----- */
#define HUD_H 24

static void put_rgb(uint8_t *px, uint16_t c)
{
    uint8_t r = (c >> 11) & 0x1F, g = (c >> 5) & 0x3F, b = c & 0x1F;
    px[0] = (uint8_t)(r << 3 | r >> 2);
    px[1] = (uint8_t)(g << 2 | g >> 4);
    px[2] = (uint8_t)(b << 3 | b >> 2);
}

static void write_frame(void)
{
    static uint8_t frame[(LCD_MAX_HEIGHT + HUD_H) * LCD_MAX_WIDTH * 3];
    const master_t *m = sim_last_master_frame();

    for (int y = 0; y < LCD_MAX_HEIGHT; y++)
        for (int x = 0; x < LCD_MAX_WIDTH; x++)
            put_rgb(&frame[(y * LCD_MAX_WIDTH + x) * 3], sim_fb[y][x]);

    /* 8 "LEDs" like the board's LED bar: P1 lives on 0-2, P2 lives on 5-7 */
    for (int y = 0; y < HUD_H; y++)
        for (int x = 0; x < LCD_MAX_WIDTH; x++) {
            uint16_t c = (y == 0) ? 0x4208 : 0x1082;
            int led = x / 30, dx = x % 30 - 15, dy = y - HUD_H / 2;
            if (dx * dx + dy * dy <= 25) {
                bool lit = (led < 3 && led < m->vessel1_life) || (led >= 5 && 7 - led < m->vessel2_life);
                c = lit ? 0x07E0 : 0x2945;
            }
            put_rgb(&frame[((LCD_MAX_HEIGHT + y) * LCD_MAX_WIDTH + x) * 3], c);
        }

    fwrite(frame, 1, sizeof(frame), video);
}

/* ---- end of run ---------------------------------------------------------- */
static void finish(void)
{
    const char *failure = scenario->verdict ? scenario->verdict() : NULL;

    if (video != NULL && video != stdout)
        fclose(video);
    else if (video == stdout)
        fflush(stdout);

    fprintf(stderr, "%s: %s after %u ms of game time (%u frames sent to the slave), trace %016llx\n",
            scenario->name, failure ? "FAIL" : "ok", sim_now(), sim_frames_sent(),
            (unsigned long long)sim_trace_hash());
    if (failure)
        fprintf(stderr, "  %s\n", failure);
    exit(failure ? 1 : 0);
}

/* ---- simulated clock: one idle-hook call = end of the current tick ------ */
static slave_action_t slave_input;

static void begin_tick(uint32_t now)
{
    scenario->step(now, &slave_input);
    if (now % SIM_SLAVE_PERIOD == 0)
        sim_ethernet_rx(&slave_input);
}

void vApplicationIdleHook(void)
{
    uint32_t now = sim_now();

    if (video != NULL && now % frame_period_ms == 0)
        write_frame();
    if (now >= duration_ms)
        finish();

    xTaskIncrementTick();
    ticks_done++;
    begin_tick(now + 1);
}

/* ---- watchdog: a task that never blocks starves the idle task ----------- */
static void watchdog(int sig)
{
    static uint32_t last = (uint32_t)-1;
    (void)sig;
    if (ticks_done == last) {
        static const char msg[] = "sim: no idle time for 5 s: a task never blocks\n";
        (void)!write(2, msg, sizeof(msg) - 1);
        _exit(3);
    }
    last = ticks_done;
}

static void usage(void)
{
    fprintf(stderr, "usage: sim <scenario> [--seed N] [--duration MS] [--video FILE|-] [--fps N]\n"
                    "       sim list\n");
    exit(64);
}

int main(int argc, char **argv)
{
    if (argc < 2)
        usage();
    if (strcmp(argv[1], "list") == 0) {
        sim_list_scenarios();
        return 0;
    }
    scenario = sim_find_scenario(argv[1]);
    if (scenario == NULL) {
        fprintf(stderr, "unknown scenario '%s'\n", argv[1]);
        sim_list_scenarios();
        return 64;
    }
    duration_ms = scenario->duration_ms;

    for (int i = 2; i < argc; i++) {
        if (i + 1 >= argc)
            usage();
        if (strcmp(argv[i], "--seed") == 0)
            sim_rnd_override(true, (uint32_t)strtoul(argv[++i], NULL, 0));
        else if (strcmp(argv[i], "--duration") == 0)
            duration_ms = (uint32_t)strtoul(argv[++i], NULL, 0);
        else if (strcmp(argv[i], "--fps") == 0)
            frame_period_ms = 1000 / (uint32_t)strtoul(argv[++i], NULL, 0);
        else if (strcmp(argv[i], "--video") == 0) {
            const char *path = argv[++i];
            video = strcmp(path, "-") == 0 ? stdout : fopen(path, "wb");
            if (video == NULL) {
                perror(path);
                return 1;
            }
        } else
            usage();
    }

    signal(SIGALRM, watchdog);
    struct itimerval wd = { { 5, 0 }, { 5, 0 } };
    setitimer(ITIMER_REAL, &wd, NULL);

    sim_lcd_reset();
    sim_board_reset();
    begin_tick(0);

    game_main();        /* starts the scheduler and never returns */
    fprintf(stderr, "sim: the game's main() returned\n");
    return 1;
}
