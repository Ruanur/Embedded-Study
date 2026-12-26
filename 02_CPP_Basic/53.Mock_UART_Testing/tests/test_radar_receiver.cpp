
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#include "IUart.hpp"
#include "RadarMonitor.hpp"
#include "RadarReceiver.hpp"

class MockUart : public IUart
{
private:
    std::vector<std::uint8_t> packet_;
    bool timeout_ = false;
    int readCount_ = 0;

public:
    void SetPacket(
        const std::vector<std::uint8_t> &packet)
    {
        packet_ = packet;
        timeout_ = false;
    }

    void SetTimeout(bool enabled)
    {
        timeout_ = enabled;
    }

    int ReadCount() const
    {
        return readCount_;
    }

    std::vector<std::uint8_t> ReadPacket() override
    {
        ++readCount_;

        if (timeout_)
        {
            throw std::runtime_error("UART timeout");
        }

        return packet_;
    }
};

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

// 예제: 정상 UART 패킷
void TestValidPacket(TestRunner &runner)
{
    RadarMonitor monitor;
    monitor.Start();

    MockUart uart;
    uart.SetPacket({0xAA, 7, 0x04, 0xB0, 80});

    RadarReceiver receiver(uart, monitor);

    receiver.Poll();

    auto nearest = monitor.NearestValid();

    bool correct =
        monitor.Size() == 1 &&
        monitor.CountValid() == 1 &&
        nearest &&
        nearest->id == 7 &&
        nearest->distance_mm == 1200 &&
        nearest->signal_strength == 80 &&
        uart.ReadCount() == 1;

    runner.Check(correct, "Valid UART packet");
}

// TODO 2: 잘못된 Header
void TestInvalidHeader(TestRunner &runner)
{
    RadarMonitor monitor;
    monitor.Start();

    MockUart uart;
    RadarReceiver receiver(uart, monitor);

    // 먼저 정상 패킷 저장
    uart.SetPacket({0xAA, 7, 0x04, 0xB0, 80});
    receiver.Poll();

    // Header가 잘못된 패킷
    uart.SetPacket({0x00, 8, 0x02, 0x58, 90});

    bool rejected = false;

    // TODO:
    // receiver.Poll() 호출
    // invalid_argument 발생 확인
    // what() == "invalid UART packet" 검사
    try
    {
        receiver.Poll();
    }   
    catch(const std::invalid_argument& e)
    {
        rejected = std::string(e.what()) == "invalid UART packet";
    }
    

    auto nearest = monitor.NearestValid();

    runner.Check(
        rejected &&
            monitor.Size() == 1 &&
            nearest &&
            nearest->id == 7,
        "Invalid header rollback");
}

// TODO 3: 길이가 부족한 패킷
void TestShortPacket(TestRunner &runner)
{
    RadarMonitor monitor;
    monitor.Start();

    MockUart uart;
    uart.SetPacket({0xAA, 7, 0x04});

    RadarReceiver receiver(uart, monitor);

    bool rejected = false;

    // TODO:
    // 3바이트 패킷 수신 시도
    // invalid_argument 발생 확인
    // monitor.Size()가 0인지 확인
    try
    {
        receiver.Poll();
    }
    catch(const std::invalid_argument& e)
    {
        rejected = std::string(e.what()) == "invalid UART packet";
    }
    

    runner.Check(
        rejected &&
            monitor.Size() == 0 &&
            uart.ReadCount() == 1,
        "Short packet rejected");
}

// TODO 4: 타임아웃 시 데이터 보존
void TestTimeoutRollback(TestRunner &runner)
{
    RadarMonitor monitor;
    monitor.Start();

    MockUart uart;
    RadarReceiver receiver(uart, monitor);

    uart.SetPacket({0xAA, 7, 0x04, 0xB0, 80});
    receiver.Poll();

    uart.SetTimeout(true);

    bool rejected = false;

    // TODO:
    // receiver.Poll() 호출
    // runtime_error("UART timeout") 확인
    // 기존 ID 7, 거리 1200 유지 확인
    try
    {
        receiver.Poll();
    }
    catch(const std::runtime_error& e)
    {
        rejected = std::string(e.what()) == "UART timeout";
    }
    

    auto nearest = monitor.NearestValid();

    runner.Check(
        rejected &&
            monitor.Size() == 1 &&
            nearest &&
            nearest->id == 7 &&
            nearest->distance_mm == 1200 &&
            uart.ReadCount() == 2,
        "Timeout rollback");
}

// TODO 5: 잘못된 거리 및 신호
void TestInvalidDataRollback(TestRunner &runner)
{
    RadarMonitor monitor;
    monitor.Start();

    MockUart uart;
    RadarReceiver receiver(uart, monitor);

    uart.SetPacket({0xAA, 7, 0x04, 0xB0, 80});
    receiver.Poll();

    bool distanceRejected = false;
    bool signalRejected = false;

    // TODO:
    // 거리 10001mm 패킷
    // {0xAA, 8, 0x27, 0x11, 90}
    //
    // invalid_argument("invalid target data")
    // 발생 여부 확인

    uart.SetPacket({0xAA, 8, 0x27, 0x11, 90});

    try
    {
        receiver.Poll();
    }
    catch(const std::invalid_argument& e)
    {
        distanceRejected = std::string(e.what()) == "invalid target data";
    }
    
    uart.SetPacket({0xAA, 9, 0x02, 0x58, 101});

    // TODO:
    // 신호 세기 101 패킷
    // {0xAA, 9, 0x02, 0x58, 101}
    //
    // 동일하게 예외 발생 여부 확인

    try
    {
        receiver.Poll();
    }
    catch(const std::invalid_argument& e)
    {
        signalRejected = std::string(e.what()) == "invalid target data";
    }
    

    auto nearest = monitor.NearestValid();

    runner.Check(
        distanceRejected &&
            signalRejected &&
            monitor.Size() == 1 &&
            nearest &&
            nearest->id == 7 &&
            nearest->distance_mm == 1200,
        "Invalid target data rollback");
}

// TODO 6: 정지 상태에서 UART 패킷 수신
void TestStoppedMonitor(TestRunner &runner)
{
    RadarMonitor monitor;

    MockUart uart;
    uart.SetPacket({0xAA, 7, 0x04, 0xB0, 80});

    RadarReceiver receiver(uart, monitor);

    bool rejected = false;

    // TODO:
    // monitor.Start()를 호출하지 않은 상태로
    // receiver.Poll() 실행
    //
    // logic_error("device not running") 확인
    try
    {
        receiver.Poll();
    }
    catch(const std::logic_error& e)
    {
        rejected = std::string(e.what()) == "device not running";
    }
    

    runner.Check(
        rejected &&
            monitor.Size() == 0,
        "Stopped monitor rejects packet");
}

int main()
{
    TestRunner runner;

    TestValidPacket(runner);
    TestInvalidHeader(runner);
    TestShortPacket(runner);
    TestTimeoutRollback(runner);
    TestInvalidDataRollback(runner);
    TestStoppedMonitor(runner);

    runner.PrintSummary();

    return runner.failed == 0 ? 0 : 1;
}
