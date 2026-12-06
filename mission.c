/*
 * mission.c
 *
 * Sends scan results to the Python shell in the same style as the partners'
 * coordinate code: "TYPE x y T" lines, coordinates in cm, T = heading 0-359,
 * ended with "\n\r", sent with their sendMessage().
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

#include "Global.h"                
#include "Coordinate_Functions.h"   
#include "botMovement.h"            
#include "sensor.h"
#include "servo.h"

#define CYBOT_RADIUS_CM 17.0   // same radius the partners use in their code
#define MISSION_PI      3.14159265f



// "OBJECT <class> x y T"
static void send_object(const Object_t *s, coordinates sensor)
{
    object o;
    char msg[50];

    o.Loc = s->center_angle;
    o.Dist = s->distance;
    o.Width = s->linear_width;
    o.Pos = calcObjCoordinates(o, sensor);

    sprintf(msg, "OBJECT %s %.1f %.1f %d\n\r", object_class_name(s->classification),
            o.Pos.x, o.Pos.y, cyBOT.T);
    sendMessage(msg);
}

// "PLAN <type> x y T": the target point for a move, or the current position
static void send_plan(const Decision_t *d)
{
    double x = cyBOT.x;
    double y = cyBOT.y;
    int heading = cyBOT.T;
    float bearing;
    char msg[50];

    if (d->type == DECISION_GO_TO_SURVIVOR || d->type == DECISION_GO_THROUGH_GAP)
    {
        // turn_deg is + for left, the same direction T increases
        heading = angleNormalize(cyBOT.T + (int) d->turn_deg);
        bearing = heading * (MISSION_PI / 180.0f);
        x = clamp_zero(x + d->distance_cm * cos(bearing));
        y = clamp_zero(y + d->distance_cm * sin(bearing));
    }

    sprintf(msg, "PLAN %s %.1f %.1f %d\n\r", decision_name(d->type), x, y, heading);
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
    sensor = sensorCoordUpdate(CYBOT_RADIUS_CM, cyBOT, cyBOT);

    for (i = 0; i < n; i++)
    {
        send_object(&objs[i], sensor);   // the survivor goes out as OBJECT SURVIVOR
    }

    decision = make_decision(objs, n);
    send_plan(&decision);

    *count = n;
    return decision;
}
