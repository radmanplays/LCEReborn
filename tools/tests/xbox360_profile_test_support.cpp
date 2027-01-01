#include "game/world/generation/PlayerUID.hpp"

#include <cstring>

PlayerUID::PlayerUID(int)
{
    std::memset(this, 0, sizeof(PlayerUID));
}
