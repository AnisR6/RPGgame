#pragma once
#include "ecs/combat/components/DeadComponent.hpp"
#include "ecs/combat/systems/BattleState.hpp"
#include "ecs/core/systems/SystemContext.hpp"

// TODO: implement Escaped outcome for Flee
enum class BattleOutcome { Ongoing, Victory, Defeat, Escaped };

class BattleOutcomeEvaluator {

  public:
	static BattleOutcome evaluate(const Engine::ECS::SystemContext &context, const BattleState &battleState)
	{
		const auto &partyMembers = battleState.turnOrderState.playerPartyEntities;
		const auto &enemies = battleState.turnOrderState.enemyEntities;

		bool partyMembersAlive = false;
		for (const auto &partyMember : partyMembers) {
			if (!context.HasComponent<DeadComponent>(partyMember)) {
				partyMembersAlive = true;
				break;
			}
		}

		bool enemiesAlive = false;
		for (const auto &enemy : enemies) {
			if (!context.HasComponent<DeadComponent>(enemy)) {
				enemiesAlive = true;
				break;
			}
		}

		if (!enemiesAlive) {
			return BattleOutcome::Victory;
		}
		if (!partyMembersAlive) {
			return BattleOutcome::Defeat;
		}
		return BattleOutcome::Ongoing;
	}
};