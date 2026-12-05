#pragma once
#include "game_state/ecs/components/combat/ActionEffectsComponent.hpp"
#include "game_state/ecs/system/combat/combat_action/ActionResult.hpp"
#include "game_state/ecs/system/combat/combat_action/combat_action_executor/StatsContext.hpp"

namespace Engine::ECS::EffectApplication {
ActionResult applyEffects(const ActionEffectsComponent &actionEffectsComponent, const StatsContext &statsContext);
}