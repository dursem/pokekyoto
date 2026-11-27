#include "global.h"
#include "daycare.h"
#include "event_data.h"
#include "event_object_movement.h"
#include "field_camera.h"
#include "fieldmap.h"
#include "house_building.h"
#include "house_plot.h"
#include "load_save.h"
#include "overworld.h"
#include "constants/berry.h"
#include "constants/layouts.h"
#include "constants/maps.h"

struct HousePlotMaps
{
    u16 yard;
    u16 interior;
    s16 facadeX;
    s16 facadeY;
    u16 firstStageTile;
};

// This array index is also the permanent property ID in save data.
static const struct HousePlotMaps sPropertyMaps[] =
{
    { MAP_ROUTE103, MAP_SENDAI_HOMESTEAD_INTERIOR, 6, 5, 0x700 },
    { MAP_OLDALE_HOMESTEAD_YARD, MAP_OLDALE_HOMESTEAD_INTERIOR, 7, 1, 0x2C0 },
};
STATIC_ASSERT(ARRAY_COUNT(sPropertyMaps) <= HOUSE_PROPERTY_COUNT, PropertyMapsFitSave);

// Each stage is a row-major 7 by 6 block in the yard secondary tileset.
// The bitmask selects the cells with visible art. Apron tiles remain walkable.
enum
{
    HOUSE_WIDTH = 7,
    HOUSE_HEIGHT = 6,
    HOUSE_APRON = 0x06C,
};

static const u8 sFacadeMask[HOUSE_MAX_STAGE][HOUSE_HEIGHT] =
{
    { 0x00, 0x1F, 0x1F, 0x1F, 0x1F, 0x1F },
    { 0x02, 0x1F, 0x1F, 0x1F, 0x1F, 0x1F },
    { 0x07, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F },
};

static u16 CurrentMap(void)
{
    return ((u16)(u8)gSaveBlock1Ptr->location.mapGroup << 8) | (u8)gSaveBlock1Ptr->location.mapNum;
}

u8 HousePlot_GetProperty(void)
{
    u32 i;
    u16 map = CurrentMap();

    if (map == MAP_SENDAI_HOMESTEAD_UPSTAIRS)
        return 0;
    for (i = 0; i < ARRAY_COUNT(sPropertyMaps); i++)
        if (sPropertyMaps[i].yard == map || sPropertyMaps[i].interior == map)
            return i;
    return HOUSE_NO_PROPERTY;
}

bool32 HousePlot_IsInterior(void)
{
    u8 property = HousePlot_GetProperty();
    return property != HOUSE_NO_PROPERTY && CurrentMap() != sPropertyMaps[property].yard;
}

static u16 SendaiGroundLayout(void)
{
    static const u16 layouts[] =
    {
        [0] = LAYOUT_SENDAI_HOMESTEAD_INTERIOR_STAGE_1,
        [1] = LAYOUT_SENDAI_HOMESTEAD_INTERIOR_STAGE_1,
        [2] = LAYOUT_SENDAI_HOMESTEAD_INTERIOR_STAGE_2,
        [3] = LAYOUT_SENDAI_HOMESTEAD_INTERIOR_STAGE_3,
    };
    return layouts[House_GetStage(0)];
}

bool32 HousePlot_SelectInteriorLayout(void)
{
    u16 layoutId;

    if (CurrentMap() == MAP_SENDAI_HOMESTEAD_UPSTAIRS)
        return TRUE;
    if (CurrentMap() != MAP_SENDAI_HOMESTEAD_INTERIOR)
        return FALSE;
    layoutId = SendaiGroundLayout();
    if (layoutId != gSaveBlock1Ptr->mapLayoutId)
        SetCurrentMapLayout(layoutId);
    // Earlier releases used the same stage 2/3 IDs for different floors.
    // Rebuild from the current layout and the saved furniture on every load.
    return TRUE;
}

// Every outdoor save version uses the original 4 rows of 15 decorating cells.
// Map those stable coordinates to clear turf beside the bench, house and fields
// and along the south meadow. The painted fields, paths and door stay usable.
// Keep the saved-cell order: slots covered by the newer lamps, paths and
// hedges move to clear grass above and between the berry plots.
struct GrassStrip
{
    u8 x, y, count, spacing;
};

