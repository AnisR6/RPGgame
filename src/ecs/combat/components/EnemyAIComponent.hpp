#pragma once

struct UtilityWeights {
	float offense = 1.f;
	float recovery = 1.f;
	float resourceCost = 1.f;
};

enum class EnemyAIProfile { AggressiveMelee, Support, Debuffer, Buffer, Neutral };

struct EnemyAIComponent {
	EnemyAIProfile profile{};
	float intelligence = 0.5f;
};
