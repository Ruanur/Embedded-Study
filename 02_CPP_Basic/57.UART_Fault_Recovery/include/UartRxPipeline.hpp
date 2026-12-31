
#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "RingBuffer.hpp"
#include "UartStreamParser.hpp"

class UartRxPipeline
{
private:
    RingBuffer rxBuffer_;
    UartStreamParser parser_;

    std::size_t droppedBytes_ = 0;

    // 수신 오류가 발생했는지 기록
    bool faulted_ = false;

public:
    bool ReceiveByte(std::uint8_t value);

    std::vector<RadarTarget> Process();

    std::size_t BufferedBytes() const;
    std::size_t PendingParserBytes() const;
    std::size_t DroppedBytes() const;

    // 오류 상태인지 확인
    bool IsFaulted() const;

    // 오류 상태 해제
    // 손실 통계는 유지
    void Recover();

    // 모든 상태 및 통계 초기화
    void Reset();
};
