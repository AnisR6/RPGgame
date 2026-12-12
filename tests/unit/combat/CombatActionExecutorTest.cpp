#include "CombatTestFixture.hpp"

#include <catch2/catch_test_macros.hpp>

TEST_CASE_METHOD(CombatTestFixture, "Physical damage is calculated correctly", "[combat][executor]")
{
	const auto actor = createPartyMember(defaultStats);
	const auto target = createEnemy(defaultStats);
	const auto baseAttack = createBaseAttack();

	const CombatAction action{.actorEntity = actor, .targetEntities = {target}, .actionEntity = baseAttack};

	const auto result = executor.execute(action, ExecutionMode::Execute);

	REQUIRE(getStats(target).currHP == 90);

	REQUIRE(result.size() == 1);

	const auto &damageResult = std::get<DamageEffectResult>(result.at(0));

	REQUIRE(damageResult.outcomes.size() == 1);

	const auto &outcome = damageResult.outcomes.front();

	CHECK(outcome.targetEntity == target);
	CHECK(outcome.dealtDamage == 10);
	CHECK_FALSE(outcome.gotKilled);
}

TEST_CASE_METHOD(CombatTestFixture, "Magical damage is calculated correctly, MP gets drained correctly",
                 "[combat][executor][magic]")
{
	const auto actor = createPartyMember(defaultStats);
	const auto target = createEnemy(defaultStats);
	const auto fireball = createAttackSpell(10, TargetScope::SingleEnemy, ElementType::Fire);

	const CombatAction action{.actorEntity = actor, .targetEntities = {target}, .actionEntity = fireball};

	const auto result = executor.execute(action, ExecutionMode::Execute);

	REQUIRE(getStats(target).currHP == 90);

	// two effect results (DamageEffectResult, CostMPEffectResult)
	REQUIRE(result.size() == 2);

	SECTION("Correct amount of MP is drained")
	{
		const auto &costMPResult = std::get<CostMPEffectResult>(result.at(1));

		CHECK(costMPResult.consumedMP == 5);
		CHECK(getStats(actor).currMP == 95);
	}

	SECTION("Magical damage calculation is correct")
	{
		const auto &damageResult = std::get<DamageEffectResult>(result.at(0));

		REQUIRE(damageResult.outcomes.size() == 1);

		const auto &outcome = damageResult.outcomes.front();

		CHECK(outcome.targetEntity == target);
		CHECK(outcome.dealtDamage == 10);
		CHECK_FALSE(outcome.gotKilled);
	}
}

TEST_CASE_METHOD(CombatTestFixture, "Lethal damage reduces HP to zero", "[combat][executor][death]")
{
	const auto actor = createPartyMember(defaultStats);
	const auto target = createEnemy(defaultStats);
	const auto attack = createBaseAttack(50);

	getStats(target).currHP = 5;

	const CombatAction action{.actorEntity = actor, .targetEntities = {target}, .actionEntity = attack};

	const auto result = executor.execute(action, ExecutionMode::Execute);

	REQUIRE(result.size() == 1);

	const auto &damageResult = std::get<DamageEffectResult>(result.at(0));

	REQUIRE(damageResult.outcomes.size() == 1);

	const auto &outcome = damageResult.outcomes.front();

	CHECK(getStats(target).currHP == 0);
	CHECK(outcome.gotKilled);
	CHECK(outcome.targetEntity == target);
	CHECK(outcome.dealtDamage == 5);
}

TEST_CASE_METHOD(CombatTestFixture, "Damage cannot be negative => higher defense than attack does not cause healing",
                 "[combat][executor]")
{
	const auto actor = createPartyMember(defaultStats);
	const auto target = createEnemy(defaultStats);
	const auto attack = createBaseAttack(10);

	getStats(target).defense = 100;
	getStats(target).currHP = 50;

	const CombatAction action{.actorEntity = actor, .targetEntities = {target}, .actionEntity = attack};

	const auto result = executor.execute(action, ExecutionMode::Execute);

	const auto &damage = std::get<DamageEffectResult>(result.at(0));

	CHECK(getStats(target).currHP == 50);
	CHECK(damage.outcomes.at(0).dealtDamage == 0);
}

