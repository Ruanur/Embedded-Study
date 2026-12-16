
#include <iostream>
#include <vector>
#include <map>
#include <optional>
#include <algorithm>
#include <stdexcept>
#include <cstddef>

enum class DeviceState
{
    Idle,
    Running
};

struct RadarTarget
{
    int id;
    int distance_mm;
    int signal_strength;
};

// RAII: 스캔 처리 구간 관리
class ScanScope
{
public:
    ScanScope()
    {
        std::cout << "[SCAN] Begin\n";
    }

    ~ScanScope()
    {
        std::cout << "[SCAN] End\n";
    }

    ScanScope(const ScanScope &) = delete;
    ScanScope &operator=(const ScanScope &) = delete;
};

class RadarMonitor
{
private:
    DeviceState state_ = DeviceState::Idle;

    int thresholdMm_ = 3000;
    int minSignal_ = 60;

    std::map<int, RadarTarget> targets_;

public:
    // TODO 1: 장치 상태 전환
    bool Start()
    {
        // Running이면 false
        // Idle이면 Running으로 변경 후 true
        if (state_ == DeviceState::Idle)
        {
            state_ = DeviceState::Running;
            return true;
        }

        return false;
    }

    bool Stop()
    {
        // Idle이면 false
        // Running이면 Idle로 변경 후 true
        if (state_ == DeviceState::Running)
        {
            state_ = DeviceState::Idle;
            return true;
        }

        return false;
    }

    // TODO 2: 임계값 설정
    void SetThreshold(int value)
    {
        // 100~5000 범위 검사
        // 잘못된 값이면 invalid_argument 발생
        // 메시지: threshold must be 100..5000 mm
        // 정상일 때만 thresholdMm_ 갱신
        if (value < 100 || value > 5000)
        {
            throw std::invalid_argument("threshold must be 100..5000 mm");
        }
        thresholdMm_ = value;
        //(void)value;
    }

    int Threshold() const
    {
        return thresholdMm_;
    }

    // TODO 3: 스캔 처리
    void ProcessScan(
        const std::vector<RadarTarget> &scan,
        bool timeout)
    {
        ScanScope scope;

        // 1. Running 상태가 아니라면
        //    std::logic_error("device not running")
        //
        if (!(state_ == DeviceState::Running))
        {
            throw std::logic_error("device not running");
        }
        // 2. timeout이 true라면
        //    std::runtime_error("UART timeout")
        //
        if (timeout)
        {
            throw std::runtime_error("UART timeout");
        }
        // 3. 임시 map 생성
        //    std::map<int, RadarTarget> nextTargets;
        //
        std::map<int, RadarTarget> nextTargets;
        // 4. scan의 모든 목표물 검사
        //    거리: 0~10000
        //    신호: 0~100
        //
        for (const RadarTarget& target : scan)
        {
            if (target.distance_mm < 0 || target.distance_mm > 10000 
                || target.signal_strength < 0 || target.signal_strength > 100)
            {
                //    잘못된 데이터:
                //    std::invalid_argument("invalid target data")
                throw std::invalid_argument("invalid target data");
            }

            // 5. nextTargets.emplace()를 사용해 추가
            //    ID 중복 시:
            //    std::invalid_argument("duplicate target id")
            //
            auto result = nextTargets.emplace(target.id, target);

            if (!result.second)
            {
                throw std::invalid_argument("duplicate target id");
            }
        }

        // 6. 모든 검사 성공 후에만
        //    targets_.swap(nextTargets) 실행

        targets_.swap(nextTargets);
        //(void)scan;
        //(void)timeout;
    }

    // TODO 4: 유효 목표물 개수
    std::size_t CountValid() const
    {
        // std::count_if() 사용
        //
        // 조건:
        // distance_mm <= thresholdMm_
        // signal_strength >= minSignal_
        //
        // map의 각 요소는 key-value 쌍이라는
        // 점에 주의할 것

        return std::count_if(
            targets_.begin(),
            targets_.end(),
            [this](const auto &entry)
            {
                const RadarTarget &target = entry.second;

                // TODO: 거리와 신호 조건 반환
                return target.distance_mm <= thresholdMm_ && target.signal_strength >= minSignal_;
            });
    }

