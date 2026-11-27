// jitter_buffer.hpp — буфер для компенсации джиттера пакетной передачи.
// Header-only. Принимает пачки семплов (пакеты) и выдаёт ровный поток.
// Чистый C++17, без зависимостей от железа.
#pragma once

#include <stdint.h>
#include <string.h>
#include <new>
#include <stdexcept>

namespace audio21 {

class JitterBuffer {
public:
    using AllocFn = int16_t* (*)(size_t samples);

    explicit JitterBuffer(uint32_t capacity, AllocFn alloc = nullptr)
        : m_buffer(nullptr), m_capacity(capacity), m_useDelete(false),
          m_targetLevel(capacity / 2), m_readIdx(0), m_writeIdx(0), m_count(0),
          m_overflowCount(0), m_overflowFlag(false) {
        if (alloc) {
            m_buffer = alloc(m_capacity);
            if (!m_buffer) {
                m_useDelete = false;
                m_buffer = nullptr;
            } else {
                m_useDelete = false;
            }
        } else {
            m_buffer = new int16_t[m_capacity];
            m_useDelete = true;
        }
        if (m_buffer) {
            clear();
        }
    }

    ~JitterBuffer() { if (m_useDelete && m_buffer) delete[] m_buffer; }

    bool allocated() const { return m_buffer != nullptr; }

    void setTargetLevel(uint32_t samples) {
        if (samples > m_capacity) samples = m_capacity;
        m_targetLevel = samples;
    }

    void setTargetMs(uint32_t ms, uint32_t sampleRate) {
        setTargetLevel((ms * sampleRate) / 1000);
    }

    void push(const int16_t* data, size_t n) {
        for (size_t i = 0; i < n; i++) {
            if (m_count == m_capacity) {
                m_readIdx++;
                if (m_readIdx >= m_capacity) m_readIdx = 0;
                m_count--;
                m_overflowCount++;
                m_overflowFlag = true;
            }
            m_buffer[m_writeIdx] = data[i];
            m_writeIdx++;
            if (m_writeIdx >= m_capacity) m_writeIdx = 0;
            m_count++;
        }
    }

    bool pop(int16_t& out) {
        if (m_count == 0) return false;
        out = m_buffer[m_readIdx];
        m_readIdx++;
        if (m_readIdx >= m_capacity) m_readIdx = 0;
        m_count--;
        return true;
    }

    uint32_t available() const { return m_count; }

    int32_t deficit() const { return static_cast<int32_t>(m_targetLevel) - static_cast<int32_t>(m_count); }

    bool ready() const { return m_count >= m_targetLevel; }

    uint32_t overflowCount() const { return m_overflowCount; }

    bool overflowOccurred() {
        bool occurred = m_overflowFlag;
        m_overflowFlag = false;
        return occurred;
    }

    void clear() {
        memset(m_buffer, 0, m_capacity * sizeof(int16_t));
        m_readIdx = 0;
        m_writeIdx = 0;
        m_count = 0;
    }

private:
    int16_t* m_buffer;
    uint32_t m_capacity;
    bool m_useDelete = true;
    uint32_t m_targetLevel = 0;
    uint32_t m_readIdx = 0;
    uint32_t m_writeIdx = 0;
    uint32_t m_count = 0;
    uint32_t m_overflowCount = 0;
    bool m_overflowFlag = false;
};

} // namespace audio21
