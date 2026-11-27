House_EventScript_SaleSign::
	lockall
	specialvar VAR_RESULT, HouseWorkbench_GetStage
	goto_if_ne VAR_RESULT, 0, House_Sign_Owned
House_Sign_Offer:
	specialvar VAR_RESULT, HousePlot_GetProperty
	goto_if_ne VAR_RESULT, 0, House_Sign_OldaleOffer
	call House_Preview
	goto House_Sign_Answer
House_Sign_OldaleOffer:
	showmoneybox 0, 0
	msgbox House_Text_Buy, MSGBOX_YESNO
	hidemoneybox
House_Sign_Answer:
	goto_if_ne VAR_RESULT, YES, House_Close
	closemessage
	setvar VAR_0x8005, 0
	specialvar VAR_RESULT, HouseWorkbench_ChangeStage
	goto_if_eq VAR_RESULT, FALSE, House_Sign_NoMoney
	call House_RevealHouse
	msgbox House_Text_Bought, MSGBOX_DEFAULT
	call House_FinishReveal
	goto House_Close
House_Sign_NoMoney:
	msgbox House_Text_NoMoney, MSGBOX_DEFAULT
	goto House_Close
House_Sign_Owned:
	msgbox House_Text_Owned, MSGBOX_DEFAULT
	goto House_Close

House_EventScript_Workbench::
	lockall
	specialvar VAR_RESULT, HouseWorkbench_GetStage
	goto_if_eq VAR_RESULT, 0, House_Sign_Offer
House_Bench_Main:
	specialvar VAR_RESULT, HouseWorkbench_GetStage
	message House_Text_Workbench
	waitmessage
	goto_if_eq VAR_RESULT, 1, House_Bench_OfferStageTwo
	goto_if_eq VAR_RESULT, 2, House_Bench_OfferStageThree
	dynmultipush House_Menu_View, 5
	goto House_Bench_CheckDayCare
House_Bench_OfferStageTwo:
	dynmultipush House_Menu_StageTwo, 5
	goto House_Bench_CheckDayCare
House_Bench_OfferStageThree:
	dynmultipush House_Menu_StageThree, 5
House_Bench_CheckDayCare:
	specialvar VAR_RESULT, HouseDayCare_GetStatus
	goto_if_eq VAR_RESULT, 0, House_Bench_Choices
	goto_if_eq VAR_RESULT, 2, House_Bench_ViewDayCare
	dynmultipush House_Menu_OpenDayCare, 8
	goto House_Bench_Choices
House_Bench_ViewDayCare:
	dynmultipush House_Menu_ViewDayCare, 8
House_Bench_Choices:
	dynmultipush House_Menu_Craft, 0
	dynmultipush House_Menu_Place, 1
	dynmultipush House_Menu_Move, 2
	dynmultipush House_Menu_Store, 3
	dynmultipush House_Menu_Materials, 4
	specialvar VAR_RESULT, HouseFarm_GetStatus
	goto_if_eq VAR_RESULT, 0, House_Bench_ShowMenu
	dynmultipush House_Menu_BerryFarm, 7
House_Bench_ShowMenu:
	dynmultipush House_Menu_Close, 6
	dynmultistack 0, 0, FALSE, 5, FALSE, 5, DYN_MULTICHOICE_CB_NONE
	closemessage
	switch VAR_RESULT
	case 0, House_Bench_Craft
	case 1, House_Bench_Place
	case 2, House_Bench_Move
	case 3, House_Bench_Store
	case 4, House_Bench_Materials
	case 5, House_Bench_Upgrade
	case 7, HouseFarm_EventScript_Workbench
	case 8, House_Bench_DayCare
	goto House_Close

House_Bench_Materials:
	special HouseWorkbench_BufferSupplies
	msgbox House_Text_Materials, MSGBOX_DEFAULT
	goto House_Bench_Main

House_Bench_Upgrade:
	specialvar VAR_0x8005, HouseWorkbench_GetStage
	specialvar VAR_RESULT, HousePlot_GetProperty
	goto_if_ne VAR_RESULT, 0, House_Bench_OldaleUpgrade
	call House_Preview
	goto House_Bench_UpgradeAnswer
House_Bench_OldaleUpgrade:
	specialvar VAR_RESULT, HouseWorkbench_GetStage
	goto_if_eq VAR_RESULT, 3, House_Bench_MaxStage
	showmoneybox 0, 0
	msgbox House_Text_Upgrade, MSGBOX_YESNO
	hidemoneybox
