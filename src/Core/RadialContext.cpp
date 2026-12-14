///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  RadialContext.h
/// Description  :  Primary interface for radial menus.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "RadialContext.h"

#include <map>
#include <fstream>

#include "imgui/imgui_internal.h"
#include "imgui_extensions.h"
#include "nlohmann/json.hpp"
using json = nlohmann::json;

#include "Addon.h"
#include "Shared.h"
#include "Util.h"
#include "resource.h"
#include "StateObserver.h"

#define NORMAL_ITEM_COLOR ImColor(255, 255, 255, 255)
#define NORMAL_ITEM_COLOR_HOVER ImColor(245, 192, 67, 255)
#define SMALL_ITEM_COLOR ImColor(255, 255, 255, 0)
#define SMALL_ITEM_COLOR_HOVER ImColor(255, 255, 255, 255)

/* helpers start */
static bool HasChanges = false;

static std::mutex UnboundKeysMutex;
static std::map<EGameBinds, std::vector<std::string>> UnboundKeys;

void GameBindSelectable(ActionBase* aAction, const char* aLabel, EGameBinds aGameBind)
{
	bool isBound = APIDefs->GameBinds_IsBound(aGameBind);

	if (!isBound)
	{
		ImGui::PushStyleColor(ImGuiCol_Text, (ImVec4)ImColor(255, 255, 0, 255));
	}

	if (ImGui::Selectable((APIDefs->Localization_Translate(aLabel) + ("##" + std::to_string(aGameBind))).c_str()))
	{
		((ActionGameInputBind*)aAction)->Identifier = aGameBind;
		HasChanges = true;
	}

	if (!isBound)
	{
		ImGui::PopStyleColor();
		ImGui::TooltipGeneric("Bind this Game InputBind via the Nexus options in order to be able to use it.\nIt must match the game.");
	}
}

std::string GameBindToString(EGameBinds aGameBind)
{
	static std::map<EGameBinds, std::string> LookupTable =
	{
		// Movement
		{ GB_MoveForward, "((MoveForward))" },
		{ GB_MoveBackward, "((MoveBackward))" },
		{ GB_MoveLeft, "((MoveLeft))" },
		{ GB_MoveRight, "((MoveRight))" },
		{ GB_MoveTurnLeft, "((MoveTurnLeft))" },
		{ GB_MoveTurnRight, "((MoveTurnRight))" },
		{ GB_MoveDodge, "((MoveDodge))" },
		{ GB_MoveAutoRun, "((MoveAutoRun))" },
		{ GB_MoveWalk, "((MoveWalk))" },
		{ GB_MoveJump_SwimUp_FlyUp, "((MoveJump))"},
		{ GB_MoveSwimDown_FlyDown, "((MoveSwimDown))" },
		{ GB_MoveAboutFace, "((MoveAboutFace))" },

		// Skills
		{ GB_SkillWeaponSwap, "((SkillWeaponSwap))" },
		{ GB_SkillWeapon1, "((SkillWeapon1))" },
		{ GB_SkillWeapon2, "((SkillWeapon2))" },
		{ GB_SkillWeapon3, "((SkillWeapon3))" },
		{ GB_SkillWeapon4, "((SkillWeapon4))" },
		{ GB_SkillWeapon5, "((SkillWeapon5))" },
		{ GB_SkillHeal, "((SkillHeal))" },
		{ GB_SkillUtility1, "((SkillUtility1))" },
		{ GB_SkillUtility2, "((SkillUtility2))" },
		{ GB_SkillUtility3, "((SkillUtility3))" },
		{ GB_SkillElite, "((SkillElite))" },
		{ GB_SkillProfession1, "((SkillProfession1))" },
		{ GB_SkillProfession2, "((SkillProfession2))" },
		{ GB_SkillProfession3, "((SkillProfession3))" },
		{ GB_SkillProfession4, "((SkillProfession4))" },
		{ GB_SkillProfession5, "((SkillProfession5))" },
		{ GB_SkillProfession6, "((SkillProfession6))" },
		{ GB_SkillProfession7, "((SkillProfession7))" },
		{ GB_SkillSpecialAction, "((SkillSpecialAction))" },

		// Targeting
		{ GB_TargetAlert, "((TargetAlert))" },
		{ GB_TargetCall, "((TargetCall))" },
		{ GB_TargetTake, "((TargetTake))" },
		{ GB_TargetCallLocal, "((TargetCallLocal))" },
		{ GB_TargetTakeLocal, "((TargetTakeLocal))" },
		{ GB_TargetEnemyNearest, "((TargetEnemyNearest))" },
		{ GB_TargetEnemyNext, "((TargetEnemyNext))" },
		{ GB_TargetEnemyPrev, "((TargetEnemyPrev))" },
		{ GB_TargetAllyNearest, "((TargetAllyNearest))" },
		{ GB_TargetAllyNext, "((TargetAllyNext))" },
		{ GB_TargetAllyPrev, "((TargetAllyPrev))" },
		{ GB_TargetLock, "((TargetLock))" },
		{ GB_TargetSnapGroundTarget, "((TargetSnapGroundTarget))" },
		{ GB_TargetSnapGroundTargetToggle, "((TargetSnapGroundTargetToggle))" },
		{ GB_TargetAutoTargetingDisable, "((TargetAutoTargetingDisable))" },
		{ GB_TargetAutoTargetingToggle, "((TargetAutoTargetingToggle))" },
		{ GB_TargetAllyTargetingMode, "((TargetAllyTargetingMode))" },
		{ GB_TargetAllyTargetingModeToggle, "((TargetAllyTargetingModeToggle))" },

		// UI Binds
		{ GB_UiCommerce, "((UiCommerce))" }, // TradingPost
		{ GB_UiContacts, "((UiContacts))" },
		{ GB_UiGuild, "((UiGuild))" },
		{ GB_UiHero, "((UiHero))" },
		{ GB_UiInventory, "((UiInventory))" },
		{ GB_UiKennel, "((UiKennel))" }, // Pets
		{ GB_UiLogout, "((UiLogout))" },
		{ GB_UiMail, "((UiMail))" },
		{ GB_UiOptions, "((UiOptions))" },
		{ GB_UiParty, "((UiParty))" },
		{ GB_UiPvp, "((UiPvp))" },
		{ GB_UiPvpBuild, "((UiPvpBuild))" },
		{ GB_UiScoreboard, "((UiScoreboard))" },
		{ GB_UiSeasonalObjectivesShop, "((UiSeasonalObjectivesShop))" }, // Wizard's Vault
		{ GB_UiInformation, "((UiInformation))" },
		{ GB_UiChatToggle, "((UiChatToggle))" },
		{ GB_UiChatCommand, "((UiChatCommand))" },
		{ GB_UiChatFocus, "((UiChatFocus))" },
		{ GB_UiChatReply, "((UiChatReply))" },
		{ GB_UiToggle, "((UiToggle))" },
		{ GB_UiSquadBroadcastChatToggle, "((UiSquadBroadcastChatToggle))" },
		{ GB_UiSquadBroadcastChatCommand, "((UiSquadBroadcastChatCommand))" },
		{ GB_UiSquadBroadcastChatFocus, "((UiSquadBroadcastChatFocus))" },

		// Camera
		{ GB_CameraFree, "((CameraFree))" },
		{ GB_CameraZoomIn, "((CameraZoomIn))" },
		{ GB_CameraZoomOut, "((CameraZoomOut))" },
		{ GB_CameraReverse, "((CameraReverse))" },
		{ GB_CameraActionMode, "((CameraActionMode))" },
		{ GB_CameraActionModeDisable, "((CameraActionModeDisable))" },

		// Screenshots
		{ GB_ScreenshotNormal, "((ScreenshotNormal))" },
		{ GB_ScreenshotStereoscopic, "((ScreenshotStereoscopic))" },

		// Map
		{ GB_MapToggle, "((MapToggle))" },
		{ GB_MapFocusPlayer, "((MapFocusPlayer))" },
		{ GB_MapFloorDown, "((MapFloorDown))" },
		{ GB_MapFloorUp, "((MapFloorUp))" },
		{ GB_MapZoomIn, "((MapZoomIn))" },
		{ GB_MapZoomOut, "((MapZoomOut))" },

		// Mounts
		{ GB_SpumoniToggle, "((SpumoniToggle))" },
		{ GB_SpumoniMovement, "((SpumoniMovement))" },
		{ GB_SpumoniSecondaryMovement, "((SpumoniSecondaryMovement))" },
		{ GB_SpumoniMAM01, "((SpumoniMAM01))" }, // Raptor
		{ GB_SpumoniMAM02, "((SpumoniMAM02))" }, // Springer
		{ GB_SpumoniMAM03, "((SpumoniMAM03))" }, // Skimmer
		{ GB_SpumoniMAM04, "((SpumoniMAM04))" }, // Jackal
		{ GB_SpumoniMAM05, "((SpumoniMAM05))" }, // Griffon
		{ GB_SpumoniMAM06, "((SpumoniMAM06))" }, // RollerBeetle
		{ GB_SpumoniMAM07, "((SpumoniMAM07))" }, // Warclaw
		{ GB_SpumoniMAM08, "((SpumoniMAM08))" }, // Skyscale
		{ GB_SpumoniMAM09, "((SpumoniMAM09))" }, // SiegeTurtle

		// Spectator Binds
		{ GB_SpectatorNearestFixed, "((SpectatorNearestFixed))" },
		{ GB_SpectatorNearestPlayer, "((SpectatorNearestPlayer))" },
		{ GB_SpectatorPlayerRed1, "((SpectatorPlayerRed1))" },
		{ GB_SpectatorPlayerRed2, "((SpectatorPlayerRed2))" },
		{ GB_SpectatorPlayerRed3, "((SpectatorPlayerRed3))" },
		{ GB_SpectatorPlayerRed4, "((SpectatorPlayerRed4))" },
		{ GB_SpectatorPlayerRed5, "((SpectatorPlayerRed5))" },
		{ GB_SpectatorPlayerBlue1, "((SpectatorPlayerBlue1))" },
		{ GB_SpectatorPlayerBlue2, "((SpectatorPlayerBlue2))" },
		{ GB_SpectatorPlayerBlue3, "((SpectatorPlayerBlue3))" },
		{ GB_SpectatorPlayerBlue4, "((SpectatorPlayerBlue4))" },
		{ GB_SpectatorPlayerBlue5, "((SpectatorPlayerBlue5))" },
		{ GB_SpectatorFreeCamera, "((SpectatorFreeCamera))" },
		{ GB_SpectatorFreeCameraMode, "((SpectatorFreeCameraMode))" },
		{ GB_SpectatorFreeMoveForward, "((SpectatorFreeMoveForward))" },
		{ GB_SpectatorFreeMoveBackward, "((SpectatorFreeMoveBackward))" },
		{ GB_SpectatorFreeMoveLeft, "((SpectatorFreeMoveLeft))" },
		{ GB_SpectatorFreeMoveRight, "((SpectatorFreeMoveRight))" },
		{ GB_SpectatorFreeMoveUp, "((SpectatorFreeMoveUp))" },
		{ GB_SpectatorFreeMoveDown, "((SpectatorFreeMoveDown))" },

		// Squad Markers
		{ GB_SquadMarkerPlaceWorld1, "((SquadMarkerPlaceWorld1))" }, // Arrow
		{ GB_SquadMarkerPlaceWorld2, "((SquadMarkerPlaceWorld2))" }, // Circle
		{ GB_SquadMarkerPlaceWorld3, "((SquadMarkerPlaceWorld3))" }, // Heart
		{ GB_SquadMarkerPlaceWorld4, "((SquadMarkerPlaceWorld4))" }, // Square
		{ GB_SquadMarkerPlaceWorld5, "((SquadMarkerPlaceWorld5))" }, // Star
		{ GB_SquadMarkerPlaceWorld6, "((SquadMarkerPlaceWorld6))" }, // Swirl
		{ GB_SquadMarkerPlaceWorld7, "((SquadMarkerPlaceWorld7))" }, // Triangle
		{ GB_SquadMarkerPlaceWorld8, "((SquadMarkerPlaceWorld8))" }, // Cross
		{ GB_SquadMarkerClearAllWorld, "((SquadMarkerClearAllWorld))" },
		{ GB_SquadMarkerSetAgent1, "((SquadMarkerSetAgent1))" }, // Arrow
		{ GB_SquadMarkerSetAgent2, "((SquadMarkerSetAgent2))" }, // Circle
		{ GB_SquadMarkerSetAgent3, "((SquadMarkerSetAgent3))" }, // Heart
		{ GB_SquadMarkerSetAgent4, "((SquadMarkerSetAgent4))" }, // Square
		{ GB_SquadMarkerSetAgent5, "((SquadMarkerSetAgent5))" }, // Star
		{ GB_SquadMarkerSetAgent6, "((SquadMarkerSetAgent6))" }, // Swirl
		{ GB_SquadMarkerSetAgent7, "((SquadMarkerSetAgent7))" }, // Triangle
		{ GB_SquadMarkerSetAgent8, "((SquadMarkerSetAgent8))" }, // Cross
		{ GB_SquadMarkerClearAllAgent, "((SquadMarkerClearAllAgent))" },

		// Mastery Skills
		{ GB_MasteryAccess, "((MasteryAccess))" },
		{ GB_MasteryAccess01, "((MasteryAccess01))" }, // Fishing
		{ GB_MasteryAccess02, "((MasteryAccess02))" }, // Skiff
		{ GB_MasteryAccess03, "((MasteryAccess03))" }, // Jade Bot Waypoint
		{ GB_MasteryAccess04, "((MasteryAccess04))" }, // Rift Scan
		{ GB_MasteryAccess05, "((MasteryAccess05))" }, // Skyscale
		{ GB_MasteryAccess06, "((MasteryAccess06))" }, // Homestead Doorway

		// Miscellaneous Binds
		{ GB_MiscAoELoot, "((MiscAoELoot))" },
		{ GB_MiscInteract, "((MiscInteract))" },
		{ GB_MiscShowEnemies, "((MiscShowEnemies))" },
		{ GB_MiscShowAllies, "((MiscShowAllies))" },
		{ GB_MiscCombatStance, "((MiscCombatStance))" }, // Stow/Draw
		{ GB_MiscToggleLanguage, "((MiscToggleLanguage))" },
		{ GB_MiscTogglePetCombat, "((MiscTogglePetCombat))" },
		{ GB_MiscToggleFullScreen, "((MiscToggleFullScreen))" },
		{ GB_MiscToggleDecorationMode, "((MiscToggleDecorationMode))" }, // Decoration Mode

		// Toys/Novelties
		{ GB_ToyUseDefault, "((ToyUseDefault))" },
		{ GB_ToyUseSlot1, "((ToyUseSlot1))" }, // Chair
		{ GB_ToyUseSlot2, "((ToyUseSlot2))" }, // Instrument
		{ GB_ToyUseSlot3, "((ToyUseSlot3))" }, // Held Item
		{ GB_ToyUseSlot4, "((ToyUseSlot4))" }, // Toy
		{ GB_ToyUseSlot5, "((ToyUseSlot5))" }, // Tonic
		//ToyUseSlot6 unused

		// Build Templates
		{ GB_Loadout1, "((Loadout1))" },
		{ GB_Loadout2, "((Loadout2))" },
		{ GB_Loadout3, "((Loadout3))" },
		{ GB_Loadout4, "((Loadout4))" },
		{ GB_Loadout5, "((Loadout5))" },
		{ GB_Loadout6, "((Loadout6))" },
		{ GB_Loadout7, "((Loadout7))" },
		{ GB_Loadout8, "((Loadout8))" },
		{ GB_Loadout9, "((Loadout9))" },

		// Equipment Templates
		{ GB_GearLoadout1, "((GearLoadout1))" },
		{ GB_GearLoadout2, "((GearLoadout2))" },
		{ GB_GearLoadout3, "((GearLoadout3))" },
		{ GB_GearLoadout4, "((GearLoadout4))" },
		{ GB_GearLoadout5, "((GearLoadout5))" },
		{ GB_GearLoadout6, "((GearLoadout6))" },
		{ GB_GearLoadout7, "((GearLoadout7))" },
		{ GB_GearLoadout8, "((GearLoadout8))" },
		{ GB_GearLoadout9, "((GearLoadout9))" }
	};

	return LookupTable[aGameBind];
}

