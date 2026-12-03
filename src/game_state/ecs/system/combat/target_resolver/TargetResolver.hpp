#pragma once
#include "game_state/ecs/components/combat/TargetScopeComponent.hpp"
#include "game_state/ecs/entity/Entity.hpp"
#include "game_state/ecs/system/SystemContext.hpp"
#include "game_state/ecs/system/combat/battle_state/BattleState.hpp"
#include "game_state/ecs/world/World.hpp"

#include <vector>

namespace Engine::ECS {
using TargetGroup = std::vector<Entity>;

class TargetResolver {
  private:
	const World &world;

  public:
	explicit TargetResolver(const World &world) : world(world) {}

	[[nodiscard]] std::vector<TargetGroup> resolve(TargetScope targetScope, Entity actor,
	                                               const std::vector<Entity> &allies,
	                                               const std::vector<Entity> &enemies) const;

	bool retarget(const BattleState &state, CombatAction &action) const;

	// Add world to TargetResolver per reference
};
} // namespace Engine::ECS