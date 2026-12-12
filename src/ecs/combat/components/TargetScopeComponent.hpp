#pragma once

enum class TargetScope { SingleEnemy, AllEnemies, SingleAlly, AllAllies, Self, SingleDeadAlly, AllDeadAllies };

struct TargetScopeComponent {
	TargetScope targetScope;
};
