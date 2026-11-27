OldaleHomesteadYard_MapScripts::
	.byte 0

OldaleHomestead_Guide::
	lock
	faceplayer
	msgbox OldaleHomestead_VisitText, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, Homestead_Done
	closemessage
	warp MAP_OLDALE_HOMESTEAD_YARD, 8, 17
	waitstate
	release
	end

OldaleHomestead_Return::
	lock
	faceplayer
	msgbox OldaleHomestead_ReturnText, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, Homestead_Done
	closemessage
	warp MAP_OLDALE_TOWN, 10, 13
	waitstate
	release
	end

OldaleHomestead_Door::
	lockall
	specialvar VAR_RESULT, HouseWorkbench_GetStage
	goto_if_eq VAR_RESULT, 0, Homestead_Locked
	goto_if_eq VAR_RESULT, 3, Homestead_InactiveDoor
	goto OldaleHomestead_Enter

OldaleHomestead_WideDoor::
	lockall
	specialvar VAR_RESULT, HouseWorkbench_GetStage
	goto_if_ne VAR_RESULT, 3, Homestead_InactiveDoor
OldaleHomestead_Enter:
	warp MAP_OLDALE_HOMESTEAD_INTERIOR, 6, 8
	waitstate
	releaseall
	end

OldaleHomestead_VisitText:
	.string "Visit the house for sale\n"
	.string "near Oldale Town?$"

OldaleHomestead_ReturnText:
	.string "Head back to Oldale Town?$"
