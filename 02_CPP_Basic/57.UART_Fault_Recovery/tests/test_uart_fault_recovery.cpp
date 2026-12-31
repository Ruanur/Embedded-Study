
#include <cstdint>
#include <initializer_list>
#include <iostream>

#include "UartRxPipeline.hpp"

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

bool Send(
    UartRxPipeline &pipeline,
    std::initializer_list<std::uint8_t> bytes)
{
    bool success = true;

    for (auto byte : bytes)
    {
        if (!pipeline.ReceiveByte(byte))
        {
            success = false;
        }
    }

    return success;
}

// 1. 초기 상태
void TestInitialState(TestRunner &runner)
{
    UartRxPipeline pipeline;

    runner.Check(
        !pipeline.IsFaulted() &&
            pipeline.BufferedBytes() == 0 &&
            pipeline.PendingParserBytes() == 0 &&
            pipeline.DroppedBytes() == 0 &&
            pipeline.Process().empty(),
        "Initial state");
}

// 2. 정상 패킷
void TestValidPacket(TestRunner &runner)
{
    UartRxPipeline pipeline;

    bool received = Send(
        pipeline,
        {0xAA, 7, 0x04, 0xB0, 80});

    auto result = pipeline.Process();

    runner.Check(
        received &&
            result.size() == 1 &&
            result[0].id == 7 &&
            result[0].distance_mm == 1200 &&
            result[0].signal_strength == 80 &&
            !pipeline.IsFaulted() &&
            pipeline.BufferedBytes() == 0,
        "Valid packet");
}

// 3. 부분 수신
void TestFragmentedPacket(TestRunner &runner)
{
    UartRxPipeline pipeline;

    Send(pipeline, {0xAA, 7, 0x04});

    auto first = pipeline.Process();

    bool pending =
        first.empty() &&
        pipeline.BufferedBytes() == 0 &&
        pipeline.PendingParserBytes() == 3;

    Send(pipeline, {0xB0, 80});

    auto second = pipeline.Process();

    runner.Check(
        pending &&
            second.size() == 1 &&
            second[0].id == 7 &&
            second[0].distance_mm == 1200 &&
            pipeline.PendingParserBytes() == 0,
        "Fragmented packet");
}

// 4. 정확히 8바이트를 저장했을 때
void TestCapacityBoundary(TestRunner &runner)
{
    UartRxPipeline pipeline;

    bool received = Send(
        pipeline,
        {0xAA, 7, 0x04, 0xB0, 80,
         0xAA, 8, 0x02});

    bool buffered = pipeline.BufferedBytes() == 8;

    auto first = pipeline.Process();

    bool correct =
        received &&
        buffered &&
        !pipeline.IsFaulted() &&
        first.size() == 1 &&
        first[0].id == 7 &&
        pipeline.PendingParserBytes() == 3;

    Send(pipeline, {0x58, 90});

    auto second = pipeline.Process();

    runner.Check(
        correct &&
            second.size() == 1 &&
            second[0].id == 8 &&
            second[0].distance_mm == 600 &&
            pipeline.DroppedBytes() == 0,
        "Capacity boundary");
}

// 5. 오버플로우 시 버퍼 폐기
void TestOverflowFlush(TestRunner &runner)
{
    UartRxPipeline pipeline;

    Send(
        pipeline,
        {0xAA, 7, 0x04, 0xB0, 80,
         0xAA, 8, 0x02});

    bool rejected = !pipeline.ReceiveByte(0x58);

    auto result = pipeline.Process();

    runner.Check(
        rejected &&
            pipeline.IsFaulted() &&
            pipeline.DroppedBytes() == 9 &&
            pipeline.BufferedBytes() == 0 &&
            pipeline.PendingParserBytes() == 0 &&
            result.empty(),
        "Overflow flushes receive buffer");
}

// 6. 파서에 미완성 데이터가 남아 있을 때
void TestOverflowFlushesParser(TestRunner &runner)
{
    UartRxPipeline pipeline;

    Send(pipeline, {0xAA, 7, 0x04});
    pipeline.Process();

    bool pending =
        pipeline.PendingParserBytes() == 3;

    Send(pipeline, {1, 2, 3, 4, 5, 6, 7, 8});

    bool rejected = !pipeline.ReceiveByte(9);

    runner.Check(
        pending &&
            rejected &&
            pipeline.IsFaulted() &&
            pipeline.DroppedBytes() == 12 &&
            pipeline.BufferedBytes() == 0 &&
            pipeline.PendingParserBytes() == 0,
        "Overflow flushes parser state");
}

