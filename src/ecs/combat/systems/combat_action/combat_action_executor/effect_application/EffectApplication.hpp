#pragma once
#include "ecs/combat/components/ActionEffectsComponent.hpp"
#include "ecs/combat/systems/combat_action/ActionResult.hpp"
#include "ecs/combat/systems/combat_action/combat_action_executor/StatsContext.hpp"

namespace Engine::ECS::EffectApplication {
ActionResult applyEffects(const ActionEffectsComponent &actionEffectsComponent, const StatsContext &statsContext);
}