

/**
 * main.c
 */

#include "open_interface.h"
#include "movement.h"
#include "uart.h"
#include <string.h>
#include "botMovement.h"
#include "Global.h"
#include "mission.h"
#include "cyBot_Scan.h"
#include "servo.h"
#include "ping.h"
#include "adc.h"
#include "sensor.h"
#include "lcd.h"
#include "button.h"
#include "timer.h"
#include "music.h"



char message[50];

void sendMessage(char messageSent[]);





int main(void)
{
    // THESE TWO MUST COME FIRST.
    // timer_init(): servo_init, ping_read and every timer_wait call need it.
    // lcd_init(): sensor.c writes to the LCD on every scan step. Without it the
    // LCD's port clocks are never turned on, the first write hard-faults, and
    // the CyBot freezes right after moving the servo to 0 (the symptom seen).
    timer_init();
    lcd_init();

    //Initializes sensor_data struct to be used in movement functions
    oi_t *sensor_data = oi_alloc();
    oi_init(sensor_data);
    load_songs();

    cyBOT_Scan_t scan_data;
    cyBOT_Scan_t *ptr = &scan_data;
    Object_t objects[MAX_OBJECTS];
    int object_count = 0;
    int *object_pointer = &object_count;

    adc_init();
    ping_init();
    servo_init();
    //servo_calibrate();

    servo_move(90);              // face forward and give the servo time to get there
    timer_waitMillis(500);

    cyBOT.x = 0.0;
    cyBOT.y = 0.0;
    cyBOT.T = 90;
    double dummy = 0;
    //Initializes UART serial communication with cybot
    uart_init();

    lcd_printf("Ready\nm = scan");

    while(1){

        //keyGiven stores the key that was pressed on the keyboard
        char keyGiven = uart_receive();

            //If such key pressed was w, commands the bot to move forward 50 millimeters
            if(keyGiven == 'w'){
                dummy = hazard_move_forward(sensor_data, 100);

            //If such key pressed was s, commands the bot to move backward 50 millimeters
            } else if (keyGiven == 's'){
                hazard_move_backward(sensor_data, -50);

            //If such key pressed was a, commands the bot to turn left 45 degrees
            } else if (keyGiven == 'a'){
                counterclockwise_turn(sensor_data, 15);

            //If such key pressed was d, commands the bot to turn right 45 degrees
            } else if (keyGiven == 'd'){
                clockwise_turn(sensor_data, 15);

            //m = full scan: find objects, classify them, send them to Python
            } else if (keyGiven == 'm'){

                lcd_printf("Scanning...");
                mission_scan(ptr, objects, object_pointer);
                lcd_printf("Scan done\n%d objects", object_count);
            }
            else if(keyGiven == 'h'){
                oi_play_song(1);
            }

    }

    //Frees the sensor_data, and de-initializes it.
    oi_free(sensor_data);


    return 0;
}
