
#include "RadarMonitor.hpp"

#include <algorithm>
#include <iostream>
#include <stdexcept>

// 이 파일 내부에서만 사용하는 클래스 (무명 nanespace)
namespace
{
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
}

// TODO 1: 장치 시작
bool RadarMonitor::Start()
{
    // Day 50의 Start() 구현 이동
    if (state_ == DeviceState::Idle)
    {
        state_ = DeviceState::Running;
        return true;
    }
    return false;
}

// TODO 2: 장치 정지
bool RadarMonitor::Stop()
{
    // Day 50의 Stop() 구현 이동
    if (state_ == DeviceState::Running)
    {
        state_ = DeviceState::Idle;
        return true;
    }
    return false;
}

// TODO 3: 임계값 설정
void RadarMonitor::SetThreshold(int value)
{
    // Day 50의 SetThreshold() 구현 이동
    if (value < 100 || value > 5000)
    {
        throw std::invalid_argument("threshold must be 100..5000 mm");
    }
    
    thresholdMm_ = value;
}

int RadarMonitor::Threshold() const
{
    return thresholdMm_;
}

// TODO 4: 스캔 처리
void RadarMonitor::ProcessScan(
    const std::vector<RadarTarget> &scan,
    bool timeout)
{
    ScanScope scope;

    // Day 50의 ProcessScan() 구현 이동
    //
    // 1. Running 상태 검사
    if (!(state_ == DeviceState::Running))
    {
        throw std::logic_error("device not running");
    }
    // 2. timeout 검사
    if (timeout)
    {
        throw std::runtime_error("UART timeout");
    }
    // 3. 임시 map 생성
    std::map<int, RadarTarget> nextTargets;
    // 4. 목표물 거리 및 신호 검증
    // 5. 중복 ID 검사
    for (const RadarTarget &target : scan)
    {
        if (target.distance_mm < 0 || target.distance_mm > 10000 || target.signal_strength < 0 || target.signal_strength > 100)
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
    // 6. 모든 검사 성공 후 swap()
    targets_.swap(nextTargets);
    (void)scan;
    (void)timeout;
}

// TODO 5: 유효 목표물 개수
std::size_t RadarMonitor::CountValid() const
{
    // Day 50에서 구현한 count_if() 사용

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

// TODO 6: 최근접 유효 목표물
std::optional<RadarTarget>
RadarMonitor::NearestValid() const
{
    std::optional<RadarTarget> nearest = std::nullopt;
    // Day 50에서 구현한 optional 기반 검색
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

std::size_t RadarMonitor::Size() const
{
    return targets_.size();
}
