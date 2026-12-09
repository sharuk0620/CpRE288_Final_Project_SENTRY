
/**
 * main.c
 */

//Imports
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

//Char Array to store message to be sent to PYTHON GUI
char message[50];

//Function to send messages to the Python GUI
//void sendMessage(char messageSent[]);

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

    //Loads the songs to be used to play on the cyBOT when a survivor is confirmed to be found by operators
    load_songs();

    //Defines a cyBOT_Scan_t struct. !!!NOTE: THIS IS NOT THE SAME cyBOT_Scan_t given to us. It has been repurposed to contain only a struct hold our own ping and IR values
    cyBOT_Scan_t scan_data;

    //Defines a pointer to the cyBOT_Scan_t
    cyBOT_Scan_t *ptr = &scan_data;

    //Defines an array of Object_t instantiations, and set it's size to the maximum object count possible
    Object_t objects[MAX_OBJECTS];

    //Defines the current counted objects to be 0
    int object_count = 0;

    //Defines a pointer to the memory address of object_count
    int *object_pointer = &object_count;

    //Iniitlaizes ADC, PING, and SERVO functionalities
    adc_init();
    ping_init();
    servo_init();

    //Method to calibrate servo when needed
    //servo_calibrate();

    //Moves the servo to face forward, waits for the servo to get there
    servo_move(90);
    timer_waitMillis(500);

    //Sets the cyBOT x and y coordinates to (0,0), facing 90 degrees (NORTH) at the start
    cyBOT.x = 0.0;
    cyBOT.y = 0.0;
    cyBOT.T = 90;

    //Initializes a dummy variable to hold the distance traveled by the forward movement functions
    double dummy = 0;

    //Initializes UART serial communication with cybot
    uart_init();

    //Prints out on the LCD that the bot is ready to scan / proceed with the project
    lcd_printf("Ready\nm = scan");

    while (1)
    {

        //keyGiven stores the key that was pressed on the keyboard
        char keyGiven = uart_receive();

        //If such key pressed was w, commands the bot to move forward 100 millimeters, and runs internal logic to check for hazards,
        //print position of hazard if applicable, and print out the position of the bot
        if (keyGiven == 'w')
        {
            dummy = hazard_move_forward(sensor_data, 100);

            //If such key pressed was s, commands the bot to move backward 100 millimeters, and runs internal logic to calculate new position of bot
        }
        else if (keyGiven == 's')
        {
            hazard_move_backward(sensor_data, -100);

            //If such key pressed was a, commands the bot to turn left 15 degrees, and runs internal logic to calculate new facing angle of the bot
        }
        else if (keyGiven == 'a')
        {
            counterclockwise_turn(sensor_data, 15);

            //If such key pressed was q, commands the bot to turn left 90 degrees, and runs internal logic to calculate new facing angle of the bot
        }
        else if (keyGiven == 'q')
        {
            counterclockwise_turn(sensor_data, 90);

            //If such key pressed was d, commands the bot to turn right 15 degrees, and runs internal logic to calculate new facing angle of the bot
        }
        else if (keyGiven == 'd')
        {
            clockwise_turn(sensor_data, 15);

            //If such key pressed was e, commands the bot to turn right 90 degrees, and runs internal logic to calculate new facing angle of the bot
        }
        else if (keyGiven == 'e')
        {
            clockwise_turn(sensor_data, 90);

            //m = full scan: find objects, classify them, send them to Python
        }
        else if (keyGiven == 'm')
        {

            //Prints to the LCD that the bot is canning
            lcd_printf("Scanning...");

            //Run scanning logic to print scan data, show graphical data on Python GUI, and list out objects, their positions, and their classifications
            mission_scan(ptr, objects, object_pointer);

            //Prints a success message when the scan is done, and showcases the number of objects found
            lcd_printf("Scan done\n%d objects", object_count);
        }

        //If such key pressed was h, commands the bot to play the loaded songs (Rick Roll)
        else if (keyGiven == 'h')
        {
            oi_play_song(1);
        }

    }

    //Frees the sensor_data, and de-initializes it.
    oi_free(sensor_data);

    //Returns the function
    return 0;
}
