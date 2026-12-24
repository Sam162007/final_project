/* util.c - small input helpers (same style as emp.c: scanf + clearInput, readLine) */
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "util.h"

void clearInput(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF)
        ;
}

void readLine(char buf[], int size) {
    if (fgets(buf, size, stdin) == NULL) {
        buf[0] = '\0';
        return;
    }
    size_t n = strlen(buf);
    if (n > 0 && buf[n - 1] == '\n')
        buf[n - 1] = '\0';
    else
        clearInput();                 /* line was longer than the buffer */
}

int readInt(const char prompt[], int *value) {
    printf("%s", prompt);
    if (scanf("%d", value) != 1) {
        clearInput();
        printf("Invalid input: please type a number.\n");
        return 0;
    }
    clearInput();
    return 1;
}

int compareNoCase(const char a[], const char b[]) {
    int i = 0;
    while (a[i] != '\0' && b[i] != '\0') {
        int x = tolower((unsigned char)a[i]);
        int y = tolower((unsigned char)b[i]);
        if (x != y) return x - y;
        i++;
    }
    return tolower((unsigned char)a[i]) - tolower((unsigned char)b[i]);
}

int onlyDigits(const char s[]) {
    if (s[0] == '\0') return 0;
    for (int i = 0; s[i] != '\0'; i++)
        if (!isdigit((unsigned char)s[i])) return 0;
    return 1;
}
