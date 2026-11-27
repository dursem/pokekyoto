#include "global.h"
#include "berry.h"
#include "house_building.h"
#include "house_plot.h"
#include "item.h"
#include "money.h"

#define HOUSE_SAVE_MAGIC 0x31425348 // "HSB1" in the unused tail of Kyoto SaveBlock3.
#define HOUSE_STOCK_LIMIT 99

enum
{
    SENDAI_BERRY_FARM = 1 << 0,
    SENDAI_DAY_CARE = 1 << 1,
};

STATIC_ASSERT(sizeof(struct HousePiece) == 3, HousePieceSaveSize);
STATIC_ASSERT(BERRY_TREE_HOUSE_LAST - BERRY_TREE_HOUSE_FIRST + 1 == HOUSE_PROPERTY_COUNT, HouseBerryTreeCount);
STATIC_ASSERT(BERRY_TREE_HOUSE_LAST < BERRY_TREES_COUNT, HouseBerryTreesFit);
STATIC_ASSERT(BERRY_TREE_HOUSE_FARM_FIRST > BERRY_TREE_HOUSE_LAST && BERRY_TREE_HOUSE_FARM_LAST < BERRY_TREES_COUNT, HouseFarmTreesFit);

static const struct HouseRecipe sRecipes[HOUSE_KIND_COUNT] =
{
    [HOUSE_FENCE]     = {.materials = {[HOUSE_WOOD] = 2}},
    [HOUSE_TREE]      = {.materials = {[HOUSE_WOOD] = 1, [HOUSE_FIBRE] = 2}},
    [HOUSE_BERRY_PLOT] = {.materials = {[HOUSE_WOOD] = 2, [HOUSE_STONE] = 2}, .oranBerries = 3},
    [HOUSE_CHAIR]     = {.materials = {[HOUSE_WOOD] = 3}},
    [HOUSE_PLANT]     = {.materials = {[HOUSE_STONE] = 1, [HOUSE_FIBRE] = 2}},
};

static struct HouseBuildingSave *GetHouseSave(void)
{
    struct HouseBuildingSave *save = &gSaveBlock3Ptr->houseBuilding;
    // An older save has no header here. Nothing else in either save block moves.
    if (save->magic != HOUSE_SAVE_MAGIC)
    {
        memset(save, 0, sizeof(*save));
        save->magic = HOUSE_SAVE_MAGIC;
    }
    return save;
}

static struct HouseProperty *GetProperty(u8 property)
{
    if (property >= HOUSE_PROPERTY_COUNT)
        return NULL;
    return &GetHouseSave()->properties[property];
}

static struct HouseProperty *GetOwnedProperty(u8 property)
{
    struct HouseProperty *house = GetProperty(property);
    if (house == NULL || house->stage == 0 || house->stage > HOUSE_MAX_STAGE)
        return NULL;
    return house;
}

u8 House_GetStage(u8 property)
{
    struct HouseProperty *house = GetOwnedProperty(property);
    if (house == NULL)
        return 0;
    return house->stage;
}

u32 House_GetUpgradePrice(u8 property)
{
    switch (House_GetStage(property))
    {
    case 1:
        return HOUSE_STAGE_2_PRICE;
    case 2:
        return HOUSE_STAGE_3_PRICE;
    default:
        return 0;
    }
}

bool8 House_TryBuy(u8 property)
{
    struct HouseProperty *house = GetProperty(property);
    if (house == NULL || house->stage != 0 || !IsEnoughMoney(&gSaveBlock1Ptr->money, HOUSE_BUY_PRICE))
        return FALSE;
    RemoveMoney(&gSaveBlock1Ptr->money, HOUSE_BUY_PRICE);
    house->stage = 1;
    return TRUE;
}

bool32 HouseFarm_IsOpen(void)
{
    return House_GetStage(0) != 0 && (GetHouseSave()->sendaiFacilities & SENDAI_BERRY_FARM);
}

u16 HouseFarm_GetStatus(void)
{
    if (HousePlot_GetProperty() != 0 || HousePlot_IsInterior() || House_GetStage(0) == 0)
        return 0;
    return HouseFarm_IsOpen() ? 2 : 1;
}

u16 HouseFarm_TryOpen(void)
{
    if (HouseFarm_GetStatus() != 1 || !CheckBagHasItem(ITEM_ORAN_BERRY, 5)
        || !RemoveBagItem(ITEM_ORAN_BERRY, 5))
        return FALSE;
    GetHouseSave()->sendaiFacilities |= SENDAI_BERRY_FARM;
    return TRUE;
}

bool32 HouseDayCare_IsBuilt(void)
{
    return House_GetStage(0) != 0 && (GetHouseSave()->sendaiFacilities & SENDAI_DAY_CARE);
}

