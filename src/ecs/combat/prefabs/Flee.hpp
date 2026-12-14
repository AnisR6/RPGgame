#pragma once
#include "ecs/combat/components/ActionComponent.hpp"
#include "ecs/combat/components/ActionEffectsComponent.hpp"
#include "ecs/combat/components/FleeComponent.hpp"
#include "ecs/combat/components/TargetScopeComponent.hpp"
#include "ecs/core/world/World.hpp"
#include "ecs/shared/components/NameComponent.hpp"

namespace Prefabs {
struct FleeBlueprint {
	ActionComponent actionComponent;
	FleeComponent fleeComponent;
	NameComponent nameComponent;
	TargetScopeComponent targetScopeComponent{TargetScope::Flee};
	ActionEffectsComponent actionEffectsComponent{.actionEffects = {FleeEffect{}}};
};

inline Engine::ECS::Entity CreateFlee(Engine::ECS::World &world, FleeBlueprint &&blueprint)
{
	const auto entity = world.CreateEntity();
	world.EmplaceComponent<ActionComponent>(entity, blueprint.actionComponent);
	world.EmplaceComponent<FleeComponent>(entity, blueprint.fleeComponent);
	world.EmplaceComponent<NameComponent>(entity, blueprint.nameComponent);
	world.EmplaceComponent<TargetScopeComponent>(entity, blueprint.targetScopeComponent);
	world.EmplaceComponent<ActionEffectsComponent>(entity, blueprint.actionEffectsComponent);
	return entity;
}
} // namespace Prefabs
