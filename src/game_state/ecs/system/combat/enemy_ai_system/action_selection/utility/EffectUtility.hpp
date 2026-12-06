#pragma once
#include "game_state/ecs/components/combat/EnemyAIComponent.hpp"
#include "game_state/ecs/system/combat/combat_action/ActionResult.hpp"

namespace Engine::ECS::EffectUtility {
float valuateEffectResult(const EffectResult &effectResult, const EnemyAIProfile &profile);
}