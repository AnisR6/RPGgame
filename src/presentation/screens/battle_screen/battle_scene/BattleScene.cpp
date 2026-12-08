#include "BattleScene.hpp"

#include <SFML/Graphics/RenderTarget.hpp>

void BattleScene::draw(sf::RenderTarget &target) const
{
	target.draw(backgroundSprite);
}

void BattleScene::loadBackground(const std::filesystem::path &path)
{
	if (!backgroundTexture.loadFromFile(path)) {
		throw std::runtime_error("Failed to load battle background");
	}

	backgroundSprite.setTexture(backgroundTexture, true);
}