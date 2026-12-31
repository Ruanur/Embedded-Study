
#include "UartRxPipeline.hpp"

#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

// TODO 1: UART 수신 및 오류 상태 처리
bool UartRxPipeline::ReceiveByte(std::uint8_t value)
{
    // 1. 이미 faulted_ 상태라면
    //    droppedBytes_ 증가 후 false 반환
    if (faulted_)
    {
        droppedBytes_++;
        return false;
    }

    // 2. rxBuffer_.Push(value) 시도
    //    성공하면 true 반환
    if (rxBuffer_.Push(value))
    {
        return true;
    }

    // 3. Push 실패 시 폐기 바이트 수 계산
    //
    //    링 버퍼에 남은 바이트
    //  + 파서 내부 미완성 바이트
    //  + 이번에 저장하지 못한 바이트 1개
    droppedBytes_ += rxBuffer_.Size() + parser_.PendingBytes() + 1;

    // 4. rxBuffer_ 초기화
    rxBuffer_.Clear();

    // 5. parser_ 초기화
    parser_.Reset();

    // 6. faulted_ = true
    faulted_ = true;

    // 7. false 반환
    return false;
}

// TODO 2: Strong Exception Guarantee
std::vector<RadarTarget> UartRxPipeline::Process()
{
    // 1. faulted_ 상태라면
    //    빈 결과 반환
    if (faulted_)
    {
        return {};
    }

    // 2. rxBuffer_ 복사본 생성
    RingBuffer stagedRx = rxBuffer_;
    
    // 3. parser_ 복사본 생성
    UartStreamParser stagedParser = parser_;

    // 4. 임시 바이트 벡터 chunk 생성
    std::vector<std::uint8_t> chunk;

    // 5. 복사본 링 버퍼에서
    //    모든 바이트를 Pop() 하여
    //    chunk에 저장
    while (!stagedRx.IsEmpty())
    {
        auto value = stagedRx.Pop();

        if (value.has_value())
        {
            chunk.push_back(*value);
        }
    }

    // 6. 복사본 파서의 Feed(chunk) 호출
    //    반환된 RadarTarget 목록 저장
    std::vector<RadarTarget> completed = stagedParser.Feed(chunk);

    // 7. 모든 작업이 성공했다면
    //    복사본 상태를 원본 멤버에 반영
    //
    //    std::move 사용
    rxBuffer_ = std::move(stagedRx);
    parser_ = std::move(stagedParser);
    // 8. 완성된 RadarTarget 목록 반환

    return completed;
}

// TODO 3: 링 버퍼에 남은 바이트 수
std::size_t UartRxPipeline::BufferedBytes() const
{
    return rxBuffer_.Size();
}

// TODO 4: 파서에 남은 미완성 바이트 수
std::size_t UartRxPipeline::PendingParserBytes() const
{
    return parser_.PendingBytes();
}

// TODO 5: 폐기된 바이트 수
std::size_t UartRxPipeline::DroppedBytes() const
{
    return droppedBytes_;
}

// TODO 6: 오류 상태 확인
bool UartRxPipeline::IsFaulted() const
{
    return faulted_;
}

// TODO 7: 오류 상태 해제
void UartRxPipeline::Recover()
{
    // 1. 링 버퍼 초기화
    rxBuffer_.Clear();
    // 2. 파서 초기화
    parser_.Reset();
    // 3. faulted_ = false
    //
    faulted_ = false;
    // 주의:
    // droppedBytes_는 초기화하지 않음
}

// TODO 8: 전체 초기화
void UartRxPipeline::Reset()
{
    // 1. 링 버퍼 초기화
    rxBuffer_.Clear();
    // 2. 파서 초기화
    parser_.Reset();
    // 3. droppedBytes_ = 0
    droppedBytes_ = 0;
    // 4. faulted_ = false
    faulted_ = false;
}
