// library.h -- the library functions the game calls: C library, Sony's libraries
//
// Written by hand: the debug info has no prototypes for them, and no SDK header was at hand. They are written down from
// knowledge of the libraries' public interfaces, with the types of types.h. What a matching call confirms is the number of
// parameters and which are int, 64-bit, float or pointer; not const, not signedness, not what a pointer points to.
// Add a function here when a new one turns up.

#ifndef HH_LIBRARY_H
#define HH_LIBRARY_H

#include "types.h"

// C library
int printf(const char *format, ...);
int sprintf(char *buf, const char *format, ...);
int vsprintf(char *buf, const char *format, va_list args);
void *memcpy(void *dst, const void *src, size_t n);
void *memmove(void *dst, const void *src, size_t n);
void *memset(void *dst, int c, size_t n);
int memcmp(const void *a, const void *b, size_t n);
void bzero(void *dst, size_t n);
char *strcpy(char *dst, const char *src);
char *strncpy(char *dst, const char *src, size_t n);
char *strcat(char *dst, const char *src);
int strcmp(const char *a, const char *b);
int strncmp(const char *a, const char *b, size_t n);
int strcasecmp(const char *a, const char *b);
int strncasecmp(const char *a, const char *b, size_t n);
size_t strlen(const char *s);
char *strstr(const char *s, const char *find);
char *index(const char *s, int c);
char *strchr(const char *s, int c);
char *strrchr(const char *s, int c);
char *strupr(char *s);
char *strlwr(char *s);
char *strtok(char *s, const char *separators);
int atoi(const char *s);
void qsort(void *base, size_t n, size_t size, int (*compare)(const void *, const void *));
void *malloc(size_t size);
void *memalign(size_t alignment, size_t size);
void free(void *p);
int abs(int x);
int rand(void);
void srand(unsigned int seed);
extern const char _ctype_[];    // a class for each character: 1 upper case, 2 lower case, 4 digit
#define islower(c) ((_ctype_ + 1)[(unsigned int) (c)] & 2)
#define isupper(c) ((_ctype_ + 1)[(unsigned int) (c)] & 1)
#define isalnum(c) ((_ctype_ + 1)[(unsigned int) (c)] & 7)
#define isspace(c) ((_ctype_ + 1)[(unsigned int) (c)] & 8)
#define toupper(c) ({ int __x = (c); islower(__x) ? __x - 'a' + 'A' : __x; })
#define tolower(c) ({ int __x = (c); isupper(__x) ? __x - 'A' + 'a' : __x; })
void exit(int status);
void __assert(const char *file, int line, const char *expression);    // what assert() calls
double sin(double x);
double cos(double x);
double tan(double x);
double sqrt(double x);
double floor(double x);
double ceil(double x);
float sinf(float x);
float cosf(float x);
float tanf(float x);
float sqrtf(float x);
float acosf(float x);
float atan2f(float y, float x);

// zlib 1.1, whose source isn't part of this project
int inflateInit2_(z_streamp stream, int windowBits, const char *version, int stream_size);
int inflate(z_streamp stream, int flush);
int inflateEnd(z_streamp stream);

