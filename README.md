# Bus Seat Reservation - Group 8
Data Structures using C + MySQL, Final Project

Group members: Anamika, Sam, Kashih, Vedant, Snehal

## 1. About our project
We made a menu-driven C program that is connected to MySQL. A passenger can book a seat on a bus trip. Every trip has 10 rows with 4 seats each (1A to 10D). If the trip is full, the passenger goes to the waitlist. When someone cancels, the first person waiting gets that seat and a new PNR.

Menu options:

    1 Show all trips
    2 Seat map of a trip
    3 Book a seat
    4 Cancel by PNR
    5 Search a booking by PNR
    6 Passenger list (sorted by name)
    7 Show the waitlist
    0 Exit

## 2. Data structures we used

| Data structure | File | Why we used it |
|---|---|---|
| 2D array `seats[10][4]` in every trip | `seat.c` | To store the seat map. We can reach any seat directly. 0 means free, otherwise it stores the PNR. |
| Array `trips[]` | `trip.c` | There are only a few trips, loaded when the program starts. |
| Linked queue (`front`, `rear`) in every trip | `queue.c` | For the waitlist. Whoever comes first gets the seat first. No shifting is needed. |
| Array `bookings[]` sorted by PNR, with binary search | `booking.c` | PNR keeps increasing (AUTO_INCREMENT), so adding at the end keeps it sorted. Search takes O(log n). |
| Insertion sort on a copy | `booking.c` | To show passengers by name without disturbing the PNR order. |

### Seat map
![Seat map](images/seat_map.png)

### Waitlist queue
![Waitlist queue](images/waitlist_queue.png)

## 3. How to run
1. Open `database.sql` in MySQL Workbench and run it. It creates `bus_db`, the 3 tables and sample rows.
2. In `db.c`, change `DB_HOST`, `DB_USER`, `DB_PASS` and `DB_NAME` to your MySQL settings.
3. Compile all the `.c` files together.
   - Linux / WSL: `make`
   - Mac (same options as the College Management System):
     `cc main.c db.c actions.c booking.c trip.c seat.c queue.c util.c -o app -I/usr/local/mysql/include -L/usr/local/mysql/lib -lmysqlclient -Wl,-rpath,/usr/local/mysql/lib`
   - Windows: use the command from *Connecting C to MySQL - Step by Step*, section 6, and list all 8 `.c` files.
4. Run `./app`.

## 4. How MySQL and our data structures work together
MySQL keeps the data permanently. The arrays and queue hold a working copy in RAM. For every change we first run the SQL, and only if it works we update the data structure. So a failed query does not leave the two different.

![Flow of one change](images/flow.png)

| When | MySQL | Data structure |
|---|---|---|
| Program starts | `SELECT ... ORDER BY ...` on trips, bookings, waitlist | Fill trips, seats, bookings array and waitlist queue |
| Book a seat | `INSERT INTO bookings` (PNR = `mysql_insert_id`) | Add to bookings array and mark the seat |
| Trip full | `INSERT INTO waitlist` | Enqueue |
| Cancel | `UPDATE bookings SET status='CANCELLED'`, then `INSERT` for the waiting passenger and `DELETE FROM waitlist` | Remove from array (shift), free the seat, dequeue, add new booking |
| Program ends | `mysql_close` | Free every queue node |

Searching, sorting and the queue are done in C, not in SQL. We use `WHERE` / `ORDER BY` only while loading data at the start.

## 5. Who wrote what

| File | What it contains | Written by |
|---|---|---|
| `main.c` | Connection, menu, calls to other files, freeing memory at exit | Snehal |
| `actions.c/.h` | `bookSeat`, `cancelBooking` (SQL first, then RAM) | Snehal |
| `util.c/.h` | `clearInput`, `readLine`, `readInt`, `compareNoCase`, `onlyDigits` | Snehal |
| `db.c/.h` | Connect, load at start, run a query, escape text | Anamika |
| `database.sql` | CREATE DATABASE / TABLE, sample rows | Anamika |
| `README.md` | This file | Anamika |
| `seat.c/.h` | 2D array: `parseSeat`, `printSeatMap`, `findFreeSeat`, `countBooked` | Sam |
| `trip.c/.h` | Trips array, show trips, seat map and waitlist menu options | Sam |
| `queue.c/.h` | Linked waitlist queue: enqueue, dequeue, print, free | Kashih |
| `booking.c/.h` | Bookings array, `binarySearchPNR`, shifting delete, search, sorted passenger list | Vedant |

## 6. Testing (all passed)
In the sample data, trip 1 has a few bookings (3B is free) and trip 4 is full with 2 people waiting.

| Test | What we did | Expected result | Result |
|---|---|---|---|
| Book and repeat | Book 3B on trip 1, then 3B again | New PNR printed, 3B shows XX. Second time "Seat already booked." | Pass |
| Invalid seat | Book 11A, then 3E | "Invalid seat." both times | Pass |
| Waitlist | Book once more on trip 4 (full) | "Trip full: waitlist position 3." | Pass |
| Cancel gives the seat | Cancel a PNR of trip 4 | First waiting passenger gets that seat with a new PNR | Pass |
| Search | Search a PNR from the sample rows, then 9999 | Booking printed, 9999 "not found" | Pass |
| Restart | Quit and run again | Bookings, seat map and waitlist are still there | Pass |
| Bad input | Letters in a menu, empty name, phone `12ab` | Error message, nothing changes | Pass |
| Memory | Built with AddressSanitizer and leak check | No errors, no leaks | Pass |

Extra feature (window seat): we have not added it. It would pick the first free seat in column A or D (see `findFreeSeat`).
<img width="760" height="200" alt="flow" src="https://github.com/user-attachments/assets/a520b3b8-234e-4ba2-9821-aaadef286bc6" />
<img width="520" height="660" alt="seat_map" src="https://github.com/user-attachments/assets/2750c136-b5f1-4201-8981-5b711ae8408c" />
<img width="760" height="230" alt="waitlist_queue" src="https://github.com/user-attachments/assets/35d42512-b4db-43ab-97f4-a94b9001b6cc" />
