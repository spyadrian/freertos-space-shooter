#include "threads.h"

#include "display.h"
#include "FreeRTOS.h"
#include "task.h"
#include "game.h"
#include "collisions.h"


void thread_bullet(void *params){

	uint16_t *bullets_idx = (uint16_t *)params;
	uint16_t idx = *bullets_idx + VESSEL1_BALL_IDX;
	*bullets_idx += 1;

	sprite_t *bullet = &sprite[idx];
	sprite_t *vessel_from = &sprite[idx - VESSEL1_BALL_IDX];
	int collision_id = 0;

	portTickType wait_from = xTaskGetTickCount();

	// - main loop -

	while (1) {

		// 0. Game state condition
		if (game_state == PAUSED) {

			vTaskDelayUntil(&wait_from, BALL_DELAY);
			continue;
		}

		if (bullet->active) {

			bullet->old_pos = bullet->pos;

			// 1. Check collision
			if (idx < VESSEL_NB + VESSEL1_BALL_IDX) 	// with spaceship
				collision_id = test_collision(idx, sprite, 0, SPACESHIP1_IDX + SPACESHIP_NB - 1);
			else					// without spaceship
				collision_id = test_collision(idx, sprite, 0, SPACESHIP1_IDX - 1);

			if (collision_id != NO_COLLISION) {

				// for sprite collision only
				if (collision_id >= 0) {

					sprite[collision_id].sprite_hit += 1;

					// vessels
					if (collision_id < VESSEL_NB) {

						sprite[collision_id].active = false;
						erase_sprite(&sprite[collision_id]);
					}
					// spaceship
					else {

						if (sprite[collision_id].sprite_hit == SPACESHIP_HIT_MAX) {

							if (vessel_from->sprite_hit >= 1)
								vessel_from->sprite_hit -= 1;

							sprite[collision_id].active = false;
							erase_sprite(&sprite[collision_id]);
						}
					}
				}

				bullet->active = false;
				erase_sprite(bullet);
			}
			else {

				// 2. Move bullets
				bullet->pos.x += bullet->speed.x;
				bullet->pos.y += bullet->speed.y;

				// 3. Display sprite
				display_sprite(bullet, NONE);
			}
		}

		// 4. Wait
		vTaskDelayUntil(&wait_from, BALL_DELAY);
	}
}
