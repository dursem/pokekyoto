#ifndef GUARD_HOUSE_PLACEMENT_H
#define GUARD_HOUSE_PLACEMENT_H

#include "constants/house_placement.h"

struct FieldInput;

bool8 HousePlacement_Start(u8 mode, u8 piece);
bool8 HousePlacement_HandleInput(const struct FieldInput *input);
void HousePlacement_OnMapLoad(void);
void HousePlacement_Refresh(void);

#endif
