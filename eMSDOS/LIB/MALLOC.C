/* =====================================================================
 * eOS Kernel Library Subsystem - LIB/MALLOC.C
 * 16-bit Segmented Real-Mode Kernel Heap Allocation Infrastructure
 * ===================================================================== */

#include "../H/KERNEL.H"

#define HEAP_SIZE 16384
static unsigned char kernel_heap[HEAP_SIZE];

typedef struct heap_block {
    unsigned short size;
    unsigned char free;
    struct heap_block *next;
} heap_block_t;

static heap_block_t *heap_start = (heap_block_t *)kernel_heap;
static int heap_initialized = 0;

void eos_heap_init(void) {
    heap_start->size = HEAP_SIZE - sizeof(heap_block_t);
    heap_start->free = 1;
    heap_start->next = (struct heap_block *)NULL;
    heap_initialized = 1;
}

void* eos_malloc(unsigned short size) {
    heap_block_t *current;
    if (!heap_initialized) {
        eos_heap_init();
    }
    size = (size + 3) & ~3;
    current = heap_start;
    while (current != NULL) {
        if (current->free && current->size >= size) {
            if (current->size >= size + sizeof(heap_block_t) + 4) {
                heap_block_t *new_block = (heap_block_t *)((unsigned char *)current + sizeof(heap_block_t) + size);
                new_block->size = current->size - size - sizeof(heap_block_t);
                new_block->free = 1;
                new_block->next = current->next;
                current->size = size;
                current->free = 0;
                current->next = new_block;
            } else {
                current->free = 0;
            }
            return (void *)((unsigned char *)current + sizeof(heap_block_t));
        }
        current = current->next;
    }
    return NULL;
}

void eos_free(void *ptr) {
    heap_block_t *current, *block;
    if (ptr == NULL) return;
    block = (heap_block_t *)((unsigned char *)ptr - sizeof(heap_block_t));
    block->free = 1;
    current = heap_start;
    while (current != NULL) {
        if (current->free && current->next && current->next->free) {
            current->size += sizeof(heap_block_t) + current->next->size;
            current->next = current->next->next;
            continue;
        }
        current = current->next;
    }
}
