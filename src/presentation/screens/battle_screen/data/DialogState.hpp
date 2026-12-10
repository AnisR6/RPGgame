#pragma once
#include <functional>
#include <string>
#include <vector>

struct DialogState {
	std::vector<std::string> battleDialogMessages;
	std::function<void()> onDialogFinished;
	std::size_t currentMessageIndex = 0;
};
