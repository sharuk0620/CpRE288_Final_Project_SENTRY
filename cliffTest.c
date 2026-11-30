/*
 * cliffTest.c
 *
 *  Created on: Nov 15, 2026
 *      Author: ssharuk
 */

#include "movement.h"
#include "open_interface.h"
#include "uart.h"
#include <string.h>
#include "botMovement.h"

char message[50];

void sendMessage(char messageSent[]);
//CLIFF SENSOR:

//Black/Felt for Hole - Value <= 250
//Normal Gray Floor - 250 <= Value <= 2500
//White Tape for boundary Value >= 2500


int main(void)
{

    //Initializes UART functionality for cyBot
    uart_init();
    double dummy;


    //Initializes sensor_data struct to be used in movement functions
    oi_t *sensor_data = oi_alloc();
    oi_init(sensor_data);


    dummy = hazard_move_forward(sensor_data, 100);


    sprintf(message, "Distance Travelled: %.2f\n\r", dummy);
    sendMessage(message);
    memset(message, 0, sizeof(message)); //clears message to be reused



    /*
    while(1){

        sprintf(message, "Left: %d\t\tFrontLeft: %d\t\tRight: %d\t\tFrontRight: %d\n\r", sensor_data->cliffLeftSignal, sensor_data->cliffFrontLeftSignal, sensor_data->cliffRightSignal, sensor_data->cliffFrontRightSignal);
        sendMessage(message);
        memset(message, 0, sizeof(message)); //clears message to be reused

        oi_update(sensor_data);

    }
    */




    //Frees the sensor_data, and de-initializes it.
    oi_free(sensor_data);

    return 0;
}


//Sends a message to putty byte by byte
void sendMessage(char messageSent[])
{
//While not equal to null
    while (*messageSent != '\0')
    {
        uart_sendChar(*messageSent);
        messageSent++;
    }
}