// Sony kernel
int AddIntcHandler(int cause, int (*handler)(), int next);
int RemoveIntcHandler(int cause, int id);
int EnableIntc(int cause);
int DisableIntc(int cause);
int AddDmacHandler(int channel, int (*handler)(), int next);
int RemoveDmacHandler(int channel, int id);
int EnableDmac(int channel);
int DisableDmac(int channel);
int DIntr(void);
int EIntr(void);
int CreateSema(struct SemaParam *param);
int DeleteSema(int id);
int SignalSema(int id);
int WaitSema(int id);
int CreateThread(struct ThreadParam *param);
int DeleteThread(int id);
int StartThread(int id, void *arg);
int TerminateThread(int id);
int iTerminateThread(int id);
void ExitDeleteThread(void);
int ReferThreadStatus(int id, struct ThreadParam *status);
int ChangeThreadPriority(int id, int priority);
int RotateThreadReadyQueue(int priority);
int iRotateThreadReadyQueue(int priority);
int GetThreadId(void);
int SleepThread(void);
int WakeupThread(int id);
int iWakeupThread(int id);
int SuspendThread(int id);
int iSuspendThread(int id);
int ResumeThread(int id);
int SetAlarm(unsigned short lines, void (*handler)(), void *common);    // calls handler(id, time, common) after so many lines of the screen
int ReleaseAlarm(int id);
int iReleaseAlarm(int id);
void Exit(int status);
int GetMemorySize(void);    // in bytes
void ENTRYPOINT(void);    // where the program starts: Sony's crt0
// 3DO's functions for the processor. They are written in assembly, so they have no debug info
void *teCPU_GetGP(void);
void *teCPU_SetGP(void *gp);    // by its name it sets $gp, but its instruction for that stands behind its return
void *teCPU_RestoreGP(void);    // sets $gp for the program; returns what it was before
void tCPU_EnableIRQ(void);
void tCPU_DisableIRQ(void);
bool32 tCPU_IsIRQEnabled(void);
void tCPU_GetFPURegisters(uint32 *storage);    // 32 registers
void tCPU_SetFPURegisters(uint32 *storage);
extern int _gp;    // set by the linker; its address is a thread's $gp
extern int _end;    // set by the linker; its address is the end of the program
// More symbols that the linker sets, for the table of target_t.c. Several stand at each of its addresses; these are the ones whose names fit
extern char __libinit_obj[];    // the pointers to the library's modules
extern char __libinit_objend[];
extern char __libupd_obj[];    // the pointers to what the library calls for each frame
extern char __libupd_objend[];
extern char _stack_size[];    // its address is the size of the stack
extern char _fbss[];    // the variables without a value
// the programs of the vector unit, assembled outside of C
extern tVUCode_MicroProgram tgVUCode_DefaultMicroCode0;
extern tVUCode_MicroProgram tgVUCode_DefaultMicroCode1;
extern tVUCode_MicroProgram tgVUCode_DefaultMicroCode2;
extern tVUCode_MicroProgram tgVUCode_DefaultMicroCode3;
extern tSYSTEMFONT_FONT systemFont;    // the font of systemfont_t.c, assembled as well
// the end of an interrupt handler: waits for its writes and allows interrupts again
#define ExitHandler() __asm__ volatile("sync.l; ei")
// interrupts off, tried again until the status register shows it, and on. Macros of ours: the original has these instructions
// in the middle of its functions, and stat is recorded as a variable of theirs
#define DI() { \
    u_int stat; \
    do { \
        __asm__ volatile("di; sync.p; mfc0 %0, $12" : "=r" (stat)); \
    } while (stat & 0x10000); \
}
#define EI() __asm__ volatile("ei")
void FlushCache(int operation);

// Sony files, IOP and RPC
int sceOpen(const char *name, int flags, ...);
int sceClose(int fd);
int sceRead(int fd, void *buf, int size);
int sceWrite(int fd, const void *buf, int size);
int sceLseek(int fd, int offset, int where);
int sceFsReset(void);
void sceSifInitRpc(unsigned int mode);
unsigned int sceSifSetDma(sceSifDmaData *data, int n);
int sceSifDmaStat(unsigned int id);
unsigned int sceSifSendCmd(unsigned int command, void *packet, int size, void *from, void *to, int length);
int sceSifGetSreg(int number);
int sceSifRebootIop(const char *image);
int sceSifSyncIop(void);
int sceSifInitIopHeap(void);
void *sceSifAllocIopHeap(unsigned int size);
int sceSifFreeIopHeap(void *addr);
int sceSifLoadFileReset(void);
int sceSifLoadModule(const char *name, int args, const char *argp);

// Sony disc
int sceCdInit(int mode);
int sceCdInitEeCB(int priority, void *stack, int size);
int sceCdMmode(int media);
int sceCdDiskReady(int mode);
int sceCdGetDiskType(void);
int sceCdSearchFile(sceCdlFILE *file, const char *name);
int sceCdRead(unsigned int lbn, unsigned int sectors, void *buf, sceCdRMode *mode);
int sceCdSeek(unsigned int lbn);
int sceCdSync(int mode);
int sceCdGetError(void);
int sceCdBreak(void);
int sceCdPause(void);
int sceCdStop(void);
unsigned int sceCdGetReadPos(void);
sceCdlLOCCD *sceCdIntToPos(int lsn, sceCdlLOCCD *pos);
int sceCdPosToInt(sceCdlLOCCD *pos);
int sceCdReadClock(sceCdCLOCK *clock);
void *sceCdCallback(void (*function)());
int sceCdStInit(unsigned int bufmax, unsigned int bankmax, unsigned int iop_bufaddr);
int sceCdStStart(unsigned int lbn, sceCdRMode *mode);
int sceCdStStop(void);
int sceCdStRead(unsigned int sectors, unsigned int *buf, unsigned int mode, unsigned int *err);

