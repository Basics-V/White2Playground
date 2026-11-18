#include "MODS.h"
#include "swantypes.h"
#include "gfl/core/gfl_heap.h"
#include "gfl/fs/gfl_archive.h"

STRUCT_DECLARE(StatusScreenSys)
STRUCT_DECLARE(MoveStatusScreenSys)
STRUCT_DECLARE(CellSetupData)
STRUCT_DECLARE(CellObject)
STRUCT_DECLARE(CellResource)
STRUCT_DECLARE(CellPosition)

struct StatusScreenSys {
    HeapID heapID;
    u8 unk1[0x36];

    b32 isEgg;
    u32 happiness;
    u8 unk2[0x50];

    MoveStatusScreenSys* moveStatusScreenSys;
    u8 unk3[0x14];

    u32 moveTypePalette;
    u8 unk4[0x2c];

    u32 moveCategories[3];
    u8 unk5[0x28];

    u32 moveTypeAnim;
    u8 unk6[0x20];

    u32 typeFields[17];
    void* cellWork;
    // ...
};

struct MoveStatusScreenSys {
    u8 unk1[0x94];
    CellObject* moveCategoryCell;
    // ...
};

struct CellPosition {
    s16 x, y;
};

struct CellSetupData {
    CellPosition position;
    u16 unk1;
    u8 unk2;
    u8 unk3;
};

struct CellResource {
    u8 unk1[0x20];
};

#define NCGR_IDX 182
#define PLT_IDX  2

u32 PML_MoveGetParam(u32, u32);
u32 PML_MoveGetParamCore(u8*, u32);
u32 PML_MoveGetCategory(u32);
b32 getMoveFlag(u32, u32);

u8 GetPokemonTypeIconDatID(u8);
u8 GetPokemonTypeIconPalette(u8);
u8 GetPokemonTypeIconPaletteFile();
u8 GetMoveCategoryIconPalette(u8);

u32 GFL_UploadCellResource(ArcTool* arcTool, u32 datID, b32, u32 level, HeapID heapID);
u32 GFL_UploadCellPaletteResource(ArcTool* arcTool, u32 datID, u32 level, u32 vramDest, HeapID heapID);
u32 GFL_UploadCellPaletteResourceParams(ArcTool* arcTool, u32 datID, u32 level, u32 vramDest, u16 pltOffset, u16 pltCount, HeapID heapID);
CellObject* GFL_InitCellObject(void* cellWork, u32 cellIdx, u32 pltIdx, u32 animIdx, CellSetupData* cellSetupData, u16, HeapID heapID);
void GFL_LoadCellResource(u32 resourceIdx, CellResource* cellResource);
void GFL_SetCellResource(CellObject* cellObj, CellResource* cellResource);
void GFL_SetCellPaletteOffset(CellObject* cellObj, u32 pltIdx, u32);
void GFL_FreeCellObject(CellObject* cellObj);
void GFL_FreeCellResource(u32 resourceIdx);
void GFL_FreeCellPaletteResource(u32 paletteIdx);
void GFL_SetCellDrawStatus(CellObject* cellObj, b32 status);
void GFL_SetCellDrawPos(CellObject* cellObj, CellPosition* pos, u16 level);

void StatusScreen_LoadMoveCells(StatusScreenSys*, MoveStatusScreenSys*);
void StatusScreen_FreeMoveCells(StatusScreenSys*, MoveStatusScreenSys*);
void StatusScreen_FreeGraphic(StatusScreenSys*);

#ifdef EXPAND_MOVE_CATEGORY_ICON
#include "Util.h"

static u32 categoryCellResource = -1;
static u8  categoryCellPaletteOffset = -1;
static CellObject* dualCategoryCellObject = NULL;
static b32 drawDualCategory = false;

/*
    Creates
*/

void THUMB_BRANCH_LINK_StatusScreen_LoadCells_0x1b2(StatusScreenSys* statScrnSys, MoveStatusScreenSys* mvStatScrnSys) {
    CellSetupData cellSetupData;
    cellSetupData.position.x = 0xC0;
    cellSetupData.position.y = 0x38;
    cellSetupData.unk2 = 10;
    cellSetupData.unk3 = 1;
    cellSetupData.unk1 = 0;

    dualCategoryCellObject = GFL_InitCellObject(statScrnSys->cellWork, statScrnSys->moveCategories[0],
        statScrnSys->moveTypePalette, statScrnSys->moveTypeAnim, &cellSetupData,
        1, statScrnSys->heapID);
    GFL_SetCellDrawStatus(dualCategoryCellObject, false);

    StatusScreen_LoadMoveCells(statScrnSys, mvStatScrnSys);
}

