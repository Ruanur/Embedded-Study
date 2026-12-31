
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

// 테스트에서 여러 바이트를 간편하게 수신하기 위한 함수
bool Send(
    UartRxPipeline &pipeline,
    std::initializer_list<std::uint8_t> bytes)
{
    bool success = true;

    for (auto byte : bytes)
    {
        bool accepted = pipeline.ReceiveByte(byte);

        if (!accepted)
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

    auto result = pipeline.Process();

    runner.Check(
        result.empty() &&
            pipeline.BufferedBytes() == 0 &&
            pipeline.PendingParserBytes() == 0 &&
            pipeline.DroppedBytes() == 0,
        "Initial state");
}

// 2. 정상 패킷 수신
void TestValidPacket(TestRunner &runner)
{
    UartRxPipeline pipeline;

    bool received = Send(
        pipeline,
        {0xAA, 7, 0x04, 0xB0, 80});

    bool buffered = pipeline.BufferedBytes() == 5;

    auto result = pipeline.Process();

    runner.Check(
        received &&
            buffered &&
            result.size() == 1 &&
            result[0].id == 7 &&
            result[0].distance_mm == 1200 &&
            result[0].signal_strength == 80 &&
            pipeline.BufferedBytes() == 0 &&
            pipeline.PendingParserBytes() == 0,
        "Valid UART packet");
}

// 3. 부분 수신
void TestFragmentedPacket(TestRunner &runner)
{
    UartRxPipeline pipeline;

    bool firstReceived = Send(
        pipeline,
        {0xAA, 7, 0x04});

    auto first = pipeline.Process();

    bool pending =
        firstReceived &&
        first.empty() &&
        pipeline.BufferedBytes() == 0 &&
        pipeline.PendingParserBytes() == 3;

    bool secondReceived = Send(
        pipeline,
        {0xB0, 80});

    auto second = pipeline.Process();

    runner.Check(
        pending &&
            secondReceived &&
            second.size() == 1 &&
            second[0].id == 7 &&
            second[0].distance_mm == 1200 &&
            pipeline.PendingParserBytes() == 0,
        "Fragmented packet");
}

// 4. 두 패킷 연속 수신
void TestMultiplePackets(TestRunner &runner)
{
    UartRxPipeline pipeline;

    // 링 버퍼 용량 8바이트를 정확히 사용
    bool firstReceived = Send(
        pipeline,
        {0xAA, 7, 0x04, 0xB0, 80,
         0xAA, 8, 0x02});

    auto first = pipeline.Process();

    bool firstCorrect =
        firstReceived &&
        first.size() == 1 &&
        first[0].id == 7 &&
        pipeline.PendingParserBytes() == 3;

    bool secondReceived = Send(
        pipeline,
        {0x58, 90});

    auto second = pipeline.Process();

    runner.Check(
        firstCorrect &&
            secondReceived &&
            second.size() == 1 &&
            second[0].id == 8 &&
            second[0].distance_mm == 600 &&
            second[0].signal_strength == 90 &&
            pipeline.PendingParserBytes() == 0 &&
            pipeline.DroppedBytes() == 0,
        "Multiple packets across drains");
}

// 5. 잡음 제거 후 정상 패킷
void TestNoiseRecovery(TestRunner &runner)
{
    UartRxPipeline pipeline;

    bool received = Send(
        pipeline,
        {0x00, 0xFF, 0x55,
         0xAA, 9, 0x00, 0x64, 70});

    auto result = pipeline.Process();

    runner.Check(
        received &&
            result.size() == 1 &&
            result[0].id == 9 &&
            result[0].distance_mm == 100 &&
            pipeline.BufferedBytes() == 0 &&
            pipeline.PendingParserBytes() == 0,
        "Noise recovery");
}

// 6. 잘못된 거리 패킷 이후 복구
void TestInvalidPacketRecovery(TestRunner &runner)
{
    UartRxPipeline pipeline;

    bool invalidReceived = Send(
        pipeline,
        {0xAA, 5, 0x27, 0x11, 80});

    auto invalidResult = pipeline.Process();

    bool rejected =
        invalidReceived &&
        invalidResult.empty() &&
        pipeline.PendingParserBytes() == 0;

    bool validReceived = Send(
        pipeline,
        {0xAA, 7, 0x04, 0xB0, 80});

    auto validResult = pipeline.Process();

    runner.Check(
        rejected &&
            validReceived &&
            validResult.size() == 1 &&
            validResult[0].id == 7 &&
            validResult[0].distance_mm == 1200,
        "Invalid packet recovery");
}

// 7. 링 버퍼 오버플로우
void TestBufferOverflow(TestRunner &runner)
{
    UartRxPipeline pipeline;

    // 잡음 8바이트로 버퍼를 가득 채움
    bool filled = Send(
        pipeline,
        {0, 0, 0, 0, 0, 0, 0, 0});

    bool rejected1 = !pipeline.ReceiveByte(0x11);
    bool rejected2 = !pipeline.ReceiveByte(0x22);

    bool overflow =
        filled &&
        rejected1 &&
        rejected2 &&
        pipeline.BufferedBytes() == 8 &&
        pipeline.DroppedBytes() == 2;

    auto noiseResult = pipeline.Process();

    bool drained =
        noiseResult.empty() &&
        pipeline.BufferedBytes() == 0 &&
        pipeline.PendingParserBytes() == 0;

    // 버퍼를 비운 뒤 다시 정상 패킷 수신
    bool received = Send(
        pipeline,
        {0xAA, 7, 0x04, 0xB0, 80});

    auto result = pipeline.Process();

    runner.Check(
        overflow &&
            drained &&
            received &&
            result.size() == 1 &&
            result[0].id == 7 &&
            pipeline.DroppedBytes() == 2,
        "Buffer overflow and recovery");
}

// 8. 0값도 정상 데이터
void TestZeroValues(TestRunner &runner)
{
    UartRxPipeline pipeline;

    bool received = Send(
        pipeline,
        {0xAA, 0, 0, 0, 0});

    auto result = pipeline.Process();

    runner.Check(
        received &&
            result.size() == 1 &&
            result[0].id == 0 &&
            result[0].distance_mm == 0 &&
            result[0].signal_strength == 0,
        "Zero values are valid");
}

// 9. 전체 수신 상태 초기화
void TestReset(TestRunner &runner)
{
    UartRxPipeline pipeline;

    Send(pipeline, {0xAA, 7, 0x04});
    pipeline.Process();

    // 파서에는 3바이트가 보관된 상태
    pipeline.ReceiveByte(0xB0);

    pipeline.Reset();

    bool cleared =
        pipeline.BufferedBytes() == 0 &&
        pipeline.PendingParserBytes() == 0 &&
        pipeline.DroppedBytes() == 0;

    bool received = Send(
        pipeline,
        {0xAA, 8, 0x02, 0x58, 90});

    auto result = pipeline.Process();

    runner.Check(
        cleared &&
            received &&
            result.size() == 1 &&
            result[0].id == 8 &&
            result[0].distance_mm == 600,
        "Reset clears receive state");
}

int main()
{
    TestRunner runner;

    TestInitialState(runner);
    TestValidPacket(runner);
    TestFragmentedPacket(runner);
    TestMultiplePackets(runner);
    TestNoiseRecovery(runner);
    TestInvalidPacketRecovery(runner);
    TestBufferOverflow(runner);
    TestZeroValues(runner);
    TestReset(runner);

    runner.PrintSummary();

    return runner.failed == 0 ? 0 : 1;
}