// Sony graphics and DMA
// guess: the parameters' names
int sceDevFont(u_long128 *packet, int x, int y, int z, const char *text, int mode);
// the registers of timer 0, by their names in Sony's EE manual. The game lets it count the lines of the screen
#define T0_COUNT ((volatile u_int *) 0x10000000)
#define T0_MODE ((volatile u_int *) 0x10000010)
// registers of the DMA channels 1 (to the vector unit 1) and 2 (to the graphics chip), and of the units that take their data, by their names in Sony's
// EE manual
#define GIF_MODE ((volatile u_int *) 0x10003010)
#define GIF_STAT ((volatile u_int *) 0x10003020)
#define VIF1_STAT ((volatile u_int *) 0x10003C00)
#define VIF1_FBRST ((volatile u_int *) 0x10003C10)
#define VIF1_ERR ((volatile u_int *) 0x10003C20)
#define VIF1_MARK ((volatile u_int *) 0x10003C30)
#define D1_CHCR ((volatile u_int *) 0x10009000)
#define D1_QWC ((volatile u_int *) 0x10009020)
#define D1_TADR ((volatile u_int *) 0x10009030)
#define D2_CHCR ((volatile u_int *) 0x1000A000)
#define D2_QWC ((volatile u_int *) 0x1000A020)
#define D2_TADR ((volatile u_int *) 0x1000A030)
#define D_STAT ((volatile u_int *) 0x1000E010)
// registers of the graphics chip that the CPU reaches itself, by their names in Sony's GS manual
#define GS_PMODE ((volatile u_long *) 0x12000000)
#define GS_SMODE2 ((volatile u_long *) 0x12000020)
#define GS_DISPFB1 ((volatile u_long *) 0x12000070)
#define GS_DISPLAY1 ((volatile u_long *) 0x12000080)
#define GS_DISPFB2 ((volatile u_long *) 0x12000090)
#define GS_DISPLAY2 ((volatile u_long *) 0x120000A0)
#define GS_BGCOLOR ((volatile u_long *) 0x120000E0)
#define GS_CSR ((volatile u_long *) 0x12001000)
#define GS_SIGLBLID ((volatile u_long *) 0x12001080)
void sceGsResetGraph(short mode, short inter, short omode, short ffmode);
void sceGsResetPath(void);
unsigned long sceGsGetIMR(void);
unsigned long sceGsPutIMR(unsigned long imr);
unsigned long isceGsPutIMR(unsigned long imr);
int sceGsSyncPath(int mode, unsigned short timeout);
int sceGsSyncV(int mode);
void sceGsSetDefDBuff(sceGsDBuff *dp, short psm, short w, short h, short ztest, short zpsm, short clear);
int sceGsSwapDBuff(sceGsDBuff *dp, int id);
int sceGsSetDefDrawEnv(sceGsDrawEnv1 *draw, short psm, short w, short h, short ztest, short zpsm);
int sceGsPutDrawEnv(sceGifTag *giftag);
void sceGsSetDefDispEnv(sceGsDispEnv *disp, short psm, short w, short h, short dx, short dy);
int sceGsPutDispEnv(sceGsDispEnv *disp);
int sceGsSetHalfOffset(sceGsDrawEnv1 *draw, short centerx, short centery, short halfoff);
int sceGsSetDefLoadImage(sceGsLoadImage *lp, short dbp, short dbw, short dpsm, short x, short y, short w, short h);
int sceGsSetDefStoreImage(sceGsStoreImage *sp, short sbp, short sbw, short spsm, short x, short y, short w, short h);
int sceGsExecLoadImage(sceGsLoadImage *lp, u_long128 *srcaddr);
int sceGsExecStoreImage(sceGsStoreImage *sp, u_long128 *dstaddr);
sceDmaChan *sceDmaGetChan(int id);
int sceDmaReset(int mode);
void sceDmaSend(sceDmaChan *d, void *tag);
void sceDmaSendN(sceDmaChan *d, void *addr, int size);
void sceGifPkInit(sceGifPacket *packet, u_long128 *base);
void sceGifPkReset(sceGifPacket *packet);
void sceGifPkTerminate(sceGifPacket *packet);
unsigned int sceGifPkSize(sceGifPacket *packet);
void sceGifPkAddGsData(sceGifPacket *packet, unsigned long data);
void sceGifPkAddGsAD(sceGifPacket *packet, unsigned int address, unsigned long data);
void sceGifPkOpenGifTag(sceGifPacket *packet, u_long128 giftag);
void sceGifPkCloseGifTag(sceGifPacket *packet);
void sceGifPkCnt(sceGifPacket *packet, unsigned int word0, unsigned int word1, unsigned int flag);
void sceGifPkEnd(sceGifPacket *packet, unsigned int word0, unsigned int word1, unsigned int flag);
void sceGifPkRef(sceGifPacket *packet, u_long128 *addr, unsigned int size, unsigned int word0, unsigned int word1, unsigned int flag);
unsigned int *sceGifPkReserve(sceGifPacket *packet, unsigned int n);
int sceDevVif0Reset(void);
int sceDevVif1Reset(void);
int sceDevVif1Pause(int mode);
int sceDevVif1GetCnd(sceDevVif1Cnd *cnd);
int sceDevVu0Reset(void);
int sceDevVu1Reset(void);
int sceVpu0Reset(void);
void sceDevVu1PutTBit(int value);
int sceDevVu1Pause(void);
int sceDevVu1GetCnd(sceDevVu1Cnd *cnd);
unsigned int sceDevVu1GetTpc(void);
void SetGsCrt(short interlaced, short mode, short field);

