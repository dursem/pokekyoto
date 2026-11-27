#ifndef GUARD_HOUSE_PLOT_H
#define GUARD_HOUSE_PLOT_H

#include "gba/types.h"

#define HOUSE_NO_PROPERTY 0xFF
#define HOUSE_ROUTE_DOOR_X 7
#define HOUSE_ROUTE_DOOR_Y 10
#define HOUSE_DAY_CARE_DOOR_X 44
#define HOUSE_DAY_CARE_DOOR_Y 10

struct Coords16;

u8 HousePlot_GetProperty(void);
bool32 HousePlot_IsInterior(void);
bool32 HousePlot_IsDayCareObstacle(s16 x, s16 y);
bool32 HousePlot_SelectInteriorLayout(void);
bool32 HousePlot_GetMapPosition(u8 property, u8 zone, s16 x, s16 y, struct Coords16 *pos);
bool32 HousePlot_GetSavedPosition(u8 property, u8 zone, s16 x, s16 y, struct Coords16 *pos);
void HousePlot_DrawRouteConnection(s32 destX, s32 destY, s32 left, s32 top, s32 width, s32 height);
bool32 HousePlot_IsBuildable(s16 x, s16 y);
u16 HousePlot_GetPieceMetatile(u8 kind, u8 property);
void HousePlot_ApplyStage(void);
void HousePlot_DrawStage(void);
void HousePlot_ShowFarm(void);
void HousePlot_CheckContinuePosition(void);

#endif
