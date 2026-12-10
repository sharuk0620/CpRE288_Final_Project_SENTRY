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

//Turns the bot clockwise a specified number of degrees and updates bot's angle
void clockwise_turn(oi_t *sensor, int degrees);

//Turns the bot counterclockwise a specified number of degrees and updates bot's angle
void counterclockwise_turn(oi_t *sensor, int degrees);

//Moves the bot backwards a specified number of millimeters
void simple_move_backward(oi_t *sensor, double millimeters);

//Moves the bot backwards a specified number of millimeters, and updates bot's global position
void hazard_move_backward(oi_t *sensor, double millimeters);

//Moves the bot forward a specified number of millimeters, updating the bot's position if no hazard or calculating the positon of a hazard if a hazard is met
double hazard_move_forward(oi_t *sensor, double millimeters);

//Normalizes an angle by converting any negative angle to it's positive equivalent to be utilized for vector math for positioning.
int angleNormalize(int angle);

#endif /* BOTMOVEMENT_H_ */
