#include "global.h"
#include "house_building.h"
#include "house_placement.h"
#include "house_plot.h"
#include "event_data.h"
#include "event_object_movement.h"
#include "field_camera.h"
#include "field_control_avatar.h"
#include "field_player_avatar.h"
#include "fieldmap.h"
#include "script.h"
#include "string_util.h"
#include "constants/berry.h"
#include "constants/event_bg.h"

extern const u8 House_EventScript_Workbench[];
extern const u8 House_EventScript_EditorFeedback[];
extern const u8 House_EventScript_InteractBerry[];

#define NO_SLOT HOUSE_LAYOUT_CAPACITY

// Moving a piece is a selection until the destination is confirmed.
// Cancellation, leaving the property and resetting the game never remove it.
EWRAM_DATA static u8 sEditMode = 0;
EWRAM_DATA static u8 sPieceKind = 0;
EWRAM_DATA static u8 sSelectedSlot = 0;

static const u8 sStopped[] = _("Finished arranging.");
static const u8 sNoPiece[] = _("Face a piece you placed, then press A.");
static const u8 sChooseDestination[] = _("Walk to the new spot and face it.\nPress A to move the piece, or B to stop.");
static const u8 sCannotPlace[] = _("You can't build there. Try a clear\nspot in the decorating area.");
static const u8 sOccupied[] = _("There is something in that spot.");
static const u8 sFull[] = _("There is no room for another piece.\nPut one back in storage first.");
static const u8 sPlaced[] = _("Placed!");
static const u8 sMoved[] = _("Moved!");
static const u8 sStored[] = _("Returned to the workbench.");
static const u8 sStorageFull[] = _("The workbench has no room for this.");
static const u8 sGrowing[] = _("Something is growing here.\nHarvest it before storing this plot.");

static u8 CurrentZone(void)
{
    return HousePlot_IsInterior() ? HOUSE_INTERIOR : HOUSE_YARD;
}

static u8 FindPiece(u8 property, u8 zone, s16 x, s16 y)
{
    struct Coords16 saved;
    u32 i;
    if (!HousePlot_GetSavedPosition(property, zone, x, y, &saved))
        return NO_SLOT;
    for (i = 0; i < HOUSE_LAYOUT_CAPACITY; i++)
    {
        const struct HousePiece *piece = House_GetPiece(property, zone, i);
        if (piece != NULL && piece->kind != HOUSE_NONE && piece->x == saved.x && piece->y == saved.y)
            return i;
    }
    return NO_SLOT;
}

static bool8 HasMapEvent(s16 x, s16 y)
{
    const struct MapEvents *events = gMapHeader.events;
    u32 i;
    for (i = 0; i < events->warpCount; i++)
        if (events->warps[i].x == x && events->warps[i].y == y)
            return TRUE;
    for (i = 0; i < events->bgEventCount; i++)
        if (events->bgEvents[i].x == x && events->bgEvents[i].y == y)
            return TRUE;
    for (i = 0; i < events->coordEventCount; i++)
        if (events->coordEvents[i].x == x && events->coordEvents[i].y == y)
            return TRUE;
    for (i = 0; i < events->objectEventCount; i++)
        if (events->objectEvents[i].x == x && events->objectEvents[i].y == y)
            return TRUE;
    return FALSE;
}

static u16 BaseEntry(s16 x, s16 y)
{
    return gMapHeader.mapLayout->map[y * gMapHeader.mapLayout->width + x];
}

static bool8 IsBuildable(s16 x, s16 y)
{
    const struct MapLayout *layout = gMapHeader.mapLayout;
    return x >= 0 && y >= 0 && x <= 255 && y <= 255
        && x < layout->width && y < layout->height
        && HousePlot_IsBuildable(x, y) && !HasMapEvent(x, y)
        && !UNPACK_COLLISION(BaseEntry(x, y));
}

static void DrawPiece(u8 property, u8 zone, const struct HousePiece *piece, bool8 redraw)
{
    struct Coords16 pos;
    u16 tile;
    if (piece == NULL || !House_IsAllowedInZone(piece->kind, zone))
        return;
    if (!HousePlot_GetMapPosition(property, zone, piece->x, piece->y, &pos))
        return;
    tile = HousePlot_GetPieceMetatile(piece->kind, property);
    if (tile == MAPGRID_UNDEFINED || !IsBuildable(pos.x, pos.y))
        return;
    MapGridSetMetatileIdAt(pos.x + MAP_OFFSET, pos.y + MAP_OFFSET, tile | MAPGRID_IMPASSABLE);
    if (redraw)
        CurrentMapDrawMetatileAt(pos.x + MAP_OFFSET, pos.y + MAP_OFFSET);
}

