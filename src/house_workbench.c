#include "global.h"
#include "constants/characters.h"
#include "event_data.h"
#include "house_building.h"
#include "house_placement.h"
#include "house_plot.h"
#include "item.h"
#include "string_util.h"
#include "clock.h"

static const u8 *const sPieceNames[HOUSE_KIND_COUNT] =
{
    [HOUSE_FENCE] = COMPOUND_STRING("Fence"),
    [HOUSE_TREE] = COMPOUND_STRING("Small tree"),
    [HOUSE_BERRY_PLOT] = COMPOUND_STRING("Berry plot"),
    [HOUSE_CHAIR] = COMPOUND_STRING("Chair"),
    [HOUSE_PLANT] = COMPOUND_STRING("Potted plant"),
};

static const u8 *const sMaterialNames[HOUSE_MATERIAL_COUNT] =
{
    [HOUSE_WOOD] = COMPOUND_STRING("Wood"),
    [HOUSE_STONE] = COMPOUND_STRING("Stone"),
    [HOUSE_FIBRE] = COMPOUND_STRING("Fibre"),
};

// Specials invoked by data/scripts/house_workbench.inc.
u16 HouseWorkbench_GetStage(void);
u16 HouseWorkbench_ChangeStage(void);
void HouseWorkbench_BufferSupplies(void);
u16 HouseWorkbench_CatalogEntry(void);
void HouseWorkbench_BufferRecipe(void);
u16 HouseWorkbench_Craft(void);
u16 HouseWorkbench_StartEditor(void);
u16 HouseWorkbench_CheckCrop(void);
u16 HouseWorkbench_NextSeed(void);
u16 HouseWorkbench_Plant(void);
u16 HouseWorkbench_Harvest(void);

u16 HouseWorkbench_GetStage(void)
{
    u8 property = HousePlot_GetProperty();
    u8 stage = House_GetStage(property);
    ConvertIntToDecimalStringN(gStringVar1, stage, STR_CONV_MODE_LEFT_ALIGN, 1);
    StringCopy(gStringVar2, HousePlot_IsInterior() ? COMPOUND_STRING("Indoor") : COMPOUND_STRING("Outdoor"));
    ConvertIntToDecimalStringN(gStringVar3, stage == 0 ? HOUSE_BUY_PRICE : House_GetUpgradePrice(property), STR_CONV_MODE_LEFT_ALIGN, 6);
    return stage;
}

u16 HouseWorkbench_ChangeStage(void)
{
    u8 property = HousePlot_GetProperty();
    u8 stage = House_GetStage(property);
    bool8 success;
    // Spend only for the stage shown on the purchase screen.
    if (stage != gSpecialVar_0x8005)
        return FALSE;
    success = stage == 0 ? House_TryBuy(property) : House_TryUpgrade(property);
    if (success)
        HousePlot_DrawStage();
    return success;
}

void HouseWorkbench_BufferSupplies(void)
{
    ConvertIntToDecimalStringN(gStringVar1, House_GetMaterial(HOUSE_WOOD), STR_CONV_MODE_LEFT_ALIGN, 3);
    ConvertIntToDecimalStringN(gStringVar2, House_GetMaterial(HOUSE_STONE), STR_CONV_MODE_LEFT_ALIGN, 3);
    ConvertIntToDecimalStringN(gStringVar3, House_GetMaterial(HOUSE_FIBRE), STR_CONV_MODE_LEFT_ALIGN, 3);
}

// Script iterates kinds in 0x8005. 0x8006 is either HOUSE_EDIT_PLACE or 0 (craft).
u16 HouseWorkbench_CatalogEntry(void)
{
    u16 kind = gSpecialVar_0x8005;
    u8 stored;
    u8 *end;
    if (kind >= HOUSE_KIND_COUNT)
        return 0;
    if (!House_IsAllowedInZone(kind, HousePlot_IsInterior() ? HOUSE_INTERIOR : HOUSE_YARD))
        return 2;
    stored = House_GetStored(HousePlot_GetProperty(), kind);
    if (gSpecialVar_0x8006 == HOUSE_EDIT_PLACE && !stored)
        return 2;
    end = StringCopy(gStringVar1, sPieceNames[kind]);
    if (gSpecialVar_0x8006 == HOUSE_EDIT_PLACE)
    {
        end = StringCopy(end, COMPOUND_STRING("  x"));
        ConvertIntToDecimalStringN(end, stored, STR_CONV_MODE_LEFT_ALIGN, 3);
    }
    return 1;
}

static u8 *AppendIngredient(u8 *dest, const u8 *name, u16 owned, u8 needed)
{
    dest = StringCopy(dest, name);
    dest = StringCopy(dest, COMPOUND_STRING("  "));
    dest = ConvertIntToDecimalStringN(dest, owned, STR_CONV_MODE_LEFT_ALIGN, 5);
    dest = StringCopy(dest, COMPOUND_STRING(" / "));
    return ConvertIntToDecimalStringN(dest, needed, STR_CONV_MODE_LEFT_ALIGN, 3);
}

