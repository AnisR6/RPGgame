#pragma once

#include "ecs/combat/systems/combat_action/ActionResult.hpp"
#include "ecs/combat/systems/combat_action/CombatAction.hpp"
#include "ecs/combat/systems/turn_execution_system/BattleOutcomeEvaluator.hpp"
#include "ecs/core/entity/Entity.hpp"
#include <variant>
#include <vector>

struct BattleInfoRequest {};

struct BattleInfoResponse {
	std::vector<Engine::ECS::Entity> playerPartyEntities;
	std::vector<Engine::ECS::Entity> enemyPartyEntities;
	std::size_t currentActorIndex;
};

struct BattleExitRequest {};

struct CombatActionRequest {
	CombatAction combatAction;
};

struct ShowPreActionDialogRequest {
	CombatAction combatAction;
};

struct ShowPostActionDialogRequest {
	ActionResult actionResult;
};

struct ShowBattleOutcomeDialogRequest {
	BattleOutcome battleOutcome;
};

struct ShowPreActionDialogFinished {};

struct ShowPostActionDialogFinished {};

struct ShowBattleOutcomeDialogFinished {};

struct PlayBattleAnimationRequest {
	CombatAction combatAction;
};

struct PlayBattleAnimationFinished {};

struct PlayerTurnStarted {};

using BattleMessage =
    std::variant<BattleInfoRequest, BattleInfoResponse, BattleExitRequest, CombatActionRequest,
                 ShowPreActionDialogRequest, ShowPostActionDialogRequest, ShowPreActionDialogFinished,
                 ShowPostActionDialogFinished, ShowBattleOutcomeDialogRequest, ShowBattleOutcomeDialogFinished,
                 PlayBattleAnimationRequest, PlayBattleAnimationFinished, PlayerTurnStarted>;