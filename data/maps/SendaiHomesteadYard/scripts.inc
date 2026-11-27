SendaiHomesteadYard_MapScripts::
	map_script MAP_SCRIPT_ON_FRAME_TABLE, SendaiHomesteadYard_CheckOldArrival
	.byte 0

@ The old map ID also remains a safe destination for saved or custom warps.
SendaiHomesteadYard_CheckOldArrival:
	map_script_2 VAR_TEMP_0, 0, SendaiHomesteadYard_MoveToRoute
	.2byte 0

SendaiHomesteadYard_MoveToRoute:
	lockall
	setvar VAR_TEMP_0, 1
	warp MAP_ROUTE103, 2, 14
	waitstate
	releaseall
	end

@ A local map based on the older release may still refer to this guide.
SendaiHomestead_Guide::
	msgbox SendaiHomestead_Directions, MSGBOX_NPC
	end

@ The old yard keeps its map ID for existing saves and warp references.
SendaiHomestead_Return::
	lock
	faceplayer
	msgbox SendaiHomestead_ReturnText, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, Homestead_Done
	closemessage
	warp MAP_ROUTE103, 2, 14
	waitstate
	release
	end

SendaiHomestead_Directions:
	.string "Follow the road south out of town.\n"
	.string "The house is on Route 103.$"

SendaiHomestead_ReturnText:
	.string "Head to Route 103?$"

Homestead_Locked:
	msgbox Homestead_LockedText, MSGBOX_DEFAULT
	releaseall
	end

Homestead_LockedText:
	.string "The front door is locked. Check the\n"
	.string "outdoor workbench to buy the house.$"

Homestead_Done:
	release
	end

Homestead_InactiveDoor:
	releaseall
	end
