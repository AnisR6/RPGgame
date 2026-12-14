#pragma once
#include "ecs/combat/components/DeadComponent.hpp"
#include "ecs/combat/components/TargetScopeComponent.hpp"
#include "ecs/combat/systems/BattleState.hpp"
#include "ecs/combat/systems/combat_action/CombatAction.hpp"
#include "ecs/core/entity/Entity.hpp"

#include <concepts>
#include <vector>

template <typename T>
concept TargetResolverContext = requires(const T &context, Engine::ECS::Entity entity) {
	{ context.template HasComponent<DeadComponent>(entity) } -> std::convertible_to<bool>;
	context.template GetComponent<TargetScopeComponent>(entity);
};

namespace TargetResolver {

using TargetGroup = std::vector<Engine::ECS::Entity>;

template <TargetResolverContext TContext>
[[nodiscard]] std::vector<TargetGroup> Resolve(const TargetScope targetScope, Engine::ECS::Entity actor,
                                               const std::vector<Engine::ECS::Entity> &allies,
                                               const std::vector<Engine::ECS::Entity> &enemies, const TContext &context)
{
	switch (targetScope) {
	case TargetScope::Self:
		return {{actor}};

	case TargetScope::SingleAlly:
	case TargetScope::SingleEnemy: {
		const auto &candidates = targetScope == TargetScope::SingleAlly ? allies : enemies;
		std::vector<TargetGroup> result;

		for (const auto candidate : candidates) {
			if (!context.template HasComponent<DeadComponent>(candidate)) {
				result.push_back({candidate});
			}
		}
		return result;
	}
	case TargetScope::Flee:
	case TargetScope::AllAllies:
	case TargetScope::AllEnemies: {
		const auto &candidates = targetScope == TargetScope::AllAllies ? allies : enemies;
		TargetGroup targetGroup;

		for (const auto candidate : candidates) {
			if (!context.template HasComponent<DeadComponent>(candidate)) {
				targetGroup.push_back(candidate);
			}
		}

		if (targetGroup.empty()) {
			return {};
		}

		return {std::move(targetGroup)};
	}
	case TargetScope::SingleDeadAlly: {
		std::vector<TargetGroup> result;

		for (const auto ally : allies) {
			if (context.template HasComponent<DeadComponent>(ally)) {
				result.push_back({ally});
			}
		}

		return result;
	}
	case TargetScope::AllDeadAllies: {
		TargetGroup targetGroup;

		for (const auto ally : allies) {
			if (context.template HasComponent<DeadComponent>(ally)) {
				targetGroup.push_back(ally);
			}
		}

		if (targetGroup.empty()) {
			return {};
		}
		return {std::move(targetGroup)};
	}
	}
	return {};
}

template <TargetResolverContext TContext>
bool Retarget(const BattleState &state, CombatAction &action, const TContext &context)
{
	const auto &targetScope = context.template GetComponent<TargetScopeComponent>(action.actionEntity).targetScope;
	const auto &players = state.turnOrderState.playerPartyEntities;
	const auto &enemies = state.turnOrderState.enemyEntities;

	const bool actorIsPlayer = std::ranges::find(players, action.actorEntity) != players.end();
	const auto &allies = actorIsPlayer ? players : enemies;
	const auto &opponents = actorIsPlayer ? enemies : players;

	auto targetGroups = Resolve(targetScope, action.actorEntity, allies, opponents, context);

	if (targetGroups.empty()) {
		action.targetEntities.clear();
		return false;
	}

	if (std::ranges::find(targetGroups, action.targetEntities) != targetGroups.end()) {
		return true;
	}

	action.targetEntities = std::move(targetGroups.front());
	return true;
}
} // namespace TargetResolver
