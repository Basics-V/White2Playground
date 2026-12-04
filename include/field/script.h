#include "swantypes.h"

#include "field/fieldmap.h"

// Typedefs
STRUCT_DECLARE(ScriptVM)
STRUCT_DECLARE(ScriptVMSetup)
STRUCT_DECLARE(FieldScriptEnv)
STRUCT_DECLARE(FieldScriptSetup)
STRUCT_DECLARE(ScriptWork)
typedef int (ScriptFunc)(ScriptVM*, FieldScriptEnv*);
typedef ScriptFunc* ScriptCall;
typedef bool (*VMNativeCallback)(ScriptVM*, FieldScriptEnv*);

// Structures
struct ScriptVMSetup {
    u16 StackCapacity;
    u16 VMVarCount;
    ScriptCall* CommandSet;
    u32 CommandSetSize;
    ScriptCall* CommandSetOverlay;
    u32 CommandSetOverlaySize;
    u32 OverlayCommandSetStart;
};
struct FieldScriptSetup {
    u16 zoneID;
    u16 scriptID;
    int cmdFeatureSetLevel;
    b32 isReducedFeatureSet;
    ScriptWork* workEnv;
};

// Methods
C_DECL_BEGIN

FieldScriptEnv* CreateFieldScriptEnv(FieldScriptSetup*, HeapID);
ScriptVM* VM_Create(HeapID, ScriptVMSetup*);
ScriptCall* GetCurrentScrPluginTable(GameData*);
u32 GetCurrentScrPluginCmdCount(GameData*);
ScriptVM* EventScriptCall_Start(GameEvent*, u16, FieldActor*, void*, HeapID);
ScriptWork* FieldScriptEnv_GetScriptWork(FieldScriptEnv*);
u16 ScriptReadAny(ScriptVM*, FieldScriptEnv*);
u16* ScriptReadVar(ScriptVM*, FieldScriptEnv*);
HeapID FieldScriptEnv_GetHeapID(FieldScriptEnv*);
GameData* FieldScriptEnv_GetGameData(FieldScriptEnv*);
GameSystem* FieldScriptEnv_GetGameSystem(FieldScriptEnv*);
void VM_SetNativeCallback(ScriptVM*, VMNativeCallback);
void VM_StackPush(ScriptVM*, u32);
u32 VM_StackPop(ScriptVM*);

C_DECL_END
