/*
 * Simulated LPC17xx GPIO registers: plain memory with the CMSIS field names
 * used by the game (FIODIR, FIOPIN, FIOSET, FIOCLR and their byte aliases).
 *
 * Writes to FIOSET/FIOCLR have no side effect on FIOPIN here, so the LEDs are
 * not modelled; inputs (joystick, button A) are driven through FIOPIN.
 */
#ifndef SIM_LPC17XX_H
#define SIM_LPC17XX_H

#include <stdint.h>

#define SIM_REG32(name) \
    union { volatile uint32_t name; struct { volatile uint8_t name##0, name##1, name##2, name##3; }; }

typedef struct {
    SIM_REG32(FIODIR);
    uint32_t RESERVED0[3];
    SIM_REG32(FIOMASK);
    SIM_REG32(FIOPIN);
    SIM_REG32(FIOSET);
    SIM_REG32(FIOCLR);
} LPC_GPIO_TypeDef;

/* only needed for the prototypes of ssp.h (the LCD itself is simulated) */
typedef struct {
    volatile uint32_t CR0, CR1, DR, SR, CPSR, IMSC, RIS, MIS, ICR, DMACR;
} LPC_SSP_TypeDef;

extern LPC_GPIO_TypeDef sim_gpio[5];

#define LPC_GPIO0 (&sim_gpio[0])
#define LPC_GPIO1 (&sim_gpio[1])
#define LPC_GPIO2 (&sim_gpio[2])
#define LPC_GPIO3 (&sim_gpio[3])
#define LPC_GPIO4 (&sim_gpio[4])

#endif /* SIM_LPC17XX_H */
