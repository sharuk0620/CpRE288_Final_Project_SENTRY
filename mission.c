/*
 * mission.c
 *
 * Sends scan results to the Python shell in the same style as the partners'
 * coordinate code: "TYPE x y T" lines, coordinates in cm, ended with "\n\r",
 * sent with their sendMessage().
 *
 *   OBJECT <LARGEST|MEDIUM|SURVIVOR|UNKNOWN> x y T   one per object found
 *   PLAN <SEARCH|RESCAN|TO_SURVIVOR|THRU_GAP|BLOCKED> x y T   the next decision
 *
 * For a PLAN that moves, x y is the point the CyBot would drive to and T is the
 * heading it would have there. For the others, x y T is where it stands now.
 */

#include "mission.h"

#include <math.h>
#include <stdio.h>

#include "Coordinate_Functions.h"   // partners' file: coordinates, object, calcObjCoordinates...
#include "Global.h"                 // partners' file: cyBOT position
#include "sensor.h"
#include "servo.h"

#define CYBOT_RADIUS_CM 17.0   // same radius the partners use in their code
#define MISSION_PI      3.14159265f

// Defined in the partners' file; sends a string over UART
void sendMessage(char messageSent[]);

// "OBJECT <class> x y T" with x y from the partners' calcObjCoordinates
static void send_object(const Object_t *s, coordinates sensor)
{
    object o;
    char msg[50];

    o.Loc = s->center_angle;
    o.Dist = s->distance;
    o.Width = s->linear_width;
    o.Pos = calcObjCoordinates(o, sensor);

    sprintf(msg, "OBJECT %s %.1f %.1f %d\n\r", object_class_name(s->classification),
            o.Pos.x, o.Pos.y, (int) cyBOT.T);
    sendMessage(msg);
}

// "PLAN <type> x y T": the target point for a move, or the current position
static void send_plan(const Decision_t *d)
{
    float heading = cyBOT.T;
    float x = cyBOT.x;
    float y = cyBOT.y;
    char msg[50];

    if (d->type == DECISION_GO_TO_SURVIVOR || d->type == DECISION_GO_THROUGH_GAP)
    {
        heading = cyBOT.T + d->turn_deg;   // turn_deg is + for left, like T
        x += d->distance_cm * cos(heading * (MISSION_PI / 180.0f));
        y += d->distance_cm * sin(heading * (MISSION_PI / 180.0f));
    }

    sprintf(msg, "PLAN %s %.1f %.1f %d\n\r", decision_name(d->type), x, y, (int) heading);
    sendMessage(msg);
}

Decision_t mission_scan(cyBOT_Scan_t *scan_data, Object_t objs[], int *count)
{
    coordinates sensor;
    Decision_t decision;
    int n, i;

    scan_full_arc(scan_data, 0, 180);
    n = find_all_objects(scan_sensor_data_array, 0, 180, scan_data, objs, MAX_OBJECTS);
    update_all_objects(objs, n);   // ids, cut-off flags, size classes
    servo_move(90);

    // Everything below goes out automatically after every scan
    sensor = cyBOT;
    sensor = sensorCoordUpdate(CYBOT_RADIUS_CM, sensor, cyBOT);

    for (i = 0; i < n; i++)
    {
        send_object(&objs[i], sensor);   // the survivor goes out as OBJECT SURVIVOR
    }

    decision = make_decision(objs, n);
    send_plan(&decision);

    *count = n;
    return decision;
}
