/*
 * display.h
 *
 *  Created on: 31 janv. 2019
 *      Author: pillouxv
 */

#ifndef DISPLAY_H_
#define DISPLAY_H_

#include <stdint.h>
#include "game.h"


/* adaptation of display_bitmap16() function. The 'color' given as parameter
 * modifies the original one, turning them to green or red. If NONE is given,
 * the color is not modified.
 * Parameters: bitmap: pointer on image bitmap
 *             x, y:   coordinates of the top-left pixel of the image
 * 	           width, height: image dimension [pixels]
 * 	           color: NONE if the image must be displayed as it is, GREEN or RED to turn it to green or red
 */
void display_bitmap16_special(uint16_t *bitmap, uint16_t x, uint16_t y, uint16_t width, uint16_t height, color_t color);

/* display the lifes on the leds of Mylab2: 3 on left for slave, 3 on right for master
 * Parameters: vessel_life1, vessel_life2: number of lifes of each player (0 to 3)
 */
void display_lifes();

/* If new position is different from the previous one, this function erase
 * the pixels that are left behind the new position and displays the matrix
 * of the sprite at the new position.
 * Parameters: sprite: pointer on the sprite to be displayed
 *             color: NONE if the image must be displayed as it is, GREEN or RED to turn it to green or red
 */
void display_sprite(sprite_t *sprite, color_t color);

/* Erase a sprite at its previous position
 * Parameter: sprite: pointer on the sprite to be erased
 */
void erase_sprite(sprite_t *sprite);


#endif /* DISPLAY_H_ */
