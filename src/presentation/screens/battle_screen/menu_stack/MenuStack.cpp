#include "MenuStack.hpp"
#include <stdexcept>

void MenuStack::pushMenu(const MenuType menuType)
{
	menuStack.push_back(menuType);
	onMenuChanged(topMenu());
}

MenuType MenuStack::topMenu()
{
	if (menuStack.empty()) {
		throw std::runtime_error("menuStack is empty: retrieving top menu not possible");
	}
	return std::move(menuStack.back());
}

void MenuStack::popMenu()
{
	if (menuStack.size() <= 1) {
		throw std::runtime_error("menuStack was popped with one or less menus on it");
	}
	menuStack.pop_back();
	onMenuChanged(topMenu());
}

void MenuStack::clearMenuStack()
{
	menuStack.clear();
}

bool MenuStack::isEmpty() const
{
	return menuStack.empty();
}
