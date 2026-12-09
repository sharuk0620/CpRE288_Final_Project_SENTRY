/*
 * botMovement.c
 *
 *  Created on: Nov 16, 2026
 *      Author: ssharuk
 */

#include "open_interface.h"
#include "botMovement.h"
#include "Global.h"
#include "Coordinate_Functions.h"


char message[50];

#define PI_F 3.14159265358979323846f

/*
enum HAZARD{
    //Bumpers
    LEFTBUMPER,
    RIGHTBUMPER,
    BOTHBUMPER,

    //Cliff sensors for holes
    LEFTCLIFFHOLE,
    RIGHTCLIFFHOLE,
    FRONTLEFTCLIFFHOLE,
    FRONTRIGHTCLIFFHOLE,

    //Cliff sensors for field boundary
    LEFTCLIFFBOUNDARY,
    RIGHTCLIFFBOUNDARY,
    LEFTFRONTCLIFFBOUNDARY,
    RIGHTFRONTCLIFFBOUNDARY,

    //If no hazard was detected
    NOCOLLISION
};
*/

//Turns the robot clockwise a specified number of degrees
void clockwise_turn(oi_t *sensor, int degrees){

    //The current angle the robot has turned
    double curAngle = 0;

    //While the current angle is greater than the amount specified (clockwise angles are read by CyBot as negative degrees)
    while(curAngle > (-1 * degrees)){

        //Updates sensor, and increments curAngle with the angles currently turned
        oi_update(sensor);
        curAngle += sensor->angle;

        oi_setWheels(-75, 75);

        /*
        //If the CyBot has turned more than 80% of the degrees specified, slows down the wheels to avoid overshoot, else keeps it a constant 75.
        if(curAngle < (0.80 * degrees)){
            oi_setWheels(75, -75);
        } else {
            oi_setWheels(20, -20);
        }
        */

    }



    //Stops the wheels
    oi_setWheels(0, 0);

    cyBOT.T = angleNormalize(cyBOT.T - degrees);

    sprintf(message, "POS %.1f %.1f %.0f\n\r",cyBOT.x, cyBOT.y, cyBOT.T);
    sendMessage(message);
    memset(message, 0, sizeof(message)); //clears message to be reused

}


//Turns the robot counterclockwise a specified number of degrees
void counterclockwise_turn(oi_t *sensor, int degrees){

    //The current angle the robot has turned
    double curAngle = 0;

    //While the current angle is less than the amount specified  (clockwise angles are read by CyBot as negative degrees)
    while(curAngle < degrees){

        //Updates sensor, and increments curAngle with the angles currently turned
        oi_update(sensor);
        curAngle += sensor->angle;

        oi_setWheels(75, -75);

        /*
        //If the CyBot has turned more than 80% of the degrees specified, slows down the wheels to avoid overshoot, else keeps it a constant 75.
        if(curAngle < (0.80 * degrees)){
            oi_setWheels(75, -75);
        } else {
            oi_setWheels(20, -20);
        }
        */

    }



    //Stops the wheels
    oi_setWheels(0, 0);

    cyBOT.T = angleNormalize(cyBOT.T + degrees);

    sprintf(message, "POS %.1f %.1f %.0f\n\r",cyBOT.x, cyBOT.y, cyBOT.T);
    sendMessage(message);
    memset(message, 0, sizeof(message)); //clears message to be reused

}

//Moves the robot backwards a certain millimeter amount
void simple_move_backward(oi_t *sensor, double millimeters){

    //Sum defines the distance covered by the robot
    double sum = 0;

    //As the sum is greater than the millimeters specified (millimeters should be a negative number)
    while (sum > millimeters){

        //Updates the sensor, increments sum with the read sensor value, and sets wheels to 100 backwards until sum is = to millimeters, meaning it has went that distance
        oi_update(sensor);
        sum += sensor->distance;
        oi_setWheels(-68, -45);

    }
    //Stops wheels
    oi_setWheels(0, 0);
}

//Moves the robot backwards a certain millimeter amount
void hazard_move_backward(oi_t *sensor, double millimeters){

    //Sum defines the distance covered by the robot
    double sum = 0;

    double distTraveled = 0;

    //As the sum is greater than the millimeters specified (millimeters should be a negative number)
    while (sum > millimeters){

        //Updates the sensor, increments sum with the read sensor value, and sets wheels to 100 backwards until sum is = to millimeters, meaning it has went that distance
        oi_update(sensor);
        sum += sensor->distance;
        oi_setWheels(-50, -50);
    }
    //Stops wheels
    oi_setWheels(0, 0);

    distTraveled = -1 * millimeters;

    //Works to try and counteract drift on the GUI side
    float expectedOffset =  0;//-.002734;//5 degree offset per 160 mm travelled
    cyBOT.T -= expectedOffset * distTraveled;


    cyBOT.x = (cyBOT.x - ((distTraveled/10) * cos(cyBOT.T * (PI_F/180))));
    cyBOT.y = (cyBOT.y - ((distTraveled/10) * sin(cyBOT.T * (PI_F/180))));

    sprintf(message, "POS %.1f %.1f %.0f\n\r",cyBOT.x, cyBOT.y, cyBOT.T);
    sendMessage(message);
    memset(message, 0, sizeof(message)); //clears message to be reused
}

