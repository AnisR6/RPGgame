#include "ecs/combat/systems/target_resolver/TargetResolver.hpp"

#include "CombatTestFixture.hpp"

#include <catch2/catch_test_macros.hpp>

TEST_CASE_METHOD(CombatTestFixture, "Only living enemies can be targeted", "[combat][targeting]")
{
	const auto actor = createPartyMember(defaultStats);

	const auto enemy1 = createEnemy(defaultStats);
	const auto enemy2 = createEnemy(defaultStats);
	const auto deadEnemy = createEnemy(defaultStats);

	getStats(deadEnemy).currHP = 0;
	world.EmplaceComponent<DeadComponent>(deadEnemy);

	const std::vector allies{actor};
	const std::vector enemies{enemy1, deadEnemy, enemy2};

	SECTION("SingleEnemy")
	{
		const auto groups = TargetResolver::Resolve(TargetScope::SingleEnemy, actor, allies, enemies, world);

		REQUIRE(groups.size() == 2);

		REQUIRE(groups.at(0).size() == 1);
		REQUIRE(groups.at(1).size() == 1);

		CHECK(groups.at(0).front() == enemy1);
		CHECK(groups.at(1).front() == enemy2);
	}

	SECTION("AllEnemies")
	{
		const auto groups = TargetResolver::Resolve(TargetScope::AllEnemies, actor, allies, enemies, world);

		REQUIRE(groups.size() == 1);
		REQUIRE(groups.front().size() == 2);

		CHECK(groups.front().at(0) == enemy1);
		CHECK(groups.front().at(1) == enemy2);
	}
}

TEST_CASE_METHOD(CombatTestFixture, "Allies are targeted according to their death state", "[combat][targeting]")
{
	const auto actor = createPartyMember(defaultStats);
	const auto livingAlly = createPartyMember(defaultStats);
	const auto deadAlly = createPartyMember(defaultStats);

	getStats(deadAlly).currHP = 0;
	world.EmplaceComponent<DeadComponent>(deadAlly);

	const std::vector allies{actor, livingAlly, deadAlly};

	SECTION("SingleAlly")
	{
		const auto groups = TargetResolver::Resolve(TargetScope::SingleAlly, actor, allies, {}, world);

		REQUIRE(groups.size() == 2);

		CHECK(groups.at(0).size() == 1);
		CHECK(groups.at(1).size() == 1);

		CHECK(groups.at(0).at(0) == actor);
		CHECK(groups.at(1).at(0) == livingAlly);
	}

	SECTION("SingleDeadAlly")
	{
		const auto groups = TargetResolver::Resolve(TargetScope::SingleDeadAlly, actor, allies, {}, world);

		REQUIRE(groups.size() == 1);
		REQUIRE(groups.front().size() == 1);

		CHECK(groups.front().front() == deadAlly);
	}

	SECTION("AllAllies")
	{
		const auto groups = TargetResolver::Resolve(TargetScope::AllAllies, actor, allies, {}, world);

		REQUIRE(groups.size() == 1);
		REQUIRE(groups.front().size() == 2);

		CHECK(groups.front().at(0) == actor);
		CHECK(groups.front().at(1) == livingAlly);
	}

	SECTION("Self")
	{
		const auto groups = TargetResolver::Resolve(TargetScope::Self, actor, allies, {}, world);

		REQUIRE(groups.size() == 1);
		REQUIRE(groups.front().size() == 1);

		CHECK(groups.front().front() == actor);
	}
}

TEST_CASE_METHOD(CombatTestFixture, "No target groups are created without valid targets", "[combat][targeting]")
{
	const auto actor = createPartyMember(defaultStats);
	const auto enemy = createEnemy(defaultStats);

	getStats(enemy).currHP = 0;
	world.EmplaceComponent<DeadComponent>(enemy);

	SECTION("SingleEnemy")
	{
		CHECK(TargetResolver::Resolve(TargetScope::SingleEnemy, actor, {actor}, {enemy}, world).empty());
	}

	SECTION("AllEnemies")
	{
		CHECK(TargetResolver::Resolve(TargetScope::AllEnemies, actor, {actor}, {enemy}, world).empty());
	}

	SECTION("No dead allies to revive")
	{
		CHECK(TargetResolver::Resolve(TargetScope::SingleDeadAlly, actor, {actor}, {enemy}, world).empty());
	}
}

