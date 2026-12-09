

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

//#include "sensor-data.h"

#define PI_F 3.14159265358979323846f

char message[50];

/*
coordinates sensorCoordUpdate(float cyBOTRadius, coordinates sensor, coordinates cyBOT);
coordinates calcObjCoordinates(object obj,coordinates sensor);
void calcHitObject(enum Hazard Flag, double distTraveled, char message[]);
//void CyBOTCoordUpdate(coordinates cyBOT, enum Hazard Flag, double distTraveled);
void sendMessage(char messageSent[]);
*/

coordinates sensorCoordUpdate(float cyBOTRadius, coordinates sensor, coordinates cyBOT){
    sensor.x = cyBOT.x + cyBOTRadius*cos(cyBOT.T*(PI_F/(180)));
    sensor.y = cyBOT.y + cyBOTRadius*sin(cyBOT.T*(PI_F/(180)));
    sensor.T = cyBOT.T;

    return sensor;
}
coordinates calcObjCoordinates(object obj,coordinates sensor){
    float dist = obj.Dist + obj.Width/2;
    obj.Pos.x = sensor.x + dist*cos((obj.Loc + sensor.T - 90)*(PI_F/(180)));//Check if the -90 is necessary here
    obj.Pos.y = sensor.y + dist*sin((obj.Loc + sensor.T - 90)*(PI_F/(180)));//Check if the -90 is necessary here

    return obj.Pos;
}

void calcHitObject(HAZARD Flag, double distTraveled){

    sprintf(message, "ANGLE IS %.0f\n\r", cyBOT.T);
    sendMessage(message);
    memset(message, 0, sizeof(message)); //clears message to be reused

    distTraveled /= 10; //Converts to cm

    coordinates Pos;
        Pos.x = cyBOT.x + (distTraveled * cos(cyBOT.T * PI_F/180));
        Pos.y = cyBOT.y + (distTraveled * sin(cyBOT.T * PI_F/180));
        Pos.T = cyBOT.T;


    //Flag is a variable defined as keeping track of which side of the cybot is hit
    float cyBOTRadius = 17; //Total cybot radius defined as 17cm, check this.
    switch(Flag){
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

    if(Pos.x <= 0.0){
        Pos.x = 0.0;
    }
    if(Pos.y <= 0.0){
        Pos.y = 0.0;
    }



    //Printing object and coordinates section
    char *collisionType = NULL;

    switch(Flag){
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

    if(collisionType != "NO COLLISION"){
        sprintf(message, "OBJECT %s %.1f %.1f %.0f\n\r", collisionType, Pos.x, Pos.y, Pos.T);
        sendMessage(message);
        memset(message, 0, sizeof(message)); //clears message to be reused
    }

    sprintf(message, "POS %.1f %.1f %.0f\n\r",cyBOT.x, cyBOT.y, cyBOT.T);
    sendMessage(message);
    memset(message, 0, sizeof(message)); //clears message to be reused


        //Update the coordinates of the CyBOT; check Hayden's format for updating coordinates
    //sendMessage("A ");
    //return Pos;
}

/*
void CyBOTCoordUpdate(coordinates cyBOT, enum Hazard Flag, double distTraveled){

    coordinates Pos;
        Pos.x = cyBOT.x + distTraveled * cos(cyBOT.T * 180/PI_F)/10;
        Pos.y = cyBOT.y + distTraveled * sin(cyBOT.T * 180/PI_F)/10;
        Pos.T = cyBOT.T;
    if(Flag != NOCOLLISION){
        coordinates dummy = calcHitObject(Flag, distTraveled);
    }
    else{
        cyBOT = Pos;
        sendMessage("No collision occured\n");
    }

}
*/

void sendMessage(char messageSent[])
{
//While not equal to null
    while (*messageSent != '\0')
    {
        uart_sendChar(*messageSent);
        messageSent++;
    }
}
