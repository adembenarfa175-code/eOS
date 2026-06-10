/* ==============================================================================
 * eOS BUNDLE PACKER (TOOLS/EBN.C)
 * Developer: Professional
 * Target: Host Tool (Linux/Termux) - Pure Packing Engine
 * Status: Production-Ready
 * ============================================================================== */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#define EBN_MAGIC "EBN1"

typedef struct {
    char magic[4];        
    uint32_t file_count;  
    uint32_t data_offset; 
} EBN_MasterHeader;

typedef struct {
    char filename[48];    
    uint32_t size;        
    uint32_t offset;      
} EBN_FileRecord;

const char* get_basename(const char* path) {
    const char* base = strrchr(path, '/');
    return base ? base + 1 : path;
}

uint32_t get_file_size(FILE* f) {
    fseek(f, 0, SEEK_END);
    uint32_t size = ftell(f);
    fseek(f, 0, SEEK_SET);
    return size;
}

int main(int argc, char* argv[]) {
    if (argc < 3) {
        printf("eOS Bundle Packer (Termux Host) - Developer: Professional\n");
        printf("Usage: %s <output.ebn> <file1> <file2> ...\n", argv[0]);
        return 1;
    }

    const char* output_filename = argv[1];
    int file_count = argc - 2;

    FILE* out_file = fopen(output_filename, "wb");
    if (!out_file) {
        printf("[!] Error: Could not create %s\n", output_filename);
        return 1;
    }

    EBN_MasterHeader master;
    memcpy(master.magic, EBN_MAGIC, 4);
    master.file_count = file_count;
    master.data_offset = sizeof(EBN_MasterHeader) + (file_count * sizeof(EBN_FileRecord));

    fwrite(&master, sizeof(EBN_MasterHeader), 1, out_file);

    EBN_FileRecord* records = (EBN_FileRecord*)malloc(file_count * sizeof(EBN_FileRecord));
    uint32_t current_offset = master.data_offset;

    for (int i = 0; i < file_count; i++) {
        const char* input_path = argv[i + 2];
        FILE* in_file = fopen(input_path, "rb");
        if (!in_file) {
            printf("[!] Error: Cannot open %s\n", input_path);
            fclose(out_file);
            free(records);
            return 1;
        }
        uint32_t fsize = get_file_size(in_file);
        fclose(in_file);

        memset(records[i].filename, 0, 48);
        strncpy(records[i].filename, get_basename(input_path), 47);
        records[i].size = fsize;
        records[i].offset = current_offset;

        current_offset += fsize;
    }

    fwrite(records, sizeof(EBN_FileRecord), file_count, out_file);

    char buffer[4096];
    for (int i = 0; i < file_count; i++) {
        const char* input_path = argv[i + 2];
        FILE* in_file = fopen(input_path, "rb");
        size_t bytes_read;
        while ((bytes_read = fread(buffer, 1, sizeof(buffer), in_file)) > 0) {
            fwrite(buffer, 1, bytes_read, out_file);
        }
        fclose(in_file);
    }

    fclose(out_file);
    free(records);
    printf("[+] SYSTEM.EBN generated successfully (%u bytes).\n", current_offset);
    return 0;
}

