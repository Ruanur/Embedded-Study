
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

    // 링 버퍼에 저장하지 못한 바이트 수
    std::size_t droppedBytes_ = 0;

public:
    // UART에서 수신한 바이트 저장
    bool ReceiveByte(std::uint8_t value);

    // 수신된 데이터를 파서에 전달
    std::vector<RadarTarget> Process();

    // 링 버퍼에 저장된 바이트 수
    std::size_t BufferedBytes() const;

    // 파서 내부에 보관된 미완성 바이트 수
    std::size_t PendingParserBytes() const;

    // 저장 실패로 손실된 바이트 수
    std::size_t DroppedBytes() const;

    // 모든 수신 상태 초기화
    void Reset();
};