TEST_CASE_METHOD(CombatTestFixture, "Single enemy retargeting works correctly", "[combat][targeting][retargeting]")
{
	const auto actor = createPartyMember(defaultStats);
	const auto enemy1 = createEnemy(defaultStats);
	const auto enemy2 = createEnemy(defaultStats);
	const auto attack = createBaseAttack();

	CombatAction action{.actorEntity = actor, .targetEntities = {enemy2}, .actionEntity = attack};

	BattlePhaseState battlePhaseState{BattlePhase::ExecuteTurn};
	TurnOrderState turnOrderState{.playerPartyEntities = {actor}, .enemyEntities = {enemy1, enemy2}};
	RoundActionsState roundActionsState{{action}};
	BattleState battleState{
	    .battlePhaseState = battlePhaseState, .turnOrderState = turnOrderState, .roundActionsState = roundActionsState};

	SECTION("Valid target remains unchanged")
	{
		REQUIRE(TargetResolver::Retarget(battleState, action, world));

		REQUIRE(action.targetEntities.size() == 1);
		CHECK(action.targetEntities.front() == enemy2);
	}

	SECTION("Dead target is replaced")
	{
		getStats(enemy2).currHP = 0;
		world.EmplaceComponent<DeadComponent>(enemy2);

		REQUIRE(TargetResolver::Retarget(battleState, action, world));

		REQUIRE(action.targetEntities.size() == 1);
		CHECK(action.targetEntities.front() == enemy1);
	}

	SECTION("No valid targets remain")
	{
		getStats(enemy1).currHP = 0;
		getStats(enemy2).currHP = 0;

		world.EmplaceComponent<DeadComponent>(enemy1);
		world.EmplaceComponent<DeadComponent>(enemy2);

		CHECK_FALSE(TargetResolver::Retarget(battleState, action, world));
	}
}

TEST_CASE_METHOD(CombatTestFixture, "AoE retargeting updates target groups", "[combat][targeting][retargeting]")
{
	const auto actor = createPartyMember(defaultStats);
	const auto enemy1 = createEnemy(defaultStats);
	const auto enemy2 = createEnemy(defaultStats);
	const auto enemy3 = createEnemy(defaultStats);

	const auto spell = createAttackSpell(10, TargetScope::AllEnemies, ElementType::Fire);

	CombatAction action{.actorEntity = actor, .targetEntities = {enemy1, enemy2, enemy3}, .actionEntity = spell};

	BattlePhaseState battlePhaseState{BattlePhase::ExecuteTurn};

	TurnOrderState turnOrderState{.playerPartyEntities = {actor}, .enemyEntities = {enemy1, enemy2, enemy3}};

	RoundActionsState roundActionsState{{action}};

	BattleState battleState{
	    .battlePhaseState = battlePhaseState, .turnOrderState = turnOrderState, .roundActionsState = roundActionsState};

	getStats(enemy2).currHP = 0;
	world.EmplaceComponent<DeadComponent>(enemy2);

	REQUIRE(TargetResolver::Retarget(battleState, action, world));

	REQUIRE(action.targetEntities.size() == 2);

	CHECK(action.targetEntities.at(0) == enemy1);
	CHECK(action.targetEntities.at(1) == enemy3);
}

TEST_CASE_METHOD(CombatTestFixture, "Enemy retargeting selects living party members",
                 "[combat][targeting][retargeting]")
{
	const auto actor = createEnemy(defaultStats);
	const auto hero1 = createPartyMember(defaultStats);
	const auto hero2 = createPartyMember(defaultStats);

	const auto attack = createBaseAttack();

	CombatAction action{.actorEntity = actor, .targetEntities = {hero2}, .actionEntity = attack};

	BattlePhaseState battlePhaseState{BattlePhase::ExecuteTurn};

	TurnOrderState turnOrderState{.playerPartyEntities = {hero1, hero2}, .enemyEntities = {actor}};

	RoundActionsState roundActionsState{{action}};

	BattleState battleState{
	    .battlePhaseState = battlePhaseState, .turnOrderState = turnOrderState, .roundActionsState = roundActionsState};

	getStats(hero2).currHP = 0;
	world.EmplaceComponent<DeadComponent>(hero2);

	REQUIRE(TargetResolver::Retarget(battleState, action, world));

	REQUIRE(action.targetEntities.size() == 1);

	CHECK(action.targetEntities.front() == hero1);
}