static const struct GrassStrip sRouteGrass[] =
{
    {3, 12, 2, 2},
    {16, 5, 2, 2}, {13, 11, 1, 1},
    {20, 5, 2, 2}, {13, 13, 4, 1},
    {17, 5, 8, 2},
    {3, 18, 29, 1},
    {24, 5, 5, 2}, {16, 8, 7, 2},
};

static const u8 sSavedYardStarts[] = {2, 10, 16};

static s16 SavedYardIndex(s16 x, s16 y)
{
    u32 strip;

    if (y < 10 || y > 16 || (y & 1))
        return -1;
    for (strip = 0; strip < ARRAY_COUNT(sSavedYardStarts); strip++)
        if (x >= sSavedYardStarts[strip] && x < sSavedYardStarts[strip] + 5)
            return ((y - 10) / 2) * 15 + strip * 5 + x - sSavedYardStarts[strip];
    return -1;
}

enum
{
    // Ground furnishings keep their original save coordinates. No old room used
    // the high bit, so both floors can use one inventory and one 12-piece limit.
    HOUSE_UPPER_FLOOR_X = 0x80,
    HOUSE_WING_OFFSET = 8,
};

static bool32 GroundRoomPosition(u8 property, s16 x, s16 y, bool32 toSaved, struct Coords16 *pos)
{
    if (!(y & 1))
        return FALSE;
    if (y >= 3 && y <= 7 && ((x >= 2 && x <= 5) || (x >= 8 && x <= 11)))
        return TRUE;
    if (property != 0)
        return FALSE;
    if (y >= 3 && y <= 7 && x >= 15 && x <= 18)
        return House_GetStage(0) >= 2;

    // The old southeast annex became the far-east room. Its local furniture
    // pattern stays intact, even for existing pieces moved there after loading.
    if (House_GetStage(0) != 3)
        return FALSE;
    if (toSaved && x >= 23 && x <= 26 && y >= 3 && y <= 7)
    {
        pos->x = x - HOUSE_WING_OFFSET;
        pos->y = y + HOUSE_WING_OFFSET;
        return TRUE;
    }
    if (!toSaved && x >= 15 && x <= 18 && y >= 11 && y <= 15)
    {
        pos->x = x + HOUSE_WING_OFFSET;
        pos->y = y - HOUSE_WING_OFFSET;
        return TRUE;
    }
    return FALSE;
}

static bool32 SimplePosition(u8 property, u8 zone, s16 x, s16 y, bool32 toSaved, struct Coords16 *pos)
{
    pos->x = x;
    pos->y = y;
    if (property >= ARRAY_COUNT(sPropertyMaps))
        return FALSE;
    if (zone != HOUSE_INTERIOR)
        return zone == HOUSE_YARD && SavedYardIndex(x, y) >= 0;
    if (property != 0 || CurrentMap() != MAP_SENDAI_HOMESTEAD_UPSTAIRS)
        return GroundRoomPosition(property, x, y, toSaved, pos);

    if (!toSaved)
        x -= HOUSE_UPPER_FLOOR_X;
    if (House_GetStage(0) < 2 || y < 3 || y > 7 || !(y & 1)
     || !((x >= 3 && x <= 5) || (x >= 8 && x <= 11)))
        return FALSE;
    pos->x = toSaved ? x + HOUSE_UPPER_FLOOR_X : x;
    return TRUE;
}

bool32 HousePlot_GetMapPosition(u8 property, u8 zone, s16 x, s16 y, struct Coords16 *pos)
{
    s16 index;
    u32 i;
    if (property != 0 || zone != HOUSE_YARD)
        return SimplePosition(property, zone, x, y, FALSE, pos);

    index = SavedYardIndex(x, y);
    if (index < 0)
        return FALSE;
    for (i = 0; i < ARRAY_COUNT(sRouteGrass); i++)
    {
        const struct GrassStrip *strip = &sRouteGrass[i];
        if (index < strip->count)
        {
            pos->x = strip->x + index * strip->spacing;
            pos->y = strip->y;
            return TRUE;
        }
        index -= strip->count;
    }
    return FALSE;
}