void HouseWorkbench_BufferRecipe(void)
{
    u8 kind = gSpecialVar_0x8005;
    const struct HouseRecipe *recipe = House_GetRecipe(kind);
    u8 lines = 0;
    u32 material;
    u8 *end;

    if (recipe == NULL)
        return;
    end = StringCopy(gStringVar4, sPieceNames[kind]);
    end = StringCopy(end, COMPOUND_STRING(" recipe\nOn hand / needed"));
    for (material = 0; material < HOUSE_MATERIAL_COUNT; material++)
    {
        if (recipe->materials[material] != 0)
        {
            *end++ = lines == 0 ? CHAR_PROMPT_CLEAR : (lines == 1 ? CHAR_NEWLINE : CHAR_PROMPT_SCROLL);
            end = AppendIngredient(end, sMaterialNames[material], House_GetMaterial(material), recipe->materials[material]);
            lines++;
        }
    }
    if (recipe->oranBerries)
    {
        *end++ = lines == 0 ? CHAR_PROMPT_CLEAR : (lines == 1 ? CHAR_NEWLINE : CHAR_PROMPT_SCROLL);
        end = AppendIngredient(end, COMPOUND_STRING("Oran Berries"), CountTotalItemQuantityInBag(ITEM_ORAN_BERRY), recipe->oranBerries);
    }
    StringCopy(end, COMPOUND_STRING("\pMake one?"));
}

u16 HouseWorkbench_Craft(void)
{
    u8 kind = gSpecialVar_0x8005;
    u8 property = HousePlot_GetProperty();
    const struct HouseRecipe *recipe = House_GetRecipe(kind);
    u32 material;
    if (!House_TryCraft(property, kind))
    {
        StringCopy(gStringVar4, kind == HOUSE_BERRY_PLOT
            ? COMPOUND_STRING("Each house has room for one berry\nplot, including one in storage.")
            : COMPOUND_STRING("You already own as many of this\nitem as the house can hold."));
        if (recipe != NULL)
        {
            for (material = 0; material < HOUSE_MATERIAL_COUNT; material++)
            {
                if (House_GetMaterial(material) < recipe->materials[material])
                {
                    StringCopy(gStringVar4, COMPOUND_STRING("You'll need more building materials.\nCheck the recipe at the workbench."));
                    return FALSE;
                }
            }
            if (recipe->oranBerries && !CheckBagHasItem(ITEM_ORAN_BERRY, recipe->oranBerries))
                StringCopy(gStringVar4, COMPOUND_STRING("You'll need more Oran Berries\nin your Bag to make this."));
        }
        return FALSE;
    }
    StringCopy(gStringVar1, sPieceNames[kind]);
    return TRUE;
}

u16 HouseWorkbench_StartEditor(void)
{
    return HousePlacement_Start(gSpecialVar_0x8006, gSpecialVar_0x8005);
}

u16 HouseWorkbench_CheckCrop(void)
{
    u8 property = HousePlot_GetProperty();
    u8 stage;
    DoTimeBasedEvents();
    stage = House_GetBerryStage(property);
    HousePlacement_Refresh();
    if (stage != BERRY_STAGE_NO_BERRY)
        CopyItemNameHandlePlural(House_GetPlantedBerryItem(property), gStringVar1, 1);
    return stage;
}

// The picker runs on the field screen. Iterating berry IDs, rather than Bag
// slots, groups multiple stacks into one row and excludes non-plantable items.
u16 HouseWorkbench_NextSeed(void)
{
    u32 berry;
    for (berry = gSpecialVar_0x8005 + 1; berry <= NUM_BERRIES; berry++)
    {
        enum Item item = BerryTypeToItemId(berry);
        u16 quantity = CountTotalItemQuantityInBag(item);
        if (quantity != 0)
        {
            u8 *end = StringCopy(gStringVar1, GetItemName(item));
            end = StringCopy(end, COMPOUND_STRING("  x"));
            ConvertIntToDecimalStringN(end, quantity, STR_CONV_MODE_LEFT_ALIGN, 5);
            gSpecialVar_0x8005 = berry;
            return TRUE;
        }
    }
    return FALSE;
}

u16 HouseWorkbench_Plant(void)
{
    enum Item item = BerryTypeToItemId(gSpecialVar_0x8005);
    if (!House_TryPlantBerry(HousePlot_GetProperty(), item))
        return FALSE;
    CopyItemNameHandlePlural(item, gStringVar1, 1);
    HousePlacement_Refresh();
    return TRUE;
}

u16 HouseWorkbench_Harvest(void)
{
    u8 property = HousePlot_GetProperty();
    u16 item = House_GetPlantedBerryItem(property);
    u8 count = House_TryHarvestBerries(property);
    if (count != 0)
    {
        CopyItemNameHandlePlural(item, gStringVar1, count);
        ConvertIntToDecimalStringN(gStringVar2, count, STR_CONV_MODE_LEFT_ALIGN, 3);
        HousePlacement_Refresh();
    }
    return count;
}
