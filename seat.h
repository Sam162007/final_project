#ifndef SEAT_H
#define SEAT_H
#include "common.h"
int  parseSeat(char seat[], int *row, int *col);        /* "3B" -> row 2, col 1; 0 if invalid */
void seatName(int row, int col, char out[]);            /* row 2, col 1 -> "3B"              */
void printSeatMap(struct Trip *t);
int  findFreeSeat(struct Trip *t, int *row, int *col);  /* 1 = found, 0 = bus full           */
int  countBooked(struct Trip *t);
#endif