bool32 HousePlot_GetSavedPosition(u8 property, u8 zone, s16 x, s16 y, struct Coords16 *pos)
{
    u32 i, index = 0;
    if (property != 0 || zone != HOUSE_YARD)
        return SimplePosition(property, zone, x, y, TRUE, pos);

    for (i = 0; i < ARRAY_COUNT(sRouteGrass); i++)
    {
        const struct GrassStrip *strip = &sRouteGrass[i];
        if (y == strip->y && x >= strip->x && x < strip->x + strip->count * strip->spacing && (x - strip->x) % strip->spacing == 0)
        {
            index += (x - strip->x) / strip->spacing;
            pos->x = sSavedYardStarts[(index % 15) / 5] + index % 5;
            pos->y = 10 + 2 * (index / 15);
            return TRUE;
        }
        index += strip->count;
    }
    return FALSE;
}

bool32 HousePlot_IsBuildable(s16 x, s16 y)
{
    struct Coords16 pos;
    return HousePlot_GetSavedPosition(HousePlot_GetProperty(), HousePlot_IsInterior() ? HOUSE_INTERIOR : HOUSE_YARD, x, y, &pos);
}

u16 HousePlot_GetPieceMetatile(u8 kind, u8 property)
{
    u8 growth;

    switch (kind)
    {
    case HOUSE_FENCE: return 0x193;
    case HOUSE_TREE:  return 0x008;
    case HOUSE_CHAIR: return property == 0 ? 0x4A4 : 0x381;
    case HOUSE_PLANT: return property == 0 ? 0x4A5 : 0x2CA;
    case HOUSE_BERRY_PLOT:
        growth = House_GetBerryStage(property);
        if (growth == BERRY_STAGE_BERRIES || growth == BERRY_STAGE_FLOWERING)
            return 0x2AD;
        if (growth >= BERRY_STAGE_SPROUTED)
            return 0x008;
        return 0x25C;
    default:
        return MAPGRID_UNDEFINED;
    }
}

static s16 DoorColumn(u8 stage)
{
    return stage == HOUSE_MAX_STAGE ? 3 : 1;
}

static s16 DoorX(const struct HousePlotMaps *plot, u8 stage)
{
    // All Route 103 stages meet the same path. The detached Oldale yard keeps
    // its original facade position, so its larger house has a different door.
    return plot->yard == MAP_ROUTE103 ? HOUSE_ROUTE_DOOR_X : plot->facadeX + DoorColumn(stage);
}

static s16 DoorLandingY(const struct HousePlotMaps *plot)
{
    return plot->facadeY + HOUSE_HEIGHT;
}

// A connection window maps part of a neighbor into the active map's border.
// These coordinates also describe the full active map during a normal load.
struct HouseMapWindow
{
    s32 left, top, width, height;
    s32 destX, destY;
};

static void SetWindowMetatile(const struct HouseMapWindow *window, s16 x, s16 y, u16 tile, bool32 withElevation)
{
    s32 col = x - window->left;
    s32 row = y - window->top;
    if (col < 0 || col >= window->width || row < 0 || row >= window->height)
        return;
    if (withElevation)
        MapGridSetMetatileEntryAt(window->destX + col, window->destY + row, tile);
    else
        MapGridSetMetatileIdAt(window->destX + col, window->destY + row, tile);
}

