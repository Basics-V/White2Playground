#include "MODS.h"

#include "swantypes.h"
#include "field/script.h"

#ifdef CUSTOM_COMMANDS
#include "Util.h"
#include "CUSTOM_COMMANDS.h"

// Globals
static bool useExtendedCommandSet = false;

FieldScriptEnv* THUMB_BRANCH_LINK_FieldScript_CreateVM_0x2a(FieldScriptSetup* envSetup, HeapID heapID) {
    useExtendedCommandSet = false;
    for (u32 i = 0; i < NELEMS(customCommandSetScriptIDs); i++)
        if (customCommandSetScriptIDs[i] == envSetup->scriptID)
            useExtendedCommandSet = true;

    return CreateFieldScriptEnv(envSetup, heapID);
}

ScriptVM* THUMB_BRANCH_LINK_FieldScript_CreateVM_0x68(HeapID heapID, ScriptVMSetup* vmSetup) {
    if (useExtendedCommandSet) {
        u32 size = 0;
        for (ScriptCall* i = (ScriptCall*)ExtendedCommandSet; *i != NULL; i++)
            size++;

        vmSetup->CommandSetOverlay = (ScriptCall*)ExtendedCommandSet;
        vmSetup->CommandSetOverlaySize = size;
    }
    return VM_Create(heapID, vmSetup);
}

#endif
