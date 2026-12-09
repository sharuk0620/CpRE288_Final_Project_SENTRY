/*
 * Global.h
 *
 *  Created on: Dec 4, 2026
 *      Author: gtwohig
 */

#ifndef GLOBAL_H_
#define GLOBAL_H_

typedef enum{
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
    FRONTLEFTCLIFFBOUNDARY,
    FRONTRIGHTCLIFFBOUNDARY,

    //If no hazard was detected
    NOCOLLISION
} HAZARD;

typedef struct //Maybe use import variable declaration
{
    double x;
    double y;
    float T;
} coordinates;

extern coordinates cyBOT;

typedef struct
{ //I made our object data a struct
    float Width;
    float Dist;
    char Loc;
    char Rad;
    char Ang;
    coordinates Pos;
} object;



#endif /* GLOBAL_H_ */
