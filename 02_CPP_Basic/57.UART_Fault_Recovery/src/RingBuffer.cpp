
#include "RingBuffer.hpp"

#include <cstddef>
#include <cstdint>
#include <optional>

// TODO 1: 1바이트 저장
bool RingBuffer::Push(std::uint8_t value)
{
    // 1. 버퍼가 가득 찼는지 검사
    if (IsFull())
    {
        // 2. 가득 찼다면 false 반환
        return false;
    }

    // 3. data_[tail_]에 value 저장
    data_[tail_] = value;

    // 4. tail_을 다음 위치로 이동
    tail_ = (tail_ + 1) % kCapacity;
    // 5. count_ 증가
    count_++;
    // 6. true 반환
    return true;
}

// TODO 2: 1바이트 읽기
std::optional<std::uint8_t> RingBuffer::Pop()
{
    // 1. 버퍼가 비었는지 검사
    if (IsEmpty())
    {
        // 2. 비었다면 std::nullopt 반환
        return std::nullopt;
    }

    // 3. data_[head_]의 값 저장
    std::uint8_t value = data_[head_];
    
    // 4. head_를 다음 위치로 이동
    head_ = (head_ + 1) % kCapacity;
    // 5. count_ 감소
    count_--;
    // 6. 읽은 값 반환
    return value;
}

// TODO 3: 현재 저장된 바이트 수
std::size_t RingBuffer::Size() const
{
    return count_;
}

// TODO 4: 전체 버퍼 용량
std::size_t RingBuffer::Capacity() const
{
    return kCapacity;
}

// TODO 5: 버퍼가 비어 있는가?
bool RingBuffer::IsEmpty() const
{
    return count_ == 0;
}

// TODO 6: 버퍼가 가득 찼는가?
bool RingBuffer::IsFull() const
{
    return count_ == kCapacity;
}

// TODO 7: 버퍼 상태 초기화
void RingBuffer::Clear()
{
    // head_, tail_, count_를 초기화
    //
    // 배열의 모든 데이터를 0으로
    // 덮어쓰는 작업은 이번 과제에서 불필요
    head_ = 0;
    tail_ = 0;
    count_ = 0;
}
