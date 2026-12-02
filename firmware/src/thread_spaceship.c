#include "threads.h"

#include "lcd.h"
#include "display.h"
#include "FreeRTOS.h"
#include "task.h"
#include "game.h"
#include "collisions.h"
#include "custom_rand.h"

#ifndef SIGNUM
	#define SIGNUM(x) (((x) > 0) ? 1 : (((x) < 0) ? -1 : 0))
#endif

void thread_spaceship(void *params) {

	uint16_t *spaceships_idx = (uint16_t *)params;
	uint16_t idx = *spaceships_idx + VESSEL_NB;
	*spaceships_idx += 1;

	sprite_t *spaceship = &sprite[idx];
	sprite_t *bullet = &sprite[idx + VESSEL_NB + SPACESHIP_NB];

	int collision_type = 0;
	bool respawn_flag = false;
	int count_speed_change = 0;

	portTickType wait_from = xTaskGetTickCount();

	// - main loop -

	while (1) {

		// 0. Game state condition
		if (game_state == PAUSED) {

			respawn_flag = false;
			count_speed_change = 0;
			vTaskDelayUntil(&wait_from, SPACESHIP_DELAY);
			continue;
		}

		if (spaceship->active) {

			// 1. Get New Direction each 200ms
			if (count_speed_change >= 8) {

				uint32_t rnd_speed = rnd32() % 6;
				spaceship->speed = spaceship_speed_convert[rnd_speed];
				spaceship->bmp_idx = rnd_speed;
				spaceship->bmp = spaceship_bmp[rnd_speed];

				count_speed_change = 0;
			}

			// 2. Handle collision & move
			collision_type = test_collision(idx, sprite, SPACESHIP1_IDX, SPACESHIP1_IDX + SPACESHIP_NB - 1);
			spaceship->old_pos = spaceship->pos;

			if (collision_type == NO_COLLISION) {

				spaceship->pos.x += spaceship->speed.x;
				spaceship->pos.y += spaceship->speed.y;
			}
			else {

				uint32_t rnd_speed = rnd32() % 6;
				spaceship->speed = spaceship_speed_convert[rnd_speed];
				spaceship->bmp_idx = rnd_speed;
				spaceship->bmp = spaceship_bmp[rnd_speed];
			}

			// 3. Shot a bullet
			if (!bullet->active) {

				int bullet_x = spaceship->pos.x + (spaceship->width / 2) + (spaceship->speed.x * ((spaceship->width + 1) / 2 + 2));
				int bullet_y = spaceship->pos.y + (spaceship->height / 2) + (spaceship->speed.y * ((spaceship->height + 1) / 2 + 2));

				// only if the bullet can appear on the screen
				if (!(bullet_x < 0 || (bullet_x + bullet->width) > (LCD_MAX_WIDTH - 1) || bullet_y < 0 || (bullet_y + bullet->height) > (LCD_MAX_HEIGHT - 1))) {

					bullet->old_pos = bullet->pos;
					bullet->pos.x = bullet_x;
					bullet->pos.y = bullet_y;

					bullet->speed.x = SIGNUM(spaceship->speed.x) * SPACESHIP_BALL_SPEED;
					bullet->speed.y = SIGNUM(spaceship->speed.y) * SPACESHIP_BALL_SPEED;

					bullet->active = true;
				}
			}

			// 4. Display spaceship
			color_t spaceship_color = RED;

			if (spaceship->sprite_hit < 3) {

				spaceship_color = NONE;
			}
			else if (spaceship->sprite_hit < 6) {

				spaceship_color = GREEN;
			}

			display_sprite(spaceship, spaceship_color);
			count_speed_change += 1;
		}

		// 5. Re-spawn of the spaceship
		else {

			collision_type = test_collision(idx, sprite, SPACESHIP1_IDX, SPACESHIP1_IDX + SPACESHIP_NB - 1);

			if (!respawn_flag && rnd32() % 100 == 0) {

				respawn_flag = true;
			}
			else if (respawn_flag && collision_type == NO_COLLISION) {

				respawn_flag = false;
				spaceship->active = true;
				spaceship->sprite_hit = 0;
			}
		}

		// 6. Wait
		vTaskDelayUntil(&wait_from, SPACESHIP_DELAY);
	}
}
