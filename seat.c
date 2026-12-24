/* seat.c - the 2D array seat map: seats[10][4] */
#include <stdio.h>
#include <ctype.h>
#include "seat.h"

int parseSeat(char seat[], int *row, int *col) {
    int i = 0, number = 0;
    if (!isdigit((unsigned char)seat[0])) return 0;
    while (isdigit((unsigned char)seat[i])) {
        number = number * 10 + (seat[i] - '0');
        if (number > 99) return 0;             /* stops overflow on long digit strings */
        i++;
    }
    char letter = (char)toupper((unsigned char)seat[i]);
    if (letter < 'A' || letter > 'D') return 0;
    if (seat[i + 1] != '\0') return 0;         /* nothing may follow the letter */
    if (number < 1 || number > ROWS) return 0;
    *row = number - 1;
    *col = letter - 'A';
    return 1;
}

void seatName(int row, int col, char out[]) {
    sprintf(out, "%d%c", row + 1, 'A' + col);
}

int countBooked(struct Trip *t) {
    int n = 0;
    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++)
            if (t->seats[r][c] != 0) n++;
    return n;
}

int findFreeSeat(struct Trip *t, int *row, int *col) {
    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++)
            if (t->seats[r][c] == 0) {
                *row = r;
                *col = c;
                return 1;
            }
    return 0;
}

void printSeatMap(struct Trip *t) {
    char name[8];
    printf("\nSeat map - trip %d: %s -> %s on %s   (XX = booked)\n", t->id, t->source, t->destination, t->date);
    printf("          A    B         C    D\n");
    for (int r = 0; r < ROWS; r++) {
        printf("  Row %2d ", r + 1);
        for (int c = 0; c < COLS; c++) {
            if (t->seats[r][c] != 0)
                printf(" %-4s", "XX");
            else {
                seatName(r, c, name);
                printf(" %-4s", name);
            }
            if (c == 1) printf("     ");     /* the aisle */
        }
        printf("\n");
    }
    printf("Free seats: %d of %d\n", ROWS * COLS - countBooked(t), ROWS * COLS);
}
