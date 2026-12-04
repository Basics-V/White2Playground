#include "MODS.h"

#include "swantypes.h"
#include "nds/mem.h"
#include "save/savecontrol.h"

#include "FileHandler.h"
#include "Util.h"

// Methods
u16 getCRC16(u8* data, u32 size);
void* getCGearSkinDataBlkAddress(SaveControl*);
void loadExtraSaveBlkToPtr(SaveControl*, int blockNum, HeapID, void* ptr, u32 size);
void CGear_SetSkinCRC(void* cSkinBlk, u16 skinCRC);
void GameData_QueueExtraSave(GameData*, int blockNum);
int GameData_ExecExtraSave(GameData*, int blockNum);
void freeIntermediateSaveExtraBlksAfterLoad2(SaveControl*, int blockNum);
void CGear_SetSkinDisplay(void* cSkinBlk, bool toggle);

#ifdef CGEAR_SKIN_SCRIPT
#include "CGearSkin.h"

u32 VM_StackPeek(ScriptVM* vm) {
    u32 ret = VM_StackPop(vm);
    VM_StackPush(vm, ret);
    return ret;
}

// Callback procedure
bool CGear_UpdateBackgroundSkin(ScriptVM* vm, FieldScriptEnv* env) {
    CGearSkinTask* skinTask = (CGearSkinTask*)VM_StackPeek(vm);
    switch (skinTask->state) {
        case 0: {
            u32 skinSize = GetFileSize(skinTask->filePath);
            if (skinSize != 0x2600) {
                skinTask->state = -1;
                break;
            }

            u8* skinData = (u8*)GFL_HeapAllocate(skinTask->heapID, skinSize, 0, __FILE__, __LINE__);
            ReadDataFromFile(skinTask->filePath, skinSize, skinData, 0);

            // Calculate the CRC from the data
            u16 skinCRC = getCRC16(skinData, 0x2600);

            // Allocate the CGear skin data save struct
            void* cGearSkinData = GFL_HeapAllocate(skinTask->heapID, 0x2800, 0, __FILE__, __LINE__);
            skinTask->cGearSkinData = cGearSkinData;

            // Load the extra save block to the cGearSkinData
            loadExtraSaveBlkToPtr(skinTask->savCtrl, 4, skinTask->heapID, cGearSkinData, 0x2800);

            // Copy and free the data object
            sys_memcpy(skinData, cGearSkinData, 0x2600);
            GFL_HeapFree(skinData);

            // Set the checksum
            CGear_SetSkinCRC(getCGearSkinDataBlkAddress(skinTask->savCtrl), skinCRC);

            // Queue the saving process
            GameData_QueueExtraSave(skinTask->gameData, 4);

            // Progress the state
            skinTask->state++;
            break;
        }
        case 1: {
            if (GameData_ExecExtraSave(skinTask->gameData, 4) == 2) {
                // Free the extra save block after save has finished writing
                freeIntermediateSaveExtraBlksAfterLoad2(skinTask->savCtrl, 4);

                // Make the CGear skin display visible
                CGear_SetSkinDisplay(getCGearSkinDataBlkAddress(skinTask->savCtrl), true);

                // Progress the state
                skinTask->state++;
            }
            break;
        }
        default: {
            if (skinTask->cGearSkinData != NULL)
                GFL_HeapFree(skinTask->cGearSkinData);
            GFL_HeapFree(skinTask);
            VM_StackPop(vm);
            return true;
        }
    }
    return false;
}

void CGear_SetDisplayMode(bool toggle) {
    CGear_SetSkinDisplay(getCGearSkinDataBlkAddress(SaveControl_GetInstance()), toggle);
}

#endif
