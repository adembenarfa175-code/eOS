#ifndef BOOTMGR_H
#define BOOTMGR_H

#include <stdint.h>
#include <stddef.h>

typedef enum _BOOT_MODE {
    ModeNormalBoot,
    ModeMultiBootList,
    ModeAdvancedOptions,
    ModeForceRecovery // نمط قسري في حال وجود تلف
} BOOT_MODE;

typedef enum _SUB_CHOICE {
    ChoiceDefault,
    ChoiceNativeDOS,
    ChoiceRecovery
} SUB_CHOICE;

// هياكل نظام الملفات FAT32
typedef struct _FAT32_BBP {
    uint8_t  AssemblyJump[3];
    char     OemID[8];
    uint16_t BytesPerSector;
    uint8_t  SectorsPerCluster;
    uint16_t ReservedSectors;
    uint8_t  NumberOfFATs;
    uint16_t RootEntriesCount;
    uint16_t TotalSectors16;
    uint8_t  MediaDescriptor;
    uint16_t SectorsPerFAT16;
    uint16_t SectorsPerTrack;
    uint16_t HeadsCount;
    uint32_t HiddenSectors;
    uint32_t TotalSectors32;
    uint32_t SectorsPerFAT32;
    uint16_t ExtFlags;
    uint16_t FatVersion;
    uint32_t RootCluster;
    uint16_t FsInfoSector;
    uint16_t BkBootSector;
    uint8_t  Reserved[12];
    uint8_t  DriveNumber;
    uint8_t  Reserved1;
    uint8_t  BootSignature;
    uint32_t VolumeID;
    char     VolumeLabel[11];
    char     FileSystemType[8];
} __attribute__((packed)) FAT32_BBP;

// الدالات الأساسية للتحكم بالمنظومة
void BootMgr_Initialize(void);
BOOT_MODE BootMgr_ScanKeysTimeout(uint32_t Seconds);
void BootMgr_DisplayMultiBoot(void);
SUB_CHOICE BootMgr_DisplayAdvancedOptions(const char* notice_msg);
void BootMgr_ExecuteBoot(BOOT_MODE Mode, SUB_CHOICE Sub);

// محرك الفحص ونظام الملفات
int FAT32_InitializeDrive(uintptr_t BiosBpbAddress);
int FAT32_CheckFileExists(const char* Path);
void VFS_MountRecoveryToX(const char* SourcePath, const char* TargetLetter);

#endif

