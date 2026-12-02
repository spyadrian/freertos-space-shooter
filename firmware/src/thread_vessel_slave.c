#include "threads.h"

#include "LPC17xx.h"
#include "display.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "game.h"
#include "collisions.h"

#ifndef SIGNUM
	#define SIGNUM(x) (((x) > 0) ? 1 : (((x) < 0) ? -1 : 0))
#endif


void thread_vessel_slave(void *params){

	sprite_t *vessel = &sprite[1];
	sprite_t *bullet = &sprite[VESSEL2_BALL_IDX];

	slave_action_t slave_action_rec;
	int counter = 0;
	int frames_counter = 0;
	bool led_state = false;
	int old_sprite_hit = 0;

	// - main loop -

	while (1) {

		// 1. Wait and read the data
		xQueueReceive(slave_queue, &slave_action_rec, portMAX_DELAY);
		frames_counter++;

		if (frames_counter == 64) {
			led_state = !led_state;
			frames_counter = 0;

			if (led_state)
				LPC_GPIO2->FIOSET0 = 1 << 3;
			else
				LPC_GPIO2->FIOCLR0 = 1 << 3;
		}

		// 2. Game state condition
		if (game_state == PAUSED) {

			counter = 0;
			continue;
		}

		// 3. Handle life
		if (vessel->sprite_hit != old_sprite_hit) {

			old_sprite_hit = vessel->sprite_hit;
			display_lifes();
		}

		if (vessel->active) {

			// 4. Handle shot
			if (slave_action_rec.shoot && bullet->active == false) {

				bullet->old_pos = bullet->pos;
				bullet->pos.x = vessel->pos.x + (vessel->width / 2);
				bullet->pos.y = vessel->pos.y + vessel->height + 1;

				bullet->active = true;
			}

			// 5. Move vessel
			vessel->speed.x = slave_action_rec.vessel2_dir;

			int col = test_collision(1, sprite, 0, 0);

			while(col != NO_COLLISION && vessel->speed.x != 0) {

				if (vessel->speed.x > 0)
					vessel->speed.x -= 1;
				else
					vessel->speed.x += 1;

				col = test_collision(1, sprite, 0, 0);
			}

			vessel->old_pos = vessel->pos;
			vessel->pos.x += vessel->speed.x;

			// 6. Show vessel
			display_sprite(vessel, NONE);
		}
		else {

			// 7. Handle dead
			counter += 1;

			if (counter == VESSEL_FADING_DELAY / SLAVE_TASK_DELAY) {	// one action frame every 10 ms

				counter = 0;
				vessel->active = true;
				display_bitmap16_special(vessel->bmp, vessel->pos.x, vessel->pos.y, vessel->width, vessel->height, NONE);
			}
		}
	}
}