static void DrawPieces(bool8 redraw)
{
    u8 property = HousePlot_GetProperty();
    u8 zone;
    u32 i;

    if (property >= HOUSE_PROPERTY_COUNT || House_GetStage(property) == 0)
        return;
    zone = CurrentZone();
    for (i = 0; i < HOUSE_LAYOUT_CAPACITY; i++)
        DrawPiece(property, zone, House_GetPiece(property, zone, i), redraw);
}

// A saved map view can still contain the legacy bench graphics. Both solid
// halves have workbench events; the back of each half extends one cell up.
static void RestoreWorkbenchFromLayout(void)
{
    const struct MapEvents *events = gMapHeader.events;
    u32 i;
    for (i = 0; i < events->bgEventCount; i++)
    {
        const struct BgEvent *event = &events->bgEvents[i];
        if (event->kind == BG_EVENT_PLAYER_FACING_ANY && event->bgUnion.script == House_EventScript_Workbench)
        {
            s16 x = event->x, y = event->y;
            if (x < 0 || y < 1 || x >= gMapHeader.mapLayout->width || y >= gMapHeader.mapLayout->height)
                continue;
            MapGridSetMetatileEntryAt(x + MAP_OFFSET, y + MAP_OFFSET, BaseEntry(x, y) | MAPGRID_IMPASSABLE);
            MapGridSetMetatileEntryAt(x + MAP_OFFSET, y - 1 + MAP_OFFSET, BaseEntry(x, y - 1));
        }
    }
}

static void RestoreRouteLayout(void)
{
    const struct MapLayout *layout = gMapHeader.mapLayout;
    s32 x, y;

    // This yard is rebuilt from its authored terrain and permanent house data.
    // Discard older cached terrain and furniture at its former display slots;
    // the house, farm and saved pieces are drawn back in the order below.
    for (y = 0; y < layout->height; y++)
        for (x = 0; x < layout->width; x++)
            MapGridSetMetatileEntryAt(x + MAP_OFFSET, y + MAP_OFFSET, layout->map[y * layout->width + x]);
}

void HousePlacement_OnMapLoad(void)
{
    u8 property = HousePlot_GetProperty();

    sEditMode = 0;
    if (property < HOUSE_PROPERTY_COUNT)
    {
        if (property == 0 && !HousePlot_IsInterior())
            RestoreRouteLayout();
        HousePlot_ApplyStage();
        RestoreWorkbenchFromLayout();
        DrawPieces(FALSE);
    }
}

void HousePlacement_Refresh(void)
{
    DrawPieces(TRUE);
}

bool8 HousePlacement_Start(u8 mode, u8 kind)
{
    u8 property = HousePlot_GetProperty();
    u8 zone;
    u32 slot;
    u8 placedCount = 0;
    bool32 piecesHere = FALSE;
    if (property >= HOUSE_PROPERTY_COUNT || !House_GetStage(property))
        return FALSE;
    if (mode != HOUSE_EDIT_PLACE && mode != HOUSE_EDIT_MOVE && mode != HOUSE_EDIT_STORE)
        return FALSE;
    zone = CurrentZone();
    if (mode == HOUSE_EDIT_PLACE && (!House_IsAllowedInZone(kind, zone) || !House_GetStored(property, kind)))
        return FALSE;
    for (slot = 0; slot < HOUSE_LAYOUT_CAPACITY; slot++)
    {
        const struct HousePiece *piece = House_GetPiece(property, zone, slot);
        if (piece != NULL && piece->kind != HOUSE_NONE)
        {
            struct Coords16 pos;
            placedCount++;
            if (HousePlot_GetMapPosition(property, zone, piece->x, piece->y, &pos))
                piecesHere = TRUE;
        }
    }
    if ((mode == HOUSE_EDIT_PLACE && placedCount == HOUSE_LAYOUT_CAPACITY)
        || (mode != HOUSE_EDIT_PLACE && !piecesHere))
        return FALSE;

    sEditMode = mode;
    sPieceKind = kind;
    sSelectedSlot = NO_SLOT;
    return TRUE;
}

