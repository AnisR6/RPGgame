#include "CombatTestFixture.hpp"

#include <catch2/catch_test_macros.hpp>

namespace {
class SystemForBattleOutcomeTests : public Engine::ECS::ISystem {
  private:
	BattleOutcomeEvaluator &evaluator;
	BattleState &battleState;
	BattleOutcome &outcome;

  public:
	SystemForBattleOutcomeTests(BattleOutcomeEvaluator &evaluator, BattleState &battleState, BattleOutcome &outcome)
	    : evaluator(evaluator), battleState(battleState), outcome(outcome)
	{
	}

	void Update(Engine::ECS::SystemContext &context, float deltaTime) override
	{
		outcome = BattleOutcomeEvaluator::evaluate(context, battleState);
	}
};
} // namespace

TEST_CASE_METHOD(CombatTestFixture, "Battle outcome is evaluated correctly", "[combat][outcome]")
{
	const auto hero1 = createPartyMember(defaultStats);
	const auto hero2 = createPartyMember(defaultStats);

	const auto enemy1 = createEnemy(defaultStats);
	const auto enemy2 = createEnemy(defaultStats);

	BattlePhaseState battlePhaseState{BattlePhase::ExecuteTurn};

	TurnOrderState turnOrderState{.playerPartyEntities = {hero1, hero2}, .enemyEntities = {enemy1, enemy2}};

	RoundActionsState roundActionsState{};

	BattleState battleState{
	    .battlePhaseState = battlePhaseState, .turnOrderState = turnOrderState, .roundActionsState = roundActionsState};

	BattleOutcome expectedOutcome = BattleOutcome::Ongoing;
	BattleOutcome actualOutcome = BattleOutcome::Ongoing;

	SECTION("All combatants are alive")
	{
		expectedOutcome = BattleOutcome::Ongoing;
	}

	SECTION("Both sides still have living combatants")
	{
		killCombatant(hero1);
		killCombatant(enemy1);

		expectedOutcome = BattleOutcome::Ongoing;
	}

	SECTION("All enemies are dead")
	{
		killCombatant(enemy1);
		killCombatant(enemy2);

		expectedOutcome = BattleOutcome::Victory;
	}

	SECTION("All party members are dead")
	{
		killCombatant(hero1);
		killCombatant(hero2);

		expectedOutcome = BattleOutcome::Defeat;
	}

	Engine::ECS::SystemManager testSystemManager;

	testSystemManager.RegisterSystem<SystemForBattleOutcomeTests>(battleOutcomeEvaluator, battleState, actualOutcome);

	world.UpdateSystems(testSystemManager, 0.0f);

	CHECK(actualOutcome == expectedOutcome);
}