static void DrawFacade(const struct HousePlotMaps *plot, u8 stage, const struct HouseMapWindow *window)
{
    u32 row;
    s16 left, x;
    bool32 isRoute = plot->yard == MAP_ROUTE103;
    const struct MapLayout *layout = Overworld_GetMapHeaderByGroupAndId(MAP_GROUP(plot->yard), MAP_NUM(plot->yard))->mapLayout;

    if (stage == 0 || stage > HOUSE_MAX_STAGE)
        stage = 1;

    if (isRoute)
    {
        // Refresh terrain retained by older saved map views, including the
        // obsolete lawn barrier. Keep the authored northern tile's collision
        // before the stage-three roof is applied over that cell.
        SetWindowMetatile(window, 4, 5, layout->map[5 * layout->width + 4], TRUE);
        SetWindowMetatile(window, 28, 12, layout->map[12 * layout->width + 28], TRUE);
    }

    left = DoorX(plot, stage) - DoorColumn(stage);
    for (row = 0; row < HOUSE_HEIGHT; row++)
    {
        // Include the former right wing in case it is still in a saved map
        // view. Its two vacated columns receive their original Route 103 tiles.
        for (x = left; x < plot->facadeX + HOUSE_WIDTH; x++)
        {
            u32 col = x - left;
            s16 y = plot->facadeY + row;
            u16 tile = HOUSE_APRON;
            if (isRoute)
                tile = layout->map[y * layout->width + x];
            // The artist's starter is already present in the Route 103 layout.
            // Empty parts of larger roofs retain their authored base terrain.
            if ((!isRoute || stage != 1) && (sFacadeMask[stage - 1][row] & (1 << col)))
                tile = (tile & MAPGRID_ELEVATION_MASK) | (plot->firstStageTile + (stage - 1) * HOUSE_WIDTH * HOUSE_HEIGHT
                        + row * HOUSE_WIDTH + col) | MAPGRID_IMPASSABLE;
            SetWindowMetatile(window, x, y, tile, isRoute);
        }
        // The detached yard previously had one more column of aproned garage.
        if (!isRoute)
            SetWindowMetatile(window, plot->facadeX + HOUSE_WIDTH, plot->facadeY + row, HOUSE_APRON, FALSE);
    }
    if (isRoute)
    {
        // Earlier saves cached a three-tile opening in the artist's fence.
        for (x = 1; x <= 3; x++)
            SetWindowMetatile(window, x, 11, layout->map[11 * layout->width + x], TRUE);
    }
}

// The map author laid out each plot as three solid soil tiles with a second
// row of walkable edges. Restore the full entries, including their elevations.
static void DrawRouteFarm(const struct HouseMapWindow *window)
{
    const struct MapHeader *route = Overworld_GetMapHeaderByGroupAndId(MAP_GROUP(MAP_ROUTE103), MAP_NUM(MAP_ROUTE103));
    const struct MapLayout *layout = route->mapLayout;
    // Sample the lawn beside each individual plot in the authored map.
    bool32 open = HouseFarm_IsOpen();

    for (u32 i = 0; i < route->events->objectEventCount; i++)
    {
        const struct ObjectEventTemplate *bed = &route->events->objectEvents[i];
        if (bed->flagId != FLAG_HIDE_ROUTE103_HOUSE_FARM || bed->x < 1 || bed->y < 1
         || bed->x + 1 >= layout->width || bed->y + 1 >= layout->height)
            continue;
        u16 grass = layout->map[(bed->y - 1) * layout->width + bed->x];

        for (s32 y = bed->y; y <= bed->y + 1; y++)
        {
            for (s32 x = bed->x - 1; x <= bed->x + 1; x++)
            {
                s32 col = x - window->left, row = y - window->top;
                if (col >= 0 && col < window->width && row >= 0 && row < window->height)
                    MapGridSetMetatileEntryAt(window->destX + col, window->destY + row,
                                              open ? layout->map[y * layout->width + x] : grass);
            }
        }
    }
}

static void ApplyActiveFarm(const struct HouseMapWindow *window)
{
    if (HouseFarm_IsOpen())
        FlagClear(FLAG_HIDE_ROUTE103_HOUSE_FARM);
    else
        FlagSet(FLAG_HIDE_ROUTE103_HOUSE_FARM);
    DrawRouteFarm(window);
}

// Each bit is one 16px cell containing pixels from the artist's facade.
static const u8 sDayCareRows[] = { 0x70, 0xF8, 0xFF, 0xFF, 0xFD, 0xFD, 0xFF };

bool32 HousePlot_IsDayCareObstacle(s16 x, s16 y)
{
    s16 col = x - (HOUSE_DAY_CARE_DOOR_X - 5);
    s16 row = y - (HOUSE_DAY_CARE_DOOR_Y - 6);
    if (row < 0 || row >= (s16)ARRAY_COUNT(sDayCareRows) || col < 0 || col >= 8)
        return FALSE;
    // Only a few pixels of the top rail overlap these two accessible grass cells.
    if (row == 2 && col < 2)
        return FALSE;
    // The pen has grass underfoot, but its new fence would trap an older save.
    return (sDayCareRows[row] & (1 << col)) || (col == 1 && (row == 4 || row == 5));
}