// 7. 오류 상태에서 추가 데이터 거부
void TestFaultLatching(TestRunner &runner)
{
    UartRxPipeline pipeline;

    Send(pipeline, {0, 0, 0, 0, 0, 0, 0, 0});

    bool firstRejected =
        !pipeline.ReceiveByte(0x11);

    bool secondRejected =
        !pipeline.ReceiveByte(0xAA);

    bool thirdRejected =
        !pipeline.ReceiveByte(0x07);

    runner.Check(
        firstRejected &&
            secondRejected &&
            thirdRejected &&
            pipeline.IsFaulted() &&
            pipeline.DroppedBytes() == 11 &&
            pipeline.BufferedBytes() == 0 &&
            pipeline.Process().empty(),
        "Fault state rejects further bytes");
}

// 8. Recover 후 다시 수신 가능
void TestRecover(TestRunner &runner)
{
    UartRxPipeline pipeline;

    Send(pipeline, {0, 0, 0, 0, 0, 0, 0, 0});
    pipeline.ReceiveByte(0xFF);

    bool faulted = pipeline.IsFaulted();

    pipeline.Recover();

    bool recovered =
        !pipeline.IsFaulted() &&
        pipeline.DroppedBytes() == 9 &&
        pipeline.BufferedBytes() == 0;

    bool received = Send(
        pipeline,
        {0xAA, 7, 0x04, 0xB0, 80});

    auto result = pipeline.Process();

    runner.Check(
        faulted &&
            recovered &&
            received &&
            result.size() == 1 &&
            result[0].id == 7 &&
            pipeline.DroppedBytes() == 9,
        "Recover resumes reception");
}

// 9. Reset은 손실 통계까지 초기화
void TestReset(TestRunner &runner)
{
    UartRxPipeline pipeline;

    Send(pipeline, {0xAA, 7, 0x04});
    pipeline.Process();

    Send(pipeline, {1, 2, 3, 4, 5, 6, 7, 8});
    pipeline.ReceiveByte(9);

    pipeline.Reset();

    bool cleared =
        !pipeline.IsFaulted() &&
        pipeline.BufferedBytes() == 0 &&
        pipeline.PendingParserBytes() == 0 &&
        pipeline.DroppedBytes() == 0;

    Send(pipeline, {0xAA, 8, 0x02, 0x58, 90});

    auto result = pipeline.Process();

    runner.Check(
        cleared &&
            result.size() == 1 &&
            result[0].id == 8 &&
            result[0].distance_mm == 600,
        "Reset clears all state");
}

// 10. 잘못된 패킷 이후 정상 데이터 처리
void TestParserRecovery(TestRunner &runner)
{
    UartRxPipeline pipeline;

    Send(
        pipeline,
        {0x00, 0xFF,
         0xAA, 5, 0x27, 0x11, 80,
         0xAA});

    auto first = pipeline.Process();

    bool pending =
        first.empty() &&
        pipeline.PendingParserBytes() == 1 &&
        !pipeline.IsFaulted();

    Send(pipeline, {7, 0x04, 0xB0, 80});

    auto second = pipeline.Process();

    runner.Check(
        pending &&
            second.size() == 1 &&
            second[0].id == 7 &&
            second[0].distance_mm == 1200 &&
            pipeline.DroppedBytes() == 0,
        "Parser recovery across reads");
}

int main()
{
    TestRunner runner;

    TestInitialState(runner);
    TestValidPacket(runner);
    TestFragmentedPacket(runner);
    TestCapacityBoundary(runner);
    TestOverflowFlush(runner);
    TestOverflowFlushesParser(runner);
    TestFaultLatching(runner);
    TestRecover(runner);
    TestReset(runner);
    TestParserRecovery(runner);

    runner.PrintSummary();

    return runner.failed == 0 ? 0 : 1;
}
