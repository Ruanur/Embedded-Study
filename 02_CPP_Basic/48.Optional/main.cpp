
#include <iostream>
#include <map>
#include <optional>
#include <numeric>
#include <cstddef>
#include <iomanip>

struct RadarTarget
{
    int id;
    int distance_mm;
    int signal_strength;
};

class TargetRegistry
{
private:
    std::map<int, RadarTarget> targets_;

public:
    bool Add(const RadarTarget &target)
    {
        return targets_.emplace(target.id, target).second;
    }

    // TODO 1
    // ID로 목표물 조회
    std::optional<RadarTarget> FindById(int id) const
    {
        // 1. targets_.find(id) 사용
        // 2. ID가 존재하지 않으면 std::nullopt
        // 3. 존재하면 해당 RadarTarget 반환
        auto it = targets_.find(id);
        if (it == targets_.end())
        {
            return std::nullopt;
        }

        return it->second;
    }

    // TODO 2
    // 조건을 만족하는 목표물 중 가장 가까운 목표물 검색
    std::optional<RadarTarget> FindNearestValid(
        int maxDistanceMm,
        int minSignal) const
    {
        std::optional<RadarTarget> nearest = std::nullopt;

        for (const auto &[id, target] : targets_)
        {
            // TODO
            // 1. 거리 조건 검사
            // 2. 신호 세기 조건 검사
            // 3. 두 조건을 모두 만족하면 후보
            // 4. nearest가 비어 있거나
            //    더 가까운 목표물이면 교체
            // 5. 거리가 같으면 ID가 작은 것 우선
            if (maxDistanceMm >= target.distance_mm && target.signal_strength >= minSignal)
            {
                if (!nearest || nearest->distance_mm > target.distance_mm || (nearest->distance_mm == target.distance_mm && target.id < nearest->id))
                {
                    nearest = target;
                }
            }
        }

        return nearest;
    }

    // TODO 3
    // 저장된 모든 목표물의 평균 거리
    std::optional<double> GetAverageDistance() const
    {
        // 1. targets_가 비어 있으면 std::nullopt
        if (targets_.empty())
        {
            return std::nullopt;
        }

        // 2. 모든 목표물 거리 합산
        double sum = 0.0;

        for (const auto& [id, target] : targets_)
        {
            sum += target.distance_mm;
        }
        
        // 3. double 자료형으로 평균 계산
        double avg = sum / targets_.size();

        // 4. 계산한 평균값 반환
        return avg;
    }

    std::size_t Size() const
    {
        return targets_.size();
    }
};

int main()
{
    std::cout << std::fixed
              << std::setprecision(2);

    TargetRegistry registry;

    registry.Add({101, 4200, 75});
    registry.Add({102, 1500, 40});
    registry.Add({103, 2600, 85});
    registry.Add({104, 900, 70});
    registry.Add({105, 1500, 90});

    // ID 검색
    /*
    [Find By ID]
    ID=102 Distance=1500 mm
    [SEARCH 999] NOT FOUND
    */
    std::cout << "[Find By ID]\n";

    auto found = registry.FindById(102);

    if (found)
    {
        std::cout << "ID=" << found->id
                  << " Distance="
                  << found->distance_mm
                  << " mm\n";
    }
    else
    {
        std::cout << "NOT FOUND\n";
    }

    auto missing = registry.FindById(999);

    std::cout << "[SEARCH 999] "
              << (missing ? "FOUND" : "NOT FOUND")
              << '\n';

    // 가장 가까운 유효 목표물
    std::cout << "\n[Nearest Valid Target]\n";

    auto nearest = registry.FindNearestValid(3000, 60);

    if (nearest)
    {
        std::cout << "ID=" << nearest->id
                  << " Distance="
                  << nearest->distance_mm
                  << " mm\n";
    }
    else
    {
        std::cout << "NONE\n";
    }

    // 신호 세기 95 이상인 목표물 검색
    auto noMatch = registry.FindNearestValid(3000, 95);

    std::cout << "[SIGNAL >= 95] "
              << (noMatch ? "FOUND" : "NONE")
              << '\n';

    // 평균 거리
    std::cout << "\n[Average Distance]\n";

    auto average = registry.GetAverageDistance();

    if (average)
    {
        std::cout << "Average: "
                  << *average << " mm\n";
    }
    else
    {
        std::cout << "Average: UNAVAILABLE\n";
    }

    // 빈 Registry 테스트
    std::cout << "\n[Empty Registry]\n";

    TargetRegistry emptyRegistry;

    auto emptyAverage = emptyRegistry.GetAverageDistance();

    if (!emptyAverage)
    {
        std::cout << "Average: UNAVAILABLE\n";
    }

    return 0;
}

/*
[Find By ID]
ID=102 Distance=1500 mm
[SEARCH 999] NOT FOUND

[Nearest Valid Target]
ID=104 Distance=900 mm
[SIGNAL >= 95] NONE

[Average Distance]
Average: 2140.00 mm

[Empty Registry]
Average: UNAVAILABLE
*/