/**
 * Name        : main.c
 * Version     : 1.0
 * Description : two-player space shooter (master board)
 *
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <cr_section_macros.h>

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"
#include "lcd.h"
#include "traces_ref.h"
#include "custom_rand.h"
#include "display.h"
#include "game.h"
#include "collisions.h"
#include "lcd.h"
#include "ethernet_mgt.h"

#include "threads.h"

coord_t spaceship_speed_convert[6]={{SPACESHIP_SPEED, -SPACESHIP_SPEED},{0, -SPACESHIP_SPEED},  {-SPACESHIP_SPEED, -SPACESHIP_SPEED},
									{-SPACESHIP_SPEED, SPACESHIP_SPEED}, {0, SPACESHIP_SPEED}, {SPACESHIP_SPEED, SPACESHIP_SPEED}};

static unsigned short ball_size=2;
static unsigned short ball_bmp[4]={0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF};

int vessel1_life=0, vessel2_life=0;
// 2 for the vessels (sprite[0] & sprite[1]), spaceship sprites, then vessel ball, slave vessel ball, spaceship balls
sprite_t sprite[SPRITES_NB];

__DATA(RAM2) static master_t master_tx[2];
__DATA(RAM2) static slave_action_t slave_action[2];

xQueueHandle slave_queue;
game_state_t game_state;


/* Description: Reset the parameter of all sprite
 */
void reset_sprite()
{
	sprite_t *vessel_master = &sprite[0];
	sprite_t *vessel_slave = &sprite[1];
	static unsigned short slave_bmp[25*25];

	// master vessel
	vessel_master->width = vessel_master->height = vessel_side;
	vessel_master->bmp = (unsigned short *)vessel_bmp;
	vessel_master->pos.x = 120;
	vessel_master->old_pos.x = 121;
	vessel_master->pos.y = vessel_master->old_pos.y = LCD_MAX_HEIGHT-vessel_master->height;
	vessel_master->active = false;
	vessel_master->speed.y = 0;
	vessel_master->sprite_hit = 0;
	vessel_master->x_max=LCD_MAX_WIDTH-1;
	vessel_master->x_min=0;
	vessel_master->y_max=LCD_MAX_HEIGHT-1;
	vessel_master->y_min=LCD_MAX_HEIGHT-1-vessel_master->height;

	// slave vessel
	// create a copy of the vessel mirrored vertically
	for (int j = 0; j < vessel_side; j++) {
		for (int i = 0; i < vessel_side; i++)
			slave_bmp[j*vessel_side+i] = vessel_bmp[vessel_side*(vessel_side-j-1)+i];
	}

	vessel_slave->width = vessel_slave->height = vessel_side;
	vessel_slave->bmp = slave_bmp;
	vessel_slave->pos.x = 100;
	vessel_slave->old_pos.x = 101;
	vessel_slave->pos.y = vessel_slave->old_pos.y=0;
	vessel_slave->active = false;
	vessel_slave->speed.y = 0;
	vessel_slave->sprite_hit = 0;
	vessel_slave->x_max = LCD_MAX_WIDTH-1;
	vessel_slave->x_min = 0;
	vessel_slave->y_max = vessel_master->height;
	vessel_slave->y_min = 0;

	// spaceships
	for (int i = 0; i < SPACESHIP_NB; i++)
	{
		sprite[i + VESSEL_NB].width = spaceship_size;
		sprite[i + VESSEL_NB].height = spaceship_size;
		sprite[i + VESSEL_NB].bmp_idx = rnd32()%6;
		sprite[i + VESSEL_NB].speed = spaceship_speed_convert[sprite[i+2].bmp_idx];
		sprite[i + VESSEL_NB].bmp = spaceship_bmp[sprite[i+2].bmp_idx];
		sprite[i + VESSEL_NB].sprite_hit = 0;
		sprite[i + VESSEL_NB].y_max = SPACESHIP_VERT_MAX;
		sprite[i + VESSEL_NB].y_min = SPACESHIP_VERT_MIN;
		sprite[i + VESSEL_NB].x_max = LCD_MAX_WIDTH-1;
		sprite[i + VESSEL_NB].x_min = 0;
		sprite[i + VESSEL_NB].active = false;
		sprite[i + VESSEL_NB].pos.x = i*40+40;
		sprite[i + VESSEL_NB].old_pos.x = i*40+41;
		sprite[i + VESSEL_NB].pos.y = sprite[i+2].old_pos.y=LCD_MAX_HEIGHT/2-spaceship_size/2;
	}

	// bullets
	for (int i = 0; i < BALLS_NB; i++)
	{
		sprite[i + VESSEL_NB + SPACESHIP_NB].bmp = ball_bmp;
		sprite[i + VESSEL_NB + SPACESHIP_NB].height = ball_size;
		sprite[i + VESSEL_NB + SPACESHIP_NB].width = ball_size;
		sprite[i + VESSEL_NB + SPACESHIP_NB].x_min = 0;
		sprite[i + VESSEL_NB + SPACESHIP_NB].y_min = 0;
		sprite[i + VESSEL_NB + SPACESHIP_NB].x_max = LCD_MAX_WIDTH-1;
		sprite[i + VESSEL_NB + SPACESHIP_NB].y_max = LCD_MAX_HEIGHT-1;
		sprite[i + VESSEL_NB + SPACESHIP_NB].active = false;
	}

	// master's bullet
	sprite[VESSEL1_BALL_IDX].speed.x = 0;
	sprite[VESSEL1_BALL_IDX].speed.y = -VESSEL_BALL_SPEED;

	// slave's bullet
	sprite[VESSEL2_BALL_IDX].speed.x = 0;
	sprite[VESSEL2_BALL_IDX].speed.y = VESSEL_BALL_SPEED;
}


