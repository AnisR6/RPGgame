#pragma once
#include "game_state/ecs/entity/Entity.hpp"
#include "game_state/ecs/system/combat/combat_action/ActionResult.hpp"
#include "game_state/ecs/system/combat/combat_action/CombatAction.hpp"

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

struct ShowPreActionDialogFinished {};

struct ShowPostActionDialogFinished {};

struct PlayBattleAnimationRequest {
	CombatAction combatAction;
};

struct PlayBattleAnimationFinished {};

struct PlayerTurnStarted {};

using BattleMessage =
    std::variant<BattleInfoRequest, BattleInfoResponse, CombatActionRequest, ShowPreActionDialogRequest,
                 ShowPostActionDialogRequest, ShowPostActionDialogFinished, ShowPreActionDialogFinished,
                 PlayBattleAnimationRequest, PlayBattleAnimationFinished, PlayerTurnStarted>;