TEST_CASE_METHOD(CombatTestFixture, "AoE damage affects all targets", "[combat][executor][aoe]")
{
	const auto actor = createPartyMember(defaultStats);
	const auto enemy1 = createEnemy(defaultStats);
	const auto enemy2 = createEnemy(defaultStats);

	const auto spell = createAttackSpell(10, TargetScope::AllEnemies, ElementType::Fire);

	const CombatAction action{.actorEntity = actor, .targetEntities = {enemy1, enemy2}, .actionEntity = spell};

	const auto result = executor.execute(action, ExecutionMode::Execute);

	const auto &damage = std::get<DamageEffectResult>(result.at(0));

	REQUIRE(damage.outcomes.size() == 2);

	CHECK(getStats(enemy1).currHP == 90);
	CHECK(getStats(enemy2).currHP == 90);

	CHECK(damage.outcomes.at(0).targetEntity == enemy1);
	CHECK(damage.outcomes.at(1).targetEntity == enemy2);

	CHECK(getStats(actor).currMP == 95);
}

TEST_CASE_METHOD(CombatTestFixture, "Combat action simulation", "[combat][executor][simulation]")
{
	const auto actor = createPartyMember(defaultStats);
	const auto target = createEnemy(defaultStats);
	const auto attack = createBaseAttack();

	const CombatAction action{.actorEntity = actor, .targetEntities = {target}, .actionEntity = attack};

	SECTION("Simulation does not modify world")
	{
		executor.execute(action, ExecutionMode::Simulate);

		CHECK(getStats(actor).currHP == 100);
		CHECK(getStats(target).currHP == 100);
	}

	SECTION("Simulation returns the correct damage")
	{
		const auto result = executor.execute(action, ExecutionMode::Simulate);

		const auto &damage = std::get<DamageEffectResult>(result.at(0));

		CHECK(damage.outcomes.at(0).dealtDamage == 10);
	}

	SECTION("Simulation and execution return equal damage")
	{
		const auto simulated = executor.execute(action, ExecutionMode::Simulate);

		const auto executed = executor.execute(action, ExecutionMode::Execute);

		const auto &simulatedDamage = std::get<DamageEffectResult>(simulated.at(0));

		const auto &executedDamage = std::get<DamageEffectResult>(executed.at(0));

		CHECK(simulatedDamage.outcomes.at(0).dealtDamage == executedDamage.outcomes.at(0).dealtDamage);
	}
}

TEST_CASE_METHOD(CombatTestFixture, "Spell simulation does not consume MP", "[combat][executor][simulation]")
{
	const auto actor = createPartyMember(defaultStats);
	const auto target = createEnemy(defaultStats);

	const auto spell = createAttackSpell(10, TargetScope::SingleEnemy, ElementType::Fire);

	const CombatAction action{.actorEntity = actor, .targetEntities = {target}, .actionEntity = spell};

	const auto result = executor.execute(action, ExecutionMode::Simulate);

	CHECK(getStats(actor).currMP == 100);
	CHECK(getStats(target).currHP == 100);

	const auto &cost = std::get<CostMPEffectResult>(result.at(1));

	CHECK(cost.consumedMP == 5);
}

TEST_CASE_METHOD(CombatTestFixture, "Healing works correctly", "[combat][executor][healing]")
{
	const auto actor = createPartyMember(defaultStats);
	const auto target = createPartyMember(defaultStats);

	getStats(actor).magic = 20;
	getStats(target).magic = 5;

	constexpr auto powerOfHealSpell = 10;
	const auto healSpell = createHealSpell(powerOfHealSpell, TargetScope::SingleAlly);

	const CombatAction healAction{.actorEntity = actor, .targetEntities = {target}, .actionEntity = healSpell};

	SECTION("Healing in general")
	{
		getStats(target).currHP = 10;

		const auto result = executor.execute(healAction, ExecutionMode::Execute);

		REQUIRE(result.size() == 2);

		const auto &healingResult = std::get<HealingEffectResult>(result.at(0));

		REQUIRE(healingResult.outcomes.size() == 1);

		const auto &outcome = healingResult.outcomes.front();

		CHECK(outcome.targetEntity == target);
		CHECK(outcome.healedHP == 30);
		CHECK(getStats(target).currHP == 40);
	}

	SECTION("Healing a combatant with full HP")
	{
		getStats(target).currHP = 100;

		const auto result = executor.execute(healAction, ExecutionMode::Execute);

		const auto &healingResult = std::get<HealingEffectResult>(result.at(0));

		CHECK(getStats(target).currHP == 100);
		CHECK(healingResult.outcomes.at(0).healedHP == 0);
	}

	SECTION("Healing is capped at max HP")
	{
		getStats(target).currHP = 95;

		const auto result = executor.execute(healAction, ExecutionMode::Execute);

		const auto &healingResult = std::get<HealingEffectResult>(result.at(0));

		CHECK(getStats(target).currHP == 100);
		CHECK(healingResult.outcomes.at(0).healedHP == 5);
	}
}