// The workbench only offers construction in the owner's Route 103 yard.
u16 HouseDayCare_GetStatus(void)
{
    if (HousePlot_GetProperty() != 0 || HousePlot_IsInterior() || House_GetStage(0) == 0)
        return 0;
    return HouseDayCare_IsBuilt() ? 2 : 1;
}

u16 HouseDayCare_TryBuild(void)
{
    if (HouseDayCare_GetStatus() != 1 || !IsEnoughMoney(&gSaveBlock1Ptr->money, HOUSE_DAY_CARE_PRICE))
        return FALSE;
    RemoveMoney(&gSaveBlock1Ptr->money, HOUSE_DAY_CARE_PRICE);
    GetHouseSave()->sendaiFacilities |= SENDAI_DAY_CARE;
    HousePlot_DrawStage();
    return TRUE;
}

bool8 House_TryUpgrade(u8 property)
{
    struct HouseProperty *house = GetOwnedProperty(property);
    u32 price = House_GetUpgradePrice(property);
    if (house == NULL || price == 0 || !IsEnoughMoney(&gSaveBlock1Ptr->money, price))
        return FALSE;
    RemoveMoney(&gSaveBlock1Ptr->money, price);
    house->stage++;
    return TRUE;
}

u16 House_GetMaterial(u8 material)
{
    if (material >= HOUSE_MATERIAL_COUNT)
        return 0;
    return GetHouseSave()->materials[material];
}

u16 House_AddMaterial(u8 material, u16 count)
{
    struct HouseBuildingSave *save;
    u16 actual;
    if (material >= HOUSE_MATERIAL_COUNT)
        return 0;
    save = GetHouseSave();
    if (save->materials[material] >= HOUSE_MATERIAL_LIMIT)
        return 0;
    actual = min(count, HOUSE_MATERIAL_LIMIT - save->materials[material]);
    save->materials[material] += actual;
    return actual;
}

const struct HouseRecipe *House_GetRecipe(u8 kind)
{
    if (kind == HOUSE_NONE || kind >= HOUSE_KIND_COUNT)
        return NULL;
    return &sRecipes[kind];
}

u8 House_GetStored(u8 property, u8 kind)
{
    struct HouseProperty *house = GetOwnedProperty(property);
    if (house == NULL || kind == HOUSE_NONE || kind >= HOUSE_KIND_COUNT)
        return 0;
    return house->stored[kind];
}

bool8 House_IsAllowedInZone(u8 kind, u8 zone)
{
    if (kind >= HOUSE_FENCE && kind <= HOUSE_BERRY_PLOT)
        return zone == HOUSE_YARD;
    if (kind == HOUSE_CHAIR || kind == HOUSE_PLANT)
        return zone == HOUSE_INTERIOR;
    return FALSE;
}

static u8 CountPlaced(const struct HouseProperty *house, u8 zone, u8 kind)
{
    u8 slot, count = 0;
    for (slot = 0; slot < HOUSE_LAYOUT_CAPACITY; slot++)
    {
        if (house->layout[zone][slot].kind == kind)
            count++;
    }
    return count;
}

bool8 House_TryCraft(u8 property, u8 kind)
{
    struct HouseProperty *house = GetOwnedProperty(property);
    const struct HouseRecipe *recipe = House_GetRecipe(kind);
    u8 zone, material, limit;
    u16 *materials;
    if (house == NULL || recipe == NULL)
        return FALSE;
    zone = House_IsAllowedInZone(kind, HOUSE_YARD) ? HOUSE_YARD : HOUSE_INTERIOR;
    limit = kind == HOUSE_BERRY_PLOT ? 1 : HOUSE_STOCK_LIMIT;
    if (house->stored[kind] + CountPlaced(house, zone, kind) >= limit)
        return FALSE;
    materials = GetHouseSave()->materials;
    for (material = 0; material < HOUSE_MATERIAL_COUNT; material++)
    {
        if (materials[material] < recipe->materials[material])
            return FALSE;
    }
    // Bag removal checks availability before changing the berry pocket.
    if (recipe->oranBerries && !RemoveBagItem(ITEM_ORAN_BERRY, recipe->oranBerries))
        return FALSE;
    for (material = 0; material < HOUSE_MATERIAL_COUNT; material++)
        materials[material] -= recipe->materials[material];
    house->stored[kind]++;
    return TRUE;
}

const struct HousePiece *House_GetPiece(u8 property, u8 zone, u8 slot)
{
    struct HouseProperty *house = GetOwnedProperty(property);
    if (house == NULL || zone >= HOUSE_ZONE_COUNT || slot >= HOUSE_LAYOUT_CAPACITY)
        return NULL;
    return &house->layout[zone][slot];
}

