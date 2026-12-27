
#include <cstdint>
#include <iostream>
#include <vector>

#include "UartStreamParser.hpp"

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

// 1. 패킷이 두 번에 나누어 도착
void TestFragmentedPacket(TestRunner &runner)
{
    UartStreamParser parser;

    auto first = parser.Feed({0xAA, 7, 0x04});

    bool pending =
        first.empty() &&
        parser.PendingBytes() == 3;

    auto second = parser.Feed({0xB0, 80});

    bool completed =
        second.size() == 1 &&
        second[0].id == 7 &&
        second[0].distance_mm == 1200 &&
        second[0].signal_strength == 80 &&
        parser.PendingBytes() == 0;

    runner.Check(
        pending && completed,
        "Fragmented packet");
}

// 2. 두 패킷이 한 번에 도착
void TestConcatenatedPackets(TestRunner &runner)
{
    UartStreamParser parser;

    auto result = parser.Feed({0xAA, 7, 0x04, 0xB0, 80,
                               0xAA, 8, 0x02, 0x58, 90});

    runner.Check(
        result.size() == 2 &&
            result[0].id == 7 &&
            result[0].distance_mm == 1200 &&
            result[1].id == 8 &&
            result[1].distance_mm == 600 &&
            parser.PendingBytes() == 0,
        "Concatenated packets");
}

// 3. 앞에 잡음이 섞여 들어옴
void TestNoiseRecovery(TestRunner &runner)
{
    UartStreamParser parser;

    auto result = parser.Feed({0x00, 0xFF, 0x55,
                               0xAA, 9, 0x00, 0x64, 70});

    runner.Check(
        result.size() == 1 &&
            result[0].id == 9 &&
            result[0].distance_mm == 100 &&
            parser.PendingBytes() == 0,
        "Noise recovery");
}

// 4. 잘못된 거리 패킷 뒤에 정상 패킷
void TestInvalidDistanceRecovery(TestRunner &runner)
{
    UartStreamParser parser;

    auto result = parser.Feed({0xAA, 5, 0x27, 0x11, 80,
                               0xAA, 7, 0x04, 0xB0, 80});

    runner.Check(
        result.size() == 1 &&
            result[0].id == 7 &&
            result[0].distance_mm == 1200 &&
            parser.PendingBytes() == 0,
        "Invalid distance recovery");
}

// 5. 잘못된 신호 패킷 뒤에 정상 패킷
void TestInvalidSignalRecovery(TestRunner &runner)
{
    UartStreamParser parser;

    auto result = parser.Feed({0xAA, 5, 0x00, 0xC8, 101,
                               0xAA, 9, 0x01, 0xF4, 80});

    runner.Check(
        result.size() == 1 &&
            result[0].id == 9 &&
            result[0].distance_mm == 500 &&
            parser.PendingBytes() == 0,
        "Invalid signal recovery");
}

// 6. 부분 수신 후 Reset
void TestResetPartialPacket(TestRunner &runner)
{
    UartStreamParser parser;

    auto first = parser.Feed({0xAA, 7, 0x04, 0xB0});

    bool pending =
        first.empty() &&
        parser.PendingBytes() == 4;

    parser.Reset();

    bool cleared = parser.PendingBytes() == 0;

    auto result = parser.Feed({0xAA, 8, 0x02, 0x58, 90});

    runner.Check(
        pending &&
            cleared &&
            result.size() == 1 &&
            result[0].id == 8 &&
            result[0].distance_mm == 600,
        "Reset partial packet");
}

// 7. 빈 데이터 수신
void TestEmptyChunk(TestRunner &runner)
{
    UartStreamParser parser;

    parser.Feed({0xAA, 7});

    auto empty = parser.Feed({});

    bool unchanged =
        empty.empty() &&
        parser.PendingBytes() == 2;

    auto result = parser.Feed({0x04, 0xB0, 80});

    runner.Check(
        unchanged &&
            result.size() == 1 &&
            result[0].id == 7 &&
            result[0].distance_mm == 1200 &&
            parser.PendingBytes() == 0,
        "Empty chunk preserves buffer");
}

void TestBoundaryValues(TestRunner &runner)
{
    UartStreamParser parser;

    auto result = parser.Feed({// 거리 0mm, 신호 0
                               0xAA, 1, 0x00, 0x00, 0,

                               // 거리 10000mm, 신호 100
                               0xAA, 2, 0x27, 0x10, 100});

    runner.Check(
        result.size() == 2 &&
            result[0].id == 1 &&
            result[0].distance_mm == 0 &&
            result[0].signal_strength == 0 &&
            result[1].id == 2 &&
            result[1].distance_mm == 10000 &&
            result[1].signal_strength == 100 &&
            parser.PendingBytes() == 0,
        "Boundary values accepted");
}

int main()
{
    TestRunner runner;

    TestFragmentedPacket(runner);
    TestConcatenatedPackets(runner);
    TestNoiseRecovery(runner);
    TestInvalidDistanceRecovery(runner);
    TestInvalidSignalRecovery(runner);
    TestResetPartialPacket(runner);
    TestEmptyChunk(runner);
    TestBoundaryValues(runner);

    runner.PrintSummary();

    return runner.failed == 0 ? 0 : 1;
}
