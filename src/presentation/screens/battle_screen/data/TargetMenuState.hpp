#pragma once
#include "game_state/ecs/components/combat/TargetScopeComponent.hpp"
#include "game_state/ecs/system/combat/target_resolver/TargetResolver.hpp"
#include <functional>
#include <vector>

struct TargetMenuState {
	TargetScope targetScope = TargetScope::Self;
	std::vector<Engine::ECS::TargetGroup> targetGroups;
	std::function<void(std::vector<Engine::ECS::Entity>)> onTargetSelected;
};
