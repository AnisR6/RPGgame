#include "CombatActionExecutor.hpp"
#include "game_state/ecs/components/combat/StatsComponent.hpp"

ActionResult CombatActionExecutor::execute(const CombatAction &action, const ExecutionMode executionMode)
{
	const auto &actionEffects = world.GetComponent<ActionEffectsComponent>(action.actionEntity);
	if (executionMode == ExecutionMode::Simulate) {
		auto copiedActorStats = getStats(action.actorEntity);

		std::vector<StatsComponent> copiedTargetStats;
		copiedTargetStats.reserve(action.targetEntities.size());

		std::vector<std::reference_wrapper<StatsComponent>> targetStats;
		targetStats.reserve(action.targetEntities.size());

		for (const auto targetEntity : action.targetEntities) {
			if (targetEntity == action.actorEntity) {
				targetStats.emplace_back(copiedActorStats);
			} else {
				copiedTargetStats.push_back(getStats(targetEntity));
				targetStats.emplace_back(copiedTargetStats.back());
			}
		}

		const StatsContext copiedStatsContext{.actorStats = copiedActorStats, .targetStats = targetStats};
		return applyEffects(actionEffects, copiedStatsContext);
	}
	if (executionMode == ExecutionMode::Execute) {
		auto &originalActorStats = getStats(action.actorEntity);

		std::vector<std::reference_wrapper<StatsComponent>> targetStats;
		targetStats.reserve(action.targetEntities.size());
		for (auto &target : action.targetEntities) {
			targetStats.emplace_back(world.GetComponent<StatsComponent>(target));
		}

		const StatsContext originalStatsContext{.actorStats = originalActorStats, .targetStats = targetStats};
		return applyEffects(actionEffects, originalStatsContext);
	}
	return {};
}

ActionResult CombatActionExecutor::applyEffects(const ActionEffectsComponent &actionEffectsComponent,
                                                const StatsContext &statsContext)
{
	ActionResult result;
	for (const auto &effect : actionEffectsComponent.actionEffects) {
		result.push_back(std::visit(
		    [&statsContext](const auto &concreteEffect) { return applyEffect(concreteEffect, statsContext); }, effect));
	}
	return result;
}

EffectResult CombatActionExecutor::applyEffect(const DamageEffect &effect, const StatsContext &statsContext)
{
	for (auto &singleTargetStats : statsContext.targetStats) {
		const auto damage = effect.magical
		                        ? effect.power + statsContext.actorStats.magic - singleTargetStats.get().resistance
		                        : effect.power + statsContext.actorStats.attack - singleTargetStats.get().defense;
		singleTargetStats.get().currHP = std::max(0, singleTargetStats.get().currHP - std::max(0, damage));
	}

	return DamageEffectResult{};
}

EffectResult CombatActionExecutor::applyEffect(const HealingEffect &effect, const StatsContext &statsContext)
{

	for (auto &singleTargetStats : statsContext.targetStats) {
		const auto healingPower = effect.power + statsContext.actorStats.magic;
		singleTargetStats.get().currHP =
		    std::min(singleTargetStats.get().maxHP, singleTargetStats.get().currHP + healingPower);
	}
	return HealingEffectResult{};
}

EffectResult CombatActionExecutor::applyEffect(const CostMPEffect &effect, const StatsContext &statsContext)
{
	auto &actorStats = statsContext.actorStats;
	actorStats.currMP = std::max(0, actorStats.currMP - effect.mpCost);
	return CostMPEffectResult{};
}

StatsComponent &CombatActionExecutor::getStats(const Engine::ECS::Entity combatantEntity)
{
	return world.GetComponent<StatsComponent>(combatantEntity);
}

const StatsComponent &CombatActionExecutor::getStats(const Engine::ECS::Entity combatantEntity) const
{
	return world.GetComponent<StatsComponent>(combatantEntity);
}
