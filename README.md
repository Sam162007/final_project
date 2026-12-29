[README.md](https://github.com/user-attachments/files/36964104/README.md)
 
# Bus Seat Reservation - Group 8
Data Structures using C + MySQL - Final Project

**Group members:** Anamika, Sam, Kashih, Vedant, Snehal

## 1. What the project does
A menu-driven C program connected to MySQL. Passengers book seats on bus trips. Each trip has a seat map of
10 rows x 4 seats (1A to 10D). When a trip is full, passengers join its waitlist; when someone cancels, the
first waiting passenger gets that seat straight away and receives a new PNR.

Menu: 1 Show all trips - 2 Seat map of a trip - 3 Book a seat - 4 Cancel by PNR - 5 Search a booking by PNR -
6 Passenger list (sorted by name) - 7 Show the waitlist - 0 Exit.

## 2. Data structures used (and why)
| Data structure | Where | Why this one |
|---|---|---|
| 2D array `seats[10][4]` inside every trip | `seat.c` | The seat map. Seat 3B is `seats[2][1]`: one step, no search. 0 = free, otherwise it holds the PNR. |
| Array of trips `trips[]` | `trip.c` | A few trips, loaded at start. |
| Linked queue (`front`, `rear`) in every trip | `queue.c` | The waitlist: first to wait, first to get a seat (FIFO). Insert at rear, remove at front, no shifting. |
| Array of bookings `bookings[]`, sorted by PNR + **binary search** | `booking.c` | PNRs only grow (AUTO_INCREMENT), so a new booking added at the end keeps the array sorted. Search is O(log n). |
| **Sorting** (insertion sort on a copy) | `booking.c` | Passenger list by name. A copy is sorted so the PNR order of the main array is not broken. |

## 3. How to create the database, compile and run
1. Open `database.sql` in MySQL Workbench and run it (it creates `bus_db`, the 3 tables and the sample rows).
2. Open `db.c` and change the four lines `DB_HOST`, `DB_USER`, `DB_PASS`, `DB_NAME` to your MySQL settings.
3. Compile all `.c` files together.
   - Linux / WSL: `make`
   - Mac (same options as the College Management System):
     `cc main.c db.c actions.c booking.c trip.c seat.c queue.c util.c -o app -I/usr/local/mysql/include -L/usr/local/mysql/lib -lmysqlclient -Wl,-rpath,/usr/local/mysql/lib`
   - Windows: use the command from *Connecting C to MySQL - Step by Step*, section 6, and list all 8 `.c` files.
4. Run `./app`.

## 4. How MySQL and the data structures work together
MySQL is the permanent copy; the arrays and queue are the working copy in RAM. For **every change**: (1) run the SQL,
(2) only if it worked, change the data structure. A failed SQL never leaves RAM and MySQL different.

| When | MySQL | Data structure |
|---|---|---|
| Program starts | `SELECT ... ORDER BY ...` on trips, bookings, waitlist | Fill trips, seats + bookings array, waitlist queue |
| Book a seat | `INSERT INTO bookings` (PNR = `mysql_insert_id`) | Add to bookings array, mark the seat |
| Trip full | `INSERT INTO waitlist` | Enqueue |
| Cancel | `UPDATE bookings SET status='CANCELLED'`; then `INSERT` for the waiting passenger and `DELETE FROM waitlist` | Remove from array (shift), free seat, dequeue, add new booking |
| Program ends | `mysql_close` | Free every queue node |

Searching, sorting and the queue happen in C - not in SQL (`WHERE` / `ORDER BY` are used only to load data at start).

## 5. Files
| File | What goes in it | Written by |
|---|---|---|
| `main.c` | Connection, menu, calls to the other files, free memory at exit | Snehal |
| `actions.c/.h` | `bookSeat`, `cancelBooking` (SQL first, then RAM) | Snehal |
| `util.c/.h` | `clearInput`, `readLine`, `readInt`, `compareNoCase`, `onlyDigits` | Snehal |
| `db.c/.h` | Connect, load at start, run a query, escape text | Anamika |
| `database.sql` | CREATE DATABASE / TABLE, sample rows | Anamika |
| `README.md` | This file | Anamika |
| `seat.c/.h` | 2D array: `parseSeat`, `printSeatMap`, `findFreeSeat`, `countBooked` | Sam |
| `trip.c/.h` | Trips array, show trips, seat map and waitlist menu options | Sam |
| `queue.c/.h` | Linked waitlist queue: enqueue, dequeue, print, free | Kashih |
| `booking.c/.h` | Bookings array, `binarySearchPNR`, shifting delete, search, sorted passenger list | Vedant |

*(Change the names in this table if you swap parts - every member must still be able to explain any part.)*

## 6. Test table (all passed)
Sample data: trip 1 has a few bookings (3B free), trip 4 is full with 2 people waiting.

| Test | Do this | Expected result | Result |
|---|---|---|---|
| Book and repeat | Book 3B on trip 1, then 3B again | New PNR printed, 3B shows XX; second time "Seat already booked." | Pass |
| Invalid seat | Book 11A, then 3E | "Invalid seat." both times | Pass |
| Waitlist | Book once more on trip 4 (full) | "Trip full: waitlist position 3." | Pass |
| Cancel gives the seat | Cancel a PNR of trip 4 | First waitlisted passenger gets that seat with a new PNR | Pass |
| Search | Search a PNR from the sample rows, then 9999 | Booking printed; 9999 "not found" | Pass |
| Restart | Quit and run again | Bookings, seat map and waitlist are still there | Pass |
| Bad input | Type letters in a menu, empty name, phone `12ab` | Error message, nothing changes | Pass |
| Memory | Built with AddressSanitizer + leak check | No errors, no leaks | Pass |

**Extra (window seat):** not implemented. It is an optional extra: first free seat in column A or D (see `findFreeSeat`).
