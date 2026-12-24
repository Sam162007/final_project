#ifndef UTIL_H
#define UTIL_H
void clearInput(void);                         /* throw away the rest of the line   */
void readLine(char buf[], int size);           /* read text with spaces, no newline */
int  readInt(const char prompt[], int *value); /* 1 = ok, 0 = not a number          */
int  compareNoCase(const char a[], const char b[]);
int  onlyDigits(const char s[]);
#endif