// Sony vectors and matrices
void sceVu0Normalize(sceVu0FVECTOR v0, sceVu0FVECTOR v1);
void sceVu0OuterProduct(sceVu0FVECTOR v0, sceVu0FVECTOR v1, sceVu0FVECTOR v2);
void sceVu0ClampVector(sceVu0FVECTOR v0, sceVu0FVECTOR v1, float min, float max);
void sceVu0FTOI0Vector(sceVu0IVECTOR v0, sceVu0FVECTOR v1);
void sceVu0ApplyMatrix(sceVu0FVECTOR v0, sceVu0FMATRIX m, sceVu0FVECTOR v1);
void sceVu0MulVector(sceVu0FVECTOR v0, sceVu0FVECTOR v1, sceVu0FVECTOR v2);
void sceVu0MulMatrix(sceVu0FMATRIX m0, sceVu0FMATRIX m1, sceVu0FMATRIX m2);
void sceVu0UnitMatrix(sceVu0FMATRIX m);
void sceVu0RotMatrix(sceVu0FMATRIX m0, sceVu0FMATRIX m1, sceVu0FVECTOR rot);
void sceVu0TransMatrix(sceVu0FMATRIX m0, sceVu0FMATRIX m1, sceVu0FVECTOR tv);
void sceVu0RotTransPers(sceVu0IVECTOR v0, sceVu0FMATRIX m, sceVu0FVECTOR v1, int mode);
void sceVu0NormalLightMatrix(sceVu0FMATRIX m, sceVu0FVECTOR l0, sceVu0FVECTOR l1, sceVu0FVECTOR l2);
void sceVu0LightColorMatrix(sceVu0FMATRIX m, sceVu0FVECTOR c0, sceVu0FVECTOR c1, sceVu0FVECTOR c2, sceVu0FVECTOR a);
void sceVu0ViewScreenMatrix(sceVu0FMATRIX m, float scrz, float ax, float ay, float cx, float cy, float zmin, float zmax, float nearz, float farz);

// Sony memory card
int sceMcInit(void);
int sceMcSync(int mode, int *cmd, int *result);
int sceMcOpen(int port, int slot, const char *name, int mode);
int sceMcClose(int fd);
int sceMcRead(int fd, void *buf, int size);
int sceMcWrite(int fd, const void *buf, int size);
int sceMcMkdir(int port, int slot, const char *name);
int sceMcChdir(int port, int slot, const char *name, char *pwd);
int sceMcDelete(int port, int slot, const char *name);
int sceMcFormat(int port, int slot);
int sceMcGetInfo(int port, int slot, int *type, int *free, int *format);
int sceMcSeek(int fd, int offset, int mode);
int sceMcSetFileInfo(int port, int slot, const char *name, const char *info, unsigned int valid);
int sceMcGetDir(int port, int slot, const char *name, unsigned int mode, int maxent, sceMcTblGetDir *table);

// Sony movies
int sceMpegInit(void);
int sceMpegCreate(sceMpeg *mp, u_char *work, int size);
int sceMpegDelete(sceMpeg *mp);
int sceMpegReset(sceMpeg *mp);
int sceMpegIsEnd(sceMpeg *mp);
int sceMpegIsRefBuffEmpty(sceMpeg *mp);
int sceMpegGetPicture(sceMpeg *mp, sceIpuRGB32 *rgb32, int mbcount);
int sceMpegSetDecodeMode(sceMpeg *mp, int ni, int np, int nb);
int sceMpegDemuxPssRing(sceMpeg *mp, u_char *pss, int size, u_char *top, int ring_size);
sceMpegCallback sceMpegAddCallback(sceMpeg *mp, sceMpegCbType type, sceMpegCallback callback, void *anyData);
sceMpegCallback sceMpegAddStrCallback(sceMpeg *mp, sceMpegStrType type, int ch, sceMpegCallback callback, void *anyData);

// Sony pads, sound and fonts
int scePadInit(int mode);
int scePadPortOpen(int port, int slot, u_long128 *addr);
int scePadRead(int port, int slot, unsigned char *rdata);
int scePadGetState(int port, int slot);
int scePadGetReqState(int port, int slot);
int scePadInfoMode(int port, int slot, int term, int offs);
int scePadSetMainMode(int port, int slot, int offs, int lock);
int scePadInfoPressMode(int port, int slot);
int scePadEnterPressMode(int port, int slot);
int scePadExitPressMode(int port, int slot);
int scePadSetActAlign(int port, int slot, unsigned char *data);    // 6 bytes
int scePadSetActDirect(int port, int slot, unsigned char *data);
int sceMtapInit(void);
int sceMtapPortOpen(int port);
int sceMtapGetConnection(int port);
int sceSdRemoteInit(void);
int sceSdRemote(int mode, ...);