std::string ConditionsToString(Conditions* aConditions, bool* aLinkWithPrevious = nullptr)
{
	std::string str;
	if (aConditions->IsCombat         != EObserveBoolean::Either) { str.append(aConditions->IsCombat == EObserveBoolean::True ? "- Is in combat\n" : "- Is out of combat\n"); }
	if (aConditions->IsMounted == EObserveMount::Any)
	{
		str.append("- Is mounted\n");
	}
	else if (aConditions->IsMounted == EObserveMount::Either)
	{
		/* nop */
	}
	else if (aConditions->IsMounted == EObserveMount::NotMounted)
	{
		str.append("- Is not mounted\n");
	}
	else
	{
		str.append("- Is on " + StateObserver::StateToString(aConditions->IsMounted) + "\n");
	}
	if (aConditions->IsCommander      != EObserveBoolean::Either) { str.append(aConditions->IsCommander == EObserveBoolean::True ? "- Has commander tag\n" : "- Does not have commander tag\n"); }
	if (aConditions->IsCompetitive    != EObserveBoolean::Either) { str.append(aConditions->IsCompetitive == EObserveBoolean::True ? "- Is in WvW/PvP\n" : "- Is in PvE\n"); }
	if (aConditions->IsMapOpen        != EObserveBoolean::Either) { str.append(aConditions->IsMapOpen == EObserveBoolean::True ? "- Map is open\n" : "- Map is closed\n"); }
	if (aConditions->IsTextboxActive  != EObserveBoolean::Either) { str.append(aConditions->IsTextboxActive == EObserveBoolean::True ? "- Textbox focused\n" : "- Textbox not focused\n"); }
	if (aConditions->IsInstance       != EObserveBoolean::Either) { str.append(aConditions->IsInstance == EObserveBoolean::True ? "- Is in instance\n" : "- Is not in instance\n"); }

	/* derived game states */
	if (aConditions->IsGameplay       != EObserveBoolean::Either) { str.append(aConditions->IsGameplay == EObserveBoolean::True ? "- Is gameplay\n" : "- Is loading screen/cutscene/character select\n"); }

	/* derived positional states */
	if (aConditions->IsUnderwater     != EObserveBoolean::Either) { str.append(aConditions->IsUnderwater == EObserveBoolean::True ? "- Is underwater\n" : "- Is terrestrial\n"); }
	if (aConditions->IsOnWaterSurface != EObserveBoolean::Either) { str.append(aConditions->IsOnWaterSurface == EObserveBoolean::True ? "- Is on water surface\n" : "- Is not on water surface\n"); }
	if (aConditions->IsAirborne       != EObserveBoolean::Either) { str.append(aConditions->IsAirborne == EObserveBoolean::True ? "- Is airborne" : "- Is not airborne"); }

	if (!str.empty())
	{
		str = "Required conditions:\n" + str;
	}

	if (aLinkWithPrevious != nullptr && *aLinkWithPrevious)
	{
		if (!str.empty())
		{
			str.append("\n");
		}
		str.append("Linked with previous.");
	}
	return str;
}
/* helpers end */

bool ConditionSelectable(std::string aName, EObserveBoolean* aState, const char* aHelpTooltip = nullptr)
{
	ImGui::TableNextRow();
	ImGui::TableSetColumnIndex(0);
	float width = ImGui::GetColumnWidth();
	ImGui::Text(aName.c_str());
	if (aHelpTooltip)
	{
		ImGui::HelpMarker(aHelpTooltip);
	}

	ImGui::TableSetColumnIndex(1);
	std::string state;
	switch (*aState)
	{
		case EObserveBoolean::Either:
			state = "Either";
			break;
		case EObserveBoolean::False:
			state = "Must be false";
			break;
		case EObserveBoolean::True:
			state = "Must be true";
			break;
	}
	ImGui::PushItemWidth(width);
	if (ImGui::BeginCombo(("##observestate" + aName).c_str(), state.c_str()))
	{
		if (ImGui::Selectable("Either"))
		{
			*aState = EObserveBoolean::Either;
		}
		if (ImGui::Selectable("Must be false"))
		{
			*aState = EObserveBoolean::False;
		}
		if (ImGui::Selectable("Must be true"))
		{
			*aState = EObserveBoolean::True;
		}
		ImGui::EndCombo();
	}

	ImGui::TableSetColumnIndex(2);
	if (ImGui::Button(("Apply to all##applyallcondsel" + aName).c_str()))
	{
		return true;
	}

	return false;
}

bool ConditionSelectable(std::string aName, EObserveMount* aState, const char* aHelpTooltip = nullptr)
{
	ImGui::TableNextRow();
	ImGui::TableSetColumnIndex(0);
	float width = ImGui::GetColumnWidth();
	ImGui::Text(aName.c_str());
	if (aHelpTooltip)
	{
		ImGui::HelpMarker(aHelpTooltip);
	}

	ImGui::TableSetColumnIndex(1);
	std::string state;
	switch (*aState)
	{
		default:
		case EObserveMount::Any:
			state = "Any Mount";
			break;
		case EObserveMount::Either:
			state = "Either";
			break;
		case EObserveMount::NotMounted:
			state = "Not Mounted";
			break;
		case EObserveMount::Jackal:
			state = "Jackal";
			break;
		case EObserveMount::Griffon:
			state = "Griffon";
			break;
		case EObserveMount::Springer:
			state = "Springer";
			break;
		case EObserveMount::Skimmer:
			state = "Skimmer";
			break;
		case EObserveMount::Raptor:
			state = "Raptor";
			break;
		case EObserveMount::RollerBeetle:
			state = "Roller Beetle";
			break;
		case EObserveMount::Warclaw:
			state = "Warclaw";
			break;
		case EObserveMount::Skyscale:
			state = "Skyscale";
			break;
		case EObserveMount::Skiff:
			state = "Skiff";
			break;
		case EObserveMount::SiegeTurtle:
			state = "Siege Turtle";
			break;
	}
	ImGui::PushItemWidth(width);
	if (ImGui::BeginCombo(("##observestate" + aName).c_str(), state.c_str()))
	{
		if (ImGui::Selectable("Either"))
		{
			*aState = EObserveMount::Either;
		}

		if (ImGui::Selectable("Any Mount"))
		{
			*aState = EObserveMount::Any;
		}

		if (ImGui::Selectable("Not Mounted"))
		{
			*aState = EObserveMount::NotMounted;
		}
		
		if (ImGui::Selectable("Raptor"))
		{
			*aState = EObserveMount::Raptor;
		}
		if (ImGui::Selectable("Springer"))
		{
			*aState = EObserveMount::Springer;
		}
		if (ImGui::Selectable("Skimmer"))
		{
			*aState = EObserveMount::Skimmer;
		}
		if (ImGui::Selectable("Jackal"))
		{
			*aState = EObserveMount::Jackal;
		}
		if (ImGui::Selectable("Griffon"))
		{
			*aState = EObserveMount::Griffon;
		}
		if (ImGui::Selectable("Roller Beetle"))
		{
			*aState = EObserveMount::RollerBeetle;
		}
		if (ImGui::Selectable("Warclaw"))
		{
			*aState = EObserveMount::Warclaw;
		}
		if (ImGui::Selectable("Skyscale"))
		{
			*aState = EObserveMount::Skyscale;
		}
		if (ImGui::Selectable("Skiff"))
		{
			*aState = EObserveMount::Skiff;
		}
		if (ImGui::Selectable("Siege Turtle"))
		{
			*aState = EObserveMount::SiegeTurtle;
		}
		ImGui::EndCombo();
	}

	ImGui::TableSetColumnIndex(2);
	if (ImGui::Button(("Apply to all##applyallcondsel" + aName).c_str()))
	{
		return true;
	}

	return false;
}

int ConditionEditor(std::string aName, Conditions* aConditions, std::string aApplyAllInfo, bool* aPreviousReq = nullptr)
{
	std::string popupName = "ConditionEditor##" + aName;

	if (ImGui::Button(aName.c_str()))
	{
		ImGui::OpenPopup(popupName.c_str());
	}

	int stateIndex = -1;

	if (ImGui::BeginPopupContextItem(popupName.c_str()))
	{
		if (ImGui::BeginTable("##conditioneditortable", 3))
		{
			/* direct states */
			if (ConditionSelectable("Is in combat", &aConditions->IsCombat)) { stateIndex = 0; };
			if (ConditionSelectable("Is mounted", &aConditions->IsMounted)) { stateIndex = 1; };
			if (ConditionSelectable("Is commander", &aConditions->IsCommander)) { stateIndex = 2; };
			if (ConditionSelectable("Is in PvP/WvW", &aConditions->IsCompetitive)) { stateIndex = 3; };
			if (ConditionSelectable("Is map open", &aConditions->IsMapOpen)) { stateIndex = 4; };
			if (ConditionSelectable("Is textbox active", &aConditions->IsTextboxActive)) { stateIndex = 5; };
			if (ConditionSelectable("Is in instance", &aConditions->IsInstance)) { stateIndex = 6; };

			/* derived game states */
			if (ConditionSelectable("Is gameplay", &aConditions->IsGameplay)) { stateIndex = 7; };

			/* derived positional states */
			if (ConditionSelectable("Is underwater", &aConditions->IsUnderwater)) { stateIndex = 8; };
			if (ConditionSelectable("Is on water surface", &aConditions->IsOnWaterSurface)) { stateIndex = 9; };
			if (ConditionSelectable("Is airborne", &aConditions->IsAirborne, "Will be true when falling, gliding using an updraft, or after jumping.")) { stateIndex = 10; };
			
			ImGui::EndTable();
		}

		if (aPreviousReq)
		{
			if (ImGui::Checkbox("Link with previous action", aPreviousReq))
			{
				HasChanges = true;
			}
			ImGui::HelpMarker("Besides the set conditions, setting this means that the previous action must have executed for this one to be able to.");
		}

		if (!aApplyAllInfo.empty())
		{
			ImGui::TextDisabled(aApplyAllInfo.c_str());
		}

		if (ImGui::Button(("Apply all conditions to all##applyallcondstoall_whataname" + aName).c_str()))
		{
			stateIndex = -99;
		}

		if (ImGui::Button("Done##ConditionEditor"))
		{
			ImGui::CloseCurrentPopup();
		}

		ImGui::EndPopup();
	}

	return stateIndex;
}

