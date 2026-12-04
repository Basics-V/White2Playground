#include "MODS.h"

#include "swantypes.h"
#include "gfl/core/gfl_tcb.h"

#ifdef CGEAR_SKIN_SCRIPT

STRUCT_DECLARE(CGearSkinTask)
struct CGearSkinTask {
    GameData* gameData;
    SaveControl* savCtrl;
    const char* filePath;
    void* cGearSkinData;
    HeapID heapID;
    u8 state;
};

// skinNum = index in this array
static const char* CGearSkinPaths[] = {
    "White2Playground/CGearSkins/firewatch.cgb",
    "White2Playground/CGearSkins/rdr2_firewatch.cgb",
    "White2Playground/CGearSkins/real-estate.cgb",
    "White2Playground/CGearSkins/rayquaza.cgb",
};

C_DECL_BEGIN

bool CGear_UpdateBackgroundSkin(ScriptVM*, FieldScriptEnv*);
void CGear_SetDisplayMode(bool);

C_DECL_END

#endif