// Macros of ours, for expressions that repeat so exactly that there must have been one. The names aren't recorded. MIN and MAX compare with
// <= and >=, because functions match with these forms
#define MIN(a, b) ((a) <= (b) ? (a) : (b))
#define MAX(a, b) ((a) >= (b) ? (a) : (b))
#define SIGN(x) ((x) < 0 ? -1 : (x) > 0 ? 1 : 0)
#define ABS(x) ((x) > 0 ? (x) : -(x))
#define DEG2RAD(x) ((x) * 3.1415927f / 180.0f)
#define RAD2DEG(x) ((x) * 180.0f / 3.1415927f)
// A drawing command's length, its code, and the bit of the code that makes it half transparent. P_TAG is from Sony's libgpu.h of the first PlayStation, and
// so are the names of these macros. There they take a P_TAG pointer; here they take the command, whose P_TAG begins at tag.size
#define setlen(prim, length) (((P_TAG *) &(prim)->tag.size)->len = (length))
#define setcode(prim, number) (((P_TAG *) &(prim)->tag.size)->code = (number))
#define setSemiTrans(prim, on) \
    ((on) ? (((P_TAG *) &(prim)->tag.size)->code |= aERENDER_PRIM_CMD_CODE_SEMI_TRANS) \
          : (((P_TAG *) &(prim)->tag.size)->code &= ~aERENDER_PRIM_CMD_CODE_SEMI_TRANS))
// assert() with the line of the original, which our files don't have. A file that uses it defines ORIGINAL_FILE, its name as the original's __FILE__ gave it. Our name
#define assert_line(e, line) ((e) ? (void) 0 : __assert(ORIGINAL_FILE, line, #e))

// Copy a number of 2 or 4 bytes, byte by byte, from a place in a .zip file that needn't be aligned. Macros of ours: fileloader.c has the instructions
// for one number after the other on one line of the original, `lbu; sb` for each byte, and works out p again for each
#define READ16(x, p) (((uint8 *) &(x))[0] = (p)[0], ((uint8 *) &(x))[1] = (p)[1])
#define READ32(x, p) \
    (((uint8 *) &(x))[0] = (p)[0], ((uint8 *) &(x))[1] = (p)[1], ((uint8 *) &(x))[2] = (p)[2], ((uint8 *) &(x))[3] = (p)[3])

// The command that turns the flat pictures behind it: an axis with two vectors in the game's coordinates, where y is the height and 0x1000 is 1. The
// original has all of it on one line with a jump over a jump back, `do { } while (0)`, and that line's number in it, in 20 places of 10 files.
// ORIGINAL_FILE as for assert_line. Our name
#define setRotationAxis(prim, number, upX, upY, upZ, atX, atY, atZ) \
    do { \
        setcode(prim, aERENDER_PRIM_CMD_CODE_ROTATION_AXIS); \
        aRenderPrimCmd_Add(prim); \
        (prim)->file = ORIGINAL_FILE; \
        (prim)->line = (number); \
        (prim)->pPrimitive = NULL; \
        (prim)->pPrevPrimitive = NULL; \
        (prim)->vflLookUp.v[0] = (upX) / 4096.0f; \
        (prim)->vflLookUp.v[1] = (upZ) / 4096.0f; \
        (prim)->vflLookUp.v[2] = -((upY) / 4096.0f); \
        (prim)->vflLookAt.v[0] = (atX) / 4096.0f; \
        (prim)->vflLookAt.v[1] = (atZ) / 4096.0f; \
        (prim)->vflLookAt.v[2] = -((atY) / 4096.0f); \
    } while (0)

// A patch of a height field has 2 units on each side. PATCH_COORDS gives the number of the patch at a place, along x and y, and PATCH_PLACE the place where
// the patch with a number begins. Macros of ours: both assignments have one line number in the original, and the compiler keeps other code out of them and
// aligns what follows, as it does behind `do { } while (0)`
#define PATCH_COORDS(patchX, patchY, x, y) \
    do { \
        (patchX) = (x) * 0.5f; \
        (patchY) = (y) * 0.5f; \
    } while (0)
#define PATCH_PLACE(x, y, patchX, patchY) \
    do { \
        (x) = (patchX) * 2.0f; \
        (y) = (patchY) * 2.0f; \
    } while (0)

// Loads a rotation matrix into the graphics coprocessor of the first PlayStation, whose calls the game still uses. The name is that of Sony's inline_c.h,
// from memory: PipeScene has these ten instructions, and C can't give ctc2
#define gte_SetRotMatrix(r0) __asm__ volatile( \
    "lw $12, 0(%0);" \
    "lw $13, 4(%0);" \
    "ctc2 $12, $0;" \
    "ctc2 $13, $1;" \
    "lw $12, 8(%0);" \
    "lw $13, 12(%0);" \
    "lw $14, 16(%0);" \
    "ctc2 $12, $2;" \
    "ctc2 $13, $3;" \
    "ctc2 $14, $4" \
    : : "r" (r0) : "$12", "$13", "$14")

// Stops the program for a debugger. A macro of ours, for an instruction that C can't give: the original has it in the middle of its functions
#define BREAKPOINT() __asm__ volatile("break")

