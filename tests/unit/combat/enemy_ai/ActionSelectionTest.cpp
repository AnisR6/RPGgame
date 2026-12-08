#include "game_state/ecs/system/combat/enemy_ai_system/action_selection/ActionSelection.hpp"
#include "../CombatTestFixture.hpp"
#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <random>
#include <vector>

using Engine::ECS::ActionSelection::selectScoredActionByIntelligence;

TEST_CASE_METHOD(CombatTestFixture, "Intelligence-based action selection", "[enemy-ai][selection]")
{
	std::mt19937 rng{42};

	std::vector<ScoredAction> actions;

	for (int i = 0; i < 15; ++i) {
		actions.push_back({.action = {.actionEntity = createEntity()}, .value = static_cast<float>(i)});
	}

	SECTION("Maximum intelligence always selects the best action")
	{
		const auto selected = selectScoredActionByIntelligence(actions, 1.f, rng);

		REQUIRE(selected.actionEntity == actions.back().action.actionEntity);
	}

	SECTION("Zero intelligence only selects from the top five actions")
	{
		for (int i = 0; i < 1000; ++i) {
			const auto selected = selectScoredActionByIntelligence(actions, 0.f, rng);

			const auto candidate =
			    std::find_if(actions.end() - 5, actions.end(), [&selected](const auto &scoredAction) {
				    return scoredAction.action.actionEntity == selected.actionEntity;
			    });

			REQUIRE(candidate != actions.end());
		}
	}

	SECTION("Zero intelligence allows different actions to be selected")
	{
		const auto first = selectScoredActionByIntelligence(actions, 0.f, rng);

		bool differentActionSelected = false;

		for (int i = 0; i < 100; ++i) {
			const auto selected = selectScoredActionByIntelligence(actions, 0.f, rng);

			if (selected.actionEntity != first.actionEntity) {
				differentActionSelected = true;
				break;
			}
		}

		REQUIRE(differentActionSelected);
	}

	SECTION("Selection works with fewer than five actions")
	{
		actions.resize(3);

		for (int i = 0; i < 100; ++i) {
			const auto selected = selectScoredActionByIntelligence(actions, 0.f, rng);

			const auto candidate = std::ranges::find_if(actions, [&selected](const auto &scoredAction) {
				return scoredAction.action.actionEntity == selected.actionEntity;
			});

			REQUIRE(candidate != actions.end());
		}
	}

	SECTION("A single available action is always selected")
	{
		actions.resize(1);

		for (const float intelligence : {0.f, 0.5f, 1.f}) {
			const auto selected = selectScoredActionByIntelligence(actions, intelligence, rng);

			REQUIRE(selected.actionEntity == actions.front().action.actionEntity);
		}
	}

	SECTION("Empty action list throws an exception")
	{
		actions.clear();

		REQUIRE_THROWS_AS(selectScoredActionByIntelligence(actions, 0.5f, rng), std::invalid_argument);
	}

	SECTION("Greedy selection works with negative utility scores")
	{
		for (auto &[action, value] : actions) {
			value -= 20.f;
		}

		const auto selected = selectScoredActionByIntelligence(actions, 1.f, rng);

		REQUIRE(selected.actionEntity == actions.back().action.actionEntity);
	}
}
