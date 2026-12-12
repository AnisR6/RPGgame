#pragma once

#include "ecs/core/entity/Entity.hpp"
#include "ecs/core/world/World.hpp"
#include "ecs/overworld/components/CollisionComponent.hpp"
#include "ecs/overworld/components/PositionComponent.hpp"
#include "ecs/shared/components/SpriteComponent.hpp"
#include "ecs/overworld/components/NpcComponent.hpp"


#include <SFML/Graphics/Texture.hpp>
#include <SFML/System/Vector2.hpp>

#include <string>

namespace Prefabs {
    inline Engine::ECS::Entity CreateOverworldNpc(Engine::ECS::World& world, std::string name,
                                                    const NpcRole role,
                                                    const sf::Vector2f standingPoint,
                                                    const sf::Texture* spriteSheet                                                 
                                                    ) {
        const auto npc = world.CreateEntity();
        const CollisionComponent collision;
        const float halfBox = collision.boxSizeInPixels / 2.0f;

        world.EmplaceComponent<PositionComponent>(
            npc, PositionComponent{standingPoint - sf::Vector2f(halfBox, halfBox)});
        world.EmplaceComponent<CollisionComponent>(npc, collision);
        world.EmplaceComponent<NpcComponent>(npc, NpcComponent{ name, role });

        auto& sprite = world.EmplaceComponent<SpriteComponent>(npc);
        sprite.spriteSheet = spriteSheet;
        sprite.currentFrameNumber = 0;
        sprite.drawOffset =
            sf::Vector2f((collision.boxSizeInPixels - sprite.frameWidthInPixels) / 2.0f,
                         collision.boxSizeInPixels - sprite.frameHeightInPixels);

        return npc;
    }
}
