#pragma once
#include "game_state/ecs/entity/Entity.hpp"
#include "game_state/ecs/system/combat/combat_action/ActionResult.hpp"
#include "game_state/ecs/system/combat/combat_action/CombatAction.hpp"
#include "game_state/ecs/system/combat/turn_execution_system/BattleOutcomeEvaluator.hpp"

#include <string>
#include <variant>
#include <vector>

struct BattleInfoRequest {};

struct BattleInfoResponse {
	std::vector<Engine::ECS::Entity> playerPartyEntities;
	std::vector<Engine::ECS::Entity> enemyPartyEntities;
	std::size_t currentActorIndex;
};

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
    std::variant<BattleInfoRequest, BattleInfoResponse, CombatActionRequest, ShowPreActionDialogRequest,
                 ShowPostActionDialogRequest, ShowPreActionDialogFinished, ShowPostActionDialogFinished,
                 ShowBattleOutcomeDialogRequest, ShowBattleOutcomeDialogFinished, PlayBattleAnimationRequest,
                 PlayBattleAnimationFinished, PlayerTurnStarted>;