#pragma once

#include <string>

enum class NpcRole { Enemy, Boss, Villager, Priest, Seller };

struct NpcComponent {
    std::string name;
    NpcRole role; 
};