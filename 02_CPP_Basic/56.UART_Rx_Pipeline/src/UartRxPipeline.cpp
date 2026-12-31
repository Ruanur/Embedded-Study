
#include "UartRxPipeline.hpp"

#include <cstddef>
#include <cstdint>
#include <vector>

// TODO 1: 수신한 바이트 저장
bool UartRxPipeline::ReceiveByte(std::uint8_t value)
{
    // 1. rxBuffer_.Push(value) 호출
    bool success = rxBuffer_.Push(value);

    // 2. 저장 성공 시 true 반환
    if (success)
    {
        return true;
    }

    // 3. 저장 실패 시 droppedBytes_ 증가
    droppedBytes_++;

    // 4. 저장 실패 시 false 반환
    return false;
}

// TODO 2: 링 버퍼에서 데이터를 꺼내 파서로 전달
std::vector<RadarTarget> UartRxPipeline::Process()
{
    std::vector<std::uint8_t> chunk;

    // 1. 링 버퍼에 데이터가 남아 있는 동안 반복
    while (!rxBuffer_.IsEmpty())
    {
        // 2. rxBuffer_.Pop() 호출
        auto value = rxBuffer_.Pop();

        // 3. 값이 있다면 chunk에 추가
        if (value.has_value())
        {
            chunk.push_back(*value);
        }
    }
    
    
    // 4. 모든 바이트 추출 후 parser_.Feed(chunk) 호출
    // 5. Feed()의 반환값을 그대로 반환
    return parser_.Feed(chunk);
}

// TODO 3: 링 버퍼의 현재 크기 반환
std::size_t UartRxPipeline::BufferedBytes() const
{
    return rxBuffer_.Size();
}

// TODO 4: 파서 내부에 보관된 바이트 수 반환
std::size_t UartRxPipeline::PendingParserBytes() const
{
    return parser_.PendingBytes();
}

// TODO 5: 손실된 바이트 수 반환
std::size_t UartRxPipeline::DroppedBytes() const
{
    return droppedBytes_;
}

// TODO 6: 모든 상태 초기화
void UartRxPipeline::Reset()
{
    // rxBuffer_ 초기화
    rxBuffer_.Clear();
    // parser_ 초기화
    parser_.Reset();
    // droppedBytes_ 초기화
    droppedBytes_ = 0;
}
