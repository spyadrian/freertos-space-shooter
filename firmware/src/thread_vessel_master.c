#include "threads.h"

#include "LPC17xx.h"
#include "FreeRTOS.h"
#include "task.h"
#include "game.h"
#include "display.h"
#include "lcd.h"
#include "collisions.h"


void thread_vessel_master(void *params) {

	sprite_t *vessel = &sprite[0];
	sprite_t *bullet = &sprite[VESSEL1_BALL_IDX];

	int counter = 0;
	int old_sprite_hit = 0;
	uint32_t old_button_value = 1;	// a new game needs a new press of A

	portTickType wait_from = xTaskGetTickCount();

	// - main loop -

	while (true) {

		if (game_state == RUNNING) {

			// 1. Manage hit
			if(vessel->sprite_hit != old_sprite_hit){

				old_sprite_hit = vessel->sprite_hit;
				display_lifes();
			}

			if(vessel->sprite_hit == MAX_LIFE || sprite[1].sprite_hit == MAX_LIFE) {

				counter = 0;
				reset_sprite();
				clear_screen(LCD_BLACK);
				lcd_print(10, 10, 5, 0xFFFF, 0, "Shoot to play");
				display_lifes();

				game_state = PAUSED;
				continue;
			}

			if (vessel->active) {

				vessel->old_pos = vessel->pos;

				// 2. Manage shot
				uint32_t button_value = (~(LPC_GPIO2->FIOPIN) >> 10) & 1;
				if(button_value && (!bullet->active)) {

					bullet->active = true;
					bullet->speed.y = -4;
					bullet->speed.x = 0;
					bullet->old_pos = bullet->pos;
					bullet->pos.x = vessel->pos.x + (vessel->width / 2);
					bullet->pos.y = vessel->pos.y - 2;
				}

				// 3. Manage movement
				uint32_t joystick_value = (~(LPC_GPIO1->FIOPIN) >> 19) & 0x1f;
				switch (joystick_value) {

					case 16:
						vessel->speed.x = -3;
						while (test_collision(0, sprite, 0, 0) != NO_COLLISION) {

							vessel->speed.x += 1;
							if (vessel->speed.x == 0)
								break;
						}
						vessel->pos.x += vessel->speed.x;
					break;

					case 4:
						vessel->speed.x = 3;
						while (test_collision(0, sprite, 0, 0) != NO_COLLISION) {

							vessel->speed.x -= 1;
							if (vessel->speed.x == 0)
								break;
						}
						vessel->pos.x += vessel->speed.x;
					break;
				}

				display_sprite(vessel, NONE);
			}
			else {

				// 4. Manage death
				counter++;
				if (counter == 250) {

					vessel->active = true;
					counter = 0;
					display_bitmap16_special(vessel->bmp, vessel->pos.x, vessel->pos.y, vessel->width, vessel->height, NONE);
				}
			}
		}
		else {

			// 5. Handle restart
			uint32_t button_value = (~(LPC_GPIO2->FIOPIN) >> 10) & 1;
			if (button_value && !old_button_value) {

				// first display
				clear_screen(LCD_BLACK);
				for (int i = 0; i < VESSEL1_BALL_IDX; i++) {

					sprite[i].active = true;
					display_bitmap16_special(sprite[i].bmp, sprite[i].pos.x, sprite[i].pos.y, sprite[i].width, sprite[i].height, NONE);
				}

				game_state = RUNNING;
			}
			old_button_value = button_value;
		}

		vTaskDelayUntil(&wait_from, VESSEL_DELAY);
	}
}
