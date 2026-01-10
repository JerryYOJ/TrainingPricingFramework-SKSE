#include <MinHook.h>

#include "TrainingPrice.h"

#include "../../ConfigManager.h"
#include "../../PerkEntryPointExtenderAPI.h"

void TrainingPrice::Install() {

	MH_CreateHook((LPVOID)RELOCATION_ID(25918, 26501).address(), GetCost, (LPVOID*)&_GetCost);

}

float TrainingPrice::GetCost(unsigned int a_av)
{
	auto&& menu = (RE::TrainingMenu*)RE::UI::GetSingleton()->GetMenu(RE::TrainingMenu::MENU_NAME).get();
	float cost = _GetCost(a_av);
	if (!menu) {
		logger::critical("No training menu???");
		return cost;
	}
	auto&& trainer = menu->GetRuntimeData().trainer;

	auto&& player = RE::PlayerCharacter::GetSingleton();
	auto old = player->GetPlayerRuntimeData().advanceSkill;
	player->GetPlayerRuntimeData().advanceSkill = (RE::ActorValue)a_av;

	RE::HandleEntryPoint(RE::PerkEntryPoint::kModBuyPrices, RE::PlayerCharacter::GetSingleton(), PEPE::EntryPointFlag::None, cost, "TrainingCost", trainer);

	player->GetPlayerRuntimeData().advanceSkill = old;

	cost *= ConfigManager::getInstance().Check(trainer);

	cost = std::roundf(cost);

	return cost;
}