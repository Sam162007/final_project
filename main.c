/* main.c - connection, menu and calls to the other files (Group 8: Bus Seat Reservation) */
#include <stdio.h>
#include <stdlib.h>
#include "common.h"
#include "db.h"
#include "actions.h"
#include "booking.h"
#include "queue.h"
#include "trip.h"
#include "util.h"

/* the working copy in RAM */
struct Trip trips[MAX_TRIPS];
int tripCount = 0;
struct Booking bookings[MAX_BOOKINGS];
int bookingCount = 0;

static void freeAll(void) {                 /* every malloc has a free */
    for (int i = 0; i < tripCount; i++) freeQueue(&trips[i]);
}

static void showMenu(void) {
    printf("\n===== BUS SEAT RESERVATION =====\n");
    printf("1. Show all trips\n");
    printf("2. Show seat map of a trip\n");
    printf("3. Book a seat\n");
    printf("4. Cancel by PNR\n");
    printf("5. Search a booking by PNR\n");
    printf("6. Passenger list of a trip (sorted by name)\n");
    printf("7. Show waitlist of a trip\n");
    printf("0. Exit\n");
}

int main(void) {
    MYSQL *conn = dbConnect();
    if (conn == NULL) return 1;

    /* at start: copy every row from MySQL into the data structures (order matters) */
    if (!loadTrips(conn) || !loadBookings(conn) || !loadWaitlist(conn)) {
        freeAll();
        mysql_close(conn);
        return 1;
    }
    printf("Loaded %d trips and %d bookings from MySQL.\n", tripCount, bookingCount);

    int choice;
    do {
        showMenu();
        if (!readInt("Enter choice: ", &choice)) {
            choice = -1;
            continue;
        }
        switch (choice) {
        case 1: showTrips(); break;
        case 2: showSeatMapMenu(); break;
        case 3: bookSeat(conn); break;
        case 4: cancelBooking(conn); break;
        case 5: searchBooking(); break;
        case 6: {
            int id;
            if (readInt("Enter trip id: ", &id)) passengerList(id);
            break;
        }
        case 7: showWaitlistMenu(); break;
        case 0: printf("Goodbye!\n"); break;
        default: printf("Invalid choice: type 0 to 7.\n");
        }
    } while (choice != 0);

    freeAll();                              /* at exit */
    mysql_close(conn);
    return 0;
}