static void DrawDayCare(const struct HouseMapWindow *window)
{
    const s16 left = HOUSE_DAY_CARE_DOOR_X - 5, top = HOUSE_DAY_CARE_DOOR_Y - 6;
    const struct MapLayout *layout = Overworld_GetMapHeaderByGroupAndId(MAP_GROUP(MAP_ROUTE103), MAP_NUM(MAP_ROUTE103))->mapLayout;
    for (s16 row = 0; row < (s16)ARRAY_COUNT(sDayCareRows); row++)
    {
        for (s16 col = 0; col < 8; col++)
        {
            if (sDayCareRows[row] & (1 << col))
            {
                s16 x = left + col, y = top + row;
                // Old save views can hold the building on the southern lawn.
                // The permanent exterior, including both walkable rail cells,
                // comes directly from the same map the artist sees in OpalMap.
                SetWindowMetatile(window, 38 + col, 13 + row,
                                  layout->map[(13 + row) * layout->width + 38 + col], TRUE);
                SetWindowMetatile(window, x, y, layout->map[y * layout->width + x], TRUE);
            }
        }
    }
}

void HousePlot_ShowFarm(void)
{
    struct HouseMapWindow window = {0, 0, gMapHeader.mapLayout->width, gMapHeader.mapLayout->height, MAP_OFFSET, MAP_OFFSET};
    ApplyActiveFarm(&window);
    TrySpawnObjectEvents(0, 0);
    DrawWholeMapView();
}

void HousePlot_ApplyStage(void)
{
    u8 property = HousePlot_GetProperty();
    const struct HousePlotMaps *plot;
    u8 stage;

    if (property == HOUSE_NO_PROPERTY)
        return;
    plot = &sPropertyMaps[property];
    stage = House_GetStage(property);
    if (CurrentMap() == plot->interior)
    {
        SetDynamicWarpWithCoords(0, MAP_GROUP(plot->yard), MAP_NUM(plot->yard), WARP_ID_NONE,
                                 DoorX(plot, stage), property == 0 && stage != 0 ? HOUSE_ROUTE_DOOR_Y : DoorLandingY(plot));
    }
    else if (CurrentMap() == plot->yard)
    {
        struct HouseMapWindow window = {0, 0, gMapHeader.mapLayout->width, gMapHeader.mapLayout->height, MAP_OFFSET, MAP_OFFSET};
        DrawFacade(plot, stage, &window);
        if (property == 0)
        {
            ApplyActiveFarm(&window);
            DrawDayCare(&window);
            HouseDayCare_UpdateAttendant();
        }
    }
}

void HousePlot_DrawRouteConnection(s32 destX, s32 destY, s32 left, s32 top, s32 width, s32 height)
{
    struct HouseMapWindow window = {left, top, width, height, destX, destY};
    const struct HousePlotMaps *plot = &sPropertyMaps[0];
    u8 stage = House_GetStage(0);
    u32 i;

    DrawFacade(plot, stage, &window);
    DrawRouteFarm(&window);
    DrawDayCare(&window);
    if (stage == 0)
        return;
    for (i = 0; i < HOUSE_LAYOUT_CAPACITY; i++)
    {
        const struct HousePiece *piece = House_GetPiece(0, HOUSE_YARD, i);
        struct Coords16 pos;
        if (piece != NULL && House_IsAllowedInZone(piece->kind, HOUSE_YARD)
         && HousePlot_GetMapPosition(0, HOUSE_YARD, piece->x, piece->y, &pos))
            SetWindowMetatile(&window, pos.x, pos.y,
                              HousePlot_GetPieceMetatile(piece->kind, 0) | MAPGRID_IMPASSABLE, FALSE);
    }
}

// With the artist's southern fence restored, a player saved in the old
// opening, the flower meadow, or the passage behind the loft must reappear
// at the front path. The older stage-three roof already cut off that passage.
static bool32 IsInFormerMeadow(u8 stage, s16 x, s16 y)
{
    if (stage < 2)
        return FALSE;
    if (y >= 6 && y <= 10 && x >= 1 && x <= (stage == 2 ? 5 : 3))
        return TRUE;
    return stage == 2 && y >= 4 && y <= 5 && x >= 4 && x <= 13;
}

