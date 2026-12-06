/*
 * botMovement.h
 *
 *  Created on: Nov 16, 2026
 *      Author: ssharuk
 */

#ifndef BOTMOVEMENT_H_
#define BOTMOVEMENT_H_

#include "open_interface.h"
#include <stdio.h>

void clockwise_turn(oi_t *sensor, int degrees);

void counterclockwise_turn(oi_t *sensor, int degrees);

void simple_move_backward(oi_t *sensor, double millimeters);

void hazard_move_backward(oi_t *sensor, double millimeters);

double hazard_move_forward(oi_t *sensor, double millimeters);

int angleNormalize(int angle);

#endif /* BOTMOVEMENT_H_ */
