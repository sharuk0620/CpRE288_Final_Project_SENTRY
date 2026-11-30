/*
 * objects.c
 */

#include "objects.h"

#include <math.h>

#include "movement.h"   // pos_x, pos_y, pos_angle, turn_clockwise/counterclockwise
#include "servo.h"

#define PI 3.14159

static float bump_x[MAX_BUMPS];   // remembered bump locations (world mm)
static float bump_y[MAX_BUMPS];
static int bump_count = 0;

// Points to plot for the latest collect_objects() call (see get_plot_points)
static ScanPoint_t plot_points[MAX_PLOT_POINTS];
static int plot_count = 0;

// ---------------------------------------------------------------- classify

// Picks the known width the measurement is closest to. The boundaries land at
// 5.7, 4.0 and 2.7 cm. Anything farther than CLASS_TOLERANCE_CM from every
// known width (a wall, noise) is OBJECT_UNKNOWN.
ObjectClass_t classify_object(float width)
{
    ObjectClass_t best = OBJECT_SURVIVOR;
    float best_diff = fabs(width - WIDTH_SURVIVOR_CM);

    if (fabs(width - WIDTH_THIRD_CM) < best_diff)
    {
        best = OBJECT_THIRD_LARGEST;
        best_diff = fabs(width - WIDTH_THIRD_CM);
    }
    if (fabs(width - WIDTH_SECOND_CM) < best_diff)
    {
        best = OBJECT_SECOND_LARGEST;
        best_diff = fabs(width - WIDTH_SECOND_CM);
    }
    if (fabs(width - WIDTH_LARGEST_CM) < best_diff)
    {
        best = OBJECT_LARGEST;
        best_diff = fabs(width - WIDTH_LARGEST_CM);
    }

    if (width <= 0.0 || best_diff > CLASS_TOLERANCE_CM)
    {
        return OBJECT_UNKNOWN;
    }
    return best;
}

// Objects that were cut off by the scan edge stay UNKNOWN until rescanned
void classify_all_objects(Object_t objects[], int count)
{
    int i;

    for (i = 0; i < count; i++)
    {
        if (objects[i].verified)
        {
            objects[i].classification = classify_object(objects[i].linear_width);
        }
        else
        {
            objects[i].classification = OBJECT_UNKNOWN;
        }
    }
}

const char *object_class_name(ObjectClass_t c)
{
    if (c == OBJECT_LARGEST)        return "LARGEST";
    if (c == OBJECT_SECOND_LARGEST) return "SECOND";
    if (c == OBJECT_THIRD_LARGEST)  return "THIRD";
    if (c == OBJECT_SURVIVOR)       return "SURVIVOR";
    return "UNKNOWN";
}

// ---------------------------------------------------------------- helpers

int object_touches_edge(const Object_t *o)
{
    return (o->start <= EDGE_MARGIN_DEG || o->end >= 180 - EDGE_MARGIN_DEG);
}

// Copy a raw object from find_all_objects and fill in everything else.
// angle_offset converts angles measured after a turn back into the frame the
// scan started in. heading is pos_angle when that scan started.
static void fill_object(Object_t *o, const Object_t *raw, int id, int angle_offset, int heading)
{
    float bearing;

    *o = *raw;
    o->id = id;
    o->center_angle = raw->center_angle + angle_offset;
    o->start = raw->start + angle_offset;
    o->end = raw->end + angle_offset;

    // World position (mm), same frame as the POS lines: heading 0 = +x axis,
    // scan angle 90 = straight ahead, angles above 90 are to the left
    bearing = (heading + o->center_angle - 90.0) * (PI / 180.0);
    o->world_x = pos_x + o->distance * 10.0 * cos(bearing);
    o->world_y = pos_y + o->distance * 10.0 * sin(bearing);

    o->needs_rescan = object_touches_edge(o);
    o->verified = !o->needs_rescan;
    o->classification = o->verified ? classify_object(o->linear_width) : OBJECT_UNKNOWN;
    o->bumped = 0;
}

// Angles (original frame) that belong to a cut-off object. They are held back
// from the first plot and sent by the rescan instead.
static void held_range(const Object_t *o, int *lo, int *hi)
{
    *lo = o->start;
    *hi = o->end;

    if (o->start <= EDGE_MARGIN_DEG)
    {
        *lo = -360;    // touches the 0 edge: everything past it too
    }
    if (o->end >= 180 - EDGE_MARGIN_DEG)
    {
        *hi = 360;     // touches the 180 edge: everything past it too
    }
}

static void add_point(int out_angle, int array_index)
{
    if (plot_count < MAX_PLOT_POINTS)
    {
        plot_points[plot_count].angle = out_angle;
        plot_points[plot_count].ping_cm = scan_sensor_data_array[array_index].sound_dist;
        plot_points[plot_count].ir_cm = scan_sensor_data_array[array_index].IR_raw_val;
        plot_count++;
    }
}

// First scan: keep every point EXCEPT those of cut-off objects
static void add_first_scan(Object_t list[], int n)
{
    int a, i, skip, lo, hi;

    for (a = 0; a <= 180; a += 2)
    {
        skip = 0;
        for (i = 0; i < n; i++)
        {
            if (list[i].needs_rescan)
            {
                held_range(&list[i], &lo, &hi);
                if (a >= lo && a <= hi)
                {
                    skip = 1;
                }
            }
        }
        if (!skip)
        {
            add_point(a, a / 2);   // the array starts at the scan's start angle (0)
        }
    }
}

