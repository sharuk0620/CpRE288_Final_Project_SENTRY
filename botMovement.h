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

void hazard_move_backward(oi_t *sensor, double millimeters);

double hazard_move_forward(oi_t *sensor, double millimeters);

#endif /* BOTMOVEMENT_H_ */