House_Bench_UpgradeAnswer:
	goto_if_ne VAR_RESULT, YES, House_Bench_Main
	closemessage
	specialvar VAR_RESULT, HouseWorkbench_ChangeStage
	goto_if_eq VAR_RESULT, FALSE, House_Bench_NoMoney
	call House_RevealHouse
	specialvar VAR_RESULT, HouseWorkbench_GetStage
	msgbox House_Text_Upgraded, MSGBOX_DEFAULT
	call House_FinishReveal
	goto House_Bench_Main
House_Bench_NoMoney:
	msgbox House_Text_NoMoney, MSGBOX_DEFAULT
	goto House_Bench_Main
House_Bench_MaxStage:
	msgbox House_Text_MaxStage, MSGBOX_DEFAULT
	goto House_Bench_Main

House_Preview:
	fadescreen FADE_TO_BLACK
	special HousePreview_Open
	return

House_Bench_DayCare:
	fadescreen FADE_TO_BLACK
	special HousePreview_OpenDayCare
	goto_if_ne VAR_RESULT, YES, House_Bench_Main
	specialvar VAR_RESULT, HouseDayCare_TryBuild
	goto_if_eq VAR_RESULT, FALSE, House_Bench_NoMoney
	setvar VAR_0x8008, 1
	call House_RevealBuilding
	msgbox House_Text_DayCareBuilt, MSGBOX_DEFAULT
	call House_FinishReveal
	goto House_Bench_Main

House_RevealHouse:
	setvar VAR_0x8008, 0
House_RevealBuilding:
	callnative HouseReveal_Start
	playfanfare MUS_OBTAIN_ITEM
	delay 36
	return

House_FinishReveal:
	waitfanfare
	closemessage
	callnative HouseReveal_End
	return

House_Bench_Craft:
	setvar VAR_0x8006, 0
	message House_Text_ChooseRecipe
	goto House_Bench_Catalog
House_Bench_Place:
	setvar VAR_0x8006, HOUSE_EDIT_PLACE
	message House_Text_ChooseStored
House_Bench_Catalog:
	waitmessage
	setvar VAR_0x8005, 1
	setvar VAR_0x8007, 0
House_Catalog_Loop:
	specialvar VAR_RESULT, HouseWorkbench_CatalogEntry
	goto_if_eq VAR_RESULT, 0, House_Catalog_Ready
	goto_if_ne VAR_RESULT, 1, House_Catalog_Next
	dynmultipush gStringVar1, VAR_0x8005
	addvar VAR_0x8007, 1
House_Catalog_Next:
	addvar VAR_0x8005, 1
	goto House_Catalog_Loop
House_Catalog_Ready:
	goto_if_eq VAR_0x8007, 0, House_Catalog_Empty
	dynmultipush House_Menu_Back, 0
	dynmultistack 0, 0, FALSE, 5, FALSE, 1, DYN_MULTICHOICE_CB_NONE
	closemessage
	goto_if_eq VAR_RESULT, MULTI_B_PRESSED, House_Bench_Main
	goto_if_eq VAR_RESULT, 0, House_Bench_Main
	copyvar VAR_0x8005, VAR_RESULT
	goto_if_eq VAR_0x8006, HOUSE_EDIT_PLACE, House_Bench_Edit
	special HouseWorkbench_BufferRecipe
	msgbox gStringVar4, MSGBOX_YESNO
	goto_if_ne VAR_RESULT, YES, House_Bench_Craft
	specialvar VAR_RESULT, HouseWorkbench_Craft
	goto_if_eq VAR_RESULT, FALSE, House_Bench_CraftFailed
	playse SE_SHOP
	msgbox House_Text_Crafted, MSGBOX_DEFAULT
	goto House_Bench_Main
House_Catalog_Empty:
	closemessage
	msgbox House_Text_Empty, MSGBOX_DEFAULT
	goto House_Bench_Main
House_Bench_CraftFailed:
	msgbox gStringVar4, MSGBOX_DEFAULT
	goto House_Bench_Main

House_Bench_Move:
	setvar VAR_0x8006, HOUSE_EDIT_MOVE
	setvar VAR_0x8005, 0
	goto House_Bench_Edit