/* Description: Callback of ethernet module. This function is called when a message is received
 * Parameters: data: pointer on data received
 *             len: length of the data [bytes]
 */
void slave_info_rx(void *data, int len)
{
	slave_action_t slave_action_rec = *(slave_action_t *)data;

	xQueueSendToBackFromISR(slave_queue, &slave_action_rec, 0);
}


int main(void)
{
	// -- Initialize --

	static master_t *master_tx_ptr;
	slave_queue = xQueueCreate(10, sizeof(slave_action_t));

	init_rnd32(1);
	init_lcd();
	clear_screen(LCD_BLACK);

	// I/O
	LPC_GPIO1->FIODIR &= ~(0x1f << 19); 	// Joystick
	LPC_GPIO2->FIODIR0 = 0xff;				// Led
	LPC_GPIO2->FIODIR1 &= ~(1 << 2);		// Button A

	// short traces selected
	//init_traces(115200, 1, 1, true);

	// all sprite
	reset_sprite();

	// Ethernet
	master_tx_ptr = (master_t *)ethernet_init((unsigned char *)master_tx, 2*sizeof(master_t), (unsigned char *)slave_action, 2*sizeof(slave_action_t), slave_info_rx);

	// -- First display --

	display_lifes();
	lcd_print(10, 10, 5, 0xFFFF, 0, "Shoot to play");

	// -- RTOS calls --

	static int spaceships_idx;
	static int bullets_idx;

	// - vessel master -
	if (xTaskCreate(thread_vessel_master, (signed portCHAR *)"thread_vessel_master", configMINIMAL_STACK_SIZE, NULL, tskIDLE_PRIORITY + 1, NULL) != pdPASS)
		while(1);

	// - vessel slave -
	if (xTaskCreate(thread_vessel_slave, (signed portCHAR *)"thread_vessel_slave", configMINIMAL_STACK_SIZE, NULL, tskIDLE_PRIORITY + 2, NULL) != pdPASS)
		while(1);

	// - spaceship -
	for (int i = 0; i < SPACESHIP_NB; ++i) {
		if (xTaskCreate(thread_spaceship, (signed portCHAR *)"thread_spaceship", configMINIMAL_STACK_SIZE, &spaceships_idx, tskIDLE_PRIORITY + 1, NULL) != pdPASS)
			while(1);
	}

	// - bullet -
	for (int i = 0; i < BALLS_NB; ++i)
		if (xTaskCreate(thread_bullet, (signed portCHAR *)"thread_bullet", configMINIMAL_STACK_SIZE, &bullets_idx, tskIDLE_PRIORITY, NULL) != pdPASS)
			while(1);

	// - data transmission -
	if (xTaskCreate(thread_data_transmission, (signed portCHAR *)"thread_data_transmission", configMINIMAL_STACK_SIZE, master_tx_ptr, tskIDLE_PRIORITY + 2, NULL) != pdPASS)
		while(1);
/*
	// - trace transmission -
	if (xTaskCreate(thread_trace_transmission, (signed portCHAR *)"thread_trace_transmission", configMINIMAL_STACK_SIZE, NULL, tskIDLE_PRIORITY, NULL) != pdPASS)
		while(1);
*/
	// -- Start threads --

	game_state = PAUSED;
	vTaskStartScheduler();
	return 1;
}
