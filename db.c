/* db.c - everything that talks to MySQL: connect, load at start, run one query */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "db.h"
#include "queue.h"
#include "booking.h"
#include "trip.h"

/* Change these four lines to your own MySQL settings (the same as the College Management System). */
#define DB_HOST "localhost"
#define DB_USER "your_user"
#define DB_PASS "your_password"
#define DB_NAME "bus_db"

static const char *text(MYSQL_ROW row, int i) {      /* NULL-safe text from a row */
    return row[i] != NULL ? row[i] : "";
}

MYSQL *dbConnect(void) {
    MYSQL *conn = mysql_init(NULL);
    if (conn == NULL) {
        printf("mysql_init failed\n");
        return NULL;
    }
    if (mysql_real_connect(conn, DB_HOST, DB_USER, DB_PASS, DB_NAME, 0, NULL, 0) == NULL) {
        printf("Connection failed: %s\n", mysql_error(conn));
        mysql_close(conn);
        return NULL;
    }
    return conn;
}

int runQuery(MYSQL *conn, const char *sql) {
    if (mysql_query(conn, sql)) {
        printf("MySQL error: %s\n", mysql_error(conn));
        return 0;
    }
    return 1;
}

void escapeText(MYSQL *conn, const char src[], char dst[], int dstSize) {
    /* mysql_real_escape_string needs up to 2*length+1 bytes; our names are max 49 chars */
    if ((int)strlen(src) * 2 + 1 > dstSize) {
        dst[0] = '\0';
        return;
    }
    mysql_real_escape_string(conn, dst, src, (unsigned long)strlen(src));
}

int loadTrips(MYSQL *conn) {
    if (mysql_query(conn, "SELECT trip_id, source, destination, travel_date, fare FROM trips ORDER BY trip_id")) {
        printf("Load failed: %s\n", mysql_error(conn));
        return 0;
    }
    MYSQL_RES *res = mysql_store_result(conn);
    MYSQL_ROW row;
    tripCount = 0;
    while ((row = mysql_fetch_row(res)) != NULL && tripCount < MAX_TRIPS) {
        struct Trip *t = &trips[tripCount++];
        t->id = atoi(row[0]);
        strncpy(t->source, text(row, 1), sizeof(t->source) - 1);
        t->source[sizeof(t->source) - 1] = '\0';
        strncpy(t->destination, text(row, 2), sizeof(t->destination) - 1);
        t->destination[sizeof(t->destination) - 1] = '\0';
        strncpy(t->date, text(row, 3), sizeof(t->date) - 1);
        t->date[sizeof(t->date) - 1] = '\0';
        t->fare = atoi(text(row, 4));
        for (int r = 0; r < ROWS; r++)
            for (int c = 0; c < COLS; c++) t->seats[r][c] = 0;
        t->front = t->rear = NULL;
    }
    mysql_free_result(res);
    return 1;
}

int loadBookings(MYSQL *conn) {
    if (mysql_query(conn, "SELECT pnr, trip_id, passenger_name, phone, seat_row, seat_col "
                          "FROM bookings WHERE status = 'BOOKED' ORDER BY pnr")) {
        printf("Load failed: %s\n", mysql_error(conn));
        return 0;
    }
    MYSQL_RES *res = mysql_store_result(conn);
    MYSQL_ROW row;
    bookingCount = 0;
    while ((row = mysql_fetch_row(res)) != NULL) {
        struct Booking b;
        b.pnr = atoi(row[0]);
        b.tripId = atoi(row[1]);
        strncpy(b.name, text(row, 2), sizeof(b.name) - 1);
        b.name[sizeof(b.name) - 1] = '\0';
        strncpy(b.phone, text(row, 3), sizeof(b.phone) - 1);
        b.phone[sizeof(b.phone) - 1] = '\0';
        b.row = atoi(row[4]) - 1;               /* MySQL 1..10 -> C 0..9 */
        b.col = atoi(row[5]) - 1;               /* MySQL 1..4  -> C 0..3 */
        int ti = findTripIndex(b.tripId);
        if (ti == -1 || b.row < 0 || b.row >= ROWS || b.col < 0 || b.col >= COLS) continue;
        if (!addBooking(b)) {
            printf("Too many bookings: increase MAX_BOOKINGS.\n");
            break;
        }
        trips[ti].seats[b.row][b.col] = b.pnr;
    }
    mysql_free_result(res);
    return 1;
}

int loadWaitlist(MYSQL *conn) {
    if (mysql_query(conn, "SELECT wait_id, trip_id, passenger_name, phone FROM waitlist ORDER BY wait_id")) {
        printf("Load failed: %s\n", mysql_error(conn));
        return 0;
    }
    MYSQL_RES *res = mysql_store_result(conn);
    MYSQL_ROW row;
    while ((row = mysql_fetch_row(res)) != NULL) {
        int ti = findTripIndex(atoi(row[1]));
        if (ti != -1) enqueue(&trips[ti], atoi(row[0]), text(row, 2), text(row, 3));
    }
    mysql_free_result(res);
    return 1;
}
