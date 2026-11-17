#include "MODS.h"
#include "swantypes.h"
#include "gfl/core/gfl_heap.h"
#include "gfl/fs/gfl_archive.h"

typedef struct {
    HeapID heapID;
    u8 unk1[0xd6];
    u32 moveCategories[3];
    u8 unk2[0x4c];
    u32 typeFields[17];
    // ...
} StatusScreenSys;

#define NCGR_IDX 182
#define NCLR_IDX 183

#define MOVE_TYPE 12 // Not necessary for implementation - simply for testing with type icons (this is the electric type icon)

u32 PML_MoveGetParam(u32, u32);
u32 PML_MoveGetParamCore(u8*, u32);
u32 PML_MoveGetCategory(u32);

u8 GetPokemonTypeIconDatID(u8);
u8 GetPokemonTypeIconPalette(u8);
u8 GetPokemonTypeIconPaletteFile();
u8 GetMoveCategoryIconPalette(u8);

u32 GFL_CreateCellObject(ArcTool* arcTool, u32 datID, b32, u32 level, HeapID heapID);
u32 GFL_UploadCellPaletteResource(ArcTool* arcTool, u32 datID, u32 level, u32 vramDest, HeapID heapID);
u32 GFL_UploadCellPaletteResourceParams(ArcTool* arcTool, u32 datID, u32 level, u32 vramDest, u16 pltOffset, u16 pltCount, HeapID heapID);
void GFL_LoadCellObject(u32 index, void *cellObj);
void GFL_FreeCellObject(u32 index);
void GFL_FreeCellPaletteResource(u32 index);

void StatusScreenSys_FreeGraphic(StatusScreenSys*);

#ifdef EXPAND_MOVE_CATEGORY_ICON
static u32 moveCellObject = -1;
static u32 moveCellPalette = -1;
static u8  moveCellPaletteOffset = -1;

u32 THUMB_BRANCH_LINK_PokeSummary_LoadGraphics_0x3b2(ArcTool* arcTool, u32 datID, b32 flag, u32 level, HeapID heapID) {
    moveCellObject = GFL_CreateCellObject(arcTool, GetPokemonTypeIconDatID(MOVE_TYPE), flag, level, heapID);
    // 0x200 is free(?) space in the VRAM after other palette uploads, 0 and 3 are the defaults from loading the normal type icon palette.
    moveCellPalette = GFL_UploadCellPaletteResourceParams(arcTool, GetPokemonTypeIconPaletteFile(), level, 0x200, 0, 3, heapID);
    moveCellPaletteOffset = GetPokemonTypeIconPalette(MOVE_TYPE);

    return GFL_CreateCellObject(arcTool, datID, flag, level, heapID);
}

void THUMB_BRANCH_LINK_StatusScreenSys_CreateMoveInfo_0x96(u32 moveID, void* cellObject, StatusScreenSys* statScrnSys) {
    u32 moveCategory = PML_MoveGetCategory(moveID);
    u32 resolvedID = statScrnSys->moveCategories[moveCategory];
    if (PML_MoveGetParam(moveID, 14))
        resolvedID = moveCellObject;
    GFL_LoadCellObject(resolvedID, cellObject);
}

u8 THUMB_BRANCH_LINK_StatusScreenSys_CreateMoveInfo_0xac(u32 moveID) {
    u32 moveCategory = PML_MoveGetCategory(moveID);
    if (PML_MoveGetParam(moveID, 14))
        return moveCellPaletteOffset;
    return GetMoveCategoryIconPalette(moveCategory);
}

void THUMB_BRANCH_LINK_StatusScreen_End_0x1e(StatusScreenSys* statScrnSys) {
    if (moveCellObject != -1) {
        GFL_FreeCellObject(moveCellObject);
        moveCellObject = -1;
    }
    if (moveCellPalette != -1) {
        GFL_FreeCellPaletteResource(moveCellPalette);
        moveCellPalette = -1;
    }
    StatusScreenSys_FreeGraphic(statScrnSys);
}

// Debug function for testing w/o having to replace move params
u32 THUMB_BRANCH_LINK_PML_MoveGetParam_0x7e(u8* data, u32 param) {
    if (param == 14)
        return PML_MoveGetParamCore(data, 2) == 1; // Return true if it's a physical attack
    return PML_MoveGetParamCore(data, param);
}

#endif
