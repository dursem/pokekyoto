Route103_MapScripts::
	.byte 0

@ The house shares the existing Sendai interior and property save data.
Route103_HomesteadDoor::
	lockall
	specialvar VAR_RESULT, HouseWorkbench_GetStage
	goto_if_eq VAR_RESULT, 0, Homestead_Locked
	warp MAP_SENDAI_HOMESTEAD_INTERIOR, 6, 9
	waitstate
	releaseall
	end

Route103_HomesteadDayCareDoor::
	lockall
	specialvar VAR_RESULT, HouseDayCare_GetStatus
	goto_if_eq VAR_RESULT, 2, Route103_EnterDayCare
	msgbox Route103_Text_DayCareClosed, MSGBOX_DEFAULT
	releaseall
	end

Route103_EnterDayCare:
	warp MAP_ROUTE103_HOMESTEAD_DAY_CARE, 2, 8
	waitstate
	releaseall
	end

Route103_Text_DayCareClosed:
	.string "The Day Care is closed.\p"
	.string "The homeowner can open it at the\n"
	.string "outdoor workbench.$"
