/*
 * Board model: GPIO inputs, Ethernet link to the slave board, random numbers.
 */
#include <string.h>

#include "sim.h"
#include "LPC17xx.h"
#include "custom_rand.h"
#include "ethernet_mgt.h"

LPC_GPIO_TypeDef sim_gpio[5];

/* myLab2 inputs are active low: joystick on P1.19-P1.23, button A on P2.10 */
#define JOYSTICK_SHIFT  19
#define JOY_RIGHT_BIT   2       /* the game reads value 4 as "right" */
#define JOY_LEFT_BIT    4       /* and value 16 as "left" */
#define BUTTON_A_PIN    10

void sim_set_master_input(int joystick_dir, bool button_a)
{
    uint32_t p1 = 0xFFFFFFFF, p2 = sim_gpio[2].FIOPIN | (1u << BUTTON_A_PIN);

    if (joystick_dir < 0)
        p1 &= ~(1u << (JOYSTICK_SHIFT + JOY_LEFT_BIT));
    else if (joystick_dir > 0)
        p1 &= ~(1u << (JOYSTICK_SHIFT + JOY_RIGHT_BIT));
    if (button_a)
        p2 &= ~(1u << BUTTON_A_PIN);

    sim_gpio[1].FIOPIN = p1;
    sim_gpio[2].FIOPIN = p2;
}

/* ---------------------------------------------------------------------------
 * Ethernet: the game owns a double buffer for transmission. ethernet_init()
 * returns the first half, send_eth() "sends" the half the game just filled and
 * returns the other one. Reception calls the game's callback, as the Ethernet
 * interrupt does on the board.
 */
static unsigned char *tx_buf;
static int tx_half_len;
static int tx_current;
static rx_eth_callback_t rx_callback;
static master_t last_frame;
static uint32_t frames_sent;

unsigned char *ethernet_init(unsigned char *tx_double_buf, int double_len_tx, unsigned char *rx_double_buf,
                             int double_len_rx, rx_eth_callback_t callback)
{
    (void)rx_double_buf;
    (void)double_len_rx;
    tx_buf = tx_double_buf;
    tx_half_len = double_len_tx / 2;
    tx_current = 0;
    rx_callback = callback;
    return tx_buf;
}

unsigned char *send_eth(int length, bool blocking)
{
    (void)blocking;
    memcpy(&last_frame, tx_buf + tx_current * tx_half_len,
           (size_t)length < sizeof(last_frame) ? (size_t)length : sizeof(last_frame));
    sim_trace(0x45544800u, &last_frame, sizeof(last_frame));
    frames_sent++;
    tx_current ^= 1;
    return tx_buf + tx_current * tx_half_len;
}

void sim_ethernet_rx(const slave_action_t *action)
{
    slave_action_t copy = *action;      /* the driver hands over its rx buffer */

    if (rx_callback != NULL)
        rx_callback(&copy, sizeof(copy));
}

const master_t *sim_last_master_frame(void) { return &last_frame; }
uint32_t sim_frames_sent(void) { return frames_sent; }

/* ---------------------------------------------------------------------------
 * Random numbers: same additive lagged Fibonacci generator as the course
 * library (55 words, lags 24 and 55), so a given seed gives the same game.
 */
static uint32_t olds[55];
static int rnd_j, rnd_k;
static bool seed_forced;
static uint32_t forced_seed;

void sim_rnd_override(bool enabled, uint32_t seed)
{
    seed_forced = enabled;
    forced_seed = seed;
}

uint32_t rnd32(void)
{
    olds[rnd_k] += olds[rnd_j];
    uint32_t r = olds[rnd_k];

    if (--rnd_j < 0) rnd_j = 54;
    if (--rnd_k < 0) rnd_k = 54;
    return r;
}

void init_rnd32(uint32_t seed)
{
    if (seed_forced)
        seed = forced_seed;
    for (int i = 1; i <= 53; i++)
        olds[i] = (uint32_t)i;
    olds[54] = 0x01DF5E75;
    olds[0] = seed;
    rnd_j = 23;
    rnd_k = 54;
    for (int i = 0; i < 10000; i++)
        rnd32();
}

void sim_board_reset(void)
{
    memset(sim_gpio, 0, sizeof(sim_gpio));
    sim_set_master_input(0, false);
}
