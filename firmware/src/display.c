/*
 * display.c
 *
 *  Created on: 31 janv. 2019
 *      Author: pillouxv
 */
#include "display.h"
#include "lcd.h"

// taken from MyLab_lib:
void lcd_set_pos(unsigned char x0, unsigned int y0, unsigned char x1, unsigned int y1);
void Write_Data(unsigned char DH,unsigned char DL);
void Write_Data_U16(unsigned int y);


void display_bitmap16_special(uint16_t *bitmap, uint16_t x, uint16_t y, uint16_t width, uint16_t height, color_t color)
{
	int i;
	uint16_t pixel, blue_cpt;

	lcd_set_pos(x, y, x+width-1, y+height-1);
	for(i = 0; i<width*height; i++)
	{
		blue_cpt=bitmap[i]&0x1F;
		switch(color)
		{
		case RED:				// switch blue & red RGB components and remove green
			pixel=(bitmap[i]>>11) /*| (bitmap[i]&0x7E0)*/ | blue_cpt<<11;
			break;
		case GREEN:				// switch green with blue RGB component
			pixel=/*((bitmap[i]>>6) & 0x1F) |*/ (bitmap[i]&0xF800) | blue_cpt<<5;
			break;
		default:
			pixel=bitmap[i];
		}

		Write_Data_U16(pixel);
	}
}

void display_lifes()
{
	uint8_t player1leds = 0x7 >> sprite[0].sprite_hit;
	uint8_t player2leds = 0xe0 << sprite[1].sprite_hit;

	LPC_GPIO2->FIOCLR0 = 0xe0 | 0x7;
	LPC_GPIO2->FIOPIN0 |= player1leds | player2leds;
}

void display_sprite(sprite_t *sprite, color_t color)
{
	if(!(sprite->old_pos.x == sprite->pos.x && sprite->old_pos.y == sprite->pos.y)) {

		// remove x axis rectangle
		if (sprite->speed.x != 0){

			int rec_x = (sprite->speed.x > 0) ? sprite->old_pos.x : sprite->pos.x + sprite->width - 1;
			lcd_filled_rectangle(rec_x, sprite->old_pos.y, rec_x + ABS(sprite->speed.x), sprite->old_pos.y + sprite->height - 1, NONE);
		}

		// remove y axis rectangle
		if (sprite->speed.y != 0){

			int rec_y = (sprite->speed.y > 0) ? sprite->old_pos.y : sprite->pos.y + sprite->height - 1;
			lcd_filled_rectangle(sprite->old_pos.x, rec_y, sprite->old_pos.x + sprite->width - 1, rec_y + ABS(sprite->speed.y), NONE);
		}

		display_bitmap16_special(sprite->bmp, sprite->pos.x, sprite->pos.y, sprite->width, sprite->height, color);
	}
}


void erase_sprite(sprite_t *sprite)
{
	lcd_set_pos(sprite->pos.x, sprite->pos.y, sprite->pos.x + sprite->width - 1, sprite->pos.y + sprite->height - 1);
	for(int i = 0; i < sprite->width * sprite->height; i++){
		Write_Data_U16(0);
	}
}

