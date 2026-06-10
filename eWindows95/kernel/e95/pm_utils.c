#include "e95.h"

#define PAGE_DIRECTORY_INDEX(x) (((x) >> 22) & 0x3FF)
#define PAGE_TABLE_INDEX(x)     (((x) >> 12) & 0x3FF)

// حجز مساحات الجداول ومحاذاتها تماماً على حدود الـ 4 كيلوبايت القياسية للعتاد
uint32_t page_directory[1024] __attribute__((aligned(4096)));
uint32_t first_page_table[1024] __attribute__((aligned(4096)));

// بناء محرك الـ Identity Mapping لتأمين استقرار العناوين الحركية
void init_paging(void) {
    int i;
    
    // 1. ملء جداول الصفحات وتحديد صلاحيات القراءة، الكتابة، والتواجد (Supervisor, Read/Write, Present)
    for(i = 0; i < 1024; i++) {
        // عنونة تطابق الخريطة الحقيقية: العنوان الخطي = العنوان الفيزيائي
        first_page_table[i] = (i * 4096) | 3; // 3 تعني: Present + Read/Write
    }

    // 2. ربط جدول الصفحات الأول في أول مدخل لدليل الصفحات الرئيسي
    page_directory[0] = ((uint32_t)first_page_table) | 3;

    // 3. تصفير وتهيئة بقية مداخل الدليل لمنع تداخل العناوين
    for(i = 1; i < 1024; i++) {
        page_directory[i] = 0 | 2; // غير متواجدة في الذاكرة ولكنها تقبل القراءة/الكتابة عند الحجز الديناميكي
    }

    // 4. إرسال خريطة دليل الصفحات المطور إلى مسجل التحكم السيادي في المعالج CR3
    __asm__ __volatile__("mov %0, %%cr3" : : "r"(page_directory));

    // 5. رفع مفتاح التشغيل النهائي عبر قلب البت رقم 31 في مسجل التحكم CR0 لتفعيل الـ Paging رسمياً
    uint32_t cr0;
    __asm__ __volatile__("mov %%cr0, %0" : "=r"(cr0));
    cr0 |= 0x80000000; // تفعيل بت الـ PG Flag
    __asm__ __volatile__("mov %0, %%cr0" : : "r"(cr0));
}
