#pragma once
#include <vector>
#include <cstdint>

class PortBitmap {
public:
    PortBitmap(uint16_t start, uint16_t end);
    uint16_t allocate();
    void release(uint16_t port);
private:
    uint16_t m_start, m_end;
    std::vector<bool> m_bits;
};