void CRadialContext::CreateDefaultMountRadial()
{
	unsigned int col = ImColor(255, 255, 255, 255);
	unsigned int colHov = ImColor(245, 192, 67, 255);

	CRadialMenu* mounts = this->Add(PacksDirectory / "Mounts.json", "Mounts", ERadialType::Normal);

	if (!std::filesystem::exists(IconsDirectory / "ICON_RAPTOR.png")) { Resources::Unpack(SelfModule, IconsDirectory / "ICON_RAPTOR.png", ICON_RAPTOR, "PNG", true); }
	mounts->AddItem("Raptor", col, colHov, EIconType::File, "addons\\RadialMenus\\icons\\ICON_RAPTOR.png");
	mounts->AddItemAction("Raptor", EActionType::GameInputBind, GB_SpumoniMAM01);

	if (!std::filesystem::exists(IconsDirectory / "ICON_SPRINGER.png")) { Resources::Unpack(SelfModule, IconsDirectory / "ICON_SPRINGER.png", ICON_SPRINGER, "PNG", true); }
	mounts->AddItem("Springer", col, colHov, EIconType::File, "addons\\RadialMenus\\icons\\ICON_SPRINGER.png");
	mounts->AddItemAction("Springer", EActionType::GameInputBind, GB_SpumoniMAM02);

	if (!std::filesystem::exists(IconsDirectory / "ICON_SKIMMER.png")) { Resources::Unpack(SelfModule, IconsDirectory / "ICON_SKIMMER.png", ICON_SKIMMER, "PNG", true); }
	mounts->AddItem("Skimmer", col, colHov, EIconType::File, "addons\\RadialMenus\\icons\\ICON_SKIMMER.png");
	mounts->AddItemAction("Skimmer", EActionType::GameInputBind, GB_SpumoniMAM03);

	if (!std::filesystem::exists(IconsDirectory / "ICON_JACKAL.png")) { Resources::Unpack(SelfModule, IconsDirectory / "ICON_JACKAL.png", ICON_JACKAL, "PNG", true); }
	mounts->AddItem("Jackal", col, colHov, EIconType::File, "addons\\RadialMenus\\icons\\ICON_JACKAL.png");
	mounts->AddItemAction("Jackal", EActionType::GameInputBind, GB_SpumoniMAM04);

	if (!std::filesystem::exists(IconsDirectory / "ICON_GRIFFON.png")) { Resources::Unpack(SelfModule, IconsDirectory / "ICON_GRIFFON.png", ICON_GRIFFON, "PNG", true); }
	mounts->AddItem("Griffon", col, colHov, EIconType::File, "addons\\RadialMenus\\icons\\ICON_GRIFFON.png");
	mounts->AddItemAction("Griffon", EActionType::GameInputBind, GB_SpumoniMAM05);

	if (!std::filesystem::exists(IconsDirectory / "ICON_ROLLERBEETLE.png")) { Resources::Unpack(SelfModule, IconsDirectory / "ICON_ROLLERBEETLE.png", ICON_ROLLERBEETLE, "PNG", true); }
	mounts->AddItem("Roller Beetle", col, colHov, EIconType::File, "addons\\RadialMenus\\icons\\ICON_ROLLERBEETLE.png");
	mounts->AddItemAction("Roller Beetle", EActionType::GameInputBind, GB_SpumoniMAM06);

	if (!std::filesystem::exists(IconsDirectory / "ICON_WARCLAW.png")) { Resources::Unpack(SelfModule, IconsDirectory / "ICON_WARCLAW.png", ICON_WARCLAW, "PNG", true); }
	mounts->AddItem("Warclaw", col, colHov, EIconType::File, "addons\\RadialMenus\\icons\\ICON_WARCLAW.png");
	mounts->AddItemAction("Warclaw", EActionType::GameInputBind, GB_SpumoniMAM07);

	if (!std::filesystem::exists(IconsDirectory / "ICON_SKYSCALE.png")) { Resources::Unpack(SelfModule, IconsDirectory / "ICON_SKYSCALE.png", ICON_SKYSCALE, "PNG", true); }
	mounts->AddItem("Skyscale", col, colHov, EIconType::File, "addons\\RadialMenus\\icons\\ICON_SKYSCALE.png");
	mounts->AddItemAction("Skyscale", EActionType::GameInputBind, GB_SpumoniMAM08);

	if (!std::filesystem::exists(IconsDirectory / "ICON_SIEGETURTLE.png")) { Resources::Unpack(SelfModule, IconsDirectory / "ICON_SIEGETURTLE.png", ICON_SIEGETURTLE, "PNG", true); }
	mounts->AddItem("Siege Turtle", col, colHov, EIconType::File, "addons\\RadialMenus\\icons\\ICON_SIEGETURTLE.png");
	mounts->AddItemAction("Siege Turtle", EActionType::GameInputBind, GB_SpumoniMAM09);

	this->Save();
}

void CRadialContext::Load()
{
	const std::lock_guard<std::mutex> lock(this->Mutex);
	this->LoadInternal();
}

void CRadialContext::Save()
{
	const std::lock_guard<std::mutex> lock(this->Mutex);
	this->SaveInternal();
}

void CRadialContext::Activate(CRadialMenu* aRadial)
{
	if (!aRadial) { return; }

	if (this->ActiveRadial)
	{
		ESelectionMode mode = this->ActiveRadial->GetSelectionMode();
		/* if there's an active radial and the keybind is pressed again with click mode -> cancel */
		if (mode == ESelectionMode::Click || mode == ESelectionMode::Hover)
		{
			this->Release(ESelectionMode::Escape);
		}
	}
	else if(aRadial->Activate())
	{
		this->ActiveRadial = aRadial;
	}
}

bool CRadialContext::Release(ESelectionMode aMode)
{
	if (!this->ActiveRadial) { return false; }

	ESelectionMode targetMode = this->ActiveRadial->GetSelectionMode();

	switch (aMode)
	{
		default:
		case ESelectionMode::None: { return false; }
		case ESelectionMode::Click:
		{
			if (!(targetMode == ESelectionMode::Click || targetMode == ESelectionMode::ReleaseOrClick)) { return false; }
			this->ActiveRadial->Release();
			break;
		}
		case ESelectionMode::Release:
		{
			if (!(targetMode == ESelectionMode::Release || targetMode == ESelectionMode::ReleaseOrClick)) { return false; }
			this->ActiveRadial->Release();
			break;
		}
		case ESelectionMode::Hover:
		{
			if (targetMode != ESelectionMode::Hover) { return false; }
			this->ActiveRadial->Release();
			break;
		}
		case ESelectionMode::Escape:
		{
			this->ActiveRadial->Release(ESelectionMode::Escape);
			break;
		}
		case ESelectionMode::SingleItem:
		{
			this->ActiveRadial->Release(ESelectionMode::SingleItem);
			break;
		}
	}

	this->ActiveRadial = nullptr;

	return true;
}

void CRadialContext::Render()
{
	const std::lock_guard<std::mutex> lock(this->Mutex);

	for (CRadialMenu* radial : this->Radials)
	{
		if (radial->Render())
		{
			this->Release(ESelectionMode::Hover);
		}
	}

	this->ItemProcessor.Render();
}