static bool8 IsPositionOccupied(const struct HouseProperty *house, u8 zone, u8 x, u8 y)
{
    u8 slot;
    for (slot = 0; slot < HOUSE_LAYOUT_CAPACITY; slot++)
    {
        const struct HousePiece *piece = &house->layout[zone][slot];
        if (piece->kind != HOUSE_NONE && piece->x == x && piece->y == y)
            return TRUE;
    }
    return FALSE;
}

bool8 House_TryPlace(u8 property, u8 zone, u8 kind, u8 x, u8 y)
{
    struct HouseProperty *house = GetOwnedProperty(property);
    u8 slot;
    if (house == NULL || !House_IsAllowedInZone(kind, zone) || house->stored[kind] == 0 || IsPositionOccupied(house, zone, x, y))
        return FALSE;
    for (slot = 0; slot < HOUSE_LAYOUT_CAPACITY; slot++)
    {
        if (house->layout[zone][slot].kind == HOUSE_NONE)
        {
            house->layout[zone][slot] = (struct HousePiece){.kind = kind, .x = x, .y = y};
            house->stored[kind]--;
            return TRUE;
        }
    }
    return FALSE;
}

bool8 House_TryMove(u8 property, u8 zone, u8 slot, u8 x, u8 y)
{
    struct HouseProperty *house = GetOwnedProperty(property);
    struct HousePiece *piece;
    if (house == NULL || zone >= HOUSE_ZONE_COUNT || slot >= HOUSE_LAYOUT_CAPACITY)
        return FALSE;
    piece = &house->layout[zone][slot];
    if (!House_IsAllowedInZone(piece->kind, zone) || IsPositionOccupied(house, zone, x, y))
        return FALSE;
    piece->x = x;
    piece->y = y;
    return TRUE;
}

bool8 House_TryStore(u8 property, u8 zone, u8 slot)
{
    struct HouseProperty *house = GetOwnedProperty(property);
    struct HousePiece *piece;
    if (house == NULL || zone >= HOUSE_ZONE_COUNT || slot >= HOUSE_LAYOUT_CAPACITY)
        return FALSE;
    piece = &house->layout[zone][slot];
    if (!House_IsAllowedInZone(piece->kind, zone) || house->stored[piece->kind] >= HOUSE_STOCK_LIMIT)
        return FALSE;
    if (piece->kind == HOUSE_BERRY_PLOT && House_GetBerryStage(property) != BERRY_STAGE_NO_BERRY)
        return FALSE;
    house->stored[piece->kind]++;
    *piece = (struct HousePiece){0};
    return TRUE;
}

u8 House_GetBerryStage(u8 property)
{
    if (House_GetStage(property) == 0)
        return BERRY_STAGE_NO_BERRY;
    return GetStageByBerryTreeId(BERRY_TREE_HOUSE_FIRST + property);
}

u16 House_GetPlantedBerryItem(u8 property)
{
    if (House_GetBerryStage(property) == BERRY_STAGE_NO_BERRY)
        return ITEM_NONE;
    return BerryTypeToItemId(GetBerryTypeByBerryTreeId(BERRY_TREE_HOUSE_FIRST + property));
}

bool8 House_TryPlantBerry(u8 property, u16 itemId)
{
    struct HouseProperty *house = GetOwnedProperty(property);
    enum BerryId berry = ItemIdToBerryType(itemId);
    if (house == NULL || berry == BERRY_ID_NONE || CountPlaced(house, HOUSE_YARD, HOUSE_BERRY_PLOT) == 0)
        return FALSE;
    if (House_GetBerryStage(property) != BERRY_STAGE_NO_BERRY || !RemoveBagItem(itemId, 1))
        return FALSE;
    PlantBerryTree(BERRY_TREE_HOUSE_FIRST + property, berry, BERRY_STAGE_PLANTED, TRUE);
    return TRUE;
}

u8 House_TryHarvestBerries(u8 property)
{
    struct HouseProperty *house = GetOwnedProperty(property);
    const struct BerryTree *tree;
    u8 count;
    if (house == NULL || CountPlaced(house, HOUSE_YARD, HOUSE_BERRY_PLOT) == 0 || House_GetBerryStage(property) != BERRY_STAGE_BERRIES)
        return 0;
    tree = GetBerryTreeInfo(BERRY_TREE_HOUSE_FIRST + property);
    count = tree->berryYield;
    if (count == 0 || !AddBagItem(BerryTypeToItemId(tree->berry), count))
        return 0;
    RemoveBerryTree(BERRY_TREE_HOUSE_FIRST + property);
    return count;
}
