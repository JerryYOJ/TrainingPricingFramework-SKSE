#include <MinHook.h>

#include "TrainingPrice.h"

#include "../../ConfigManager.h"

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
	cost *= ConfigManager::getInstance().Check(trainer);

	return cost;
}