// Continue warps can point at the house even when the saved map is elsewhere.
// Read the target layout and the permanent furniture records independently of
// the active camera. The aisle at (24,6) is always clear in the new east room.
static bool32 GroundLandingBlocked(const struct MapLayout *layout, s16 x, s16 y)
{
    struct Coords16 saved = {x, y};
    u32 i;
    if (x < 0 || x >= layout->width || y < 0 || y >= layout->height
     || UNPACK_COLLISION(layout->map[y * layout->width + x]))
        return TRUE;
    if (!GroundRoomPosition(0, x, y, TRUE, &saved))
        return FALSE;
    for (i = 0; i < HOUSE_LAYOUT_CAPACITY; i++)
    {
        const struct HousePiece *piece = House_GetPiece(0, HOUSE_INTERIOR, i);
        if (piece != NULL && piece->kind != HOUSE_NONE && piece->x == saved.x && piece->y == saved.y)
            return TRUE;
    }
    return FALSE;
}

static bool32 AdjustGroundLanding(s16 *x, s16 *y)
{
    u8 stage = House_GetStage(0);
    bool32 oldAnnex = stage == 3 && *x >= 14 && *x <= 21 && *y >= 10 && *y <= 16;
    if (oldAnnex)
    {
        *x += HOUSE_WING_OFFSET;
        *y -= HOUSE_WING_OFFSET;
    }
    if (GroundLandingBlocked(GetMapLayout(SendaiGroundLayout()), *x, *y))
    {
        *x = oldAnnex ? 24 : 6;
        *y = oldAnnex ? 6 : 8;
        return TRUE;
    }
    return oldAnnex;
}

void HousePlot_CheckContinuePosition(void)
{
    s16 x = gSaveBlock1Ptr->pos.x;
    s16 y = gSaveBlock1Ptr->pos.y;
    u8 property = HousePlot_GetProperty();
    const struct HousePlotMaps *plot;
    struct WarpData *warp;

    if (UseContinueGameWarp())
    {
        warp = &gSaveBlock1Ptr->continueGameWarp;
        if (warp->mapGroup == MAP_GROUP(MAP_SENDAI_HOMESTEAD_INTERIOR)
         && warp->mapNum == MAP_NUM(MAP_SENDAI_HOMESTEAD_INTERIOR) && warp->warpId == WARP_ID_NONE)
            AdjustGroundLanding(&warp->x, &warp->y);
        return;
    }
    if (CurrentMap() == MAP_SENDAI_HOMESTEAD_INTERIOR)
    {
        if (AdjustGroundLanding(&x, &y))
        {
            warp = &gSaveBlock1Ptr->continueGameWarp;
            *warp = gSaveBlock1Ptr->location;
            warp->warpId = WARP_ID_NONE;
            warp->x = x;
            warp->y = y;
            SetContinueGameWarpStatus();
        }
        return;
    }
    if (property == HOUSE_NO_PROPERTY || CurrentMap() != sPropertyMaps[property].yard)
        return;

    bool32 closedMeadow = property == 0 && IsInFormerMeadow(House_GetStage(property), x, y);
    if (!closedMeadow && !MapGridGetCollisionAt(x + MAP_OFFSET, y + MAP_OFFSET))
        return;

    plot = &sPropertyMaps[property];
    // On the Route 103 property, terrain and furnishings outside the facade
    // also changed. Elsewhere keep the fix confined to the former footprint.
    if (property == 0)
    {
        if (!closedMeadow && (x < 0 || x > 35 || y < 5 || y > 20))
            return;
    }
    else if (x < plot->facadeX || x >= plot->facadeX + HOUSE_WIDTH
             || y < plot->facadeY || y >= plot->facadeY + HOUSE_HEIGHT)
        return;

    // A previous release allowed saving beneath the new roof. Use the
    // engine's Continue warp to regenerate both the camera and field actors.
    warp = &gSaveBlock1Ptr->continueGameWarp;
    *warp = gSaveBlock1Ptr->location;
    warp->warpId = WARP_ID_NONE;
    warp->x = DoorX(plot, House_GetStage(property));
    warp->y = DoorLandingY(plot);
    SetContinueGameWarpStatus();
}

void HousePlot_DrawStage(void)
{
    if (CurrentMap() == MAP_SENDAI_HOMESTEAD_INTERIOR)
        InitMap(); // The new dimensions need a new map grid and its saved furniture.
    else
        HousePlot_ApplyStage();
    DrawWholeMapView();
}