//Moves the bot forward a specified amount of millimeters while watching for hazards, such as bumps or holes.
//If a bump/hole is present, runs specific logic and returns the the distance that was travelled relative to the
//commanded distance
double hazard_move_forward(oi_t *sensor, double millimeters){

    //Basis for this method: Let the bot move forward, and watch for hazards.
    //The bot will move a designated amount, usually around 100-250 millimeters. 0.1 to 0.25 meters.
    //If a collision occurs, the bot will attempt to move back to where it started it's movement.
    //It will then return information regarding what occured, such as how far it travelled, the angle it is pointing, and whether an object was detected.
    //If it travelled the whole distance, no collision occured, if it didn't, the dist travelled can be used as the location for the hazard.

    //Clears sensor before moving to ensure no stored values
    oi_update(sensor);

    //distTravelled defines the distance covered by the robot relative to the commanded millimeter distance
    double distTraveled = 0;

    //Integer variables to store the IR signal received from each of the 4 cliff sensors
    int cliffValLeft = 0;
    int cliffValFrontLeft = 0;
    int cliffValRight = 0;
    int cliffValFrontRight = 0;
    HAZARD Flag = NOCOLLISION;

    //As the distTraveled is less than the millimeters specified (millimeters should be a positive number)
    while (distTraveled < millimeters){

        //Obtains sensor values from cliff sensors
        cliffValLeft = sensor->cliffLeftSignal;
        cliffValFrontLeft = sensor->cliffFrontLeftSignal;
        cliffValRight = sensor->cliffRightSignal;
        cliffValFrontRight = sensor->cliffFrontRightSignal;

        //If either the left or right bumper sensors are hit, then return out of the function by giving the specified distance - how much was actually travelled
               if(sensor->bumpLeft || sensor->bumpRight){
                   //If the left bumper has been hit

                   if(sensor->bumpLeft && sensor->bumpRight){
                       simple_move_backward(sensor, -1 * distTraveled);
                       Flag = BOTHBUMPER;
                       break;
                   }

                   if (sensor->bumpLeft){


                       //Moves the robot back 15 cm
                       simple_move_backward(sensor, -1 * distTraveled);
                       Flag = LEFTBUMPER;
                       break;

                   //If the right bumper was hit
                   } else if(sensor->bumpRight){

                       //Moves the robot back 15 cm
                       simple_move_backward(sensor, -1 * distTraveled);
                       Flag = RIGHTBUMPER;
                       break;

                   }
               }


               //LEFT CLIFF HOLE
               if(125 >= cliffValLeft){
                   simple_move_backward(sensor, -1 * distTraveled);

                   //CALCULATE STUFF HERE
                   Flag = LEFTCLIFFHOLE;
                   break;

               //LEFT CLIFF BOUNDARY
               } else if (cliffValLeft >= 2600){
                   simple_move_backward(sensor, -1 * distTraveled);

                   //CALCULATE STUFF HERE
                   Flag = LEFTCLIFFBOUNDARY;

                   break;

               }

               //FRONT LEFT CLIFF HOLE
               if(125 >= cliffValFrontLeft){
                   simple_move_backward(sensor, -1 * distTraveled);

                   //CALCULATE STUFF HERE
                   Flag = FRONTLEFTCLIFFHOLE;

                   break;

               //FRONT LEFT CLIFF BOUNDARY
               } else if (cliffValFrontLeft >= 2600){
                   simple_move_backward(sensor, -1 * distTraveled);

                   //CALCULATE STUFF HERE
                   Flag = FRONTLEFTCLIFFBOUNDARY;

                   break;

               }


               //RIGHT CLIFF HOLE
               if(125 >= cliffValRight){
                   simple_move_backward(sensor, -1 * distTraveled);

                   //CALCULATE STUFF HERE
                   Flag = RIGHTCLIFFHOLE;

                   break;

               //RIGHT CLIFF BOUNDARY
               } else if (cliffValRight >= 2600){
                   simple_move_backward(sensor, -1 * distTraveled);

                   //CALCULATE STUFF HERE
                   Flag = RIGHTCLIFFBOUNDARY;

                   break;

               }

               //FRONT RIGHT CLIFF HOLE
               if(125 >= cliffValFrontRight){
                   simple_move_backward(sensor, -1 * distTraveled);

                   //CALCULATE STUFF HERE
                   Flag = FRONTRIGHTCLIFFHOLE;

                   break;

               //FRONT RIGHT CLIFF BOUNDARY
               } else if (cliffValFrontRight >= 2600){
                   simple_move_backward(sensor, -1 * distTraveled);

                   //CALCULATE STUFF HERE
                   Flag = FRONTRIGHTCLIFFBOUNDARY;

                   break;
               }




               /*
               //Cliff Sensor Detection
               if(!(125 <= cliffValLeft && cliffValLeft <= 2500)){
                   hazard_move_backward(sensor, -1 * distTraveled);
                   break;
               }
               if(!(125 <= cliffValFrontLeft && cliffValFrontLeft <= 2500)){
                   hazard_move_backward(sensor, -1 * distTraveled);
                   break;
               }
               if(!(125 <= cliffValRight && cliffValRight <= 2500)){
                   hazard_move_backward(sensor, -1 * distTraveled);
                   break;
               }

               if(!(125 <= cliffValFrontRight && cliffValFrontRight <= 2500)){
                   hazard_move_backward(sensor, -1 * distTraveled);
                   break;
               }
               */



        //Updates the sensor, increments sum with the read sensor value, and sets wheels to 100 forwards until sum is = to millimeters, meaning it has went that distance
        oi_update(sensor);
        distTraveled += sensor->distance;
        oi_setWheels(46, 45);

    }
    //Stops wheels
    oi_setWheels(0, 0);

    //Works to try and counteract drift on the GUI side
    float expectedOffset = 0;//-.002734;//5 degree offset per 160 mm travelled
    cyBOT.T += expectedOffset * distTraveled;


    calcHitObject(Flag, distTraveled);

    return distTraveled;

}

int angleNormalize(int angle){
    return (((angle % 360) + 360) % 360);
}



