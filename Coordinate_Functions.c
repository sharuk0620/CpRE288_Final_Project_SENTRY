

#include "uart.h"
#include "servo.h"
#include "ping.h"
#include "Timer.h"
#include "lcd.h"
#include <string.h>
#include "movement.h"
#include "open_interface.h"
#include <math.h>
#include "adc.h"
#include "Global.h"
#include "Coordinate_Functions.h"
#include "botMovement.h"

#define PI_F 3.14159265358979323846f

char message[50];

//Given the coordinates and radius of the cybot, it gives the coordinates of the sensor. 
//Currently not used
coordinates sensorCoordUpdate(float cyBOTRadius, coordinates sensor, coordinates cyBOT){
    sensor.x = cyBOT.x + cyBOTRadius*cos(cyBOT.T*(PI_F/(180)));
    sensor.y = cyBOT.y + cyBOTRadius*sin(cyBOT.T*(PI_F/(180)));
    sensor.T = cyBOT.T;

    return sensor;
}
//Calculates the coordinates of a scanned object
coordinates calcObjCoordinates(object obj,coordinates sensor){ 
    float dist = obj.Dist + obj.Width/2;
    obj.Pos.x = sensor.x + dist*cos((obj.Loc + sensor.T - 90)*(PI_F/(180)));//Check if the -90 is necessary here
    obj.Pos.y = sensor.y + dist*sin((obj.Loc + sensor.T - 90)*(PI_F/(180)));//Check if the -90 is necessary here

    return obj.Pos;
}

//Updates the coordinates of the cybot and calculates the coordinates of a hit object given a collision
void calcHitObject(HAZARD Flag, double distTraveled){

    sprintf(message, "ANGLE IS %.0f\n\r", cyBOT.T);
    sendMessage(message);
    memset(message, 0, sizeof(message)); //clears message to be reused

    distTraveled /= 10; //Converts to cm

    coordinates Pos; //Updates cybot coordinates
        Pos.x = cyBOT.x + (distTraveled * cos(cyBOT.T * PI_F/180));
        Pos.y = cyBOT.y + (distTraveled * sin(cyBOT.T * PI_F/180));
        Pos.T = cyBOT.T;


    //Flag is a variable defined as keeping track of which side of the cybot is hit
    float cyBOTRadius = 17; //Total cybot radius defined as 17cm, check this.
    switch(Flag){ //Finds the position of each hit object given the relative angle on the cybot and the cybot's radius
        case NOCOLLISION:
            cyBOT = Pos;
            break;
        case BOTHBUMPER: //Both sides
            Pos.x += cyBOTRadius*cos((cyBOT.T)*(PI_F/(180)));
            Pos.y += cyBOTRadius*sin((cyBOT.T)*(PI_F/(180)));
            break;
        case LEFTBUMPER: //Left side
            Pos.x += cyBOTRadius*cos((Pos.T + 45)*(PI_F/(180)));
            Pos.y += cyBOTRadius*sin((Pos.T + 45)*(PI_F/(180)));
            Pos.T = 135;
            break;
        case RIGHTBUMPER: //Right side
            Pos.x += cyBOTRadius*cos((Pos.T - 45)*(PI_F/(180)));
            Pos.y += cyBOTRadius*sin((Pos.T - 45)*(PI_F/(180)));
            Pos.T = 45;
            break;
        case LEFTCLIFFHOLE: 
        case LEFTCLIFFBOUNDARY:
            Pos.x += cyBOTRadius*cos((Pos.T + 70)*(PI_F/(180)));
            Pos.y += cyBOTRadius*sin((Pos.T + 70)*(PI_F/(180)));
            Pos.T = 160;
            break;
        case RIGHTCLIFFHOLE:
        case RIGHTCLIFFBOUNDARY:
            Pos.x += cyBOTRadius*cos((Pos.T - 70)*(PI_F/(180)));
            Pos.y += cyBOTRadius*sin((Pos.T - 70)*(PI_F/(180)));
            Pos.T = 20;
            break;
        case FRONTLEFTCLIFFHOLE:
        case FRONTLEFTCLIFFBOUNDARY:
            Pos.x += cyBOTRadius*cos((Pos.T + 10)*(PI_F/(180)));
            Pos.y += cyBOTRadius*sin((Pos.T + 10)*(PI_F/(180)));
            Pos.T = 100;
            break;
        case FRONTRIGHTCLIFFHOLE:
        case FRONTRIGHTCLIFFBOUNDARY:
            Pos.x += cyBOTRadius*cos((Pos.T - 10)*(PI_F/(180)));
            Pos.y += cyBOTRadius*sin((Pos.T - 10)*(PI_F/(180)));
            Pos.T = 80;
            break;
    }

    //Printing object and coordinates section
    char *collisionType = NULL;

    switch(Flag){ //Creates a string to print for the collision type
    case LEFTBUMPER: //Left side
    case RIGHTBUMPER: //Right side
    case BOTHBUMPER: //Both sides
        collisionType = "BUMPER";
        break;
    case LEFTCLIFFHOLE:
    case RIGHTCLIFFHOLE:
    case FRONTLEFTCLIFFHOLE:
    case FRONTRIGHTCLIFFHOLE:
        collisionType = "HOLE";
        break;
    case LEFTCLIFFBOUNDARY:
    case RIGHTCLIFFBOUNDARY:
    case FRONTLEFTCLIFFBOUNDARY:
    case FRONTRIGHTCLIFFBOUNDARY:
        collisionType = "BOUNDARY";
        break;
    default: //No Object detected
        collisionType = "NO COLLISION";
    break;
    }

    if(collisionType != "NO COLLISION"){ //If the cyBOT hit an object, sends object coordinates to the GUI
        sprintf(message, "OBJECT %s %.1f %.1f %.0f\n\r", collisionType, Pos.x, Pos.y, Pos.T);
        sendMessage(message);
        memset(message, 0, sizeof(message)); //clears message to be reused
    }
    //Sends the updated cyBOT coordinates. If the bot hit an object, it moves back to its starting position, so it is implied to not have moved.
    sprintf(message, "POS %.1f %.1f %.0f\n\r",cyBOT.x, cyBOT.y, cyBOT.T);
    sendMessage(message);
    memset(message, 0, sizeof(message)); //clears message to be reused

}

//Used to send messages to the GUI
void sendMessage(char messageSent[])
{
//While not equal to null
    while (*messageSent != '\0')
    {
        uart_sendChar(*messageSent);
        messageSent++;
    }
}
