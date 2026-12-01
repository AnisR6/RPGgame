#include "game_state/ecs/system/combat/death_system/DeathSystem.hpp"

#include "CombatTestFixture.hpp"
#include <catch2/catch_test_macros.hpp>
#include <utility>

namespace {
// DeathSystem is a helper for another ISystem (TurnExecutionSystem)
class SystemForDeathSystemTests : public Engine::ECS::ISystem {
	std::vector<Engine::ECS::Entity> combatants;

  public:
	explicit SystemForDeathSystemTests(std::vector<Engine::ECS::Entity> combatants) : combatants(std::move(combatants))
	{
	}

	void Update(Engine::ECS::SystemContext &context, float deltaTime) override
	{
		Engine::ECS::DeathSystem::Update(context, combatants);
	}
};
} // namespace

TEST_CASE_METHOD(CombatTestFixture,
                 "Killed combatants receive DeathComponent, living combatants do not receive DeathComponent",
                 "[combat][death]")
{
	const auto livingPartyMember = createPartyMember(defaultStats);
	const auto deadPartyMember = createPartyMember(defaultStats);

	getStats(deadPartyMember).currHP = 0;

	std::vector combatants = {livingPartyMember, deadPartyMember};

	systemManager.RegisterSystem<SystemForDeathSystemTests>(combatants);
	world.UpdateSystems(systemManager, 0.0f);

	CHECK_FALSE(world.HasComponent<DeadComponent>(livingPartyMember));
	CHECK(world.HasComponent<DeadComponent>(deadPartyMember));
}

TEST_CASE_METHOD(CombatTestFixture, "DeathSystem removes DeathComponent after combatant is revived",
                 "[combat][death][revive]")
{
	const auto livingPartyMember = createPartyMember(defaultStats);
	const auto deadPartyMember = createPartyMember(defaultStats);

	getStats(deadPartyMember).currHP = 0;

	std::vector combatants = {livingPartyMember, deadPartyMember};

	systemManager.RegisterSystem<SystemForDeathSystemTests>(combatants);
	world.UpdateSystems(systemManager, 0.0f);

	CHECK(world.HasComponent<DeadComponent>(deadPartyMember));

	const auto revive = createRevive(10);

	const CombatAction reviveAction = {
	    .actorEntity = livingPartyMember, .targetEntities = {deadPartyMember}, .actionEntity = revive};

	// after this action "deadPartyMember" is revived
	executor.execute(reviveAction, ExecutionMode::Execute);

	// after updating the DeathSystem the DeathComponent should be removed
	world.UpdateSystems(systemManager, 0.0f);

	REQUIRE_FALSE(world.HasComponent<DeadComponent>(deadPartyMember));
}
