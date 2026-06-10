#ifndef API_H
#define API_H

#include "../H/TYPES.H"

/* تعريف هيكل المسجلات الموحد - مطابق لما تتوقعه النواة */
typedef struct {
    uint16_t ax, bx, cx, dx, si, di, es, ds;
    uint16_t flags; /* تمت إضافته لحل خطأ الأعضاء */
} app_regs_t;

/* ثوابت نداءات النظام (System Calls) */
#define SYS_WRITE_CHAR   0x02
#define SYS_READ_CHAR    0x01
#define SYS_PRINT_STRING 0x09
#define SYS_EXIT         0x4C
#define SYS_ALLOC_MEM    0x48
#define SYS_FREE_MEM     0x49

/* البروتوتيبات الخارجية - لاحظ استخدام extern بدلاً من static inline */
extern void _eos_int21(app_regs_t *r);
extern char sys_read_char(void);
extern void sys_print_char(char c);
extern void sys_print_string(const char *s);
extern void sys_clear_screen(void);
extern void sys_execute_dir(void);
extern void sys_get_mem_info(void);
extern int  sys_execute_program(const char *cmd);

#endif

/* File System API */
extern int sys_open(const char *path, int mode);
extern int sys_read(int handle, void *buf, int len);
extern int sys_write(int handle, const void *buf, int len);
extern int sys_create(const char *path, int attr);
extern void sys_close(int handle);
