

/**
 * main.c
 */

#include "open_interface.h"
#include "movement.h"
#include "uart.h"
#include <string.h>
#include "botMovement.h"
#include "Global.h"

char message[50];

void sendMessage(char messageSent[]);



int main(void)
{



    //Initializes sensor_data struct to be used in movement functions
    oi_t *sensor_data = oi_alloc();
    oi_init(sensor_data);

    double dummy = 0;
    //Initializes UART serial communication with cybot
    uart_init();

    cyBOT.T = 90;
    sprintf(message, "ANGLE IS %d\n\r", cyBOT.T);
    sendMessage(message);
    memset(message, 0, sizeof(message)); //clears message to be reused
    //Message to show on PuTTY when the key "m" is pressed


    //Loop incremental variable

    while(1){

        //keyGiven stores the key that was pressed on the keyboard
        char keyGiven = uart_receive();

        //If such key is not m, or the message to PuTTY conditional
        if(keyGiven != 'm'){

            //If such key pressed was w, commands the bot to move forward 200 millimeters
            if(keyGiven == 'w'){
                dummy = hazard_move_forward(sensor_data, 200);

            //If such key pressed was s, commands the bot to move backward 200 millimeters
            } else if (keyGiven == 's'){
                hazard_move_backward(sensor_data, -200);

            //If such key pressed was a, commands the bot to turn left 90 degrees and move forward 200 millimeters
            } else if (keyGiven == 'a'){
                counterclockwise_turn(sensor_data, 90);

            //If such key pressed was d, commands the bot to turn right 90 degrees and move forward 200 millimeters
            } else if (keyGiven == 'd'){
                clockwise_turn(sensor_data, 90);

            //Otherwise, print the character to the LCD screen on the bot.
            } else {
                sprintf(message, "GOT A %c\n\r", keyGiven);
                sendMessage(message);
                memset(message, 0, sizeof(message)); //clears message to be reused
            }

         //If the key pressed was m, prints message to the PuTTY terminal
         } else {
             sprintf(message, "GOT AN M\n");
             sendMessage(message);
             memset(message, 0, sizeof(message)); //clears message to be reused
            //Resets loop incremental variable
        }
    }

    //Frees the sensor_data, and de-initializes it.
    oi_free(sensor_data);


    return 0;
}

/*
void sendMessage(char messageSent[])
{
//While not equal to null
    while (*messageSent != '\0')
    {
        uart_sendChar(*messageSent);
        messageSent++;
    }
}
*/