void CRadialContext::RenderEditorTab()
{
	float width = ImGui::GetWindowContentRegionWidth();

	if (ImGui::BeginTabItem("Editor##radialmenus"))
	{
		if (ImGui::Button("Reload radials"))
		{
			this->LoadInternal();
		}
		ImGui::SameLine();

		bool showChangeInfo = HasChanges;

		if (showChangeInfo) { ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1, 1, 0, 1)); }
		if (ImGui::Button("Save changes"))
		{
			this->SaveInternal();
		}
		if (showChangeInfo) { ImGui::PopStyleColor(); }
		ImGui::SameLine();
		if (ImGui::Button("Open folder"))
		{
			ShellExecuteA(NULL, "explore", PacksDirectory.string().c_str(), NULL, NULL, SW_SHOW);
		}
		ImGui::SameLine();
		if (ImGui::Button("New radial"))
		{
			std::thread([this]() {
				OPENFILENAME ofn{};
				char buff[MAX_PATH]{};
				char initialDir[MAX_PATH]{};
				strcpy_s(initialDir, PacksDirectory.string().c_str());

				ofn.lStructSize = sizeof(OPENFILENAME);
				ofn.hwndOwner = 0;
				ofn.lpstrFile = buff;
				ofn.nMaxFile = MAX_PATH;
				ofn.lpstrFilter = "JSON\0*.json";
				ofn.Flags = OFN_PATHMUSTEXIST | OFN_CREATEPROMPT;
				ofn.lpstrInitialDir = initialDir;

				if (GetSaveFileName(&ofn))
				{
					std::filesystem::path path = ofn.lpstrFile != 0 ? ofn.lpstrFile : std::filesystem::path{};

					if (path.extension() != ".json")
					{
						path += ".json";
					}

					if (!path.empty())
					{
						if (std::filesystem::exists(path))
						{
							this->Remove(path);
						}
						this->Add(path, "New Radial " + std::to_string(this->GetLowestUnusedID()));
					}
				}
			}).detach();
		}

		if (showChangeInfo)
		{
			ImGui::TextColored(ImVec4(1, 1, 0, 1), "You might have unsaved changes.");
		}

		std::lock_guard<std::mutex> uklock(UnboundKeysMutex);
		{
			std::vector<EGameBinds> ukerase;

			/* check all binds again */
			for (auto& [bind, users] : UnboundKeys)
			{
				if (APIDefs->GameBinds_IsBound(bind))
				{
					ukerase.push_back(bind);
				}
			}

			/* erase those that are now tracked */
			for (EGameBinds bind : ukerase)
			{
				UnboundKeys.erase(bind);
			}
		}

		if (UnboundKeys.size() > 0)
		{
			ImGui::TextColored(ImVec4(1, 1, 0, 1), "Some radial menus may not function as intended. Some binds are missing. (?)");
			if (ImGui::IsItemHovered())
			{
				ImGui::BeginTooltip();
				ImGui::Text("Set the missing binds in the Nexus Game Keybinds settings.\nThey should match the bind you are using in-game.");
				ImGui::Text("Missing binds:");
				for (auto& [bindId, users] : UnboundKeys)
				{
					ImGui::Text(APIDefs->Localization_Translate(GameBindToString(bindId).c_str()));
					ImGui::SameLine();
					std::string usersStr = "used by ";
					for (size_t i = 0; i < users.size(); i++)
					{
						if (i == users.size() - 1)
						{
							usersStr.append(users[i]);
						}
						else
						{
							usersStr.append(users[i] + ", ");
						}
					}
					ImGui::TextDisabled(usersStr.c_str());
				}
				ImGui::EndTooltip();
			}
		}

		ImGui::BeginChild("##radialeditor", ImVec2(width / 6 * 2, 0));

		ImGui::TextDisabled("Select Radial Menu:");
		std::string radDel;
		for (CRadialMenu* radial : this->Radials)
		{
			if (ImGui::TreeNode(radial->GetName().c_str()))
			{
				std::string popupName = "RadialCtxMenu#" + radial->GetName();
				if (ImGui::BeginPopupContextItem(popupName.c_str()))
				{
					if (ImGui::Button("Delete"))
					{
						radDel = radial->GetName();
					}
					ImGui::EndPopup();
				}
				ImGui::OpenPopupOnItemClick(popupName.c_str(), 1);

				if (ImGui::Selectable(("Settings##" + radial->GetName()).c_str(), this->EditingMenu == radial && this->EditingItem == nullptr))
				{
					this->EditingMenu = radial;
					this->EditingItem = nullptr;
				}
				ImGui::Separator();

				int capacity = radial->GetCapacity();
				std::vector<RadialItem*> items = radial->GetItems();

				int i = 0;
				for (RadialItem* item : items)
				{
					ImGui::TextDisabled("Item");
					ImGui::SameLine();
					
					float btnSz = ImGui::GetFrameHeight();
					float btnPad = ImGui::GetStyle().ItemSpacing.x;

					if (ImGui::Selectable(item->Identifier.c_str(), this->EditingItem == item, 0, ImVec2(ImGui::GetContentRegionAvailWidth() - ((btnSz * 3) + (btnPad) * 3), 0)))
					{
						this->EditingMenu = radial;
						this->EditingItem = item;
					}
					ImGui::SameLine();
					if (ImGui::ArrowButtonCondDisabled(("up_radialitem##" + std::to_string(i)).c_str(), ImGuiDir_Up, i == 0))
					{
						radial->MoveItemUp(item->Identifier);
						HasChanges = true;
					}
					ImGui::SameLine();
					if (ImGui::ArrowButtonCondDisabled(("dn_radialitem##" + std::to_string(i)).c_str(), ImGuiDir_Down, i == items.size() - 1))
					{
						radial->MoveItemDown(item->Identifier);
						HasChanges = true;
					}
					ImGui::SameLine();
					if (ImGui::CrossButton(("x_radialitem##" + std::to_string(i)).c_str()))
					{
						this->Release(ESelectionMode::Escape);
						radial->RemoveItem(item->Identifier);
						if (this->EditingItem == item)
						{
							this->EditingItem = nullptr;
						}
						HasChanges = true;
					}

					i++;
				}

				if (ImGui::Button(("Add New Item##" + radial->GetName()).c_str(), ImVec2(ImGui::GetWindowContentRegionWidth() - ImGui::GetCursorPosX(), 0)))
				{
					radial->AddItem(std::string(), NORMAL_ITEM_COLOR, NORMAL_ITEM_COLOR_HOVER, EIconType::None, "");
					HasChanges = true;
				}
				if (capacity < items.size())
				{
					ImGui::TextColored(ImColor(255, 255, 0, 255), "Only %d items will be drawn.", capacity);
				}

				ImGui::TreePop();
			}
			else
			{
				std::string popupName = "RadialCtxMenu#" + radial->GetName();
				if (ImGui::BeginPopupContextItem(popupName.c_str()))
				{
					if (ImGui::Button("Delete"))
					{
						radDel = radial->GetName();
					}
					ImGui::EndPopup();
				}
				ImGui::OpenPopupOnItemClick(popupName.c_str(), 1);
			}
		}

		if (!radDel.empty())
		{
			this->Release(ESelectionMode::Escape);
			this->Remove(radDel);
			this->EditingItem = nullptr;
			this->EditingMenu = nullptr;
		}
		ImGui::EndChild();

		ImGui::SameLine();

		ImGui::BeginChild("##radialitemeditor", ImVec2(width / 6 * 4, 0));
		if (this->EditingMenu && !this->EditingItem) /* editing general menu settings */
		{
			ImGui::TextDisabled("ID: %d", this->EditingMenu->GetID());
			ImGui::TextDisabled("Path: %s", this->EditingMenu->GetPath().string().c_str());
			ImGui::TextDisabled("Input Bind");
			bool modifiedBinds = false;
			if (ImGui::BeginCombo("##radialinputbind", this->EditingMenu->GetInputBind().c_str()))
			{
				for (auto& [bind, radial] : this->RadialIBMap)
				{
					if (ImGui::Selectable(bind.c_str()))
					{
						if (radial != this->EditingMenu)
						{
							int tmp = radial->GetID();
							radial->SetID(this->EditingMenu->GetID());
							this->EditingMenu->SetID(tmp);

							APIDefs->Localization_Set(radial->GetInputBind().c_str(), "en", radial->GetName().c_str());
							APIDefs->Localization_Set(this->EditingMenu->GetInputBind().c_str(), "en", this->EditingMenu->GetName().c_str());
							modifiedBinds = true;
							HasChanges = true;
						}
					}
				}
				ImGui::EndCombo();
			}
			ImGui::SameLine();
			ImGui::TextDisabled("shown as \"%s\"", this->EditingMenu->GetName().c_str());

			if (modifiedBinds)
			{
				this->GenerateIBMap();
			}

			ImGui::TextDisabled("Name");
			ImGui::HelpMarker("This name has to be unique.");

			static bool editingName;
			static char inputBuff[MAX_PATH];
			if (!editingName)
			{
				if (ImGui::Button(this->EditingMenu->GetName().c_str()))
				{
					editingName = true;
					strcpy_s(inputBuff, this->EditingMenu->GetName().c_str());
				}
			}
			else
			{
				if (ImGui::InputText("##radialname", inputBuff, sizeof(inputBuff), ImGuiInputTextFlags_AutoSelectAll | ImGuiInputTextFlags_EnterReturnsTrue))
				{
					std::string newName = this->GetUnusedName(inputBuff, this->EditingMenu);

					this->EditingMenu->SetName(newName);
					APIDefs->Localization_Set(this->EditingMenu->GetInputBind().c_str(), "en", newName.c_str());

					editingName = false;
					HasChanges = true;
				}
			}

			ImGui::TextDisabled("Type");
			std::string type;
			switch (this->EditingMenu->GetType())
			{
				case ERadialType::Small:
					type = "Small";
					break;
				case ERadialType::Normal:
					type = "Normal";
					break;
			}
			if (ImGui::BeginCombo("##radialtype", type.c_str()))
			{
				if (ImGui::Selectable("Small"))
				{
					this->EditingMenu->SetType(ERadialType::Small);
					this->EditingMenu->ApplyColorToAll(SMALL_ITEM_COLOR, 1);
					this->EditingMenu->ApplyColorToAll(SMALL_ITEM_COLOR_HOVER, 2);
					HasChanges = true;
				}
				if (ImGui::Selectable("Normal"))
				{
					this->EditingMenu->SetType(ERadialType::Normal);
					this->EditingMenu->ApplyColorToAll(NORMAL_ITEM_COLOR, 1);
					this->EditingMenu->ApplyColorToAll(NORMAL_ITEM_COLOR_HOVER, 2);
					HasChanges = true;
				}
				ImGui::EndCombo();
			}

			if (this->EditingMenu->GetType() == ERadialType::Normal)
			{
				ImGui::TextDisabled("Inner Radius");
				std::string radius;
				switch (this->EditingMenu->GetGetInnerRadius())
				{
					case EInnerRadius::Small:
						radius = "Small";
						break;
					case EInnerRadius::Medium:
						radius = "Medium";
						break;
					case EInnerRadius::Big:
						radius = "Big";
						break;
				}
				if (ImGui::BeginCombo("##radialradius", radius.c_str()))
				{
					if (ImGui::Selectable("Small"))
					{
						this->EditingMenu->SetInnerRadius(EInnerRadius::Small);
						HasChanges = true;
					}
					if (ImGui::Selectable("Medium"))
					{
						this->EditingMenu->SetInnerRadius(EInnerRadius::Medium);
						HasChanges = true;
					}
					if (ImGui::Selectable("Big"))
					{
						this->EditingMenu->SetInnerRadius(EInnerRadius::Big);
						HasChanges = true;
					}
					ImGui::EndCombo();
				}
			}

			ImGui::TextDisabled("Scale");
			if (ImGui::DragFloat("##radialscale", &this->EditingMenu->Scale, 0.01f, 0.1f, 5.0f, "%.2f"))
			{
				this->EditingMenu->Invalidate();
				HasChanges = true;
			}

			ImGui::TextDisabled("Icon Scale");
			if (ImGui::DragFloat("##radialiconscale", &this->EditingMenu->IconScale, 0.01f, 0.1f, 5.0f, "%.2f"))
			{
				this->EditingMenu->Invalidate();
				HasChanges = true;
			}

			ImGui::TextDisabled("Selection Mode");
			std::string selMode;
			ESelectionMode selectionMode = this->EditingMenu->GetSelectionMode();
			switch (selectionMode)
			{
				case ESelectionMode::Click:
					selMode = "Click";
					break;
				case ESelectionMode::Release:
					selMode = "Release";
					break;
				case ESelectionMode::ReleaseOrClick:
					selMode = "Release / Click";
					break;
				case ESelectionMode::Hover:
					selMode = "Hover";
					break;
			}
			if (ImGui::BeginCombo("##radialselectionmode", selMode.c_str()))
			{
				if (ImGui::Selectable("Click"))
				{
					this->EditingMenu->SetSelectionMode(ESelectionMode::Click);
					HasChanges = true;
				}
				ImGui::TooltipGeneric("Left mouse button will select the element.");

				if (ImGui::Selectable("Release"))
				{
					this->EditingMenu->SetSelectionMode(ESelectionMode::Release);
					HasChanges = true;
				}
				ImGui::TooltipGeneric("Releasing the input bind will select the element.");

				if (ImGui::Selectable("Release / Click"))
				{
					this->EditingMenu->SetSelectionMode(ESelectionMode::ReleaseOrClick);
					HasChanges = true;
				}
				ImGui::TooltipGeneric("Releasing the input bind or left mouse button will select the element.");

				if (ImGui::Selectable("Hover"))
				{
					this->EditingMenu->SetSelectionMode(ESelectionMode::Hover);
					HasChanges = true;
				}
				ImGui::TooltipGeneric("Hovering over an element will immediately select it.");

				ImGui::EndCombo();
			}

			if (selectionMode == ESelectionMode::Hover)
			{
				ImGui::TextDisabled("Hover Timeout (milliseconds)");
				ImGui::SetNextItemWidth(ImGui::CalcItemWidth() / 2);
				if (ImGui::InputInt("##radialhovertimeout", &this->EditingMenu->HoverTimeout))
				{
					HasChanges = true;
				}
				ImGui::HelpMarker("This timeout controls how long an item needs to be hovered before it gets activated.");
			}

			ImGui::TextDisabled("Center Behavior");
			ImGui::HelpMarker("This setting controls what to do if no item is selected.");
			std::string centerbehavior;
			switch (this->EditingMenu->GetCenterBehavior())
			{
				case ECenterBehavior::None:
					centerbehavior = "Do nothing.";
					break;
				case ECenterBehavior::FirstItemMatchingActivation:
					centerbehavior = "Activate the first item, matching conditions.";
					break;
				case ECenterBehavior::SpecificItem:
					centerbehavior = "Execute a specific item.";
					break;
				case ECenterBehavior::LastUsed:
					centerbehavior = "Execute a last activated item.";
					break;
			}
			if (ImGui::BeginCombo("##radialcenterbehavior", centerbehavior.c_str()))
			{
				if (ImGui::Selectable("Do nothing."))
				{
					this->EditingMenu->SetCenterBehavior(ECenterBehavior::None);
					HasChanges = true;
				}
				if (ImGui::Selectable("Activate the first item, matching conditions."))
				{
					this->EditingMenu->SetCenterBehavior(ECenterBehavior::FirstItemMatchingActivation);
					HasChanges = true;
				}
				if (ImGui::Selectable("Execute a specific item."))
				{
					this->EditingMenu->SetCenterBehavior(ECenterBehavior::SpecificItem);
					HasChanges = true;
				}
				if (ImGui::Selectable("Execute a last activated item."))
				{
					this->EditingMenu->SetCenterBehavior(ECenterBehavior::LastUsed);
					HasChanges = true;
				}
				ImGui::EndCombo();
			}

			if (this->EditingMenu->GetCenterBehavior() == ECenterBehavior::SpecificItem)
			{
				ImGui::TextDisabled("Specific Item Name");
				ImGui::HelpMarker("This is the item that will be executed when not selecting any.");

				static bool editingSpecificItemName;
				static char inputBuff[MAX_PATH];
				if (!editingSpecificItemName)
				{
					if (ImGui::Button(this->EditingMenu->SpecificCenterItemName.empty() ? "(none)" : this->EditingMenu->SpecificCenterItemName.c_str()))
					{
						editingSpecificItemName = true;
						strcpy_s(inputBuff, this->EditingMenu->SpecificCenterItemName.c_str());
					}
				}
				else
				{
					if (ImGui::InputText("##radialcenteritemname", inputBuff, sizeof(inputBuff), ImGuiInputTextFlags_AutoSelectAll | ImGuiInputTextFlags_EnterReturnsTrue))
					{
						editingSpecificItemName = false;
						this->EditingMenu->SpecificCenterItemName = inputBuff;
						HasChanges = true;
					}
				}
			}

			ImGui::TextDisabled("Items Rotation");
			ImGui::HelpMarker("This controls the location of the items by rotating them.\nControl-Click to manually edit.");
			ImGui::SetNextItemWidth(ImGui::CalcItemWidth() / 2);
			if (ImGui::SliderInt("##radialitemrotation", &this->EditingMenu->ItemRotationDegrees, -180, 180))
			{
				HasChanges = true;
			}

			ImGui::Checkbox("Draw in Center", &this->EditingMenu->DrawInCenter);
			if (this->EditingMenu->DrawInCenter)
			{
				ImGui::BeginGroup();
				ImGui::Indent();
				ImGui::Checkbox("Do not set cursor to center on activation", &this->EditingMenu->DoNotCenterCursor);
				ImGui::EndGroup();
			}
			ImGui::Checkbox("Restore Cursor Position", &this->EditingMenu->RestoreCursor);
			ImGui::Checkbox("Show Item Name Tooltips", &this->EditingMenu->ShowItemNameTooltip);
		}
		else if (this->EditingItem) /* editing sub item */
		{
			ImGui::TextDisabled("Name");
			ImGui::HelpMarker("This name has to be unique.");

			static bool editingName;
			static char inputBuff[MAX_PATH];
			if (!editingName)
			{
				if (ImGui::Button(this->EditingItem->Identifier.c_str()))
				{
					editingName = true;
					strcpy_s(inputBuff, this->EditingItem->Identifier.c_str());
				}
			}
			else
			{
				if (ImGui::InputText("##radialitemname", inputBuff, sizeof(inputBuff), ImGuiInputTextFlags_AutoSelectAll | ImGuiInputTextFlags_EnterReturnsTrue))
				{
					editingName = false;
					this->EditingItem->Identifier = inputBuff;
					HasChanges = true;
				}
			}

			ImGui::TextDisabled("Priority");
			ImGui::HelpMarker("This setting controls which item to activate on center, if multiple items match the conditions. Higher means higher priority.");
			ImGui::SetNextItemWidth(ImGui::CalcItemWidth() / 2);
			if (ImGui::InputInt("##priority", &this->EditingItem->Priority))
			{
				HasChanges = true;
			}

			if (ImGui::BeginTable("##radialcolours", 2, ImGuiTableFlags_SizingFixedFit))
			{
				ImGui::TableNextRow();
				ImGui::TableSetColumnIndex(0);
				ImGui::TextDisabled("Color");
				if (ImGui::ColorEdit4U32("Color", &this->EditingItem->Color, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel))
				{
					HasChanges = true;
				}
				ImGui::SameLine();
				if (ImGui::Button("Apply to all##color"))
				{
					this->EditingMenu->ApplyColorToAll(this->EditingItem->Color, 1);
					HasChanges = true;
				}
				ImGui::TooltipGeneric("Applies this item's Color to all items Color in this Radial Menu.");

				ImGui::TableSetColumnIndex(1);
				ImGui::TextDisabled("Color Hover");
				if (ImGui::ColorEdit4U32("Color Hover", &this->EditingItem->ColorHover, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel))
				{
					HasChanges = true;
				}
				ImGui::SameLine();
				if (ImGui::Button("Apply to all##colorhover"))
				{
					this->EditingMenu->ApplyColorToAll(this->EditingItem->ColorHover, 2);
					HasChanges = true;
				}
				ImGui::TooltipGeneric("Applies this item's Hover Color to all items Hover Color in this Radial Menu.");

				ImGui::EndTable();
			}

			ImGui::TextDisabled("Icon");

			std::string iconType;
			switch (this->EditingItem->Icon.Type)
			{
				case EIconType::File:
					iconType = "File";
					break;
				case EIconType::URL:
					iconType = "URL";
					break;
			}
			if (ImGui::BeginCombo("##radialitemicontype", iconType.c_str()))
			{
				if (ImGui::Selectable("File"))
				{
					this->EditingItem->Icon.Type = EIconType::File;
					HasChanges = true;
				}
				if (ImGui::Selectable("URL"))
				{
					this->EditingItem->Icon.Type = EIconType::URL;
					HasChanges = true;
				}
				ImGui::EndCombo();
			}

			if (this->EditingItem->Icon.Type == EIconType::File)
			{
				if (ImGui::Button(this->EditingItem->Icon.Value.c_str(), ImVec2(ImGui::CalcItemWidth(), 0)))
				{
					std::thread([this]() {
						OPENFILENAME ofn{};
						char buff[MAX_PATH]{};
						char initialDir[MAX_PATH]{};
						strcpy_s(initialDir, IconsDirectory.string().c_str());

						ofn.lStructSize = sizeof(OPENFILENAME);
						ofn.hwndOwner = 0;
						ofn.lpstrFile = buff;
						ofn.nMaxFile = MAX_PATH;
						//ofn.lpstrFilter = "Guild Wars 2 Executable\0*.exe";
						ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST;
						ofn.lpstrInitialDir = initialDir;

						if (GetOpenFileName(&ofn))
						{
							this->EditingItem->Icon.Value = ofn.lpstrFile != 0 ? ofn.lpstrFile : "";
							if (!this->EditingItem->Icon.Value.empty())
							{
								this->EditingItem->Icon.Value = String::Replace(this->EditingItem->Icon.Value, GW2Root.string() + "\\", "");
								this->EditingItem->Icon.Texture = nullptr;
								std::filesystem::path iconPath = this->EditingItem->Icon.Value;
								if (iconPath.is_relative())
								{
									APIDefs->Textures_LoadFromFile(this->EditingItem->Icon.Value.c_str(), (GW2Root / this->EditingItem->Icon.Value).string().c_str(), nullptr);
								}
								else
								{
									APIDefs->Textures_LoadFromFile(this->EditingItem->Icon.Value.c_str(), this->EditingItem->Icon.Value.c_str(), nullptr);
								}
								HasChanges = true;
							}
						}
					}).detach();
				}
			}
			else if (this->EditingItem->Icon.Type == EIconType::URL)
			{
				static bool editingUrl;
				static char inputBuff[MAX_PATH];
				if (!editingUrl)
				{
					if (ImGui::Button(this->EditingItem->Icon.Value.c_str(), ImVec2(ImGui::CalcItemWidth(), 0)))
					{
						editingUrl = true;
						strcpy_s(inputBuff, this->EditingItem->Icon.Value.c_str());
					}
				}
				else
				{
					if (ImGui::InputText("##radialitemiconurl", inputBuff, sizeof(inputBuff), ImGuiInputTextFlags_AutoSelectAll | ImGuiInputTextFlags_EnterReturnsTrue))
					{
						editingUrl = false;
						this->EditingItem->Icon.Value = inputBuff;
						if (!this->EditingItem->Icon.Value.empty())
						{
							this->EditingItem->Icon.Texture = nullptr;
							APIDefs->Textures_LoadFromURL(this->EditingItem->Icon.Value.c_str(), URL::GetBase(this->EditingItem->Icon.Value).c_str(), URL::GetEndpoint(this->EditingItem->Icon.Value).c_str(), nullptr);
						}
						HasChanges = true;
					}
				}
			}

			ImGui::TextDisabled("Visibility");
			ImGui::HelpMarker("These conditions control when this item is visible.");
			int applyVisToAll = ConditionEditor("Edit Conditions##visibility", &this->EditingItem->Visibility, "\"Apply to all\" will affect the visibility of all items in this radial.");
			if (applyVisToAll > -1 || applyVisToAll == -99)
			{
				this->EditingMenu->ApplyConditionToAll(&this->EditingItem->Visibility, 1, applyVisToAll);
				HasChanges = true;
			}
			ImGui::TooltipGeneric(ConditionsToString(&this->EditingItem->Visibility).c_str());

			ImGui::TextDisabled("Activation");
			ImGui::HelpMarker("These conditions control whether to queue the item until they are met or if it can be immediately activated.");
			int applyActToAll = ConditionEditor("Edit Conditions##activation", &this->EditingItem->Activation, "\"Apply to all\" will affect the activation of all items in this radial.");
			if (applyActToAll > -1 || applyActToAll == -99)
			{
				this->EditingMenu->ApplyConditionToAll(&this->EditingItem->Activation, 2, applyActToAll);
				HasChanges = true;
			}
			ImGui::TooltipGeneric(ConditionsToString(&this->EditingItem->Activation).c_str());

			ImGui::TextDisabled("Timeout (seconds)");
			ImGui::HelpMarker("This timeout controls how long to wait for until the conditions are met before aborting.");
			ImGui::SetNextItemWidth(ImGui::CalcItemWidth() / 2);
			if (ImGui::InputInt("##activationtimeout", &this->EditingItem->ActivationTimeout))
			{
				HasChanges = true;
			}
			ImGui::SameLine();
			if (ImGui::Button("Apply to all##applyallactivationtimeout"))
			{
				this->EditingMenu->ApplyActivationTimeoutToAll(this->EditingItem->ActivationTimeout);
				HasChanges = true;
			}

			ImGui::TextDisabled("Actions");
			ImGui::HelpMarker("This sequence of actions will be executed in order when selecting the item.\nSelecting another item cancels execution.");

			ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1, 0, 0, 1));
			ImGui::TextWrapped("By using this editor you acknowledge to have read and understood the official Macro Policy.");
			if (ImGui::TextURL("You can read it here.", false, false))
			{
				ShellExecuteA(0, 0, "https://help.guildwars2.com/hc/en-us/articles/360013762153-Policy-Macros-and-Macro-Use", 0, 0, SW_SHOW);
			}
			ImGui::PopStyleColor();

			int idxDel = -1;
			if (ImGui::BeginTable("##radialitemactions", 4))
			{
				int i = 0;
				bool previousLinked = true;
				for (ActionBase* action : this->EditingItem->Actions)
				{
					if (!action->OnlyExecuteIfPrevious && previousLinked)
					{
						ImGui::Separator();
					}
					previousLinked = action->OnlyExecuteIfPrevious;
					std::string actionType;
					switch (action->Type)
					{
						case EActionType::InputBind: actionType = "InputBind (Nexus)"; break;
						case EActionType::GameInputBind: actionType = "InputBind (Game)"; break;
						case EActionType::GameInputBindPress: actionType = "InputBind Press (Game)"; break;
						case EActionType::GameInputBindRelease: actionType = "InputBind Release (Game)"; break;
						case EActionType::Event: actionType = "Event"; break;
						case EActionType::Delay: actionType = "Delay"; break;
						case EActionType::Return: actionType = "Return"; break;
					}
					ImGui::TableNextRow();
					ImGui::TableSetColumnIndex(0);
					ImGui::SetNextItemWidth(ImGui::GetContentRegionAvailWidth());
					if (ImGui::BeginCombo(("##radialitemactiontype" + std::to_string(i)).c_str(), actionType.c_str()))
					{
						if (ImGui::Selectable("InputBind (Nexus)"))
						{
							if (action->Type != EActionType::InputBind)
							{
								delete this->EditingItem->Actions[i];
								this->EditingItem->Actions[i] = new ActionGeneric();
								this->EditingItem->Actions[i]->Type = EActionType::InputBind;
								HasChanges = true;
							}
						}
						if (ImGui::Selectable("InputBind (Game)"))
						{
							if (action->Type != EActionType::GameInputBind)
							{
								EGameBinds persistBind = (EGameBinds)0;

								if (this->EditingItem->Actions[i]->Type == EActionType::GameInputBind ||
									this->EditingItem->Actions[i]->Type == EActionType::GameInputBindPress ||
									this->EditingItem->Actions[i]->Type == EActionType::GameInputBindRelease)
								{
									persistBind = ((ActionGameInputBind*)this->EditingItem->Actions[i])->Identifier;
								}

								delete this->EditingItem->Actions[i];
								this->EditingItem->Actions[i] = new ActionGameInputBind();
								this->EditingItem->Actions[i]->Type = EActionType::GameInputBind;
								((ActionGameInputBind*)this->EditingItem->Actions[i])->Identifier = persistBind;
								HasChanges = true;
							}
						}
						if (ImGui::Selectable("InputBind Press (Game)"))
						{
							if (action->Type != EActionType::GameInputBindPress)
							{
								EGameBinds persistBind = (EGameBinds)0;

								if (this->EditingItem->Actions[i]->Type == EActionType::GameInputBind ||
									this->EditingItem->Actions[i]->Type == EActionType::GameInputBindPress ||
									this->EditingItem->Actions[i]->Type == EActionType::GameInputBindRelease)
								{
									persistBind = ((ActionGameInputBind*)this->EditingItem->Actions[i])->Identifier;
								}

								delete this->EditingItem->Actions[i];
								this->EditingItem->Actions[i] = new ActionGameInputBind();
								this->EditingItem->Actions[i]->Type = EActionType::GameInputBindPress;
								((ActionGameInputBind*)this->EditingItem->Actions[i])->Identifier = persistBind;
								HasChanges = true;
							}
						}
						if (ImGui::Selectable("InputBind Release (Game)"))
						{
							if (action->Type != EActionType::GameInputBindRelease)
							{
								EGameBinds persistBind = (EGameBinds)0;

								if (this->EditingItem->Actions[i]->Type == EActionType::GameInputBind ||
									this->EditingItem->Actions[i]->Type == EActionType::GameInputBindPress ||
									this->EditingItem->Actions[i]->Type == EActionType::GameInputBindRelease)
								{
									persistBind = ((ActionGameInputBind*)this->EditingItem->Actions[i])->Identifier;
								}

								delete this->EditingItem->Actions[i];
								this->EditingItem->Actions[i] = new ActionGameInputBind();
								this->EditingItem->Actions[i]->Type = EActionType::GameInputBindRelease;
								((ActionGameInputBind*)this->EditingItem->Actions[i])->Identifier = persistBind;
								HasChanges = true;
							}
						}
						if (ImGui::Selectable("Event"))
						{
							if (action->Type != EActionType::Event)
							{
								delete this->EditingItem->Actions[i];
								this->EditingItem->Actions[i] = new ActionGeneric();
								this->EditingItem->Actions[i]->Type = EActionType::Event;
								HasChanges = true;
							}
						}
						if (ImGui::Selectable("Delay"))
						{
							if (action->Type != EActionType::Delay)
							{
								delete this->EditingItem->Actions[i];
								this->EditingItem->Actions[i] = new ActionDelay();
								this->EditingItem->Actions[i]->Type = EActionType::Delay;
								HasChanges = true;
							}
						}
						if (ImGui::Selectable("Return"))
						{
							if (action->Type != EActionType::Return)
							{
								delete this->EditingItem->Actions[i];
								this->EditingItem->Actions[i] = new ActionBase();
								this->EditingItem->Actions[i]->Type = EActionType::Return;
								HasChanges = true;
							}
						}
						ImGui::TooltipGeneric("Return prevents the execution of any further actions.\nUseful when linked with previous conditional actions.");
						ImGui::EndCombo();
					}

					ImGui::TableSetColumnIndex(1);
					ImGui::SetNextItemWidth(ImGui::GetContentRegionAvailWidth());
					switch (action->Type)
					{
						case EActionType::InputBind:
						case EActionType::Event:
						{
							static char inputBuff[MAX_PATH];
							strcpy_s(inputBuff, ((ActionGeneric*)action)->Identifier.c_str());

							if (ImGui::InputText(("##actionidentifier" + std::to_string(i)).c_str(), inputBuff, sizeof(inputBuff), ImGuiInputTextFlags_AutoSelectAll | ImGuiInputTextFlags_EnterReturnsTrue))
							{
								((ActionGeneric*)action)->Identifier = _strdup(inputBuff);
								HasChanges = true;
							}
							break;
						}
						case EActionType::GameInputBind:
						case EActionType::GameInputBindPress:
						case EActionType::GameInputBindRelease:
						{
							if (ImGui::BeginCombo(("##actiongamebind" + std::to_string(i)).c_str(), APIDefs->Localization_Translate(GameBindToString(((ActionGameInputBind*)action)->Identifier).c_str())))
							{
								if (ImGui::BeginMenu(APIDefs->Localization_Translate("((Movement))")))
								{
									GameBindSelectable(action, "((MoveForward))", GB_MoveForward);
									GameBindSelectable(action, "((MoveBackward))", GB_MoveBackward);
									GameBindSelectable(action, "((MoveLeft))", GB_MoveLeft);
									GameBindSelectable(action, "((MoveRight))", GB_MoveRight);
									GameBindSelectable(action, "((MoveTurnLeft))", GB_MoveTurnLeft);
									GameBindSelectable(action, "((MoveTurnRight))", GB_MoveTurnRight);
									GameBindSelectable(action, "((MoveDodge))", GB_MoveDodge);
									GameBindSelectable(action, "((MoveAutoRun))", GB_MoveAutoRun);
									GameBindSelectable(action, "((MoveWalk))", GB_MoveWalk);
									GameBindSelectable(action, "((MoveJump))", GB_MoveJump_SwimUp_FlyUp);
									GameBindSelectable(action, "((MoveSwimDown))", GB_MoveSwimDown_FlyDown);
									GameBindSelectable(action, "((MoveAboutFace))", GB_MoveAboutFace);
									ImGui::EndMenu();
								}
								if (ImGui::BeginMenu(APIDefs->Localization_Translate("((Skills))")))
								{
									GameBindSelectable(action, "((SkillWeaponSwap))", GB_SkillWeaponSwap);
									GameBindSelectable(action, "((SkillWeapon1))", GB_SkillWeapon1);
									GameBindSelectable(action, "((SkillWeapon2))", GB_SkillWeapon2);
									GameBindSelectable(action, "((SkillWeapon3))", GB_SkillWeapon3);
									GameBindSelectable(action, "((SkillWeapon4))", GB_SkillWeapon4);
									GameBindSelectable(action, "((SkillWeapon5))", GB_SkillWeapon5);
									GameBindSelectable(action, "((SkillHeal))", GB_SkillHeal);
									GameBindSelectable(action, "((SkillUtility1))", GB_SkillUtility1);
									GameBindSelectable(action, "((SkillUtility2))", GB_SkillUtility2);
									GameBindSelectable(action, "((SkillUtility3))", GB_SkillUtility3);
									GameBindSelectable(action, "((SkillElite))", GB_SkillElite);
									GameBindSelectable(action, "((SkillProfession1))", GB_SkillProfession1);
									GameBindSelectable(action, "((SkillProfession2))", GB_SkillProfession2);
									GameBindSelectable(action, "((SkillProfession3))", GB_SkillProfession3);
									GameBindSelectable(action, "((SkillProfession4))", GB_SkillProfession4);
									GameBindSelectable(action, "((SkillProfession5))", GB_SkillProfession5);
									GameBindSelectable(action, "((SkillProfession6))", GB_SkillProfession6);
									GameBindSelectable(action, "((SkillProfession7))", GB_SkillProfession7);
									GameBindSelectable(action, "((SkillSpecialAction))", GB_SkillSpecialAction);
									ImGui::EndMenu();
								}
								if (ImGui::BeginMenu(APIDefs->Localization_Translate("((Targeting))")))
								{
									GameBindSelectable(action, "((TargetAlert))", GB_TargetAlert);
									GameBindSelectable(action, "((TargetCall))", GB_TargetCall);
									GameBindSelectable(action, "((TargetTake))", GB_TargetTake);
									GameBindSelectable(action, "((TargetCallLocal))", GB_TargetCallLocal);
									GameBindSelectable(action, "((TargetTakeLocal))", GB_TargetTakeLocal);
									GameBindSelectable(action, "((TargetEnemyNearest))", GB_TargetEnemyNearest);
									GameBindSelectable(action, "((TargetEnemyNext))", GB_TargetEnemyNext);
									GameBindSelectable(action, "((TargetEnemyPrev))", GB_TargetEnemyPrev);
									GameBindSelectable(action, "((TargetAllyNearest))", GB_TargetAllyNearest);
									GameBindSelectable(action, "((TargetAllyNext))", GB_TargetAllyNext);
									GameBindSelectable(action, "((TargetAllyPrev))", GB_TargetAllyPrev);
									GameBindSelectable(action, "((TargetLock))", GB_TargetLock);
									GameBindSelectable(action, "((TargetSnapGroundTarget))", GB_TargetSnapGroundTarget);
									GameBindSelectable(action, "((TargetSnapGroundTargetToggle))", GB_TargetSnapGroundTargetToggle);
									GameBindSelectable(action, "((TargetAutoTargetingDisable))", GB_TargetAutoTargetingDisable);
									GameBindSelectable(action, "((TargetAutoTargetingToggle))", GB_TargetAutoTargetingToggle);
									GameBindSelectable(action, "((TargetAllyTargetingMode))", GB_TargetAllyTargetingMode);
									GameBindSelectable(action, "((TargetAllyTargetingModeToggle))", GB_TargetAllyTargetingModeToggle);
									ImGui::EndMenu();
								}
								if (ImGui::BeginMenu(APIDefs->Localization_Translate("((User Interface))")))
								{
									GameBindSelectable(action, "((UiCommerce))", GB_UiCommerce);
									GameBindSelectable(action, "((UiContacts))", GB_UiContacts);
									GameBindSelectable(action, "((UiGuild))", GB_UiGuild);
									GameBindSelectable(action, "((UiHero))", GB_UiHero);
									GameBindSelectable(action, "((UiInventory))", GB_UiInventory);
									GameBindSelectable(action, "((UiKennel))", GB_UiKennel);
									GameBindSelectable(action, "((UiLogout))", GB_UiLogout);
									GameBindSelectable(action, "((UiMail))", GB_UiMail);
									GameBindSelectable(action, "((UiOptions))", GB_UiOptions);
									GameBindSelectable(action, "((UiParty))", GB_UiParty);
									GameBindSelectable(action, "((UiPvp))", GB_UiPvp);
									GameBindSelectable(action, "((UiPvpBuild))", GB_UiPvpBuild);
									GameBindSelectable(action, "((UiScoreboard))", GB_UiScoreboard);
									GameBindSelectable(action, "((UiSeasonalObjectivesShop))", GB_UiSeasonalObjectivesShop);
									GameBindSelectable(action, "((UiInformation))", GB_UiInformation);
									GameBindSelectable(action, "((UiChatToggle))", GB_UiChatToggle);
									GameBindSelectable(action, "((UiChatCommand))", GB_UiChatCommand);
									GameBindSelectable(action, "((UiChatFocus))", GB_UiChatFocus);
									GameBindSelectable(action, "((UiChatReply))", GB_UiChatReply);
									GameBindSelectable(action, "((UiToggle))", GB_UiToggle);
									GameBindSelectable(action, "((UiSquadBroadcastChatToggle))", GB_UiSquadBroadcastChatToggle);
									GameBindSelectable(action, "((UiSquadBroadcastChatCommand))", GB_UiSquadBroadcastChatCommand);
									GameBindSelectable(action, "((UiSquadBroadcastChatFocus))", GB_UiSquadBroadcastChatFocus);
									ImGui::EndMenu();
								}
								if (ImGui::BeginMenu(APIDefs->Localization_Translate("((Camera))")))
								{
									GameBindSelectable(action, "((CameraFree))", GB_CameraFree);
									GameBindSelectable(action, "((CameraZoomIn))", GB_CameraZoomIn);
									GameBindSelectable(action, "((CameraZoomOut))", GB_CameraZoomOut);
									GameBindSelectable(action, "((CameraReverse))", GB_CameraReverse);
									GameBindSelectable(action, "((CameraActionMode))", GB_CameraActionMode);
									GameBindSelectable(action, "((CameraActionModeDisable))", GB_CameraActionModeDisable);
									ImGui::EndMenu();
								}
								if (ImGui::BeginMenu(APIDefs->Localization_Translate("((Screenshot))")))
								{
									GameBindSelectable(action, "((ScreenshotNormal))", GB_ScreenshotNormal);
									GameBindSelectable(action, "((ScreenshotStereoscopic))", GB_ScreenshotStereoscopic);
									ImGui::EndMenu();
								}
								if (ImGui::BeginMenu(APIDefs->Localization_Translate("((Map))")))
								{
									GameBindSelectable(action, "((MapToggle))", GB_MapToggle);
									GameBindSelectable(action, "((MapFocusPlayer))", GB_MapFocusPlayer);
									GameBindSelectable(action, "((MapFloorDown))", GB_MapFloorDown);
									GameBindSelectable(action, "((MapFloorUp))", GB_MapFloorUp);
									GameBindSelectable(action, "((MapZoomIn))", GB_MapZoomIn);
									GameBindSelectable(action, "((MapZoomOut))", GB_MapZoomOut);
									ImGui::EndMenu();
								}
								if (ImGui::BeginMenu(APIDefs->Localization_Translate("((Mounts))")))
								{
									GameBindSelectable(action, "((SpumoniToggle))", GB_SpumoniToggle);
									GameBindSelectable(action, "((SpumoniMovement))", GB_SpumoniMovement);
									GameBindSelectable(action, "((SpumoniSecondaryMovement))", GB_SpumoniSecondaryMovement);
									GameBindSelectable(action, "((SpumoniMAM01))", GB_SpumoniMAM01);
									GameBindSelectable(action, "((SpumoniMAM02))", GB_SpumoniMAM02);
									GameBindSelectable(action, "((SpumoniMAM03))", GB_SpumoniMAM03);
									GameBindSelectable(action, "((SpumoniMAM04))", GB_SpumoniMAM04);
									GameBindSelectable(action, "((SpumoniMAM05))", GB_SpumoniMAM05);
									GameBindSelectable(action, "((SpumoniMAM06))", GB_SpumoniMAM06);
									GameBindSelectable(action, "((SpumoniMAM07))", GB_SpumoniMAM07);
									GameBindSelectable(action, "((SpumoniMAM08))", GB_SpumoniMAM08);
									GameBindSelectable(action, "((SpumoniMAM09))", GB_SpumoniMAM09);
									ImGui::EndMenu();
								}
								if (ImGui::BeginMenu(APIDefs->Localization_Translate("((Spectators))")))
								{
									GameBindSelectable(action, "((SpectatorNearestFixed))", GB_SpectatorNearestFixed);
									GameBindSelectable(action, "((SpectatorNearestPlayer))", GB_SpectatorNearestPlayer);
									GameBindSelectable(action, "((SpectatorPlayerRed1))", GB_SpectatorPlayerRed1);
									GameBindSelectable(action, "((SpectatorPlayerRed2))", GB_SpectatorPlayerRed2);
									GameBindSelectable(action, "((SpectatorPlayerRed3))", GB_SpectatorPlayerRed3);
									GameBindSelectable(action, "((SpectatorPlayerRed4))", GB_SpectatorPlayerRed4);
									GameBindSelectable(action, "((SpectatorPlayerRed5))", GB_SpectatorPlayerRed5);
									GameBindSelectable(action, "((SpectatorPlayerBlue1))", GB_SpectatorPlayerBlue1);
									GameBindSelectable(action, "((SpectatorPlayerBlue2))", GB_SpectatorPlayerBlue2);
									GameBindSelectable(action, "((SpectatorPlayerBlue3))", GB_SpectatorPlayerBlue3);
									GameBindSelectable(action, "((SpectatorPlayerBlue4))", GB_SpectatorPlayerBlue4);
									GameBindSelectable(action, "((SpectatorPlayerBlue5))", GB_SpectatorPlayerBlue5);
									GameBindSelectable(action, "((SpectatorFreeCamera))", GB_SpectatorFreeCamera);
									GameBindSelectable(action, "((SpectatorFreeCameraMode))", GB_SpectatorFreeCameraMode);
									GameBindSelectable(action, "((SpectatorFreeMoveForward))", GB_SpectatorFreeMoveForward);
									GameBindSelectable(action, "((SpectatorFreeMoveBackward))", GB_SpectatorFreeMoveBackward);
									GameBindSelectable(action, "((SpectatorFreeMoveLeft))", GB_SpectatorFreeMoveLeft);
									GameBindSelectable(action, "((SpectatorFreeMoveRight))", GB_SpectatorFreeMoveRight);
									GameBindSelectable(action, "((SpectatorFreeMoveUp))", GB_SpectatorFreeMoveUp);
									GameBindSelectable(action, "((SpectatorFreeMoveDown))", GB_SpectatorFreeMoveDown);
									ImGui::EndMenu();
								}
								if (ImGui::BeginMenu(APIDefs->Localization_Translate("((Squad))")))
								{
									GameBindSelectable(action, "((SquadMarkerPlaceWorld1))", GB_SquadMarkerPlaceWorld1);
									GameBindSelectable(action, "((SquadMarkerPlaceWorld2))", GB_SquadMarkerPlaceWorld2);
									GameBindSelectable(action, "((SquadMarkerPlaceWorld3))", GB_SquadMarkerPlaceWorld3);
									GameBindSelectable(action, "((SquadMarkerPlaceWorld4))", GB_SquadMarkerPlaceWorld4);
									GameBindSelectable(action, "((SquadMarkerPlaceWorld5))", GB_SquadMarkerPlaceWorld5);
									GameBindSelectable(action, "((SquadMarkerPlaceWorld6))", GB_SquadMarkerPlaceWorld6);
									GameBindSelectable(action, "((SquadMarkerPlaceWorld7))", GB_SquadMarkerPlaceWorld7);
									GameBindSelectable(action, "((SquadMarkerPlaceWorld8))", GB_SquadMarkerPlaceWorld8);
									GameBindSelectable(action, "((SquadMarkerClearAllWorld))", GB_SquadMarkerClearAllWorld);
									GameBindSelectable(action, "((SquadMarkerSetAgent1))", GB_SquadMarkerSetAgent1);
									GameBindSelectable(action, "((SquadMarkerSetAgent2))", GB_SquadMarkerSetAgent2);
									GameBindSelectable(action, "((SquadMarkerSetAgent3))", GB_SquadMarkerSetAgent3);
									GameBindSelectable(action, "((SquadMarkerSetAgent4))", GB_SquadMarkerSetAgent4);
									GameBindSelectable(action, "((SquadMarkerSetAgent5))", GB_SquadMarkerSetAgent5);
									GameBindSelectable(action, "((SquadMarkerSetAgent6))", GB_SquadMarkerSetAgent6);
									GameBindSelectable(action, "((SquadMarkerSetAgent7))", GB_SquadMarkerSetAgent7);
									GameBindSelectable(action, "((SquadMarkerSetAgent8))", GB_SquadMarkerSetAgent8);
									GameBindSelectable(action, "((SquadMarkerClearAllAgent))", GB_SquadMarkerClearAllAgent);
									ImGui::EndMenu();
								}
								if (ImGui::BeginMenu(APIDefs->Localization_Translate("((Mastery Skills))")))
								{
									GameBindSelectable(action, "((MasteryAccess))", GB_MasteryAccess);
									GameBindSelectable(action, "((MasteryAccess01))", GB_MasteryAccess01);
									GameBindSelectable(action, "((MasteryAccess02))", GB_MasteryAccess02);
									GameBindSelectable(action, "((MasteryAccess03))", GB_MasteryAccess03);
									GameBindSelectable(action, "((MasteryAccess04))", GB_MasteryAccess04);
									GameBindSelectable(action, "((MasteryAccess05))", GB_MasteryAccess05);
									GameBindSelectable(action, "((MasteryAccess06))", GB_MasteryAccess06);
									ImGui::EndMenu();
								}
								if (ImGui::BeginMenu(APIDefs->Localization_Translate("((Miscellaneous))")))
								{
									GameBindSelectable(action, "((MiscAoELoot))", GB_MiscAoELoot);
									GameBindSelectable(action, "((MiscInteract))", GB_MiscInteract);
									GameBindSelectable(action, "((MiscShowEnemies))", GB_MiscShowEnemies);
									GameBindSelectable(action, "((MiscShowAllies))", GB_MiscShowAllies);
									GameBindSelectable(action, "((MiscCombatStance))", GB_MiscCombatStance);
									GameBindSelectable(action, "((MiscToggleLanguage))", GB_MiscToggleLanguage);
									GameBindSelectable(action, "((MiscTogglePetCombat))", GB_MiscTogglePetCombat);
									GameBindSelectable(action, "((MiscToggleFullScreen))", GB_MiscToggleFullScreen);
									GameBindSelectable(action, "((MiscToggleDecorationMode))", GB_MiscToggleDecorationMode);
									GameBindSelectable(action, "((ToyUseDefault))", GB_ToyUseDefault);
									GameBindSelectable(action, "((ToyUseSlot1))", GB_ToyUseSlot1);
									GameBindSelectable(action, "((ToyUseSlot2))", GB_ToyUseSlot2);
									GameBindSelectable(action, "((ToyUseSlot3))", GB_ToyUseSlot3);
									GameBindSelectable(action, "((ToyUseSlot4))", GB_ToyUseSlot4);
									GameBindSelectable(action, "((ToyUseSlot5))", GB_ToyUseSlot5);
									ImGui::EndMenu();
								}
								if (ImGui::BeginMenu(APIDefs->Localization_Translate("((Templates))")))
								{
									GameBindSelectable(action, "((Loadout1))", GB_Loadout1);
									GameBindSelectable(action, "((Loadout2))", GB_Loadout2);
									GameBindSelectable(action, "((Loadout3))", GB_Loadout3);
									GameBindSelectable(action, "((Loadout4))", GB_Loadout4);
									GameBindSelectable(action, "((Loadout5))", GB_Loadout5);
									GameBindSelectable(action, "((Loadout6))", GB_Loadout6);
									GameBindSelectable(action, "((Loadout7))", GB_Loadout7);
									GameBindSelectable(action, "((Loadout8))", GB_Loadout8);
									GameBindSelectable(action, "((Loadout9))", GB_Loadout9);
									GameBindSelectable(action, "((GearLoadout1))", GB_GearLoadout1);
									GameBindSelectable(action, "((GearLoadout2))", GB_GearLoadout2);
									GameBindSelectable(action, "((GearLoadout3))", GB_GearLoadout3);
									GameBindSelectable(action, "((GearLoadout4))", GB_GearLoadout4);
									GameBindSelectable(action, "((GearLoadout5))", GB_GearLoadout5);
									GameBindSelectable(action, "((GearLoadout6))", GB_GearLoadout6);
									GameBindSelectable(action, "((GearLoadout7))", GB_GearLoadout7);
									GameBindSelectable(action, "((GearLoadout8))", GB_GearLoadout8);
									GameBindSelectable(action, "((GearLoadout9))", GB_GearLoadout9);
									ImGui::EndMenu();
								}
								ImGui::EndCombo();
							}

							break;
						}
						case EActionType::Delay:
						{
							if (ImGui::InputInt(("##delay" + std::to_string(i)).c_str(), &((ActionDelay*)action)->Duration, 1, 100))
							{
								HasChanges = true;
							}
							break;
						}
						case EActionType::Return:
						{
							/* there's no parameter */
							break;
						}
					}

					ImGui::TableSetColumnIndex(2);
					ImGui::SetNextItemWidth(ImGui::GetContentRegionAvailWidth());
					int applyActionActToAll = ConditionEditor("Edit Conditions##conditionalactivation" + std::to_string(i), &action->Activation, "\"Apply to all\" will affect of all actions in this item.", &action->OnlyExecuteIfPrevious);
					if (applyActionActToAll > -1 || applyActionActToAll == -99)
					{
						this->EditingMenu->ApplyConditionToAll(this->EditingItem, &action->Activation, applyActionActToAll);
						HasChanges = true;
					}
					ImGui::TooltipGeneric(ConditionsToString(&action->Activation, &action->OnlyExecuteIfPrevious).c_str());

					ImGui::TableSetColumnIndex(3);
					if (ImGui::ArrowButtonCondDisabled(("up_action##" + std::to_string(i)).c_str(), ImGuiDir_Up, i == 0))
					{
						ActionBase* tmp = this->EditingItem->Actions[i - 1];
						this->EditingItem->Actions[i - 1] = this->EditingItem->Actions[i];
						this->EditingItem->Actions[i] = tmp;
						HasChanges = true;
					}
					ImGui::SameLine();
					if (ImGui::ArrowButtonCondDisabled(("dn_action##" + std::to_string(i)).c_str(), ImGuiDir_Down, i == this->EditingItem->Actions.size() - 1))
					{
						ActionBase* tmp = this->EditingItem->Actions[i + 1];
						this->EditingItem->Actions[i + 1] = this->EditingItem->Actions[i];
						this->EditingItem->Actions[i] = tmp;
						HasChanges = true;
					}
					ImGui::SameLine();
					if (ImGui::CrossButton(("x_action##" + std::to_string(i)).c_str()))
					{
						idxDel = i;
						HasChanges = true;
					}

					i++;
				}

				ImGui::EndTable();
			}

			if (ImGui::Button("Add Action"))
			{
				this->EditingMenu->AddItemAction(this->EditingItem->Identifier, EActionType::InputBind, "");
				HasChanges = true;
			}

			if (idxDel != -1)
			{
				this->EditingMenu->RemoveItemAction(this->EditingItem->Identifier, idxDel);
			}
		}
		ImGui::EndChild();

		ImGui::EndTabItem();
	}
}