// Sony: printing, remote calls, drawing hardware, movies, packets
void scePrintf(const char *format, ...);
int sceSifBindRpc(sceSifClientData *client, unsigned int id, unsigned int mode);
int sceSifCallRpc(sceSifClientData *client, unsigned int function, unsigned int mode, void *send, int ssize, void *receive, int rsize, sceSifEndFunc end, void *end_param);
sceSifQueueData *sceSifSetRpcQueue(sceSifQueueData *queue, int key);
void sceSifRegisterRpc(sceSifServeData *serve, unsigned int id, sceSifRpcFunc function, void *buf, sceSifRpcFunc cancel, void *cancel_buf, sceSifQueueData *queue);
sceSifServeData *sceSifGetNextRequest(sceSifQueueData *queue);
void sceSifExecRequest(sceSifServeData *serve);
int sceCdTrayReq(int param, unsigned int *changed);
int sceMcUnformat(int port, int slot);
int sceDmaSync(sceDmaChan *d, int mode, int timeout);
void sceDevVu1PutDBit(int value);
void sceGsSetDefDBuffDc(sceGsDBuffDc *dp, short psm, short w, short h, short ztest, short zpsm, short clear);
int sceGsSwapDBuffDc(sceGsDBuffDc *dp, int id);
int sceGsSetDefTexEnv(sceGsTexEnv *tex, int flush, short tbp0, short tbw, short psm, short w, short h, short tfx, short cbp, short cpsm, short cld, short filter);
int sceIpuInit(void);
void sceIpuStopDMA(sceIpuDmaEnv *env);
void sceIpuRestartDMA(sceIpuDmaEnv *env);
int sceIpuSync(int mode, unsigned short timeout);
void sceVu0CameraMatrix(sceVu0FMATRIX m, sceVu0FVECTOR p, sceVu0FVECTOR zd, sceVu0FVECTOR yd);
void sceVu0RotMatrixX(sceVu0FMATRIX m0, sceVu0FMATRIX m1, float rx);
void sceVu0RotMatrixZ(sceVu0FMATRIX m0, sceVu0FMATRIX m1, float rz);
void sceGifPkAddGsDataN(sceGifPacket *packet, unsigned long *data, unsigned int n);
void sceVif1PkInit(sceVif1Packet *packet, u_long128 *base);
void sceVif1PkReset(sceVif1Packet *packet);
void sceVif1PkTerminate(sceVif1Packet *packet);
void sceVif1PkCnt(sceVif1Packet *packet, unsigned int flag);
void sceVif1PkEnd(sceVif1Packet *packet, unsigned int flag);
void sceVif1PkRef(sceVif1Packet *packet, void *data, unsigned int n, unsigned int code1, unsigned int code2, unsigned int flag);
void sceVif1PkAddCode(sceVif1Packet *packet, unsigned int code);
void sceVif1PkAddDataN(sceVif1Packet *packet, unsigned int *data, unsigned int n);
void sceVif1PkOpenDirectCode(sceVif1Packet *packet, int flag);
void sceVif1PkCloseDirectCode(sceVif1Packet *packet);
void sceVif1PkOpenUpkCode(sceVif1Packet *packet, unsigned int address, unsigned int command, unsigned int cl, unsigned int wl);
void sceVif1PkCloseUpkCode(sceVif1Packet *packet);
void sceVif1PkAddUpkData32(sceVif1Packet *packet, unsigned int data);
void sceVif1PkAddUpkData64(sceVif1Packet *packet, unsigned long data);
void sceVif1PkAddUpkData128(sceVif1Packet *packet, u_long128 data);
void sceVif1PkAddUpkData32N(sceVif1Packet *packet, unsigned int *data, unsigned int n);
void sceVif1PkAddUpkData128N(sceVif1Packet *packet, u_long128 *data, unsigned int n);
void sceVif1PkOpenGifTag(sceVif1Packet *packet, u_long128 giftag);
void sceVif1PkCloseGifTag(sceVif1Packet *packet);
void sceVif1PkAddGsData(sceVif1Packet *packet, unsigned long data);
void sceVif1PkAddGsAD(sceVif1Packet *packet, unsigned int address, unsigned long data);

// pad_t.c: a stick that is moved far enough counts as the arrow buttons. Our name. It takes the address, or a uint16 stays out of memory
#define PAD_EMULATE_DIGITAL(pRaw, x, y) { \
    if ((x) >= pm.emulateDisplacement) { \
        *(pRaw) |= tPAD_RIGHT; \
    } else if ((x) <= -pm.emulateDisplacement) { \
        *(pRaw) |= tPAD_LEFT; \
    } \
    if ((y) >= pm.emulateDisplacement) { \
        *(pRaw) |= tPAD_DOWN; \
    } else if ((y) <= -pm.emulateDisplacement) { \
        *(pRaw) |= tPAD_UP; \
    } \
}
// wait until the writes to memory are done. A macro of ours, for an instruction that C can't give
#define SYNC() __asm__ volatile("sync.l")

