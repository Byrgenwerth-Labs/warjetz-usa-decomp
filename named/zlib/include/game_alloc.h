/* WarJetz allocator declarations from include/types.h and globals.h. */
typedef int int32;
typedef unsigned int uint32;
typedef void *tMem_Alloc();
typedef void tMem_Free();
typedef void tMem_Init();
typedef int32 tMem_InquireLargestFree();
typedef int32 tMem_InquireTotalFree();
struct tMemAllocator {
    tMem_Init *pfnInit;
    tMem_Alloc *pfnAlloc;
    tMem_Free *pfnFree;
    tMem_InquireLargestFree *pfnInquireLargestFree;
    tMem_InquireTotalFree *pfnInquireTotalFree;
    uint32 align;
    void *pHeapData;
};
typedef struct tMemAllocator tMemAllocator;
extern tMemAllocator *gpAllocator;
