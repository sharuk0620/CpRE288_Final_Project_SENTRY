/*
 * objects.c
 */

#include "objects.h"

#include <math.h>

#define PI 3.14159

// ---------------------------------------------------------------- classify

// How far a width is from the interval [lo, hi]; 0 if it is inside
static float distance_to_range(float width, float lo, float hi)
{
    if (width < lo)
    {
        return lo - width;
    }
    if (width > hi)
    {
        return width - hi;
    }
    return 0.0;
}

// Picks the size whose width (or range) the measurement is closest to. If it
// is still more than SIZE_TOLERANCE_CM away from all of them, it is UNKNOWN.
ObjectClass_t classify_object(float width)
{
    ObjectClass_t best = OBJECT_SURVIVOR;
    float best_diff = distance_to_range(width, WIDTH_SURVIVOR_CM, WIDTH_SURVIVOR_CM);
    float diff;

    diff = distance_to_range(width, WIDTH_MEDIUM_MIN_CM, WIDTH_MEDIUM_MAX_CM);
    if (diff < best_diff)
    {
        best = OBJECT_SECOND_LARGEST;   // the medium object
        best_diff = diff;
    }

    diff = distance_to_range(width, WIDTH_LARGEST_CM, WIDTH_LARGEST_CM);
    if (diff < best_diff)
    {
        best = OBJECT_LARGEST;
        best_diff = diff;
    }

    if (width <= 0.0 || best_diff > SIZE_TOLERANCE_CM)
    {
        return OBJECT_UNKNOWN;
    }
    return best;
}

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
    if (c == OBJECT_SECOND_LARGEST) return "MEDIUM";   // the 10-14.5 cm range
    if (c == OBJECT_SURVIVOR)       return "SURVIVOR";
    return "UNKNOWN";
}

// ---------------------------------------------------------------- bookkeeping

void assign_object_ids(Object_t objects[], int count)
{
    int i;

    for (i = 0; i < count; i++)
    {
        objects[i].id = i;
    }
}

int object_touches_edge(const Object_t *o)
{
    return (o->start <= EDGE_MARGIN_DEG || o->end >= 180 - EDGE_MARGIN_DEG);
}

void update_object_status(Object_t *o)
{
    o->needs_rescan = object_touches_edge(o);
    o->verified = !o->needs_rescan;

    if (o->verified)
    {
        o->classification = classify_object(o->linear_width);
    }
    else
    {
        o->classification = OBJECT_UNKNOWN;
    }
}

void update_all_objects(Object_t objects[], int count)
{
    int i;

    assign_object_ids(objects, count);
    for (i = 0; i < count; i++)
    {
        update_object_status(&objects[i]);
    }
}

// ---------------------------------------------------------------- survivor

int find_survivor(Object_t objects[], int count)
{
    int i, best = -1;

    for (i = 0; i < count; i++)
    {
        if (!objects[i].verified || objects[i].classification != OBJECT_SURVIVOR)
        {
            continue;
        }
        if (best < 0 ||
            fabs(objects[i].linear_width - WIDTH_SURVIVOR_CM) <
            fabs(objects[best].linear_width - WIDTH_SURVIVOR_CM))
        {
            best = i;
        }
    }
    return best;
}

int find_smallest_object(Object_t objects[], int count)
{
    int i, best = -1;

    for (i = 0; i < count; i++)
    {
        if (!objects[i].verified)
        {
            continue;   // width not trusted
        }
        if (best < 0 || objects[i].linear_width < objects[best].linear_width)
        {
            best = i;
        }
    }
    return best;
}

// ---------------------------------------------------------------- gaps

// Two objects are two points in polar coordinates (distance, center angle).
// distance is measured to the object's near surface, so the distance to its
// center is distance + width / 2 (the same correction calcObjCoordinates uses).
// The law of cosines gives the straight-line distance between the centers, and
// taking half of each width off leaves the clear space between them.
float gap_between_objects(const Object_t *a, const Object_t *b)
{
    float angle_diff = (a->center_angle - b->center_angle) * (PI / 180.0);
    float ra = a->distance + a->linear_width / 2.0;
    float rb = b->distance + b->linear_width / 2.0;
    float center_dist_sq = ra * ra + rb * rb - 2.0 * ra * rb * cos(angle_diff);

    if (center_dist_sq < 0.0)
    {
        center_dist_sq = 0.0;   // rounding
    }

    return sqrt(center_dist_sq) - a->linear_width / 2.0 - b->linear_width / 2.0;
}

int gap_is_passable(const Object_t *a, const Object_t *b)
{
    if (!a->verified || !b->verified)
    {
        return 0;
    }
    return gap_between_objects(a, b) >= GAP_ROBOT_WIDTH_CM + 2.0 * GAP_SIDE_MARGIN_CM;
}
