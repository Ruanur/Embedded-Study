#include <iostream>
#include <vector>
#include <algorithm>
#include <cstddef>

// 레이더 목표물 정보
struct RadarTarget
{
    int id;
    int distance_mm;
    int signal_strength;
};

// 목표물 목록 출력
void PrintTargets(const std::vector<RadarTarget> &targets)
{
    for (const RadarTarget &target : targets)
    {
        std::cout << "ID=" << target.id
                  << " Distance=" << target.distance_mm
                  << " mm Signal=" << target.signal_strength
                  << '\n';
    }
}

int main()
{
    std::vector<RadarTarget> targets{
        {101, 4200, 75},
        {102, 1500, 40},
        {103, 2600, 85},
        {104, 900, 70},
        {105, 1500, 90}};

    const int thresholdMm = 3000;
    const int minSignal = 60;

    std::cout << "[Original Targets]\n";
    PrintTargets(targets);

    // TODO 1
    // 거리 3000mm 이하이면서
    // 신호 세기 60 이상인
    // 첫 번째 목표물 검색
    std::cout << "\n[First Valid Target]\n";
    auto isValidTarget = [thresholdMm, minSignal](
                             const RadarTarget &target)
    {
        return target.distance_mm <= thresholdMm &&
               target.signal_strength >= minSignal;
    };

    auto firstMatch = std::find_if(
        targets.begin(),
        targets.end(),
        isValidTarget);

    if (firstMatch != targets.end())
    {
        std::cout << "Found ID: "
                  << firstMatch->id << '\n';
    }
    else
    {
        std::cout << "No valid target\n";
    }

    // TODO 2
    // 유효한 목표물 개수 계산
    std::cout << "\n[Valid Target Count]\n";

    auto validCount = std::count_if(
        targets.begin(),
        targets.end(),
        isValidTarget);

    std::cout << "Count: " << validCount << '\n';

    // TODO 3
    // 거리 기준 오름차순 정렬
    // 거리가 같으면 ID 오름차순 정렬
    std::cout << "\n[Sorted Targets]\n";

    std::sort(
        targets.begin(),
        targets.end(),
        [](const RadarTarget &a, const RadarTarget &b)
        {
            // TODO
            // 1. 거리가 같으면 ID 비교
            // 2. 거리가 다르면 거리 비교
            if (a.distance_mm == b.distance_mm)
            {
                return a.id < b.id;
            }
            
            return a.distance_mm < b.distance_mm;
        });

    PrintTargets(targets);

    return 0;
}

/*
[Original Targets]
ID=101 Distance=4200 mm Signal=75
ID=102 Distance=1500 mm Signal=40
ID=103 Distance=2600 mm Signal=85
ID=104 Distance=900 mm Signal=70
ID=105 Distance=1500 mm Signal=90

[First Valid Target]
Found ID: 103

[Valid Target Count]
Count: 3

[Sorted Targets]
ID=104 Distance=900 mm Signal=70
ID=102 Distance=1500 mm Signal=40
ID=105 Distance=1500 mm Signal=90
ID=103 Distance=2600 mm Signal=85
ID=101 Distance=4200 mm Signal=75
*/