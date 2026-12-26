
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#include "RadarMonitor.hpp"

// 테스트 결과 집계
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

// 예제: 상태 전환 테스트
void TestStateTransitions(TestRunner &runner)
{
    RadarMonitor monitor;

    bool firstStart = monitor.Start();
    bool secondStart = monitor.Start();
    bool firstStop = monitor.Stop();
    bool secondStop = monitor.Stop();

    runner.Check(
        firstStart &&
            !secondStart &&
            firstStop &&
            !secondStop,
        "State transitions");
}

// TODO 1: 임계값 경계 및 예외 테스트
void TestThreshold(TestRunner &runner)
{
    RadarMonitor monitor;

    monitor.SetThreshold(100);
    bool minOk = (monitor.Threshold() == 100);

    monitor.SetThreshold(5000);
    bool maxOk = (monitor.Threshold() == 5000);

    runner.Check(
        minOk && maxOk,
        "Threshold accepts bounds");

    bool lowerRejected = false;
    bool upperRejected = false;

    // TODO:
    // SetThreshold(99)가 invalid_argument를 발생시키는지
    // try-catch로 검증
    //
    try
    {
        monitor.SetThreshold(99);
    }
    catch(const std::invalid_argument&)
    {
        lowerRejected = true;
    }

    // SetThreshold(5001)도 동일하게 검증
    //
    // 두 예외 발생 후에도 Threshold()가
    // 5000을 유지하는지 확인
    try
    {
        monitor.SetThreshold(5001);
    }
    catch (const std::invalid_argument &)
    {
        upperRejected = true;
    }

    runner.Check(
        lowerRejected &&
            upperRejected &&
            monitor.Threshold() == 5000,
        "Threshold rejects invalid values");
}

// TODO 2: 정상 스캔 검증
void TestValidScan(TestRunner &runner)
{
    RadarMonitor monitor;
    monitor.Start();

    monitor.ProcessScan(
        {{101, 4200, 75},
         {102, 1500, 40},
         {103, 2600, 85},
         {104, 900, 70},
         {105, 1500, 90}},
        false);

    auto nearest = monitor.NearestValid();

    // TODO:
    // Size() == 5
    // CountValid() == 3
    // nearest에 값이 존재
    // nearest의 ID == 104
    // nearest의 거리 == 900

    bool correct = monitor.Size() == 5 && 
                monitor.CountValid() == 3 &&
                nearest && 
                nearest->id == 104 &&
                nearest->distance_mm == 900;

    runner.Check(
        correct,
        "Valid scan summary");
}

// TODO 3: 잘못된 스캔의 데이터 보존
void TestInvalidRollback(TestRunner &runner)
{
    RadarMonitor monitor;
    monitor.Start();

    // 기존 정상 스캔
    monitor.ProcessScan(
        {{101, 1200, 90},
         {102, 2400, 85}},
        false);

    bool rejected = false;
    bool preserved = false;

    // TODO:
    // 아래 데이터를 ProcessScan()에 전달
    //
    // {201, 700, 90}
    // {202, -10, 75}
    //
    // invalid_argument 발생 여부 확인
    //
    try
    {
        // TODO: 잘못된 거리 데이터가 포함된 스캔 호출
        monitor.ProcessScan({{201, 700, 90},
                            {202, -10, 75}}
                            , false);
    }
    catch(const std::invalid_argument&)
    {
        rejected = true;
    }
    
    // 이후 기존 목표물 2개가 유지되는지 확인
    // NearestValid()의 ID가 101인지 확인
    auto nearest = monitor.NearestValid();
    preserved = monitor.Size() == 2 && nearest && nearest->id == 101;

    runner.Check(
        rejected && preserved,
        "Invalid scan rollback");
}

// TODO 4: 중복 ID 스캔의 데이터 보존
void TestDuplicateRollback(TestRunner &runner)
{
    RadarMonitor monitor;
    monitor.Start();

    monitor.ProcessScan(
        {{101, 1200, 90}},
        false);

    bool rejected = false;

    // TODO:
    // {201, 500, 90}
    // {201, 600, 80}
    //
    // 위 데이터를 스캔에 전달
    // invalid_argument 발생 여부 확인
    //
    try
    {
        monitor.ProcessScan({{201, 500, 90},
                             {201, 600, 80}},
                            false);
    }
    catch (const std::invalid_argument& e)
    {
     

        // 가능하면 what()이
        // "duplicate target id"인지도 확인
        rejected = std::string(e.what()) == "duplicate target id";
    }

    auto nearest = monitor.NearestValid();

    runner.Check(
        rejected &&
            monitor.Size() == 1 &&
            nearest &&
            nearest->id == 101,
        "Duplicate scan rollback");
}

// TODO 5: UART 타임아웃 데이터 보존
void TestTimeoutRollback(TestRunner &runner)
{
    RadarMonitor monitor;
    monitor.Start();

    monitor.ProcessScan(
        {{101, 1200, 90}},
        false);

    bool rejected = false;

    // TODO:
    // ProcessScan({{301, 500, 95}}, true)
    //
    // runtime_error 발생 여부 확인

    try
    {
        monitor.ProcessScan({{301, 500, 95}}, true);
    }
    catch(const std::runtime_error&)
    {
        rejected = true;        
    }
    
    auto nearest = monitor.NearestValid();

    // 기존 목표물 보존 여부 확인
    bool preserved = monitor.Size() == 1 && 
                    nearest.has_value() && 
                    nearest->id == 101 &&
                    nearest->distance_mm == 1200 && 
                    nearest->signal_strength == 90;

    runner.Check(
        rejected && preserved,
        "Timeout rollback");
}

// TODO 6: 빈 스캔 처리
void TestEmptyScan(TestRunner &runner)
{
    RadarMonitor monitor;
    monitor.Start();

    monitor.ProcessScan(
        {{101, 1200, 90}},
        false);

    monitor.ProcessScan({}, false);

    // TODO:
    // Size() == 0
    // CountValid() == 0
    // NearestValid()에 값 없음

    bool correct = monitor.Size() == 0 && 
                    monitor.CountValid() == 0 &&
                    !monitor.NearestValid();

    runner.Check(
        correct,
        "Empty scan clears targets");
}

// TODO 7: 정지 상태에서 스캔 거부
void TestStoppedScan(TestRunner &runner)
{
    RadarMonitor monitor;

    monitor.Start();
    monitor.Stop();

    bool rejected = false;

    // TODO:
    // 정지 상태에서 ProcessScan() 호출
    //
    // logic_error 발생 여부 확인
    try
    {
        monitor.ProcessScan({{401, 600, 90}}, false);
    }
    catch(const std::logic_error& e)
    {
        rejected = true;

        std::cout << "Error: " << e.what() << '\n';
    }
    
    // 데이터가 저장되지 않았는지 확인

    runner.Check(
        rejected && monitor.Size() == 0,
        "Stopped device rejects scan");
}

int main()
{
    TestRunner runner;

    TestStateTransitions(runner);
    TestThreshold(runner);
    TestValidScan(runner);
    TestInvalidRollback(runner);
    TestDuplicateRollback(runner);
    TestTimeoutRollback(runner);
    TestEmptyScan(runner);
    TestStoppedScan(runner);

    runner.PrintSummary();

    return runner.failed == 0 ? 0 : 1;
}
