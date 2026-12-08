#pragma once
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Texture.hpp>

class BattleScene {
  private:
	sf::Texture backgroundTexture;
	sf::Sprite backgroundSprite{backgroundTexture};

  public:
	void draw(sf::RenderTarget &target) const;
	void loadBackground(const std::filesystem::path &path);
};