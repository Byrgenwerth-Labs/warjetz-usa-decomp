// rom.c -- builds the world out of the data of a level: tables of instances, each with a position and a
// woidel, the record that says what stands there

#include "common.h"
#include "romfile.h"
#include "math/ee/float_ti.h"
#include "psxcode/s4f12vect2d_inline.h"
#include "psxcode/s20f12vect2d_inline.h"
#include "psxcode/s20f12vect3d_inline.h"
#include "psxcode/s4f12_inline.h"
#include "psxcode/s20f12_inline.h"
#include "utility/global_inline.h"

/*
================
rom_CountStuffUp

Fills in the numbers of instances and models. Always 0
================
*/
int rom_CountStuffUp(WorldLoadInfoStruct *pWorldInfo)
{
    ROMSectionLoadInfoStruct *pSectionInfo;

    pSectionInfo = pWorldInfo->pROMSectionInfo;

    {
        ElfSetStruct *pRegion = pSectionInfo->pROMRegions;

        pWorldInfo->totalNumInstances = pRegion->numInstances;

        pWorldInfo->totalNumModels = pSectionInfo->numModels;
    }

    return 0;
}

/*
================
rom_AllocateWorld

Gets the memory for the world, in bytes
================
*/
void rom_AllocateWorld(int worldSize)
{
    gGame.pWorld = Allocate_InSet(worldSize);
}

bool isOpen = false;
tFILE file;

/*
================
Rom_LoadWorld

Makes the world of a level and adds everything that its instances stand for. pTableBuf is room for the two
tables of pointers into the data. Returns the size of the world's memory
================
*/
int Rom_LoadWorld(char **pROMSectionsToLoad, char *pTableBuf, int tableBufSize)
{
    WorldLoadInfoStruct *pWorldInfo;
    int i;    // unused in the original as well: the debug info lists it and the stack frame has room for it
    int worldSize;
    WorldStruct *pWorld;
    InstanceStruct *pInstances;
    void *pModels;
    char *pWorkBuf;

    // the tables stand one behind the other in the caller's buffer
    pWorldInfo = (WorldLoadInfoStruct *) pTableBuf;
    bzero(pWorldInfo, sizeof(WorldLoadInfoStruct));

    pWorldInfo->pROMSectionInfo = (ROMSectionLoadInfoStruct *) (pTableBuf + sizeof(WorldLoadInfoStruct));

    bzero(pWorldInfo->pROMSectionInfo, sizeof(ROMSectionLoadInfoStruct));

    {
        ElfLibraryStruct *pLibrary;
        ROMSectionLoadInfoStruct *pSectionInfo = pWorldInfo->pROMSectionInfo;

        pWorkBuf = pROMSectionsToLoad[0];
        pLibrary = (ElfLibraryStruct *) pWorkBuf;

        pSectionInfo->pROMSection = (ElfLevelStruct *) (pWorkBuf + pLibrary->sectionOffset);
        pSectionInfo->pROMRegions = (ElfSetStruct *) (pWorkBuf + pLibrary->setsLibOffset);
        pSectionInfo->pROMInstances = (ElfInstanceStruct *) (pWorkBuf + pLibrary->instancesLibOffset);
        pSectionInfo->pROMWoidels = pWorkBuf + pLibrary->woidelsLibOffset;
        pSectionInfo->pROMModels = (ElfModelStruct *) (pWorkBuf + pLibrary->modelsLibOffset);

        pSectionInfo->numInstances =
                (pLibrary->woidelsLibOffset - pLibrary->instancesLibOffset) / sizeof(ElfInstanceStruct);

        pSectionInfo->numModels = 0;
        pSectionInfo->firstModelOffset = 0;
    }

    rom_CountStuffUp(pWorldInfo);

    worldSize = pWorldInfo->totalNumInstances * sizeof(InstanceStruct) + sizeof(WorldStruct)
            + pWorldInfo->totalNumModels * 12 + 128;

    rom_AllocateWorld(worldSize);
    pWorld = gGame.pWorld;

    bzero(pWorld, worldSize);

    pWorld->worldLights.isValid = 0;
    World_PreLoadLights();

    // behind the world come the instances, and behind them the models, each at a multiple of 8
    pInstances = (InstanceStruct *) (((int) (pWorld + 1) + 7) & ~7);
    pModels = (void *) (((int) &pInstances[pWorldInfo->totalNumInstances] + 7) & ~7);

    pWorld->worldFlags = 0;

    pWorld->numInstances = 0;

    // guess: the level editor's units, 72 of which are 64 of the game's
    pWorld->bBox.xMin = pWorldInfo->pROMSectionInfo->pROMRegions[1].bBox.min.x * 64 / 72;
    pWorld->bBox.xMax = pWorldInfo->pROMSectionInfo->pROMRegions[1].bBox.max.x * 64 / 72;
    pWorld->bBox.zMin = pWorldInfo->pROMSectionInfo->pROMRegions[1].bBox.min.z * 64 / 72;
    pWorld->bBox.zMax = pWorldInfo->pROMSectionInfo->pROMRegions[1].bBox.max.z * 64 / 72;

    if (pWorld->bBox.xMax == pWorld->bBox.xMin) {
        pWorld->bBox.xMin = -12000;
        pWorld->bBox.zMin = -12000;
        pWorld->bBox.xMax = 12000;
        pWorld->bBox.zMax = 12000;
    }

    pWorld->numInstances = pWorldInfo->totalNumInstances;
    pWorld->pFirstInstance = pInstances;

    pWorldInfo->pWorld = pWorld;

    pWorldInfo->pModels = pModels;

    Collide_InitSystem();

    NavNode_Init();

    Behavior_Init();

    {
        ROMSectionLoadInfoStruct *pSectionInfo = pWorldInfo->pROMSectionInfo;

        {
            int instanceNum;
            ElfSetStruct *pRegion = pSectionInfo->pROMRegions;

            for (instanceNum = pRegion->firstInstanceOffset;
                    instanceNum < pRegion->firstInstanceOffset + pRegion->numInstances;
                    instanceNum++) {
                S20F12Vect3D pos;
                ElfInstanceStruct *pROMInstance = &pSectionInfo->pROMInstances[instanceNum];

                S20F12Vect3DBTP_FromS16BTExplicit(&pos, pROMInstance->position.x, pROMInstance->position.y,
                        pROMInstance->position.z);

                Woidel_AddWoidelToWorld(pSectionInfo->pROMWoidels + pROMInstance->woidelByteOffset, pWorldInfo, &pos,
                        pROMInstance->heading);
            }
        }
    }

    if (isOpen) {
        isOpen = tFile_Close(&file) ^ TRUE;
    }

    return worldSize;
}

