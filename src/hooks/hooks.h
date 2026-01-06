#include <MinHook.h>

#include "TrainingPrice/TrainingPrice.h"

namespace Hooks {
    void Install() { 
        MH_Initialize();

        TrainingPrice::Install();

        MH_EnableHook(MH_ALL_HOOKS);
        return;
    }
}