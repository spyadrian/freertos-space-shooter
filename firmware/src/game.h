/*
 * game.h
 *
 *  Created on: 14 mars 2019
 *      Author: Vincent
 */

#ifndef GAME_H_
#define GAME_H_

#include <stdbool.h>
#include <stdio.h>
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

#define TIME_FACTOR 		1				// default: 1

#define MAX_LIFE 			3

#define VESSEL_SPEED 		3				// pixels
#define VESSEL_DELAY 		(12*TIME_FACTOR)				// [ms]
#define VESSEL_FADING_DELAY 3000			// delay for vessels before appearing again after death
#define VESSEL_NB			2

#define SPACESHIP_NB 		3
#define SPACESHIP_HIT_MAX  (3*3)
#define SPACESHIP_SPEED 	1
#define SPACESHIP_VERT_MAX 	270
#define SPACESHIP_VERT_MIN 	50
#define SPACESHIP_DELAY 	(25*TIME_FACTOR)

#define BALLS_NB 			(2+SPACESHIP_NB)
#define VESSEL_BALL_SPEED 	4
#define VESSEL1_BALL_IDX 	(VESSEL_NB+SPACESHIP_NB)
#define VESSEL2_BALL_IDX 	(VESSEL_NB+SPACESHIP_NB+1)
#define SPACESHIP_BALL_SPEED 2
#define SPACESHIP1_IDX		(VESSEL_NB)
#define SPACESHIP1_BALL_IDX (2+SPACESHIP_NB+2)
#define BALL_DELAY 			(10*TIME_FACTOR)
#define SLAVE_TASK_DELAY    10

#define TRANSMISSION_DELAY 	10

#define SPRITES_NB (VESSEL_NB+SPACESHIP_NB+BALLS_NB)

#define EXIT(t) {printf("%s", t); exit(1);}

typedef struct {
	int x;
	int y;
} coord_t;

typedef enum {
	NONE,
	GREEN,
	RED
} color_t;

typedef struct {
	bool shoot;
	int vessel2_dir;			// -VESSEL_SPEED, 0 or VESSEL_SPEED
} slave_action_t;

typedef struct {
	int vessel1_life;
	int vessel2_life;
	bool active[SPRITES_NB];
	coord_t pos[SPRITES_NB];
	int bmp_idx[SPACESHIP_NB];			// index of the matrix to use (for spaceships only)
	color_t color[SPRITES_NB];
} master_t;

typedef struct {
	coord_t pos;			// coordinate of the top left of the matrix
	coord_t old_pos;		// previous coordinates
	coord_t speed;			// speed vector (direction) of the sprite
	int sprite_hit;			// number of times the sprite was touched by a bullet
	int x_min;				// minimum x coordinate which can be reached by a pixel of the matrix
	int y_min;				// idem for y
	int x_max;				// maximum x coordinate which can be reached by a pixel of the matrix
	int y_max;				// idem for y
	bool active;			// true if the matrix must be displayed
	unsigned short *bmp;	// pointer on the matrix to display
	int bmp_idx;			// index of the matrix to use (for spaceships only)
	int width;				// matrix width
	int height;				// matrix height
} sprite_t;

typedef enum {
	RUNNING,
	PAUSED,
} game_state_t;

extern const unsigned short vessel_bmp[650], vessel_side;
extern unsigned short spaceship_bmp[6][784], spaceship_size;
extern int vessel1_life, vessel2_life;
// 2 for the vessels (sprite[0] & sprite[1]), spaceship sprites, then vessel ball, slave vessel ball, spaceship balls
extern sprite_t sprite[SPRITES_NB];

extern coord_t spaceship_speed_convert[6];
extern xQueueHandle slave_queue;
extern game_state_t game_state;

void reset_sprite();

#endif /* GAME_H_ */
