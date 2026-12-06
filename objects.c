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

// ---------------------------------------------------------------- decisions

// Object center in cm: x = right of the scan heading, y = ahead. distance is
// to the near surface, so the center is half a width farther.
static void object_center_xy(const Object_t *o, float *x, float *y)
{
    float r = o->distance + o->linear_width / 2.0;

    *x = r * cos(o->center_angle * (PI / 180.0));
    *y = r * sin(o->center_angle * (PI / 180.0));
}

int path_is_clear(Object_t objs[], int n, float tx, float ty, int skip_a, int skip_b)
{
    float len = sqrt(tx * tx + ty * ty);
    float ox, oy, t, lateral, need;
    int i;

    if (len < 1.0)
    {
        return 1;
    }

    for (i = 0; i < n; i++)
    {
        if (i == skip_a || i == skip_b)
        {
            continue;
        }

        object_center_xy(&objs[i], &ox, &oy);
        t = (ox * tx + oy * ty) / len;           // distance along the path
        lateral = fabs(ox * ty - oy * tx) / len; // sideways distance from the path

        if (t <= 0 || t > len)
        {
            continue;   // behind us, or past the target
        }

        // Half the CyBot + the object's radius + margin
        need = GAP_ROBOT_WIDTH_CM / 2.0 + objs[i].linear_width / 2.0 + GAP_SIDE_MARGIN_CM;
        if (lateral < need)
        {
            return 0;
        }
    }
    return 1;
}

// Best passable gap between neighboring objects (the list is in scan order),
// judged by how close its direction is to goal_bearing (scan degrees, 90 =
// straight ahead). Fills a/b with the two object indexes and mx/my with the
// gap midpoint. Returns 1 if one was found.
static int pick_gap(Object_t objs[], int n, float goal_bearing, int *a, int *b, float *mx, float *my)
{
    float x1, y1, x2, y2, cx, cy, bearing, score;
    float best_score = 1000.0;
    int i, found = 0;

    for (i = 0; i + 1 < n; i++)
    {
        if (!gap_is_passable(&objs[i], &objs[i + 1]))
        {
            continue;
        }

        object_center_xy(&objs[i], &x1, &y1);
        object_center_xy(&objs[i + 1], &x2, &y2);
        cx = (x1 + x2) / 2.0;
        cy = (y1 + y2) / 2.0;

        if (cy <= 0.0 || !path_is_clear(objs, n, cx, cy, i, i + 1))
        {
            continue;   // behind us, or something else is in the way
        }

        bearing = atan2(cy, cx) * (180.0 / PI);
        score = fabs(bearing - goal_bearing);
        if (score < best_score)
        {
            best_score = score;
            *a = i;
            *b = i + 1;
            *mx = cx;
            *my = cy;
            found = 1;
        }
    }
    return found;
}

Decision_t make_decision(Object_t objs[], int n)
{
    Decision_t d;
    float goal_bearing = 90.0;
    float sx, sy, mx, my;
    int i, a, b;

    d.type = DECISION_SEARCH;
    d.turn_deg = 0.0;
    d.distance_cm = 0.0;
    d.object_a = -1;
    d.object_b = -1;
    d.survivor = -1;

    if (n <= 0)
    {
        return d;
    }

    // A cut-off object has an unreliable width, so rescan before deciding
    for (i = 0; i < n; i++)
    {
        if (objs[i].needs_rescan)
        {
            d.type = DECISION_RESCAN;
            d.object_a = i;
            return d;
        }
    }

    d.survivor = find_survivor(objs, n);

    if (d.survivor >= 0)
    {
        object_center_xy(&objs[d.survivor], &sx, &sy);

        if (path_is_clear(objs, n, sx, sy, d.survivor, -1))
        {
            d.type = DECISION_GO_TO_SURVIVOR;
            d.turn_deg = objs[d.survivor].center_angle - 90.0;
            d.distance_cm = objs[d.survivor].distance;   // stop at its near surface
            return d;
        }

        goal_bearing = objs[d.survivor].center_angle;   // want a gap toward the survivor
        d.type = DECISION_BLOCKED;                      // unless a gap is found below
    }

    if (pick_gap(objs, n, goal_bearing, &a, &b, &mx, &my))
    {
        d.type = DECISION_GO_THROUGH_GAP;
        d.object_a = a;
        d.object_b = b;
        d.turn_deg = atan2(my, mx) * (180.0 / PI) - 90.0;
        d.distance_cm = sqrt(mx * mx + my * my) + GAP_PASS_EXTRA_CM;
    }

    return d;
}

const char *decision_name(DecisionType_t t)
{
    if (t == DECISION_RESCAN)         return "RESCAN";
    if (t == DECISION_GO_TO_SURVIVOR) return "TO_SURVIVOR";   // no spaces: sent to the Python shell
    if (t == DECISION_GO_THROUGH_GAP) return "THRU_GAP";
    if (t == DECISION_BLOCKED)        return "BLOCKED";
    return "SEARCH";
}
