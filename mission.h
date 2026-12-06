/*
 * mission.h
 *
 * One call does a whole scan cycle: scan, find objects, classify them, send
 * the objects and the next plan to the Python shell (no key press needed), and
 * decide what to do next. It does not drive. The movement code carries out the
 * returned Decision_t.
 */

#ifndef MISSION_H_
#define MISSION_H_

#include "cyBot_Scan.h"
#include "objects.h"

// Runs one scan cycle. Fills objs[] (room for MAX_OBJECTS) and *count, sends
// "OBJECT <class> x y T" for every object and "PLAN <type> x y T" for the
// decision to the Python shell, and returns the decision.
// If the decision is DECISION_RESCAN, whoever rescans the object should call
// update_object_status() on it and then make_decision() again.
Decision_t mission_scan(cyBOT_Scan_t *scan_data, Object_t objs[], int *count);

#endif /* MISSION_H_ */
