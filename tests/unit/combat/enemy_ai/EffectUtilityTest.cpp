#include "ecs/combat/systems/enemy_ai_system/action_selection/utility/EffectUtility.hpp"
#include "ecs/combat/systems/combat_action/ActionResult.hpp"
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

using Engine::ECS::EffectUtility::valuateEffectResult;

TEST_CASE("Damage effect result valuation", "[enemy-ai][utility]")
{
	DamageEffectResult result{.outcomes = {{.dealtDamage = 50, .targetMaxHP = 100, .gotKilled = false}}};

	constexpr auto profile = EnemyAIProfile::Neutral;

	SECTION("Zero damage yields zero utility")
	{
		result.outcomes.front().dealtDamage = 0;

		REQUIRE(valuateEffectResult(result, profile) == Catch::Approx(0.f));
	}

	SECTION("Damage is normalized relative to maximum HP")
	{
		REQUIRE(valuateEffectResult(result, profile) == Catch::Approx(0.5f));

		result.outcomes.front().targetMaxHP = 200;

		REQUIRE(valuateEffectResult(result, profile) == Catch::Approx(0.25f));
	}

	SECTION("Killing a target grants additional utility")
	{
		const float damageUtility = valuateEffectResult(result, profile);

		result.outcomes.front().gotKilled = true;

		const float killUtility = valuateEffectResult(result, profile);

		REQUIRE(killUtility > damageUtility);
	}

	SECTION("Damage utility is accumulated across targets")
	{
		const float singleTargetUtility = valuateEffectResult(result, profile);

		result.outcomes.push_back(result.outcomes.front());

		const float multiTargetUtility = valuateEffectResult(result, profile);

		REQUIRE(multiTargetUtility == Catch::Approx(2.f * singleTargetUtility));
	}

	SECTION("Aggressive melee values damage higher than support")
	{
		const float meleeUtility = valuateEffectResult(result, EnemyAIProfile::AggressiveMelee);

		const float supportUtility = valuateEffectResult(result, EnemyAIProfile::Support);

		REQUIRE(meleeUtility > supportUtility);
	}
}

TEST_CASE("Healing effect result valuation", "[enemy-ai][utility]")
{
	HealingEffectResult result{.outcomes = {{.healedHP = 40, .targetPrevHP = 50, .targetMaxHP = 100}}};

	constexpr auto profile = EnemyAIProfile::Neutral;

	SECTION("Zero healing yields zero utility")
	{
		result.outcomes.front().healedHP = 0;

		REQUIRE(valuateEffectResult(result, profile) == Catch::Approx(0.f));
	}

	SECTION("Healing is normalized relative to maximum HP")
	{
		REQUIRE(valuateEffectResult(result, profile) == Catch::Approx(0.6f));

		// Keep the relative HP ratio unchanged
		result.outcomes.front().targetMaxHP = 200;
		result.outcomes.front().targetPrevHP = 100;

		REQUIRE(valuateEffectResult(result, profile) == Catch::Approx(0.3f));
	}

	SECTION("Urgent healing grants additional utility")
	{
		const float normalUtility = valuateEffectResult(result, profile);

		result.outcomes.front().targetPrevHP = 10;

		const float urgentUtility = valuateEffectResult(result, profile);

		REQUIRE(urgentUtility > normalUtility);
	}

	SECTION("Healing utility is accumulated across targets")
	{
		const float singleTargetUtility = valuateEffectResult(result, profile);

		result.outcomes.push_back(result.outcomes.front());

		const float multiTargetUtility = valuateEffectResult(result, profile);

		REQUIRE(multiTargetUtility == Catch::Approx(2.f * singleTargetUtility));
	}

	SECTION("Support values healing higher than aggressive melee")
	{
		const float meleeUtility = valuateEffectResult(result, EnemyAIProfile::AggressiveMelee);

		const float supportUtility = valuateEffectResult(result, EnemyAIProfile::Support);

		REQUIRE(supportUtility > meleeUtility);
	}
}

TEST_CASE("MP cost effect result valuation", "[enemy-ai][utility]")
{

	CostMPEffectResult result{.consumedMP = 5, .actorMaxMP = 50};

	constexpr auto profile = EnemyAIProfile::Neutral;

	SECTION("Zero MP cost yields zero utility")
	{
		result.consumedMP = 0;

		REQUIRE(valuateEffectResult(result, profile) == Catch::Approx(0.f));
	}

	SECTION("MP consumption yields negative utility")
	{
		REQUIRE(valuateEffectResult(result, profile) < 0.f);
	}

	SECTION("MP cost is normalized relative to maximum MP")
	{
		const float initialUtility = valuateEffectResult(result, profile);

		result.actorMaxMP *= 2;

		REQUIRE(valuateEffectResult(result, profile) == Catch::Approx(initialUtility / 2.f));
	}

	SECTION("Higher MP consumption decreases utility")
	{
		const float initialUtility = valuateEffectResult(result, profile);

		result.consumedMP *= 2;

		REQUIRE(valuateEffectResult(result, profile) < initialUtility);
	}

	SECTION("Zero maximum MP with zero consumption yields zero utility")
	{
		result.consumedMP = 0;
		result.actorMaxMP = 0;

		REQUIRE(valuateEffectResult(result, profile) == Catch::Approx(0.f));
	}
}