/*
================
Rom_MarkEmitterEnumsForLoad

Marks the planes that the emitters of a level let out, so that their models are loaded
================
*/
void Rom_MarkEmitterEnumsForLoad(char *pBin)
{
    char *pWorkBuf = pBin;
    WorldLoadInfoStruct tableBuf;
    WorldLoadInfoStruct *pWorldInfo;

    pWorldInfo = &tableBuf;
    // BUG: 24 is the size of the structure, but this skips 24 structures. What follows is written far outside of
    // tableBuf
    pWorldInfo->pROMSectionInfo = (ROMSectionLoadInfoStruct *) (pWorldInfo + sizeof(WorldLoadInfoStruct));

    {
        ROMSectionLoadInfoStruct *pSectionInfo = pWorldInfo->pROMSectionInfo;
        ElfLibraryStruct *pLibrary = (ElfLibraryStruct *) pWorkBuf;

        pSectionInfo->pROMRegions = (ElfSetStruct *) (pWorkBuf + pLibrary->setsLibOffset);
        pSectionInfo->pROMInstances = (ElfInstanceStruct *) (pWorkBuf + pLibrary->instancesLibOffset);
        pSectionInfo->pROMWoidels = pWorkBuf + pLibrary->woidelsLibOffset;

        {
            int instanceNum;
            ElfSetStruct *pRegion = pSectionInfo->pROMRegions;

            for (instanceNum = pRegion->firstInstanceOffset;
                    instanceNum < pRegion->firstInstanceOffset + pRegion->numInstances;
                    instanceNum++) {
                ElfInstanceStruct *pROMInstance = &pSectionInfo->pROMInstances[instanceNum];

                Woidel_MarkEmitterEnumForLoad(pSectionInfo->pROMWoidels + pROMInstance->woidelByteOffset);
            }
        }
    }
}

/*
================
Rom_CheckForForcePosts

Looks for the models of the posts of the electric fences among the instances of a level
================
*/
void Rom_CheckForForcePosts(char *pBin)
{
    char *pWorkBuf = pBin;
    WorldLoadInfoStruct tableBuf;
    WorldLoadInfoStruct *pWorldInfo;

    pWorldInfo = &tableBuf;
    // BUG: 24 is the size of the structure, but this skips 24 structures. What follows is written far outside of
    // tableBuf
    pWorldInfo->pROMSectionInfo = (ROMSectionLoadInfoStruct *) (pWorldInfo + sizeof(WorldLoadInfoStruct));

    {
        ROMSectionLoadInfoStruct *pSectionInfo = pWorldInfo->pROMSectionInfo;
        ElfLibraryStruct *pLibrary = (ElfLibraryStruct *) pWorkBuf;

        pSectionInfo->pROMRegions = (ElfSetStruct *) (pWorkBuf + pLibrary->setsLibOffset);
        pSectionInfo->pROMInstances = (ElfInstanceStruct *) (pWorkBuf + pLibrary->instancesLibOffset);
        pSectionInfo->pROMWoidels = pWorkBuf + pLibrary->woidelsLibOffset;

        {
            int instanceNum;
            ElfSetStruct *pRegion = pSectionInfo->pROMRegions;

            for (instanceNum = pRegion->firstInstanceOffset;
                    instanceNum < pRegion->firstInstanceOffset + pRegion->numInstances;
                    instanceNum++) {
                ElfInstanceStruct *pROMInstance = &pSectionInfo->pROMInstances[instanceNum];

                SquiggleWall_CheckForForcePostModelWoidel(pSectionInfo->pROMWoidels + pROMInstance->woidelByteOffset);
            }
        }
    }
}
