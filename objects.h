/*
 * objects.h
 *
 * Object size classification, survivor selection and gap checking.
 * Works on the existing Object_t from sensor.h. Pure calculations only: no
 * movement, no scanning, no plotting, no UART.
 *
 * Fields of Object_t used: id, center_angle, distance, linear_width, start,
 * end, classification, needs_rescan, verified.
 */

#ifndef OBJECTS_H_
#define OBJECTS_H_

#include "sensor.h"

#define MAX_OBJECTS 10

// Known object widths (cm)
#define WIDTH_LARGEST_CM     18.0
#define WIDTH_MEDIUM_MIN_CM  10.0
#define WIDTH_MEDIUM_MAX_CM  14.5
#define WIDTH_SURVIVOR_CM     6.0

// How far outside a known width (or range) a measurement may be and still
// count as that size. With 2.0 the class boundaries land at 8.0 cm
// (survivor/medium) and 16.25 cm (medium/largest). Under 4.0 or over 20.0 is
// OBJECT_UNKNOWN (noise, a wall).
#define SIZE_TOLERANCE_CM    2.0

// An object that starts within this many degrees of 0, or ends within this
// many of 180, was cut off by the scan, so its width is too small to trust
#define EDGE_MARGIN_DEG      4

// Gap check: the CyBot is ~34 cm wide, plus a safety margin on each side
#define GAP_ROBOT_WIDTH_CM   34.0
#define GAP_SIDE_MARGIN_CM    3.0

// ---- size classification ----
// Width (cm) -> OBJECT_LARGEST, OBJECT_SECOND_LARGEST (the medium object),
// OBJECT_SURVIVOR or OBJECT_UNKNOWN
ObjectClass_t classify_object(float width);

// Classifies a whole array. Objects that are not verified stay OBJECT_UNKNOWN.
void classify_all_objects(Object_t objects[], int count);

// "LARGEST", "MEDIUM", "SURVIVOR", "UNKNOWN" (for the LCD or other code)
const char *object_class_name(ObjectClass_t c);

// ---- per-object bookkeeping ----
// Gives objects[0..count-1] the ids 0..count-1
void assign_object_ids(Object_t objects[], int count);

// 1 if the object touches the 0 or 180 edge of the scan
int object_touches_edge(const Object_t *o);

// Sets needs_rescan / verified from start/end, then classifies. Call it again
// whenever an object's start, end or linear_width is replaced with new numbers.
void update_object_status(Object_t *o);

// assign_object_ids + update_object_status for every object. Call once after
// find_all_objects().
void update_all_objects(Object_t objects[], int count);

// ---- survivor ----
// Index of the verified object classified as OBJECT_SURVIVOR (the one closest
// to 6 cm if there are several), or -1 if there is none
int find_survivor(Object_t objects[], int count);

// Index of the verified object with the smallest linear_width, or -1
int find_smallest_object(Object_t objects[], int count);

// ---- gaps ----
// Clear distance (cm) between the edges of two objects, from their distances,
// center angles and widths. Can be negative if the objects overlap.
float gap_between_objects(const Object_t *a, const Object_t *b);

// 1 if the gap is at least GAP_ROBOT_WIDTH_CM + 2 * GAP_SIDE_MARGIN_CM.
// Returns 0 if either object is not verified (a cut-off object's width is
// too small, which would make the gap look bigger than it is).
int gap_is_passable(const Object_t *a, const Object_t *b);

// ---- decisions (pure calculation: nothing here drives the robot) ----
// Drive this far past a gap's midpoint so the whole CyBot clears the objects
#define GAP_PASS_EXTRA_CM    40.0

typedef enum
{
    DECISION_SEARCH,          // nothing useful in view: turn / move and scan again
    DECISION_RESCAN,          // an object was cut off by the scan edge: rescan it first
    DECISION_GO_TO_SURVIVOR,  // clear path to the survivor
    DECISION_GO_THROUGH_GAP,  // go through the gap between object_a and object_b
    DECISION_BLOCKED          // survivor seen but no way to it
} DecisionType_t;

typedef struct
{
    DecisionType_t type;
    float turn_deg;      // turn needed from the scan heading (+ = left / counterclockwise)
    float distance_cm;   // distance to drive after turning
    int object_a;        // gap objects (GO_THROUGH_GAP), or the cut-off object (RESCAN); else -1
    int object_b;        // second gap object, else -1
    int survivor;        // index of the survivor in the list, -1 if none
} Decision_t;

// 1 if a straight path from the CyBot to (tx, ty) (cm, x = right, y = ahead of
// the scan heading) is wide enough for the CyBot past every object except the
// two skipped indexes (-1 to skip none)
int path_is_clear(Object_t objs[], int n, float tx, float ty, int skip_a, int skip_b);

// Looks at a finished, classified scan and decides what to do next:
//  - no objects                -> SEARCH
//  - any object cut off        -> RESCAN (decide again after it is rescanned)
//  - survivor with clear path  -> GO_TO_SURVIVOR
//  - survivor but blocked      -> GO_THROUGH_GAP (passable gap nearest the survivor's
//                                 direction), or BLOCKED if there is none
//  - no survivor yet           -> GO_THROUGH_GAP (passable gap nearest straight
//                                 ahead), or SEARCH if there is none
Decision_t make_decision(Object_t objs[], int n);

const char *decision_name(DecisionType_t t);

#endif /* OBJECTS_H_ */
