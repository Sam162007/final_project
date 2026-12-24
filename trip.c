/* trip.c - array of trips and the menu options that only read data */
#include <stdio.h>
#include "trip.h"
#include "seat.h"
#include "queue.h"
#include "util.h"

int findTripIndex(int tripId) {
    for (int i = 0; i < tripCount; i++)
        if (trips[i].id == tripId) return i;
    return -1;
}

void showTrips(void) {
    if (tripCount == 0) {
        printf("There are no trips.\n");
        return;
    }
    printf("\n%-6s %-15s %-15s %-12s %-6s %-6s %s\n", "Trip", "From", "To", "Date", "Fare", "Free", "Waiting");
    for (int i = 0; i < tripCount; i++)
        printf("%-6d %-15s %-15s %-12s %-6d %-6d %d\n", trips[i].id, trips[i].source, trips[i].destination,
               trips[i].date, trips[i].fare, ROWS * COLS - countBooked(&trips[i]), queueSize(&trips[i]));
}

void showSeatMapMenu(void) {
    int id;
    if (!readInt("Enter trip id: ", &id)) return;
    int ti = findTripIndex(id);
    if (ti == -1) {
        printf("Trip not found.\n");
        return;
    }
    printSeatMap(&trips[ti]);
}

void showWaitlistMenu(void) {
    int id;
    if (!readInt("Enter trip id: ", &id)) return;
    int ti = findTripIndex(id);
    if (ti == -1) {
        printf("Trip not found.\n");
        return;
    }
    printWaitlist(&trips[ti]);
}