void CRadialContext::RenderSettingsTab()
{
	if (ImGui::BeginTabItem("Settings##radialmenus"))
	{
		ImGui::TextDisabled("Widget");
		ImGui::HelpMarker("The widget indicates the currently queued action.\nIt has a circular countdown, waiting for the action to start execution.\n\nYou can left-click to refresh the countdown or right-click to cancel the action.");

		ImGui::Checkbox("Edit position##radialmenus_widget", &this->ItemProcessor.IsEditing);

		ImGui::EndTabItem();
	}
}

void CRadialContext::RenderOptions()
{
	const std::lock_guard<std::mutex> lock(this->Mutex);

	if (ImGui::BeginTabBar("##radialmenustabbar"))
	{
		RenderEditorTab();
		RenderSettingsTab();

		if (ImGui::BeginTabItem("Debug##radialmenus"))
		{
			StateObserver::RenderDebug();
			ImGui::EndTabItem();
		}

		ImGui::EndTabBar();
	}
}

void CRadialContext::OnInputBind(std::string aIdentifier, bool aIsRelease)
{
	auto it = this->RadialIBMap.find(aIdentifier);

	if (it != this->RadialIBMap.end())
	{
		if (!aIsRelease)
		{
			this->Activate(it->second);
		}
		else
		{
			this->Release(ESelectionMode::Release);
		}
	}
}

