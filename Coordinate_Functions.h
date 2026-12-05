/*
 * Coordinate_Functions.h
 *
 *  Created on: Dec 4, 2026
 *      Author: gtwohig
 */

#ifndef COORDINATE_FUNCTIONS_H_
#define COORDINATE_FUNCTIONS_H_

#include "Global.h"

coordinates sensorCoordUpdate(float cyBOTRadius, coordinates sensor, coordinates cyBOT);
coordinates calcObjCoordinates(object obj,coordinates sensor);
void calcHitObject(HAZARD Flag, double distTraveled);
void CyBOTCoordUpdate(coordinates cyBOT, HAZARD Flag, double distTraveled);
void sendMessage(char messageSent[]);

#endif /* COORDINATE_FUNCTIONS_H_ */
