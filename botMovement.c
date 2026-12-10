/*
 * botMovement.c
 *
 *  Created on: Nov 16, 2026
 *      Author: ssharuk
 */

//Imports
#include "open_interface.h"
#include "botMovement.h"
#include "Global.h"
#include "Coordinate_Functions.h"

//Char Array to store message to be sent to PYTHON GUI
char message[50];

//PI Constant to be used with coordinate system calculations
#define PI_F 3.14159265358979323846f

//Turns the robot clockwise a specified number of degrees
void clockwise_turn(oi_t *sensor, int degrees){

    //The current angle the robot has turned
    double curAngle = 0;

    //While the current angle is greater than the amount specified (clockwise angles are read by CyBot as negative degrees)
    while(curAngle > (-1 * degrees)){

        //Updates sensor, and increments curAngle with the angles currently turned
        oi_update(sensor);
        curAngle += sensor->angle;

        //Sets the right wheel to -75 and the left wheel to +75 to turn the robot right until curAngle = degrees
        oi_setWheels(-75, 75);
    }


    //Stops the wheels
    oi_setWheels(0, 0);

    //Normalizes the angle, ensuring all angles are positive instead of negative
    cyBOT.T = angleNormalize(cyBOT.T - degrees);

    //Copies Position message into message buffer, which includes x and y position of bot, as well as angle facing
    sprintf(message, "POS %.1f %.1f %.0f\n\r",cyBOT.x, cyBOT.y, cyBOT.T);

    //Sends message to Python GUI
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

        //Sets the right wheel to +75 and the left wheel to -75 to turn the robot left until curAngle = degrees
        oi_setWheels(75, -75);

    }

    //Stops the wheels
    oi_setWheels(0, 0);

    //Normalizes the angle, ensuring all angles are positive instead of negative
    cyBOT.T = angleNormalize(cyBOT.T + degrees);

    //Copies Position message into message buffer, which includes x and y position of bot, as well as angle facing
    sprintf(message, "POS %.1f %.1f %.0f\n\r",cyBOT.x, cyBOT.y, cyBOT.T);

    //Sends message to Python GUI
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

        //Sets both wheels to -45 until the amount of millimeters to move backward has been met
        oi_setWheels(-45, -45);

    }
    //Stops wheels
    oi_setWheels(0, 0);
}

//Moves the robot backwards a certain millimeter amount, and updates the bot's current coordinates accordingly
void hazard_move_backward(oi_t *sensor, double millimeters){

    //Sum defines the distance covered by the robot
    double sum = 0;

    //Stores the negative version of the millimeters defined to be moved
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

    //Assigns distTraveled to the negative of millimeters to be able to utilized in coordinate calculations
    distTraveled = -1 * millimeters;

    //Works to try and counteract drift on the GUI side
    float expectedOffset =  0;//-.002734;//5 degree offset per 160 mm travelled

    //Adds the new calculated angle with the offset to the bot's current angle facing
    cyBOT.T -= expectedOffset * distTraveled;


    //Calculates the x and y components of the backward movement and decrements it from the current bot's position
    cyBOT.x = (cyBOT.x - ((distTraveled/10) * cos(cyBOT.T * (PI_F/180))));
    cyBOT.y = (cyBOT.y - ((distTraveled/10) * sin(cyBOT.T * (PI_F/180))));

    //Copies Position message into message buffer, which includes x and y position of bot, as well as angle facing
    sprintf(message, "POS %.1f %.1f %.0f\n\r",cyBOT.x, cyBOT.y, cyBOT.T);

    //Sends message to Python GUI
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

                   //If Both bumpers were hit, move back the distance that was traveled prior to collision, and set Flag to BOTHBUMPER
                   if(sensor->bumpLeft && sensor->bumpRight){
                       simple_move_backward(sensor, -1 * distTraveled);
                       Flag = BOTHBUMPER;
                       break;
                   }

                   //If left bumpers was hit, move back the distance that was traveled prior to collision, and set Flag to LEFTBUMPER
                   if (sensor->bumpLeft){
                       simple_move_backward(sensor, -1 * distTraveled);
                       Flag = LEFTBUMPER;
                       break;

                   //If right bumper was hit, move back the distance that was traveled prior to collision, and set Flag to RIGHTBUMPER
                   } else if(sensor->bumpRight){
                       simple_move_backward(sensor, -1 * distTraveled);
                       Flag = RIGHTBUMPER;
                       break;
                   }
               }


               //If the Left IR Cliff Sensor detects a hole, move back the distance that was traveled prior to collision, and set Flag to LEFTCLIFFHOLE
               if(125 >= cliffValLeft){
                   simple_move_backward(sensor, -1 * distTraveled);
                   Flag = LEFTCLIFFHOLE;
                   break;

               //If the Left IR Cliff Sensor detects a boundary, move back the distance that was traveled prior to collision, and set Flag to LEFTCLIFFBOUNDARY
               } else if (cliffValLeft >= 2600){
                   simple_move_backward(sensor, -1 * distTraveled);
                   Flag = LEFTCLIFFBOUNDARY;
                   break;

               }

               //If the Front Left IR Cliff Sensor detects a hole, move back the distance that was traveled prior to collision, and set Flag to FRONTLEFTCLIFFHOLE
               if(125 >= cliffValFrontLeft){
                   simple_move_backward(sensor, -1 * distTraveled);
                   Flag = FRONTLEFTCLIFFHOLE;
                   break;

               //If the Front Left IR Cliff Sensor detects a boundary, move back the distance that was traveled prior to collision, and set Flag to FRONTLEFTCLIFFBOUNDARY
               } else if (cliffValFrontLeft >= 2600){
                   simple_move_backward(sensor, -1 * distTraveled);
                   Flag = FRONTLEFTCLIFFBOUNDARY;
                   break;

               }


               //If the Right IR Cliff Sensor detects a hole, move back the distance that was traveled prior to collision, and set Flag to RIGHTCLIFFHOLE
               if(125 >= cliffValRight){
                   simple_move_backward(sensor, -1 * distTraveled);
                   Flag = RIGHTCLIFFHOLE;
                   break;

               //If the Right IR Cliff Sensor detects a boundary, move back the distance that was traveled prior to collision, and set Flag to RIGHTCLIFFBOUNDARY
               } else if (cliffValRight >= 2600){
                   simple_move_backward(sensor, -1 * distTraveled);
                   Flag = RIGHTCLIFFBOUNDARY;
                   break;

               }

               //If the Front Right IR Cliff Sensor detects a hole, move back the distance that was traveled prior to collision, and set Flag to FRONTRIGHTCLIFFHOLE
               if(125 >= cliffValFrontRight){
                   simple_move_backward(sensor, -1 * distTraveled);
                   Flag = FRONTRIGHTCLIFFHOLE;
                   break;

               //If the Front Right IR Cliff Sensor detects a boundary, move back the distance that was traveled prior to collision, and set Flag to FRONTRIGHTCLIFFBOUNDARY
               } else if (cliffValFrontRight >= 2600){
                   simple_move_backward(sensor, -1 * distTraveled);
                   Flag = FRONTRIGHTCLIFFBOUNDARY;
                   break;
               }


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

    //Calculates the position of the hazard, if one was applicable, using what type of object was hit and the distance the bot traveled before collision happened
    calcHitObject(Flag, distTraveled);

    //Returns the distance traveled
    return distTraveled;

}

//Normalizes an inputted angle if it is negative, meaning it returns the positive equivalent of the negative angle
int angleNormalize(int angle){
    return (((angle % 360) + 360) % 360);
}



