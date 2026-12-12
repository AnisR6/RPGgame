#pragma once
#include "ecs/combat/components/TargetScopeComponent.hpp"
#include "ecs/combat/systems/target_resolver/TargetResolver.hpp"
#include "ecs/core/entity/Entity.hpp"
#include <string>
#include <vector>

struct BattleActionMenuEntry {
	Engine::ECS::Entity entity;
	std::string name;
	TargetScope targetScope;
	std::vector<TargetResolver::TargetGroup> targetGroups;
};