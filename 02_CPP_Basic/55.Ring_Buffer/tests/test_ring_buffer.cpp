
#include <cstdint>
#include <iostream>

#include "RingBuffer.hpp"

struct TestRunner
{
    int passed = 0;
    int failed = 0;

    void Check(bool condition, const char *name)
    {
        if (condition)
        {
            ++passed;
            std::cout << "[PASS] " << name << '\n';
        }
        else
        {
            ++failed;
            std::cout << "[FAIL] " << name << '\n';
        }
    }

    void PrintSummary() const
    {
        std::cout << "\nSummary: "
                  << passed << " passed, "
                  << failed << " failed\n";
    }
};

// 1. 초기 상태 확인
void TestInitialState(TestRunner &runner)
{
    RingBuffer buffer;

    bool correct =
        buffer.Size() == 0 &&
        buffer.Capacity() == 8 &&
        buffer.IsEmpty() &&
        !buffer.IsFull() &&
        !buffer.Pop().has_value();

    runner.Check(correct, "Initial state");
}

// 2. 1바이트 저장 및 읽기
void TestSingleByte(TestRunner &runner)
{
    RingBuffer buffer;

    bool pushed = buffer.Push(0xAA);
    auto value = buffer.Pop();

    runner.Check(
        pushed &&
            value.has_value() &&
            *value == 0xAA &&
            buffer.IsEmpty(),
        "Single byte push/pop");
}

// 3. FIFO 순서 유지
void TestFIFO(TestRunner &runner)
{
    RingBuffer buffer;

    buffer.Push(10);
    buffer.Push(20);
    buffer.Push(30);

    auto a = buffer.Pop();
    auto b = buffer.Pop();
    auto c = buffer.Pop();

    runner.Check(
        a == 10 &&
            b == 20 &&
            c == 30 &&
            buffer.IsEmpty(),
        "FIFO order");
}

// 4. 버퍼 가득 참 및 초과 저장 거부
void TestFullBuffer(TestRunner &runner)
{
    RingBuffer buffer;

    bool writes = true;

    for (int i = 0; i < 8; ++i)
    {
        writes = buffer.Push(
                     static_cast<std::uint8_t>(i)) &&
                 writes;
    }

    bool full =
        buffer.IsFull() &&
        buffer.Size() == 8;

    bool rejected = !buffer.Push(0xFF);

    bool order = true;

    for (int i = 0; i < 8; ++i)
    {
        auto value = buffer.Pop();

        order =
            value.has_value() &&
            *value == i &&
            order;
    }

    runner.Check(
        writes &&
            full &&
            rejected &&
            order &&
            buffer.IsEmpty(),
        "Full buffer rejects overflow");
}

// 5. 인덱스 순환 확인
void TestWraparound(TestRunner &runner)
{
    RingBuffer buffer;

    for (int i = 0; i < 8; ++i)
    {
        buffer.Push(
            static_cast<std::uint8_t>(i));
    }

    // 앞의 3바이트 읽기
    buffer.Pop();
    buffer.Pop();
    buffer.Pop();

    // 비워진 공간을 재사용
    buffer.Push(8);
    buffer.Push(9);
    buffer.Push(10);

    bool correct =
        buffer.Size() == 8 &&
        buffer.IsFull();

    // 남은 데이터: 3,4,5,6,7,8,9,10
    for (int i = 3; i <= 10; ++i)
    {
        auto value = buffer.Pop();

        correct =
            value.has_value() &&
            *value == i &&
            correct;
    }

    runner.Check(
        correct &&
            buffer.IsEmpty(),
        "Index wraparound");
}

// 6. Clear 동작
void TestClear(TestRunner &runner)
{
    RingBuffer buffer;

    buffer.Push(10);
    buffer.Push(20);
    buffer.Pop();
    buffer.Push(30);

    buffer.Clear();

    bool cleared =
        buffer.Size() == 0 &&
        buffer.IsEmpty() &&
        !buffer.Pop().has_value();

    bool pushed = buffer.Push(99);
    auto value = buffer.Pop();

    runner.Check(
        cleared &&
            pushed &&
            value == 99 &&
            buffer.IsEmpty(),
        "Clear and reuse");
}

// 7. 0x00 데이터 처리
void TestZeroByte(TestRunner &runner)
{
    RingBuffer buffer;

    buffer.Push(0x00);

    auto value = buffer.Pop();
    auto empty = buffer.Pop();

    runner.Check(
        value.has_value() &&
            *value == 0 &&
            !empty.has_value(),
        "Zero byte is valid data");
}

// 8. 반복적인 읽기 및 쓰기
void TestRepeatedCycles(TestRunner &runner)
{
    RingBuffer buffer;
    bool correct = true;

    for (int cycle = 0; cycle < 5; ++cycle)
    {
        for (int i = 0; i < 8; ++i)
        {
            correct =
                buffer.Push(
                    static_cast<std::uint8_t>(
                        cycle * 8 + i)) &&
                correct;
        }

        correct =
            buffer.IsFull() && correct;

        for (int i = 0; i < 8; ++i)
        {
            auto value = buffer.Pop();

            correct =
                value.has_value() &&
                *value == cycle * 8 + i &&
                correct;
        }

        correct =
            buffer.IsEmpty() && correct;
    }

    runner.Check(
        correct,
        "Repeated push/pop cycles");
}

int main()
{
    TestRunner runner;

    TestInitialState(runner);
    TestSingleByte(runner);
    TestFIFO(runner);
    TestFullBuffer(runner);
    TestWraparound(runner);
    TestClear(runner);
    TestZeroByte(runner);
    TestRepeatedCycles(runner);

    runner.PrintSummary();

    return runner.failed == 0 ? 0 : 1;
}