// The vector unit VU0 works out positions for the processor, with a matrix that stays in its registers vf16 to vf19 from one function to the next. Macros
// of ours, for instructions that C can't give: VU0_LOAD_MATRIX loads the matrix, VU0_CLEAR_TRANSLATION makes its fourth row 0, so that points are only
// turned, and VU0_TRANSFORM_POINTS multiplies n points of pSrc by it. The last one's form is the original's: with a label whose address is taken the
// compiler optimises no loop around it, and ({ }) with a label of its own leaves 4 bytes of the stack unused at each place. The original has both
#define VU0_LOAD_MATRIX(p) __asm__ volatile( \
    "lqc2       $vf16, 0x00(%0)\n" \
    "lqc2       $vf17, 0x10(%0)\n" \
    "lqc2       $vf18, 0x20(%0)\n" \
    "lqc2       $vf19, 0x30(%0)" \
    : : "r" (p))
#define VU0_CLEAR_TRANSLATION() __asm__ volatile("qmtc2 $0, $vf19")
#define VU0_TRANSFORM_POINTS(pDst, pSrc, n) ({ \
    __label__ loop; \
    __asm__ volatile( \
        "lqc2       $vf1, 0(%1)\n" \
        "addu       $12, %0, $0\n" \
        "addu       $13, %1, $0\n" \
        "addu       $14, %2, $0" \
        : : "r" (pDst), "r" (pSrc), "r" (n) : "$12", "$13", "$14"); \
loop: \
    __asm__ volatile( \
        "pref       0, 0x40($13)\n" \
        "vmulax.xyzw    ACC, $vf16, $vf1x\n" \
        "vmadday.xyzw   ACC, $vf17, $vf1y\n" \
        "vmaddaz.xyzw   ACC, $vf18, $vf1z\n" \
        "vmaddw.xyzw    $vf2, $vf19, $vf0w\n" \
        "lqc2       $vf1, 0x10($13)\n" \
        ".set       noreorder\n" \
        "addi       $14, $14, -1\n" \
        "addi       $13, $13, 0x10\n" \
        "addi       $12, $12, 0x10\n" \
        "bne        $0, $14, %0\n" \
        "sqc2       $vf2, -0x10($12)\n" \
        ".set       reorder" \
        : : "i" (&&loop) : "$12", "$13", "$14"); \
})

// ---------------------------------------------------------------- 3DO's macros
//
// The debug info has the variables of these macros, __return and __arg1 to __arg4, in a block of their own wherever one stands. They are inline
// assembly: the code has `sub`, which the compiler never writes, and the registers $8 to $10. The names of the macros aren't recorded. These are ours,
// after the table tSin16_Table and the functions tMatrix_ApplyRotateX and so on. A whole circle is 0x10000, and the table has the first quarter of
// the sine, 0x8000 for 1; the results have 0x10000 for 1, those in a matrix 0x1000.

// $9 = the sine of the angle in the register a. The load from the table could be `lhu $9, tSin16_Table($9)`, which the assembler takes apart into these
// three. But ours goes wrong there now and then and writes the third in place of the first, depending on where in the file it stands.
#define SIN16(a) \
    "andi    $8, " a ", 0x4000\n" \
    "andi    $9, " a ", 0x3FFF\n" \
    "beqz    $8, 1f\n" \
    "li      $8, 0x3FFF\n" \
    "sub     $9, $8, $9\n" \
    "1:\n" \
    "andi    $9, $9, 0x3FFE\n" \
    ".set    noat\n" \
    "lui     $1, %%hi(tSin16_Table)\n" \
    "addu    $1, $1, $9\n" \
    "lhu     $9, %%lo(tSin16_Table)($1)\n" \
    ".set    at\n" \
    "andi    $8, " a ", 0x8000\n" \
    "beqz    $8, 2f\n" \
    "neg     $9, $9\n" \
    "2:\n"

#define tSin16(a) ({ \
    tFIXED __return; \
    tANGLE __arg1 = (a); \
    __asm__ volatile (SIN16("%1") "sll     %0, $9, 1\n" : "=r" (__return) : "r" (__arg1) : "$8", "$9"); \
    __return; \
})
#define tCos16(a) ({ \
    tFIXED __return; \
    tANGLE __arg1 = (a); \
    __asm__ volatile ("addiu   $10, %1, 0x4000\n" SIN16("$10") "sll     %0, $9, 1\n" : "=r" (__return) : "r" (__arg1) : "$8", "$9", "$10"); \
    __return; \
})

#define tMatrix_RotateX(matrix, a) ({ \
    tMATRIX *__arg1 = (matrix); \
    tANGLE __arg2 = (a); \
    __asm__ volatile ( \
    "li      $8, 0x1000\n" \
    "sw      $8, 0(%0)\n" \
    "sw      $0, 4(%0)\n" \
    "sh      $0, 12(%0)\n" \
    "sw      $0, 20(%0)\n" \
    "sw      $0, 24(%0)\n" \
    "sw      $0, 28(%0)\n" \
    SIN16("%1") \
    "sll     $10, $9, 1\n" \
    "sra     $10, $10, 4\n" \
    "sh      $10, 14(%0)\n" \
    "neg     $10, $10\n" \
    "sh      $10, 10(%0)\n" \
    "addiu   $10, %1, 0x4000\n" \
    SIN16("$10") \
    "sll     $10, $9, 1\n" \
    "sra     $10, $10, 4\n" \
    "sh      $10, 8(%0)\n" \
    "sh      $10, 16(%0)\n" \
    : : "r" (__arg1), "r" (__arg2) : "$8", "$9", "$10"); \
})

