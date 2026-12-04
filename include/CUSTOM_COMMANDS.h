#pragma once
#include "MODS.h"

#include "swantypes.h"
#include "field/script.h"

#ifdef CUSTOM_COMMANDS

static u16 customCommandSetScriptIDs[] = {
    #ifdef CGEAR_SKIN_SCRIPT
    CGEARSKIN_SCR_main,
    #endif
};

extern ScriptCall ExtendedCommandSet[];

#endif
