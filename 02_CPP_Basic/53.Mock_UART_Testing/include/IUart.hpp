#pragma once

#include <cstdint>
#include <vector>

class IUart
{
public:
    virtual ~IUart() = default;

    virtual std::vector<std::uint8_t> ReadPacket() = 0;
};