// The ONLY motion in this file. Positive = counterclockwise (toward 180).
static void rescan_turn(oi_t *oi, int deg)
{
    if (deg > 2)
    {
        turn_counterclockwise(oi, deg, 50);
    }
    else if (deg < -2)
    {
        turn_clockwise(oi, -deg, 50);
    }
}

// ---------------------------------------------------------------- rescan

// Turn to face a cut-off object, scan only a narrow window around it, turn
// back to the starting heading, fix the object's numbers and add the points
// that were held back from the first plot.
static void rescan_object(oi_t *oi, cyBOT_Scan_t *scan_data, Object_t *obj, int heading)
{
    Object_t found[MAX_OBJECTS];
    int turn = (int) (obj->center_angle - 90.0);
    int lo_w = 90 - RESCAN_HALF_WINDOW_DEG;
    int hi_w = 90 + RESCAN_HALF_WINDOW_DEG;
    int n, i, a, best = -1;
    int held_lo, held_hi;
    float off, best_off = 1000.0;

    held_range(obj, &held_lo, &held_hi);   // read before the object is overwritten

    if (turn > -3 && turn < 3)
    {
        turn = 0;
    }

    rescan_turn(oi, turn);

    scan_full_arc(scan_data, lo_w, hi_w);   // fills array indices 0..(hi_w-lo_w)/2
    n = find_all_objects(scan_sensor_data_array, lo_w, hi_w, scan_data, found, MAX_OBJECTS);

    // The object we want is the one closest to straight ahead
    for (i = 0; i < n; i++)
    {
        off = fabs(found[i].center_angle - 90.0);
        if (off < best_off)
        {
            best_off = off;
            best = i;
        }
    }

    rescan_turn(oi, -turn);   // back to the starting heading

    // Add the held-back points, mapped into the original frame
    for (a = lo_w; a <= hi_w; a += 2)
    {
        if (a + turn >= held_lo && a + turn <= held_hi)
        {
            add_point(a + turn, (a - lo_w) / 2);
        }
    }

    if (best < 0)
    {
        return;   // stays needs_rescan = 1, verified = 0
    }

    fill_object(obj, &found[best], obj->id, turn, heading);
    obj->needs_rescan = 0;   // fill_object cannot judge edges inside the rescan window
    obj->verified = 1;
    obj->classification = classify_object(obj->linear_width);
}

// ---------------------------------------------------------------- scanning

int collect_objects(oi_t *oi, cyBOT_Scan_t *scan_data, Object_t list[])
{
    Object_t raw[MAX_OBJECTS];
    int heading = pos_angle;
    int n_raw, n, i;

    plot_count = 0;

    scan_full_arc(scan_data, 0, 180);
    n_raw = find_all_objects(scan_sensor_data_array, 0, 180, scan_data, raw, MAX_OBJECTS);

    n = 0;
    for (i = 0; i < n_raw && n < MAX_OBJECTS; i++)
    {
        fill_object(&list[n], &raw[i], n, 0, heading);
        n++;
    }

    // Keep everything except cut-off objects. This must happen BEFORE any
    // rescan, because a rescan overwrites the scan array.
    add_first_scan(list, n);

    for (i = 0; i < n; i++)
    {
        if (list[i].needs_rescan)
        {
            rescan_object(oi, scan_data, &list[i], heading);
        }
    }

    servo_move(90);

    apply_bump_memory(list, n);
    return n;
}

int get_plot_points(ScanPoint_t **points)
{
    *points = plot_points;
    return plot_count;
}

int find_survivor(Object_t list[], int n)
{
    int i, best = -1;

    for (i = 0; i < n; i++)
    {
        if (!list[i].verified)
        {
            continue;   // width not trusted
        }
        if (best < 0 || list[i].linear_width < list[best].linear_width)
        {
            best = i;
        }
    }
    return best;
}

// ---------------------------------------------------------------- path check

int find_in_path(Object_t list[], int n, float tx, float ty, int skip_id)
{
    float len = sqrt(tx * tx + ty * ty);
    float ox, oy, t, lateral, need, best_t = 100000.0;
    int i, hit = -1;

    if (len < 1.0)
    {
        return -1;
    }

    for (i = 0; i < n; i++)
    {
        if (list[i].id == skip_id)
        {
            continue;
        }

        // Object position in cm: x = right of the scan heading, y = ahead
        ox = list[i].distance * cos(list[i].center_angle * (PI / 180.0));
        oy = list[i].distance * sin(list[i].center_angle * (PI / 180.0));

        t = (ox * tx + oy * ty) / len;           // distance along the path
        lateral = fabs(ox * ty - oy * tx) / len; // sideways distance from the path

        if (t <= 0 || t > len)
        {
            continue;   // behind us, or past the target
        }

        // Half the robot + the object's radius + margin
        need = ROBOT_HALF_WIDTH_CM + list[i].linear_width / 2.0 + CLEAR_SIDE_MARGIN_CM;
        if (list[i].bumped)
        {
            need += BUMPED_EXTRA_MARGIN_CM;
        }

        if (lateral < need && t < best_t)
        {
            best_t = t;
            hit = i;
        }
    }
    return hit;
}

int path_blocker(Object_t list[], int n, int target)
{
    float tx = list[target].distance * cos(list[target].center_angle * (PI / 180.0));
    float ty = list[target].distance * sin(list[target].center_angle * (PI / 180.0));

    return find_in_path(list, n, tx, ty, target);
}


}


