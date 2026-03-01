#include "PortBitmap.h"
#include <cstddef>

PortBitmap::PortBitmap(uint16_t start, uint16_t end) : m_start(start), m_end(end) {
    m_bits.resize(end - start + 1, false);
}

uint16_t PortBitmap::allocate() {
    for (std::size_t i = 0; i < m_bits.size(); ++i) {
        if (!m_bits[i]) { m_bits[i] = true; return m_start + static_cast<uint16_t>(i); }
    }
    return 0;
}

void PortBitmap::release(uint16_t port) {
    if (port < m_start || port > m_end) return;
    m_bits[port - m_start] = false;
}