House_Bench_Store:
	setvar VAR_0x8006, HOUSE_EDIT_STORE
	setvar VAR_0x8005, 0
House_Bench_Edit:
	specialvar VAR_RESULT, HouseWorkbench_StartEditor
	goto_if_eq VAR_RESULT, FALSE, House_Bench_EditFailed
	goto_if_eq VAR_0x8006, HOUSE_EDIT_MOVE, House_Bench_MoveHelp
	goto_if_eq VAR_0x8006, HOUSE_EDIT_STORE, House_Bench_StoreHelp
	msgbox House_Text_PlaceHelp, MSGBOX_DEFAULT
	goto House_Close
House_Bench_MoveHelp:
	msgbox House_Text_MoveHelp, MSGBOX_DEFAULT
	goto House_Close
House_Bench_StoreHelp:
	msgbox House_Text_StoreHelp, MSGBOX_DEFAULT
	goto House_Close
House_Bench_EditFailed:
	goto_if_eq VAR_0x8006, HOUSE_EDIT_PLACE, House_Bench_Full
	msgbox House_Text_NoPlaced, MSGBOX_DEFAULT
	goto House_Bench_Main
House_Bench_Full:
	msgbox House_Text_Full, MSGBOX_DEFAULT
	goto House_Bench_Main

House_EventScript_EditorFeedback::
	lockall
	msgbox gStringVar4, MSGBOX_DEFAULT
	goto House_Close

House_EventScript_InteractBerry::
	lockall
	specialvar VAR_RESULT, HouseWorkbench_CheckCrop
	goto_if_eq VAR_RESULT, BERRY_STAGE_NO_BERRY, House_Berry_Empty
	goto_if_eq VAR_RESULT, BERRY_STAGE_BERRIES, House_Berry_Ripe
	goto_if_eq VAR_RESULT, BERRY_STAGE_PLANTED, House_Berry_Planted
	goto_if_eq VAR_RESULT, BERRY_STAGE_FLOWERING, House_Berry_Flowering
	msgbox House_Text_Growing, MSGBOX_DEFAULT
	goto House_Close
House_Berry_Empty:
	specialvar VAR_RESULT, PlayerHasBerries
	goto_if_eq VAR_RESULT, FALSE, House_Berry_NoSeeds
	msgbox House_Text_Plant, MSGBOX_YESNO
	goto_if_ne VAR_RESULT, YES, House_Close
	message House_Text_ChooseSeed
	waitmessage
	setvar VAR_0x8005, 0
	setvar VAR_0x8007, 0
House_Berry_SeedList:
	specialvar VAR_RESULT, HouseWorkbench_NextSeed
	goto_if_eq VAR_RESULT, FALSE, House_Berry_SeedListReady
	dynmultipush gStringVar1, VAR_0x8005
	addvar VAR_0x8007, 1
	goto House_Berry_SeedList
House_Berry_SeedListReady:
	goto_if_eq VAR_0x8007, 0, House_Berry_NoSeeds
	dynmultipush House_Menu_Back, 0
	dynmultistack 0, 0, FALSE, 5, FALSE, 255, DYN_MULTICHOICE_CB_NONE
	closemessage
	goto_if_eq VAR_RESULT, MULTI_B_PRESSED, House_Close
	goto_if_eq VAR_RESULT, 0, House_Close
	copyvar VAR_0x8005, VAR_RESULT
	specialvar VAR_RESULT, HouseWorkbench_Plant
	goto_if_eq VAR_RESULT, FALSE, House_Berry_PlantFailed
	msgbox House_Text_JustPlanted, MSGBOX_DEFAULT
	goto House_Close
House_Berry_NoSeeds:
	msgbox House_Text_NoSeeds, MSGBOX_DEFAULT
	goto House_Close
House_Berry_PlantFailed:
	msgbox House_Text_FailedPlant, MSGBOX_DEFAULT
	goto House_Close
House_Berry_Planted:
	msgbox House_Text_Sprouting, MSGBOX_DEFAULT
	goto House_Close
House_Berry_Flowering:
	msgbox House_Text_Flowering, MSGBOX_DEFAULT
	goto House_Close
House_Berry_Ripe:
	msgbox House_Text_Harvest, MSGBOX_YESNO
	goto_if_ne VAR_RESULT, YES, House_Close
	specialvar VAR_RESULT, HouseWorkbench_Harvest
	goto_if_eq VAR_RESULT, 0, House_Berry_NoRoom
	playfanfare MUS_OBTAIN_BERRY
	msgbox House_Text_Picked, MSGBOX_DEFAULT
	waitfanfare
	goto House_Close