UINT CRadialContext::WndProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	switch (uMsg)
	{
		case WM_KEYDOWN:
		{
			if (wParam == VK_ESCAPE)
			{
				return this->Release(ESelectionMode::Escape) ? 0 : 1;
			}
			break;
		}
		case WM_LBUTTONDBLCLK:
		{
			this->IsLeftClickHeld = true;
			break;
		}
		case WM_LBUTTONDOWN:
		{
			this->IsLeftClickHeld = true;
			return this->Release(ESelectionMode::Click) ? 0 : 1;
			break;
		}
		case WM_LBUTTONUP:
		{
			this->IsLeftClickHeld = false;
			break;
		}
		case WM_RBUTTONDBLCLK:
		case WM_RBUTTONDOWN:
		{
			this->IsRightClickHeld = true;
			return this->Release(ESelectionMode::Escape) ? 0 : 1;
			break;
		}
		case WM_RBUTTONUP:
		{
			this->IsRightClickHeld = false;
			break;
		}
	}

	return uMsg;
}

void CRadialContext::QueueItem(RadialItem* aItem)
{
	this->ItemProcessor.QueueItem(aItem);
}

void CRadialContext::LoadInternal()
{
	this->ActiveRadial = nullptr;
	this->EditingMenu = nullptr;
	this->EditingItem = nullptr;
	while (this->Radials.size() > 0) /* clear all, with proper cleanup */
	{
		this->Remove(this->Radials.front()->GetName());
	}
	this->RadialIBMap.clear();

	std::lock_guard<std::mutex> uklock(UnboundKeysMutex);
	UnboundKeys.clear();

	for (const std::filesystem::directory_entry entry : std::filesystem::directory_iterator(PacksDirectory))
	{
		std::filesystem::path filePath = entry.path();

		if (!std::filesystem::is_regular_file(filePath))
		{
			continue;
		}

		if (filePath.extension() != ".json")
		{
			continue;
		}

		bool anyCollision = false;

		try
		{
			std::ifstream file(filePath);

			const json radialData = json::parse(file);
			
			auto revision = radialData.value("FormatRevision", 1);

			auto id = radialData.at("ID").get<int>();
			auto name = this->GetUnusedName(radialData.at("Name").get<std::string>());
			auto type = radialData.value("Type", ERadialType::None);
			auto innerRadius = radialData.value("InnerRadius", EInnerRadius::Big);
			auto selMode = radialData.value("SelectionMode", ESelectionMode::None);
			auto centerBehavior = radialData.value("CenterBehavior", ECenterBehavior::None);

			auto drawInCenter = radialData.value("DrawInCenter", false);
			auto doNotCenterCursor = radialData.value("DoNotCenterCursor", false);
			auto restoreCursor = radialData.value("RestoreCursor", false);
			auto scale = radialData.value("Scale", 1.0f);
			auto iconScale = radialData.value("IconScale", 1.0f);
			auto hoverTimeout = radialData.value("HoverTimeout", 0);
			auto itemRotation = radialData.value("ItemRotation", 0);
			auto showTooltip = radialData.value("ShowItemNameTooltip", false);
			auto centerItemName = radialData.value("CenterItemName", "");

			bool idCollision = this->IsIDInUse(id);

			if (idCollision)
			{
				anyCollision = true;
				id = 0;
			}

			CRadialMenu* radial = this->Add(filePath, name, type, selMode, id);
			radial->SetInnerRadius(innerRadius);
			radial->SetCenterBehavior(centerBehavior);
			radial->DrawInCenter = drawInCenter;
			radial->DoNotCenterCursor = doNotCenterCursor;
			radial->RestoreCursor = restoreCursor;
			radial->Scale = scale;
			radial->IconScale = iconScale;
			radial->HoverTimeout = hoverTimeout;
			radial->ItemRotationDegrees = itemRotation;
			radial->ShowItemNameTooltip = showTooltip;
			radial->SpecificCenterItemName = centerItemName;

			for (const json& radialItemData : radialData.value("Items", json::array()))
			{
				if (!radialItemData.contains("Name"))
				{
					continue;
				}

				auto itemId = radialItemData.at("Name").get<std::string>();
				auto priority = radialItemData.value("Priority", 0);
				auto color = radialItemData.value("Color", 0u);
				auto colorHover = radialItemData.value("ColorHover", 0u);
				auto iconType = radialItemData.value("IconType", EIconType::None);
				auto iconValue = radialItemData.value("IconValue", "");
				auto visibility = radialItemData.value("Visibility", Conditions{});
				auto activation = radialItemData.value("Activation", Conditions{});
				auto activationTimeout = radialItemData.value("ActivationTimeout", 0);

				/* correct mount conditions if rev 1*/
				if (revision == 1)
				{
					if ((int)visibility.IsMounted == 0)      { visibility.IsMounted = EObserveMount::Either; }
					else if ((int)visibility.IsMounted == 1) { visibility.IsMounted = EObserveMount::NotMounted; }
					else if ((int)visibility.IsMounted == 2) { visibility.IsMounted = EObserveMount::Any; }

					if ((int)activation.IsMounted == 0)      { activation.IsMounted = EObserveMount::Either; }
					else if ((int)activation.IsMounted == 1) { activation.IsMounted = EObserveMount::NotMounted; }
					else if ((int)activation.IsMounted == 2) { activation.IsMounted = EObserveMount::Any; }
				}

				radial->AddItem(itemId, color, colorHover, iconType, iconValue, priority, visibility, activation, activationTimeout);

				for (const json& radialActionData : radialItemData.value("Actions", json::array()))
				{
					auto actionType = radialActionData.value("Type", EActionType::None);
					auto actionActivation = radialActionData.value("Activation", Conditions{});
					bool execCond = radialActionData.value("OnlyExecuteIfPrevious", false);

					if (revision == 1)
					{
						if ((int)actionActivation.IsMounted == 0)      { actionActivation.IsMounted = EObserveMount::Either; }
						else if ((int)actionActivation.IsMounted == 1) { actionActivation.IsMounted = EObserveMount::NotMounted; }
						else if ((int)actionActivation.IsMounted == 2) { actionActivation.IsMounted = EObserveMount::Any; }
					}

					switch (actionType)
					{
						case EActionType::InputBind:
						case EActionType::Event:
						{
							auto actionIdentifier = radialActionData.value("Identifier", "");

							radial->AddItemAction(itemId, actionType, actionIdentifier, actionActivation, execCond);
							break;
						}
						case EActionType::GameInputBind:
						case EActionType::GameInputBindPress:
						case EActionType::GameInputBindRelease:
						{
							auto actionIdentifier = radialActionData.value("Identifier", (EGameBinds)0);

							/* Migrate legacy gamebind that the game removed. */
							if (actionIdentifier == (EGameBinds)10)
							{
								actionIdentifier = GB_MoveJump_SwimUp_FlyUp;
							}

							if (!APIDefs->GameBinds_IsBound(actionIdentifier))
							{
								auto& keyUsers = UnboundKeys[actionIdentifier];

								if (std::find(keyUsers.begin(), keyUsers.end(), name) == keyUsers.end())
								{
									keyUsers.push_back(name);
								}
							}

							radial->AddItemAction(itemId, actionType, actionIdentifier, actionActivation, execCond);
							break;
						}
						case EActionType::Delay:
						{
							auto actionDuration = radialActionData.value("Duration", 0);

							radial->AddItemAction(itemId, actionDuration, actionActivation, execCond);
							break;
						}
						case EActionType::Return:
						{
							radial->AddItemAction(itemId, EActionType::Return, actionActivation, execCond);
							break;
						}
					}
				}
			}
		}
		catch (const json::exception& ex)
		{
			APIDefs->Log(LOGL_WARNING, "Radial Menus", String::Format("%s could not be parsed. Error: %s", filePath.filename().string().c_str(), ex.what()).c_str());
		}

		if (anyCollision)
		{
			/* after all radials were properly mapped, check all ids that are 0 and reset them to the lowest possible */
			for (CRadialMenu* radial : this->Radials)
			{
				if (radial->GetID() == 0)
				{
					radial->SetID(this->GetLowestUnusedID());
				}
			}
			this->GenerateIBMap();
			this->SaveInternal();
			APIDefs->GUI_SendAlert("Some Radial bindings might have changed due to ID conflicts.");
		}
	}

	HasChanges = false;
}
void CRadialContext::SaveInternal()
{
	/* FIXME: save mappings */

	for (CRadialMenu* radial : this->Radials)
	{
		radial->Save();
	}

	HasChanges = false;
}

