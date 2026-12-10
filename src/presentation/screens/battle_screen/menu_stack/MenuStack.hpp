#pragma once
#include <functional>
#include <utility>
#include <vector>

enum class MenuType { MainMenu, SpellMenu, SkillMenu, ItemMenu, TargetMenu };

class MenuStack {
  private:
	std::vector<MenuType> menuStack;
	std::function<void(MenuType menuType)> onMenuChanged;

  public:
	explicit MenuStack(std::function<void(MenuType menuType)> onMenuChanged) : onMenuChanged(std::move(onMenuChanged))
	{
	}
	void pushMenu(MenuType menuType);
	void popMenu();
	MenuType topMenu();
	void clearMenuStack();
	[[nodiscard]] bool isEmpty() const;
};