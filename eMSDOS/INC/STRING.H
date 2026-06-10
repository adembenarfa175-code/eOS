/* =====================================================================
 * eOS Application String Manipulation Hub - INC/STRING.H
 * High Performance String Traversal Utilities for Applications
 * ===================================================================== */

#ifndef _INC_STRING_H
#define _INC_STRING_H

#include "API.H"

static inline int strlen(const char *str) {
    int len = 0;
    while (str[len] != '\0') {
        len++;
    }
    return len;
}

static inline char* strcpy(char *dest, const char *src) {
    char *ptr = dest;
    while ((*dest++ = *src++) != '\0');
    return ptr;
}

static inline char* strncpy(char *dest, const char *src, uint16_t n) {
    char *ptr = dest;
    while (n > 0) {
        if (*src != '\0') {
            *dest++ = *src++;
        } else {
            *dest++ = '\0';
        }
        n--;
    }
    return ptr;
}

static inline int strcmp(const char *s1, const char *s2) {
    while (*s1 && (*s1 == *s2)) {
        s1++;
        s2++;
    }
    return *(unsigned char *)s1 - *(unsigned char *)s2;
}

static inline int strncmp(const char *s1, const char *s2, uint16_t n) {
    while (n > 0 && *s1 && (*s1 == *s2)) {
        s1++;
        s2++;
        n--;
    }
    if (n == 0) return 0;
    return *(unsigned char *)s1 - *(unsigned char *)s2;
}

static inline void* memset(void *s, int c, uint16_t n) {
    unsigned char *p = (unsigned char *)s;
    while (n > 0) {
        *p++ = (unsigned char)c;
        n--;
    }
    return s;
}

static inline void* memcpy(void *dest, const void *src, uint16_t n) {
    char *d = (char *)dest;
    const char *s = (const char *)src;
    while (n > 0) {
        *d++ = *s++;
        n--;
    }
    return dest;
}

#endif /* _INC_STRING_H */
extern char *strcat(char *dest, const char *src);