    // TODO 5: 가장 가까운 유효 목표물
    std::optional<RadarTarget> NearestValid() const
    {
        // 1. optional 변수 선언
        //
        std::optional<RadarTarget> nearest = std::nullopt;
        // 2. targets_ 전체 순회
        //
        // 3. 유효한 목표물만 후보로 선정
        //
        // 4. 더 가까운 목표물로 교체
        //
        // 5. 거리가 같으면 ID가 작은 목표물 우선
        //
        // 6. 결과 반환
        //    목표물이 없으면 nullopt

        for (const auto &[id, target] : targets_)
        {
            // 1. 유효 목표물인지 검사
            // 2. nearest가 비어 있는지 확인
            // 3. 더 가까운 목표물인지 비교
            // 4. 거리가 같으면 ID 비교
            if (thresholdMm_ >= target.distance_mm && target.signal_strength >= minSignal_)
            {
                if (!nearest || nearest->distance_mm > target.distance_mm || (nearest->distance_mm == target.distance_mm && target.id < nearest->id))
                {
                    nearest = target;
                }
            }
        }

        return nearest;
    }

    std::size_t Size() const
    {
        return targets_.size();
    }
};

// 모니터 상태 출력
void PrintSummary(const RadarMonitor &monitor)
{
    std::cout << "Targets: "
              << monitor.Size() << '\n';

    std::cout << "Valid: "
              << monitor.CountValid() << '\n';

    auto nearest = monitor.NearestValid();

    if (nearest)
    {
        std::cout << "Nearest: ID="
                  << nearest->id
                  << " Distance="
                  << nearest->distance_mm
                  << " mm\n";
    }
    else
    {
        std::cout << "Nearest: NONE\n";
    }
}

// 스캔 실행 및 예외 처리
void RunScan(
    RadarMonitor &monitor,
    const char *title,
    const std::vector<RadarTarget> &scan,
    bool timeout)
{
    std::cout << "\n[" << title << "]\n";

    try
    {
        monitor.ProcessScan(scan, timeout);
    }
    catch (const std::exception &e)
    {
        std::cout << "[ERROR] "
                  << e.what() << '\n';
    }

    PrintSummary(monitor);
}

int main()
{
    RadarMonitor monitor;

    std::cout << "[Device]\n";

    std::cout << "Start: "
              << (monitor.Start() ? "OK" : "FAILED")
              << '\n';

    monitor.SetThreshold(3000);

    try
    {
        monitor.SetThreshold(9000);
    }
    catch (const std::invalid_argument &e)
    {
        std::cout << "[CONFIG ERROR] "
                  << e.what() << '\n';
    }

    std::cout << "Threshold: "
              << monitor.Threshold()
              << " mm\n";

    // 1. 정상 스캔
    RunScan(
        monitor,
        "Scan 1: Valid",
        {{101, 4200, 75},
         {102, 1500, 40},
         {103, 2600, 85},
         {104, 900, 70},
         {105, 1500, 90}},
        false);

    // 2. 잘못된 데이터가 포함된 스캔
    RunScan(
        monitor,
        "Scan 2: Invalid",
        {{201, 700, 90},
         {202, -10, 75}},
        false);

    // 3. 통신 타임아웃
    RunScan(
        monitor,
        "Scan 3: Timeout",
        {{301, 500, 95}},
        true);

    // 4. 정상 스캔으로 전체 데이터 교체
    // 같은 거리를 가진 두 목표물의 ID 비교
    RunScan(
        monitor,
        "Scan 4: Replace",
        {{106, 900, 80},
         {104, 900, 70},
         {201, 2400, 75}},
        false);

    // 5. 장치 정지
    std::cout << "\n[Stop]\n";

    std::cout << "Stop: "
              << (monitor.Stop() ? "OK" : "FAILED")
              << '\n';

    // 6. 정지 상태에서 스캔 시도
    RunScan(
        monitor,
        "Scan 5: Stopped",
        {{401, 600, 90}},
        false);

    return 0;
}

/*
[Device]
Start: OK
[CONFIG ERROR] threshold must be 100..5000 mm
Threshold: 3000 mm

[Scan 1: Valid]
[SCAN] Begin
[SCAN] End
Targets: 5
Valid: 3
Nearest: ID=104 Distance=900 mm

[Scan 2: Invalid]
[SCAN] Begin
[SCAN] End
[ERROR] invalid target data
Targets: 5
Valid: 3
Nearest: ID=104 Distance=900 mm

[Scan 3: Timeout]
[SCAN] Begin
[SCAN] End
[ERROR] UART timeout
Targets: 5
Valid: 3
Nearest: ID=104 Distance=900 mm

[Scan 4: Replace]
[SCAN] Begin
[SCAN] End
Targets: 3
Valid: 3
Nearest: ID=104 Distance=900 mm

[Stop]
Stop: OK

[Scan 5: Stopped]
[SCAN] Begin
[SCAN] End
[ERROR] device not running
Targets: 3
Valid: 3
Nearest: ID=104 Distance=900 mm
*/