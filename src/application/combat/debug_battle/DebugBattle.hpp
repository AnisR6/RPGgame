#pragma once
#include "ecs/core/world/World.hpp"

#include <vector>

namespace Engine::Debug::Combat {
void CreateParties(ECS::World &world, std::vector<ECS::Entity> &partyMembers, std::vector<ECS::Entity> &enemies);
}