House_Berry_NoRoom:
	msgbox House_Text_BagFull, MSGBOX_DEFAULT
House_Close:
	releaseall
	end

House_Menu_Craft:
	.string "Craft an item$"
House_Menu_Place:
	.string "Place from storage$"
House_Menu_Move:
	.string "Move an item$"
House_Menu_Store:
	.string "Put an item away$"
House_Menu_Materials:
	.string "Check materials$"
House_Menu_StageTwo:
	.string "Upgrade to Stage 2$"
House_Menu_StageThree:
	.string "Upgrade to Stage 3$"
House_Menu_View:
	.string "View house$"
House_Menu_OpenDayCare:
	.string "Open Day Care$"
House_Menu_ViewDayCare:
	.string "View Day Care$"
House_Menu_BerryFarm:
	.string "Berry farm$"
House_Menu_Back:
	.string "Back$"
House_Menu_Close:
	.string "Close$"
House_Text_Buy:
	.string "The house and yard are for sale.\nBuy this property for ¥{STR_VAR_3}?$"
House_Text_NoMoney:
	.string "You don't have enough money.$"
House_Text_Bought:
	.string "The house is yours! Use either\nworkbench to make it your own.$"
House_Text_Owned:
	.string "{PLAYER}'s house, stage {STR_VAR_1}.\nThe workbench handles upgrades.$"
House_Text_Workbench:
	.string "{STR_VAR_2} workbench\nWhat would you like to do?$"
House_Text_Materials:
	.string "Wood {STR_VAR_1}     Stone {STR_VAR_2}\nFibre {STR_VAR_3}\pCut trees for wood and grass for\nfibre. Smash rocks for stone.\pOn Route 103, you can also Cut the\nflowers beside the house for fibre.$"
House_Text_Upgrade:
	.string "Pay ¥{STR_VAR_3} to build the next\nstage of this house?$"
House_Text_Upgraded:
	.string "Your house is now stage {STR_VAR_1}!$"
House_Text_DayCareBuilt:
	.string "Your Day Care is open! Step inside\nwith a Pokémon you'd like to raise.$"
House_Text_MaxStage:
	.string "Your house is fully upgraded.$"
House_Text_ChooseRecipe:
	.string "Choose a recipe.$"
House_Text_ChooseStored:
	.string "Choose an item from storage.$"
House_Text_Empty:
	.string "There's nothing here to place.\nCraft an item at this workbench.$"
House_Text_Crafted:
	.string "{STR_VAR_1} went into storage.\nChoose Place from storage to use it.$"
House_Text_PlaceHelp:
	.string "Face the tile where you want it.\nPress A to place it or B to cancel.$"
House_Text_MoveHelp:
	.string "Face an item and press A. Then face\nits new tile and press A. B cancels.$"
House_Text_StoreHelp:
	.string "Face an item and press A to store\nit. Press B to cancel.$"
House_Text_NoPlaced:
	.string "You haven't placed anything here yet.$"
House_Text_Full:
	.string "This area is full. Put an item away\nto make room for another.$"
House_Text_Plant:
	.string "The berry plot is empty.\nPlant a Berry from your Bag?$"
House_Text_ChooseSeed:
	.string "Choose a Berry to plant.$"
House_Text_NoSeeds:
	.string "The soil is ready. Bring a Berry\nfrom your Bag to plant it here.$"
House_Text_JustPlanted:
	.string "You planted the {STR_VAR_1}!$"
House_Text_FailedPlant:
	.string "You couldn't plant that Berry.$"
House_Text_Sprouting:
	.string "The {STR_VAR_1} is in the soil.\nGive it some time to sprout.$"
House_Text_Growing:
	.string "The {STR_VAR_1} plant is growing.$"
House_Text_Flowering:
	.string "The {STR_VAR_1} plant is in bloom.$"
House_Text_Harvest:
	.string "The {STR_VAR_1} crop is ripe.\nPick the Berries?$"
House_Text_Picked:
	.string "You picked {STR_VAR_2} {STR_VAR_1}!$"
House_Text_BagFull:
	.string "Your Bag has no room for the crop.\nThe Berries are still on the plant.$"