static void RestoreTile(s16 x, s16 y)
{
    // Only unchanged, authored decorating-area floor can be covered.
    // Restore the full block, including its original collision and elevation.
    MapGridSetMetatileEntryAt(x + MAP_OFFSET, y + MAP_OFFSET, BaseEntry(x, y));
    CurrentMapDrawMetatileAt(x + MAP_OFFSET, y + MAP_OFFSET);
}

static const u8 *EditFacingTile(u8 property, u8 zone, s16 x, s16 y)
{
    struct Coords16 saved;
    const struct HousePiece *piece;
    u8 slot = FindPiece(property, zone, x, y);
    if (sEditMode == HOUSE_EDIT_STORE || (sEditMode == HOUSE_EDIT_MOVE && sSelectedSlot == NO_SLOT))
    {
        if (slot == NO_SLOT || !IsBuildable(x, y))
            return sNoPiece;
        if (sEditMode == HOUSE_EDIT_MOVE)
        {
            sSelectedSlot = slot;
            return sChooseDestination;
        }
        piece = House_GetPiece(property, zone, slot);
        if (piece->kind == HOUSE_BERRY_PLOT && House_GetBerryStage(property) != BERRY_STAGE_NO_BERRY)
            return sGrowing;
        if (!House_TryStore(property, zone, slot))
            return sStorageFull;
        RestoreTile(x, y);
        sEditMode = 0;
        return sStored;
    }

    if (slot != NO_SLOT)
        return sOccupied;
    if (!HousePlot_GetSavedPosition(property, zone, x, y, &saved) || !IsBuildable(x, y)
        || MapGridGetCollisionAt(x + MAP_OFFSET, y + MAP_OFFSET)
        || MapGridGetMetatileIdAt(x + MAP_OFFSET, y + MAP_OFFSET) != UNPACK_METATILE(BaseEntry(x, y)))
        return sCannotPlace;
    if (GetObjectEventIdByXY(x + MAP_OFFSET, y + MAP_OFFSET) != OBJECT_EVENTS_COUNT)
        return sOccupied;

    if (sEditMode == HOUSE_EDIT_MOVE)
    {
        struct HousePiece oldPiece = *House_GetPiece(property, zone, sSelectedSlot);
        struct Coords16 previous;
        if (!HousePlot_GetMapPosition(property, zone, oldPiece.x, oldPiece.y, &previous)
         || !House_TryMove(property, zone, sSelectedSlot, saved.x, saved.y))
            return sCannotPlace;
        RestoreTile(previous.x, previous.y);
        DrawPiece(property, zone, House_GetPiece(property, zone, sSelectedSlot), TRUE);
        sEditMode = 0;
        return sMoved;
    }
    if (!House_TryPlace(property, zone, sPieceKind, saved.x, saved.y))
        return sFull;
    slot = FindPiece(property, zone, x, y);
    DrawPiece(property, zone, House_GetPiece(property, zone, slot), TRUE);
    sEditMode = 0;
    return sPlaced;
}

bool8 HousePlacement_HandleInput(const struct FieldInput *input)
{
    u8 property = HousePlot_GetProperty();
    u8 zone, slot;
    s16 x, y;
    const u8 *feedback;
    if (property >= HOUSE_PROPERTY_COUNT || House_GetStage(property) == 0)
        return FALSE;
    zone = CurrentZone();

    if (sEditMode != 0 && input->pressedBButton)
    {
        sEditMode = 0;
        feedback = sStopped;
    }
    else if (input->pressedAButton)
    {
        GetXYCoordsOneStepInFrontOfPlayer(&x, &y);
        x -= MAP_OFFSET;
        y -= MAP_OFFSET;
        if (sEditMode == 0)
        {
            const struct HousePiece *piece;
            if (zone != HOUSE_YARD || !HousePlot_IsBuildable(x, y))
                return FALSE;
            slot = FindPiece(property, zone, x, y);
            piece = House_GetPiece(property, zone, slot);
            if (piece == NULL || piece->kind != HOUSE_BERRY_PLOT)
                return FALSE;
            gSpecialVar_0x8004 = slot;
            ScriptContext_SetupScript(House_EventScript_InteractBerry);
            return TRUE;
        }
        feedback = EditFacingTile(property, zone, x, y);
    }
    else
        return FALSE;

    StringCopy(gStringVar4, feedback);
    ScriptContext_SetupScript(House_EventScript_EditorFeedback);
    return TRUE;
}
