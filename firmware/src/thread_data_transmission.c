#include "threads.h"

#include "FreeRTOS.h"
#include "task.h"
#include "game.h"
#include "ethernet_mgt.h"


void thread_data_transmission(void *params){

	master_t *master_tx_ptr = (master_t *)params;

	portTickType wait_from = xTaskGetTickCount();

	// - main loop -

	while (1) {

		// 1. Refresh data
		for (int i = 0; i < SPRITES_NB; i++)
		{
			master_tx_ptr->active[i] = sprite[i].active;
			master_tx_ptr->pos[i] = sprite[i].pos;
			master_tx_ptr->color[i] = NONE;
		}

		for (int i = 0; i < SPACESHIP_NB; i++) {

			color_t spaceship_color = RED;

			if (sprite[i + VESSEL_NB].sprite_hit < 3) {

				spaceship_color = NONE;
			}
			else if (sprite[i + VESSEL_NB].sprite_hit < 6) {

				spaceship_color = GREEN;
			}

			master_tx_ptr->bmp_idx[i] = sprite[i + VESSEL_NB].bmp_idx;
			master_tx_ptr->color[i + VESSEL_NB] = spaceship_color;
		}

		master_tx_ptr->vessel1_life = MAX_LIFE - sprite[0].sprite_hit;
		master_tx_ptr->vessel2_life = MAX_LIFE - sprite[1].sprite_hit;

		// 2. Send data
		master_tx_ptr = (master_t *)send_eth(sizeof(master_t), true);

		// 3. Wait
		vTaskDelayUntil(&wait_from, TRANSMISSION_DELAY);
	}
}
