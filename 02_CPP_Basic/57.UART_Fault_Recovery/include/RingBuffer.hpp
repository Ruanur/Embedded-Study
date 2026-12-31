
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>

class RingBuffer
{
public:
    static constexpr std::size_t kCapacity = 8;

private:
    std::array<std::uint8_t, kCapacity> data_{};

    std::size_t head_ = 0;
    std::size_t tail_ = 0;
    std::size_t count_ = 0;

public:
    // 데이터 1바이트 저장
    // 성공하면 true, 가득 차면 false
    bool Push(std::uint8_t value);

    // 데이터 1바이트 읽기
    // 비어 있다면 std::nullopt 반환
    std::optional<std::uint8_t> Pop();

    // 현재 저장된 바이트 수
    std::size_t Size() const;

    // 전체 용량
    std::size_t Capacity() const;

    // 비어 있는지 확인
    bool IsEmpty() const;

    // 가득 찼는지 확인
    bool IsFull() const;

    // 버퍼 상태 초기화
    void Clear();
};
