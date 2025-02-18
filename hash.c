#include <stdlib.h>
#include <stdio.h>
#include <string.h>

unsigned long simple_hash(const char *str) {
    unsigned long nb = 0;
    for (int i = 0; i < len(str); i++) {
        nb += str[i];
    }
    return nb;
}