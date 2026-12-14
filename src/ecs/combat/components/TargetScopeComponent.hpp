#pragma once

enum class TargetScope { SingleEnemy, AllEnemies, SingleAlly, AllAllies, Self, SingleDeadAlly, AllDeadAllies, Flee };

struct TargetScopeComponent {
	TargetScope targetScope;
};
