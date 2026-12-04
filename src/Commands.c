#include "MODS.h"

#include "swantypes.h"
#include "data/heapid_def.h"
#include "field/script.h"
#include "field/field_tcb.h"
#include "save/savecontrol.h"

#ifdef CUSTOM_COMMANDS

#ifdef CGEAR_SKIN_SCRIPT
#include "Util.h"
#include "CGearSkin.h"

int SetCGearSkin(ScriptVM* vm, FieldScriptEnv* env) {
    // Fetch skin number from arguments
    u16 skinNum = ScriptReadAny(vm, env);

    // Guard against invalid skin numbers
    if (skinNum >= NELEMS(CGearSkinPaths)) return 0;

    HeapID heapID = FieldScriptEnv_GetHeapID(env);

    // Create and fill out task data (naming convention from failed TCB attempt)
    CGearSkinTask* skinTask = (CGearSkinTask*)GFL_HeapAllocate(heapID, sizeof(CGearSkinTask), 0, __FILE__, __LINE__);
    skinTask->heapID = heapID;
    skinTask->gameData = FieldScriptEnv_GetGameData(env);
    skinTask->savCtrl = SaveControl_GetInstance();
    skinTask->filePath = CGearSkinPaths[skinNum];
    skinTask->cGearSkinData = NULL;
    skinTask->state = 0;

    // Push the work to the stack
    VM_StackPush(vm, (u32)skinTask);

    // Set our callback
    VM_SetNativeCallback(vm, CGear_UpdateBackgroundSkin);

    return 1;
}

int SetCGearSkinDisplay(ScriptVM* vm, FieldScriptEnv* env) {
    // Fetch toggle from arguments
    u16 toggle = ScriptReadAny(vm, env);

    // Set the display mode
    CGear_SetDisplayMode(toggle == 1);

    return 0;
}

#endif

// Add commands to set
ScriptCall ExtendedCommandSet[] = {
    #ifdef CGEAR_SKIN_SCRIPT
    SetCGearSkin,        // 1000
    SetCGearSkinDisplay, // 1001
    #else
    NULL, // Placeholder for 1000
    NULL, // Placeholder for 1001
    #endif
    NULL // Sentinel - don't remove!!
};

#endif
