
#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "RadarMonitor.hpp"

class UartStreamParser
{
private:
    // 아직 처리하지 못한 수신 바이트
    std::vector<std::uint8_t> buffer_;

public:
    // 수신 데이터 추가 및 완성된 패킷 추출
    std::vector<RadarTarget> Feed(
        const std::vector<std::uint8_t> &chunk);

    // 현재 버퍼에 남아 있는 바이트 수
    std::size_t PendingBytes() const
    {
        return buffer_.size();
    }

    // 수신 상태 초기화
    void Reset()
    {
        buffer_.clear();
    }
};
