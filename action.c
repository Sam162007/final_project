/* actions.c - the two options that CHANGE data: book and cancel.
   Rule for every change: (1) run the SQL, (2) only if it worked, change the data structure. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "actions.h"
#include "db.h"
#include "seat.h"
#include "queue.h"
#include "booking.h"
#include "trip.h"
#include "util.h"

/* Read and check name + phone. Returns 1 if both are valid. */
static int readPassenger(char name[], char phone[]) {
    printf("Passenger name: ");
    readLine(name, 50);
    if (name[0] == '\0') {
        printf("Name cannot be empty.\n");
        return 0;
    }
    printf("Phone (digits only, max 10): ");
    readLine(phone, 11);
    if (!onlyDigits(phone)) {
        printf("Invalid phone number.\n");
        return 0;
    }
    return 1;
}

void bookSeat(MYSQL *conn) {
    int tripId;
    if (!readInt("Enter trip id: ", &tripId)) return;
    int ti = findTripIndex(tripId);
    if (ti == -1) {
        printf("Trip not found.\n");
        return;
    }
    struct Trip *t = &trips[ti];
    char name[50], phone[11], safeName[110], seatText[16], sql[400];

    /* ---- Case 1: the bus is full -> waitlist (queue) ---- */
    if (countBooked(t) == ROWS * COLS) {
        printf("This trip is full. You can join the waitlist.\n");
        if (!readPassenger(name, phone)) return;
        escapeText(conn, name, safeName, sizeof(safeName));
        snprintf(sql, sizeof(sql),
                 "INSERT INTO waitlist (trip_id, passenger_name, phone) VALUES (%d, '%s', '%s')",
                 t->id, safeName, phone);
        if (!runQuery(conn, sql)) return;                       /* SQL failed: RAM unchanged */
        int waitId = (int)mysql_insert_id(conn);
        int pos = enqueue(t, waitId, name, phone);
        if (pos > 0) printf("Trip full: waitlist position %d.\n", pos);
        return;
    }

    /* ---- Case 2: a free seat exists ---- */
    printSeatMap(t);
    if (!readPassenger(name, phone)) return;
    printf("Seat (for example 3B): ");
    readLine(seatText, sizeof(seatText));
    int row, col;
    if (!parseSeat(seatText, &row, &col)) {
        printf("Invalid seat.\n");
        return;
    }
    if (t->seats[row][col] != 0) {
        printf("Seat already booked.\n");
        return;
    }
    if (bookingCount >= MAX_BOOKINGS) {
        printf("Booking storage is full.\n");
        return;
    }
    escapeText(conn, name, safeName, sizeof(safeName));
    snprintf(sql, sizeof(sql),
             "INSERT INTO bookings (trip_id, passenger_name, phone, seat_row, seat_col, status) "
             "VALUES (%d, '%s', '%s', %d, %d, 'BOOKED')",
             t->id, safeName, phone, row + 1, col + 1);
    if (!runQuery(conn, sql)) return;                           /* nothing changes in RAM */

    struct Booking b;                                           /* SQL worked: update RAM */
    b.pnr = (int)mysql_insert_id(conn);                         /* the AUTO_INCREMENT PNR */
    b.tripId = t->id;
    strcpy(b.name, name);
    strcpy(b.phone, phone);
    b.row = row;
    b.col = col;
    addBooking(b);
    t->seats[row][col] = b.pnr;
    printf("Seat %s booked for %s. Your PNR is %d.\n", seatText, name, b.pnr);
}

void cancelBooking(MYSQL *conn) {
    int pnr;
    if (!readInt("Enter PNR to cancel: ", &pnr)) return;
    int idx = binarySearchPNR(pnr);
    if (idx == -1) {
        printf("PNR %d not found.\n", pnr);
        return;
    }
    struct Booking old = bookings[idx];                         /* keep a copy */
    char sql[400];

    snprintf(sql, sizeof(sql), "UPDATE bookings SET status = 'CANCELLED' WHERE pnr = %d", pnr);
    if (!runQuery(conn, sql)) return;

    int ti = findTripIndex(old.tripId);
    struct Trip *t = &trips[ti];
    removeBookingAt(idx);                                       /* shift the array */
    t->seats[old.row][old.col] = 0;                             /* seat is free now */
    char seat[8];
    seatName(old.row, old.col, seat);
    printf("PNR %d cancelled. Seat %s is free.\n", pnr, seat);

    /* ---- the first waiting passenger gets the seat straight away ---- */
    if (t->front == NULL) return;
    struct WaitNode *w = t->front;                              /* look at the front, do not remove yet */
    char safeName[110];
    escapeText(conn, w->name, safeName, sizeof(safeName));
    snprintf(sql, sizeof(sql),
             "INSERT INTO bookings (trip_id, passenger_name, phone, seat_row, seat_col, status) "
             "VALUES (%d, '%s', '%s', %d, %d, 'BOOKED')",
             t->id, safeName, w->phone, old.row + 1, old.col + 1);
    if (!runQuery(conn, sql)) {
        printf("The waiting passenger could not be booked now; the seat stays free.\n");
        return;
    }
    int newPnr = (int)mysql_insert_id(conn);

    snprintf(sql, sizeof(sql), "DELETE FROM waitlist WHERE wait_id = %d", w->id);
    if (!runQuery(conn, sql)) {                                 /* undo the booking so MySQL and RAM agree */
        snprintf(sql, sizeof(sql), "UPDATE bookings SET status = 'CANCELLED' WHERE pnr = %d", newPnr);
        runQuery(conn, sql);
        printf("Waitlist could not be updated; the seat stays free.\n");
        return;
    }

    struct WaitNode first;
    dequeue(t, &first);                                         /* now remove from the queue */
    struct Booking nb;
    nb.pnr = newPnr;
    nb.tripId = t->id;
    strcpy(nb.name, first.name);
    strcpy(nb.phone, first.phone);
    nb.row = old.row;
    nb.col = old.col;
    addBooking(nb);
    t->seats[old.row][old.col] = newPnr;
    printf("Waitlist: %s now has seat %s with new PNR %d.\n", first.name, seat, newPnr);
}
