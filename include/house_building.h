#ifndef GUARD_HOUSE_BUILDING_H
#define GUARD_HOUSE_BUILDING_H

#include "gba/types.h"

#define HOUSE_PROPERTY_COUNT 3
#define HOUSE_LAYOUT_CAPACITY 12
#define HOUSE_MATERIAL_LIMIT 999
#define HOUSE_BUY_PRICE 50000
#define HOUSE_STAGE_2_PRICE 50000
#define HOUSE_STAGE_3_PRICE 100000
#define HOUSE_DAY_CARE_PRICE 20000
#define HOUSE_MAX_STAGE 3

enum HouseMaterial
{
    HOUSE_WOOD,
    HOUSE_STONE,
    HOUSE_FIBRE,
    HOUSE_MATERIAL_COUNT,
};

enum HouseZone
{
    HOUSE_YARD,
    HOUSE_INTERIOR,
    HOUSE_ZONE_COUNT,
};

// Values are persisted. Append new kinds and migrate stock when the layout changes.
enum HousePieceKind
{
    HOUSE_NONE,
    HOUSE_FENCE,
    HOUSE_TREE,
    HOUSE_BERRY_PLOT,
    HOUSE_CHAIR,
    HOUSE_PLANT,
    HOUSE_KIND_COUNT,
};

struct HouseRecipe
{
    u8 materials[HOUSE_MATERIAL_COUNT];
    u8 oranBerries;
};

struct HousePiece
{
    u8 kind;
    u8 x;
    u8 y;
} PACKED;

struct HouseProperty
{
    u8 stage;
    u8 stored[HOUSE_KIND_COUNT];
    struct HousePiece layout[HOUSE_ZONE_COUNT][HOUSE_LAYOUT_CAPACITY];
};

struct HouseBuildingSave
{
    u32 magic;
    u16 materials[HOUSE_MATERIAL_COUNT];
    struct HouseProperty properties[HOUSE_PROPERTY_COUNT];
    // Older saves store the farm's FALSE/TRUE here, already matching bit zero.
    u8 sendaiFacilities;
};

bool32 HouseFarm_IsOpen(void);
u16 HouseFarm_GetStatus(void);
u16 HouseFarm_TryOpen(void);
bool32 HouseDayCare_IsBuilt(void);
u16 HouseDayCare_GetStatus(void);
u16 HouseDayCare_TryBuild(void);

u8 House_GetStage(u8 property);
u32 House_GetUpgradePrice(u8 property);
bool8 House_TryBuy(u8 property);
bool8 House_TryUpgrade(u8 property);
u16 House_GetMaterial(u8 material);
u16 House_AddMaterial(u8 material, u16 count);
const struct HouseRecipe *House_GetRecipe(u8 kind);
u8 House_GetStored(u8 property, u8 kind);
bool8 House_TryCraft(u8 property, u8 kind);
bool8 House_IsAllowedInZone(u8 kind, u8 zone);
const struct HousePiece *House_GetPiece(u8 property, u8 zone, u8 slot);
bool8 House_TryPlace(u8 property, u8 zone, u8 kind, u8 x, u8 y);
bool8 House_TryMove(u8 property, u8 zone, u8 slot, u8 x, u8 y);
bool8 House_TryStore(u8 property, u8 zone, u8 slot);
u8 House_GetBerryStage(u8 property);
u16 House_GetPlantedBerryItem(u8 property);
bool8 House_TryPlantBerry(u8 property, u16 itemId);
u8 House_TryHarvestBerries(u8 property);

#endif
