#include "game/core/System.hpp"

#include <cassert>
#include <stdint.h>

int main()
{
    const uint64_t start = System::processTimeInNanoSecs();
    const uint64_t later = System::processTimeInNanoSecs();
    assert(later >= start);
    assert(System::processTimeInMilliSecs() >= 0);
    assert(System::currentRealTimeMillis() > 0);
    assert(System::currentUnixEpochTimeSeconds() > 0);

    unsigned char sourceBytes[4] = {1, 2, 3, 4};
    unsigned char destinationBytes[4] = {0, 0, 0, 0};
    arrayWithLength<unsigned char> source(sourceBytes, 4);
    arrayWithLength<unsigned char> destination(destinationBytes, 4);
    System::arraycopy(source, 0, &destination, 0, 4);
    for (unsigned int index = 0; index < 4; ++index)
        assert(destinationBytes[index] == sourceBytes[index]);

    unsigned int value = 0x12345678u;
    System::ReverseULONG(&value);
    assert(value == 0x78563412u);

    char16_t text[2] = {static_cast<char16_t>(0x1234), static_cast<char16_t>(0xabcd)};
    System::ReverseCHAR16A(text, 2);
    assert(text[0] == static_cast<char16_t>(0x3412));
    assert(text[1] == static_cast<char16_t>(0xcdab));
    return 0;
}
