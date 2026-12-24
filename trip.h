#ifndef TRIP_H
#define TRIP_H
#include "common.h"
int  findTripIndex(int tripId);     /* index in trips[], or -1 */
void showTrips(void);               /* menu option 1           */
void showSeatMapMenu(void);         /* menu option 2           */
void showWaitlistMenu(void);        /* menu option 7           */
#endif
