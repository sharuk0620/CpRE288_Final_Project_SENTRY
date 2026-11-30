/*
 * objects.h
 *
 * Works directly on the existing Object_t (sensor.h):
 *   - classifies objects by linear width
 *   - rescans objects that were cut off by the edge of the scan
 *   - finds the survivor (smallest object)
 *   - remembers bumped objects by world position and checks paths for them
 *
 * No driving logic. The only motion is rescan_turn() in objects.c, which just
 * calls the existing turn_clockwise / turn_counterclockwise.
 */

#ifndef OBJECTS_H_
#define OBJECTS_H_

#include "cyBot_Scan.h"
#include "open_interface.h"
#include "sensor.h"

#define MAX_OBJECTS 10
#define MAX_BUMPS   10
#define MAX_PLOT_POINTS 200

// Known object widths (cm)
#define WIDTH_LARGEST_CM   6.8
#define WIDTH_SECOND_CM    4.6
#define WIDTH_THIRD_CM     3.4
#define WIDTH_SURVIVOR_CM  2.0   // ASSUMED: set this to the survivor's real width
// A width farther than this from every known width is OBJECT_UNKNOWN
#define CLASS_TOLERANCE_CM 1.2

// Cut-off detection: an object that starts within this many degrees of 0, or
// ends within this many of 180, was not fully scanned
#define EDGE_MARGIN_DEG        4
// After turning to face it, rescan 90 +/- this many degrees
#define RESCAN_HALF_WINDOW_DEG 30

// Corridor check
#define ROBOT_HALF_WIDTH_CM     17.0
#define CLEAR_SIDE_MARGIN_CM    3.0
#define BUMPED_EXTRA_MARGIN_CM  3.0   // bumped objects get a wider berth

// Bump memory (world coordinates, mm)
#define FRONT_OFFSET_MM   170   // bumper is about this far ahead of the robot center
#define BUMP_SEARCH_MM    150   // object this close to the bumper = the one we hit
#define BUMP_MATCH_MM      80   // same spot as a remembered bump = bumped object

// One scan point to plot (same values the scan array holds)
typedef struct
{
    int angle;       // degrees, in the heading the scan started at (can be <0 or >180 after a rescan)
    float ping_cm;
    float ir_cm;
} ScanPoint_t;

// ---- classification (replaces the versions in sensor.c) ----
ObjectClass_t classify_object(float width);
void classify_all_objects(Object_t objects[], int count);
const char *object_class_name(ObjectClass_t c);

// ---- scanning ----
// Full 0-180 scan -> classified objects, with cut-off objects rescanned.
// Prints nothing. Returns the object count. Angles in list[] are in the
// heading the scan started at.
int collect_objects(oi_t *oi, cyBOT_Scan_t *scan_data, Object_t list[]);

// Points to plot from the latest collect_objects(): the first scan minus the
// cut-off objects' angles, plus the rescanned points for those angles, so no
// angle appears twice. Sets *points and returns how many there are.
int get_plot_points(ScanPoint_t **points);

// 1 if the object starts at the 0 edge or ends at the 180 edge of the scan
int object_touches_edge(const Object_t *o);

// Index of the smallest fully scanned object (the survivor), or -1
int find_survivor(Object_t list[], int n);

// ---- path checking (use right after a scan, before moving) ----
// Nearest object inside a robot-wide corridor toward (tx, ty) in cm, ignoring
// the object with id skip_id (-1 = skip none). Returns -1 if the way is clear.
int find_in_path(Object_t list[], int n, float tx, float ty, int skip_id);

// Same, aimed at list[target]: an object that would be hit BEFORE the target
int path_blocker(Object_t list[], int n, int target);

// ---- bumps ----
// Call when a bump sensor fired. Works out which object was hit, marks it and
// remembers where it is (so later scans flag it too). Returns the index of the
// object hit (its world_x / world_y are the bump location) or -1.
// target = the object being driven toward, or -1.
int remember_bump(Object_t list[], int n, int target, int bumped_left, int bumped_right);

// Flag objects in a new scan that sit where an earlier bump happened
void apply_bump_memory(Object_t list[], int n);

// ---- going home (math only) ----
// Turn (degrees, + = counterclockwise) and distance (mm) from the current
// position back to the start (0, 0). The movement code does the driving.
void return_home_plan(int *turn_deg, int *dist_mm);

#endif /* OBJECTS_H_ */
