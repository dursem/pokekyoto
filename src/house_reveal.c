#include "global.h"
#include "event_data.h"
#include "field_camera.h"
#include "house_plot.h"
#include "script.h"
#include "constants/maps.h"

void HouseReveal_Start(struct ScriptContext *ctx);
void HouseReveal_End(struct ScriptContext *ctx);

static EWRAM_DATA struct Coords16 sBenchCamera = {};
static EWRAM_DATA struct Coords16 sPixelsRemaining = {};
static EWRAM_DATA void (*sFollowPlayer)(struct CameraObject *) = NULL;
static EWRAM_DATA bool8 sShowingBuilding = FALSE;
static EWRAM_DATA bool8 sReturningToBench = FALSE;

// The normal field camera scrolls the tilemap, refreshes actors and accumulates
// sub-tile offsets. Give it whole-tile travel at eight pixels per frame.
static s16 AdvanceCamera(s16 *remaining)
{
    s16 speed = 0;
    if (*remaining > 0)
        speed = 8;
    else if (*remaining < 0)
        speed = -8;
    *remaining -= speed;
    return speed;
}

static void ScrollToBuilding(struct CameraObject *camera)
{
    camera->movementSpeedX = AdvanceCamera(&sPixelsRemaining.x);
    camera->movementSpeedY = AdvanceCamera(&sPixelsRemaining.y);
}

static bool8 HasArrived(void)
{
    if (sPixelsRemaining.x || sPixelsRemaining.y)
        return FALSE;
    if (sReturningToBench)
    {
        gFieldCamera.callback = sFollowPlayer;
        sShowingBuilding = FALSE;
        sReturningToBench = FALSE;
    }
    return TRUE;
}

static void PanTo(struct ScriptContext *ctx, s16 x, s16 y)
{
    sPixelsRemaining.x = (x - gSaveBlock1Ptr->pos.x) * 16;
    sPixelsRemaining.y = (y - gSaveBlock1Ptr->pos.y) * 16;
    gFieldCamera.callback = ScrollToBuilding;
    SetupNativeScript(ctx, HasArrived);
    ctx->waitAfterCallNative = TRUE;
}

void HouseReveal_Start(struct ScriptContext *ctx)
{
    if (gSaveBlock1Ptr->location.mapGroup != MAP_GROUP(MAP_ROUTE103)
     || gSaveBlock1Ptr->location.mapNum != MAP_NUM(MAP_ROUTE103) || sShowingBuilding)
        return;
    sBenchCamera = gSaveBlock1Ptr->pos;
    sFollowPlayer = gFieldCamera.callback;
    sShowingBuilding = TRUE;
    if (gSpecialVar_0x8008 == 1)
        PanTo(ctx, HOUSE_DAY_CARE_DOOR_X - 1, HOUSE_DAY_CARE_DOOR_Y - 2);
    else
        PanTo(ctx, HOUSE_ROUTE_DOOR_X, HOUSE_ROUTE_DOOR_Y - 1);
}

void HouseReveal_End(struct ScriptContext *ctx)
{
    if (sShowingBuilding)
    {
        sReturningToBench = TRUE;
        PanTo(ctx, sBenchCamera.x, sBenchCamera.y);
    }
}
