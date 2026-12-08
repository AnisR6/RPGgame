#pragma once
#include "game_state/ecs/entity/Entity.hpp"
#include "game_state/ecs/world/World.hpp"
#include <vector>

namespace Engine::Debug::Combat {
void createParties(ECS::World &world, std::vector<ECS::Entity> &partyMembers, std::vector<ECS::Entity> &enemies);
}