CRadialMenu* CRadialContext::Add(std::filesystem::path aPath, std::string aIdentifier, ERadialType aRadialMenuType, ESelectionMode aSelectionMode, int aID)
{
	if (aID == -1) { aID = this->GetLowestUnusedID(); }

	CRadialMenu* radial = new CRadialMenu(APIDefs, SelfModule, aPath, aID, aIdentifier, 1.0f, 0, aRadialMenuType, aSelectionMode);
	std::string bind = radial->GetInputBind();
	APIDefs->InputBinds_RegisterWithString(bind.c_str(), Addon::OnInputBind, "(null)");
	APIDefs->Localization_Set(bind.c_str(), "en", aIdentifier.c_str());
	this->Radials.push_back(radial);
	this->GenerateIBMap();

	return radial;
}

void CRadialContext::Remove(std::string aIdentifier)
{
	auto it = std::find_if(this->Radials.begin(), this->Radials.end(), [aIdentifier](CRadialMenu* menu) { return menu->GetName() == aIdentifier; });

	if (it != this->Radials.end())
	{
		if (this->ActiveRadial == (*it))
		{
			this->Release(ESelectionMode::Escape);
		}

		std::string bind = (*it)->GetInputBind();
		APIDefs->InputBinds_Deregister(bind.c_str());
		delete (*it);
		this->Radials.erase(it);
		this->GenerateIBMap();
	}
}
void CRadialContext::Remove(std::filesystem::path aPath)
{
	auto it = std::find_if(this->Radials.begin(), this->Radials.end(), [aPath](CRadialMenu* menu) { return menu->GetPath() == aPath; });

	if (it != this->Radials.end())
	{
		if (this->ActiveRadial == (*it))
		{
			this->Release(ESelectionMode::Escape);
		}

		std::string bind = (*it)->GetInputBind();
		APIDefs->InputBinds_Deregister(bind.c_str());
		delete (*it);
		this->Radials.erase(it);
		this->GenerateIBMap();
	}
}

