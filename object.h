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

#endif /* OBJECTS_H_ */
