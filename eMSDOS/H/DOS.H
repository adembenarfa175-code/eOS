#ifndef _H_DOS_H
#define _H_DOS_H
#define DOS_SUCCESS 0x00
#define DOS_ERROR   0xFF
#define MAX_PATH    128
struct dos_file_header {
    uint16_t attr;
    uint16_t time;
    uint16_t date;
    uint32_t size;
    char name[13];
};
#endif