#define tMatrix_RotateY(matrix, a) ({ \
    tMATRIX *__arg1 = (matrix); \
    tANGLE __arg2 = (a); \
    __asm__ volatile ( \
    "li      $8, 0x1000\n" \
    "sw      $8, 8(%0)\n" \
    "sh      $0, 2(%0)\n" \
    "sh      $0, 6(%0)\n" \
    "sh      $0, 14(%0)\n" \
    "sw      $0, 20(%0)\n" \
    "sw      $0, 24(%0)\n" \
    "sw      $0, 28(%0)\n" \
    SIN16("%1") \
    "sll     $10, $9, 1\n" \
    "sra     $10, $10, 4\n" \
    "sh      $10, 4(%0)\n" \
    "neg     $10, $10\n" \
    "sh      $10, 12(%0)\n" \
    "addiu   $10, %1, 0x4000\n" \
    SIN16("$10") \
    "sll     $10, $9, 1\n" \
    "sra     $10, $10, 4\n" \
    "sh      $10, 0(%0)\n" \
    "sh      $10, 16(%0)\n" \
    : : "r" (__arg1), "r" (__arg2) : "$8", "$9", "$10"); \
})
#define tMatrix_RotateZ(matrix, a) ({ \
    tMATRIX *__arg1 = (matrix); \
    tANGLE __arg2 = (a); \
    __asm__ volatile ( \
    "li      $8, 0x1000\n" \
    "sh      $8, 16(%0)\n" \
    "sh      $0, 4(%0)\n" \
    "sh      $0, 10(%0)\n" \
    "sw      $0, 12(%0)\n" \
    "sw      $0, 20(%0)\n" \
    "sw      $0, 24(%0)\n" \
    "sw      $0, 28(%0)\n" \
    SIN16("%1") \
    "sll     $10, $9, 1\n" \
    "sra     $10, $10, 4\n" \
    "sh      $10, 6(%0)\n" \
    "neg     $10, $10\n" \
    "sh      $10, 2(%0)\n" \
    "addiu   $10, %1, 0x4000\n" \
    SIN16("$10") \
    "sll     $10, $9, 1\n" \
    "sra     $10, $10, 4\n" \
    "sh      $10, 0(%0)\n" \
    "sh      $10, 8(%0)\n" \
    : : "r" (__arg1), "r" (__arg2) : "$8", "$9", "$10"); \
})
#define tMatrix_Identity(matrix) ({ \
    tMATRIX *__arg1 = (matrix); \
    __asm__ volatile ( \
    "li      $8, 0x1000\n" \
    "sw      $8, 0(%0)\n" \
    "sw      $0, 4(%0)\n" \
    "sw      $8, 8(%0)\n" \
    "sw      $0, 12(%0)\n" \
    "sw      $8, 16(%0)\n" \
    "sw      $0, 20(%0)\n" \
    "sw      $0, 24(%0)\n" \
    "sw      $0, 28(%0)\n" \
    : : "r" (__arg1) : "$8"); \
})
#define tMatrix_Scale(matrix, x, y, z) ({ \
    tMATRIX *__arg1 = (matrix); \
    tSCALE __arg2 = (x); \
    tSCALE __arg3 = (y); \
    tSCALE __arg4 = (z); \
    __asm__ volatile ( \
    "sw      %1, 0(%0)\n" \
    "sw      $0, 4(%0)\n" \
    "sw      %2, 8(%0)\n" \
    "sw      $0, 12(%0)\n" \
    "sw      %3, 16(%0)\n" \
    "sw      $0, 20(%0)\n" \
    "sw      $0, 24(%0)\n" \
    "sw      $0, 28(%0)\n" \
    : : "r" (__arg1), "r" (__arg2), "r" (__arg3), "r" (__arg4)); \
})

// The upper 16 bits of a random number
#define tRandom_Get16() ((uint16) (tRandom_Get32() >> 16))

// A random number from `from` to `to`
#define tRandom_Range(from, to) ((uint16) (((tRandom_Get16() * ((to) - (from) + 1)) >> 16) + (from)))

// The compiler's stdarg.h: each argument takes 8 bytes
#define va_start(ap, last) (ap = (va_list) __builtin_next_arg(last) - (__builtin_args_info(2) < 8 ? (8 - __builtin_args_info(2)) * 8 : 0))
#define va_end(ap) ((void) 0)
#define va_arg(ap, type) (*(type *) ((ap += 8) - 8))

#endif
