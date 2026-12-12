#include "application/overworld/modes/OverworldMode.hpp"

#include "application/overworld/mappers/OverworldMapper.hpp"
#include "ecs/overworld/components/CollisionComponent.hpp"
#include "ecs/overworld/components/MapPointComponent.hpp"
#include "ecs/overworld/components/NpcComponent.hpp"
#include "ecs/overworld/prefabs/OverworldNpc.hpp"
#include <map>
#include "ecs/overworld/components/PositionComponent.hpp"
#include "ecs/shared/prefabs/Player.hpp"
#include "presentation/shared/assets/AssetManager.hpp"
#include "presentation/shared/rendering/Renderer.hpp"
#include <SFML/Graphics/Color.hpp>

#include <array>
#include <utility>

namespace {
    constexpr const char* MapFilePath = "assets/maps/overworld1.json";
    constexpr const char* TilesetFolderPath = "assets/tilesets";
    constexpr const char* PlayerSpriteSheetPath = "assets/tilesets/Player.png";
    constexpr const char* PlayerSpawnPointName = "PlayerSpawn";
    constexpr sf::Vector2f DefaultPlayerSpawnPoint(652.0f, 588.0f);

    const std::map<std::string, NpcRole> NpcRoles = {
        {"Enemy", NpcRole::Enemy},
        {"Boss", NpcRole::Boss},
        {"Villager", NpcRole::Villager},
        {"Priest", NpcRole::Priest},
        {"Seller", NpcRole::Seller},
    };
    const std::map<std::string, std::string> NpcLines = {
         {"Elder_Village1", "Welcome to our village ! traveler."},
         {"Priest_Village1", "May the light guide you."},
    };

}

OverworldMode::OverworldMode(Engine::ECS::World& world, AssetManager& assets, Renderer& renderer,
                             OverworldCallbacks callbacks)
    : screen(renderer),
      world(world),
      callbacks(std::move(callbacks)),
      systemManager(state),
      mapEntity(assets.LoadTileMap(MapFilePath, TilesetFolderPath, world)),
      playerEntity(Prefabs::CreateOverworldPlayer(world, FindPlayerStartPosition(),
                                                  assets.LoadTexture(PlayerSpriteSheetPath))),
      controller(messageBus, screen, world) {
    SpawnNpcs(assets);
    SubscribeToEvents();
}

void OverworldMode::SubscribeToEvents() {
    messageBus.Subscribe<OverworldInfoRequest>(
        [this](const OverworldInfoRequest&) { HandleOverworldInfoRequest(); });
}

void OverworldMode::SpawnNpcs(AssetManager& assets) {
    std::vector<Engine::ECS::Entity> mapPoints;


    world.CreateQuery<Engine::ECS::Including<MapPointComponent>>().ForEach(
        [&](Engine::ECS::Entity entity, MapPointComponent&) { mapPoints.push_back(entity); });

    MapComponent& map = world.GetComponent<MapComponent>(mapEntity);

    for (const Engine::ECS::Entity pointEntity : mapPoints) {
        const std::string name = world.GetComponent<MapPointComponent>(pointEntity).name;
        const std::string type = world.GetComponent<MapPointComponent>(pointEntity).type;
        const sf::Vector2f point = world.GetComponent<PositionComponent>(pointEntity).position;

        if (!NpcRoles.contains(type)) {
            continue;
        }

        const sf::Texture* picture = assets.LoadTexture("assets/npc/" + name + ".png");

        Prefabs::CreateOverworldNpc(world, name, NpcRoles.at(type), point, picture);

        const int cellX = static_cast<int>(point.x) / map.tileSizeInPixels;
        const int cellY = static_cast<int>(point.y) / map.tileSizeInPixels;
        map.solidCells[cellY * map.widthInTiles + cellX] = 1;
    }
}

void OverworldMode::OnEnter() {
    state.interactedNpc.reset();
    controller.RequestOverworldInfo();
}

bool OverworldMode::HandleEvent(const sf::Event& event) {
    return screen.HandleEvent(event);
}

void OverworldMode::Update(const float deltaTime) {
    world.UpdateSystems(systemManager, deltaTime);

    if (screen.IsDialogOpen()) {
        if (state.interactPressed) {
            screen.HideDialog();
        }
        state.interactedNpc.reset();
        return;
    }

    if (!state.interactedNpc) {
        return;
    }

    const NpcComponent npc = world.GetComponent<NpcComponent>(*state.interactedNpc);
    state.interactedNpc.reset();

    switch (npc.role) {
    case NpcRole::Enemy:
    case NpcRole::Boss:  
        callbacks.onStartBattle();
        break;
    case NpcRole::Villager:
    case NpcRole::Priest:
    case NpcRole::Seller:
        screen.ShowDialog(NpcLines.contains(npc.name) ? NpcLines.at(npc.name) : "...");
        break;
    }
}

void OverworldMode::Render(sf::RenderWindow& window) {
    window.clear();
    screen.Render(window);
    window.display();
}

void OverworldMode::HandleOverworldInfoRequest() const {
    messageBus.Publish(OverworldMapper::MapToOverworldInfoResponse(mapEntity, playerEntity));
}


sf::Vector2f OverworldMode::FindMapPoint(const std::string& pointName) const {
    sf::Vector2f point = DefaultPlayerSpawnPoint;

    auto mapPoints =
        world.CreateQuery<Engine::ECS::Including<MapPointComponent, PositionComponent>>();

    mapPoints.ForEach(
        [&](Engine::ECS::Entity, MapPointComponent& mapPoint, PositionComponent& position) {
            if (mapPoint.name == pointName) {
                point = position.position;
            }
        });

    return point;
}

sf::Vector2f OverworldMode::FindPlayerSpawnPoint() const {
    return FindMapPoint(PlayerSpawnPointName);
}

sf::Vector2f OverworldMode::FindPlayerStartPosition() const {
    const float halfBox = CollisionComponent{}.boxSizeInPixels / 2.0f;
    return FindPlayerSpawnPoint() - sf::Vector2f(halfBox, halfBox);
}
