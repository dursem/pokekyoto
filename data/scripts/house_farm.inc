HouseFarm_EventScript_Bed::
	specialvar VAR_RESULT, HouseFarm_GetStatus
	goto_if_eq VAR_RESULT, 2, BerryTreeScript
	end

HouseFarm_EventScript_Workbench::
	specialvar VAR_RESULT, HouseFarm_GetStatus
	goto_if_eq VAR_RESULT, 2, HouseFarm_WorkbenchReady
	call HouseFarm_Offer
	goto House_Bench_Main

HouseFarm_WorkbenchReady:
	msgbox HouseFarm_Text_Ready, MSGBOX_DEFAULT
	goto House_Bench_Main

HouseFarm_Offer:
	msgbox HouseFarm_Text_Offer, MSGBOX_YESNO
	goto_if_ne VAR_RESULT, YES, HouseFarm_Return
	specialvar VAR_RESULT, HouseFarm_TryOpen
	goto_if_eq VAR_RESULT, FALSE, HouseFarm_Missing
	special HousePlot_ShowFarm
	playse SE_SHOP
	msgbox HouseFarm_Text_Ready, MSGBOX_DEFAULT
HouseFarm_Return:
	return

HouseFarm_Missing:
	msgbox HouseFarm_Text_Missing, MSGBOX_DEFAULT
	return

HouseFarm_Text_Offer:
	.string "Use 5 Oran Berries to prepare all\n"
	.string "12 beds for planting?$"

HouseFarm_Text_Missing:
	.string "You need 5 Oran Berries to prepare\n"
	.string "the beds.$"

HouseFarm_Text_Ready:
	.string "All 12 beds are ready. Stand below\n"
	.string "the middle of a bed to plant a Berry.$"
