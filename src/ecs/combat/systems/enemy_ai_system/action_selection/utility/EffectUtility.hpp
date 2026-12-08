#pragma once
#include "../../../../components/EnemyAIComponent.hpp"
#include "ecs/combat/systems/combat_action/ActionResult.hpp"

namespace Engine::ECS::EffectUtility {
float valuateEffectResult(const EffectResult &effectResult, const EnemyAIProfile &profile);
}