int CRadialContext::GetLowestUnusedID()
{
	/* iterate over radials until an unused ID is found */
	int lowestUnusedId = 1;
	bool collision = false;
	do
	{
		/* reset collision check */
		collision = false;

		for (CRadialMenu* r : this->Radials)
		{
			if (r->GetID() == lowestUnusedId)
			{
				/* id is used, set collision to true to loop again and increment id */
				collision = true;
				lowestUnusedId++;
			}
		}
	} while (collision);

	return lowestUnusedId;
}
bool CRadialContext::IsIDInUse(int aID, CRadialMenu* aRadialSkip)
{
	for (CRadialMenu* r : this->Radials)
	{
		if (aRadialSkip != nullptr && aRadialSkip == r) { continue; }

		if (r->GetID() == aID)
		{
			return true;
		}
	}

	return false;
}

std::string CRadialContext::GetUnusedName(std::string aName, CRadialMenu* aRadialSkip)
{
	// if the "name" is in use get "name (2)", "name (3)" etc
	std::string newName = aName;
	int i = 1;
	while (this->IsNameInUse(newName, this->EditingMenu))
	{
		i++;
		newName = aName;
		newName.append(" (" + std::to_string(i) + ")");
	}

	return newName;
}
bool CRadialContext::IsNameInUse(std::string aName, CRadialMenu* aRadialSkip)
{
	for (CRadialMenu* r : this->Radials)
	{
		if (aRadialSkip != nullptr && aRadialSkip == r) { continue; }

		if (r->GetName() == aName)
		{
			return true;
		}
	}

	return false;
}

void CRadialContext::GenerateIBMap()
{
	this->RadialIBMap.clear();

	for (CRadialMenu* r : this->Radials)
	{
		this->RadialIBMap[r->GetInputBind()] = r;
	}
}