u32 THUMB_BRANCH_LINK_PokeSummary_LoadGraphics_0x3b2(ArcTool* arcTool, u32 datID, b32 flag, u32 level, HeapID heapID) {
    categoryCellResource = GFL_UploadCellResource(arcTool, NCGR_IDX, flag, level, heapID);
    categoryCellPaletteOffset = PLT_IDX;

    return GFL_UploadCellResource(arcTool, datID, flag, level, heapID);
}

void THUMB_BRANCH_LINK_StatusScreen_CreateMoveInfo_0x96(u32 moveID, CellResource* cellResource, StatusScreenSys* statScrnSys) {
    u32 moveCategory = PML_MoveGetCategory(moveID);
    u32 resolvedID = statScrnSys->moveCategories[moveCategory];
    if (getMoveFlag(moveID, 14)) {
        drawDualCategory = PML_MoveGetParam(moveID, 5) > 0 && dualCategoryCellObject != NULL;
        if (drawDualCategory) {
            CellResource resource;
            GFL_LoadCellResource(resolvedID, &resource);
            GFL_SetCellResource(dualCategoryCellObject, &resource);
            GFL_SetCellPaletteOffset(dualCategoryCellObject, GetMoveCategoryIconPalette(moveCategory), 1);

            // Push default to left
            GFL_SetCellDrawPos(statScrnSys->moveStatusScreenSys->moveCategoryCell,
                &(CellPosition){
                    .x = 0xA0,
                    .y = 0x38
                },
                1
            );
        }
        resolvedID = categoryCellResource;
    } else {
        drawDualCategory = false;

        // Restore cell position
        GFL_SetCellDrawPos(statScrnSys->moveStatusScreenSys->moveCategoryCell,
            &(CellPosition){
                .x = 0xAC,
                .y = 0x38
            },
            1
        );
    }
    GFL_LoadCellResource(resolvedID, cellResource);
}

u8 THUMB_BRANCH_LINK_StatusScreen_CreateMoveInfo_0xac(u32 moveID) {
    u32 moveCategory = PML_MoveGetCategory(moveID);
    if (getMoveFlag(moveID, 14) && categoryCellPaletteOffset != -1)
        return categoryCellPaletteOffset;
    return GetMoveCategoryIconPalette(moveCategory);
}

/*
    Updates
*/
void GeneralizedCategoryStatusUpdate(CellObject* cellObj, b32 status) {
    if (dualCategoryCellObject != NULL)
        GFL_SetCellDrawStatus(dualCategoryCellObject, status && drawDualCategory);
    GFL_SetCellDrawStatus(cellObj, status);
}

void THUMB_BRANCH_LINK_StatusScreen_ClearMovePage_0x74(CellObject* cellObj, b32 status) {
    GeneralizedCategoryStatusUpdate(cellObj, status);
}
void THUMB_BRANCH_LINK_StatusScreen_ClearMovePage2_0x74(CellObject* cellObj, b32 status) {
    GeneralizedCategoryStatusUpdate(cellObj, status);
}
void THUMB_BRANCH_LINK_StatusScreen_DrawMoveInfo_0x98(CellObject* cellObj, b32 status) {
    GeneralizedCategoryStatusUpdate(cellObj, status);
}
void THUMB_BRANCH_LINK_StatusScreen_DrawMoveInfoPre_0x86(CellObject* cellObj, b32 status) {
    GeneralizedCategoryStatusUpdate(cellObj, status);
}

/*
    Frees
*/

void THUMB_BRANCH_LINK_StatusScreen_FreeCells_0x16(StatusScreenSys* statScrnSys, MoveStatusScreenSys* mvStatScrnSys) {
    if (dualCategoryCellObject != NULL) {
        GFL_FreeCellObject(dualCategoryCellObject);
        dualCategoryCellObject = NULL;
    }
    StatusScreen_FreeMoveCells(statScrnSys, mvStatScrnSys);
}

void THUMB_BRANCH_LINK_StatusScreen_End_0x1e(StatusScreenSys* statScrnSys) {
    if (categoryCellResource != -1) {
        GFL_FreeCellResource(categoryCellResource);
        categoryCellResource = -1;
        categoryCellPaletteOffset = -1;
        drawDualCategory = false;
    }
    StatusScreen_FreeGraphic(statScrnSys);
}

#endif
