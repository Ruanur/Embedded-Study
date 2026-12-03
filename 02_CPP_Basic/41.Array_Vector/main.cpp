
#include <iostream>
#include <array>
#include <vector>
#include <cmath>
#include <iomanip>
#include <cstddef>

// 최대 목표물 개수
constexpr std::size_t MAX_TARGETS = 3;

// 레이더 목표 정보
struct RadarTarget
{
    int id;
    int x_mm;
    int y_mm;
};

// 거리 계산
double CalculateDistance(const RadarTarget &target)
{
    return std::hypot(
               static_cast<double>(target.x_mm),
               static_cast<double>(target.y_mm)) /
           1000.0;
}

// TODO 2
// 목표물 추가
bool AddTarget(
    std::vector<RadarTarget> &targets,
    const RadarTarget &target)
{
    // targets.size()가 MAX_TARGETS 이상이면
    // false 반환
    if (targets.size() >= MAX_TARGETS)
    {
        return false;
    }


    // 정상이라면 push_back()으로 추가
    // true 반환
    targets.push_back(target);
    return true;
}

// TODO 3
// 모든 목표물 출력
void PrintTargets(
    const std::vector<RadarTarget> &targets)
{
    // 범위 기반 for문 사용
    // 각 목표물의 ID, X, Y, 거리 출력
    for (const RadarTarget& target : targets)
    {
        // Target 1: (300, 400) mm, Distance: 0.50 m
        std::cout << "Target " << target.id << ": " << "(" << target.x_mm << ", " << target.y_mm << "), " 
        << "Distance: " << CalculateDistance(target) << " m\n";
    }
}

int main()
{
    std::cout << std::fixed
              << std::setprecision(2);

    // 고정 길이 센서 샘플
    std::array<int, 5> samples{
        400, 500, 600, 700, 800};

    std::cout << "[Fixed Array]\n";

    // TODO 1
    // samples의 모든 값을 출력
    // 평균값 계산 후 출력
    // 예상 평균: 600.00 mm
    int sum = 0;
    double avg = 0;

    std::cout << "Samples: ";
    for (int value : samples)
    {
        std::cout << value << " ";
        sum += value;
    }
    std::cout << "\n";
    avg = (double)sum / samples.size();
    std::cout << "Average: " << avg << " mm\n";

    std::vector<RadarTarget> targets;

    // 최대 3개를 저장할 용량 미리 확보
    targets.reserve(MAX_TARGETS);

    // 목표물 후보
    std::array<RadarTarget, 4> candidates{{{1, 300, 400},
                                           {2, -800, 1700},
                                           {3, 600, 800},
                                           {4, 1000, 1000}}};

    std::cout << "\n[Add Targets]\n";

    // TODO 4
    // candidates의 모든 요소를 순회
    // AddTarget() 호출
    // 성공이면 [ADD] Target ID OK
    // 실패면 [ADD] Target ID REJECT
    for (size_t i = 0; i < candidates.size(); i++)
    {
        if (AddTarget(targets, candidates[i]))
        {
            std::cout << "[ADD] Target "<< candidates[i].id <<" OK\n";
        }
        else
        {
            std::cout << "[ADD] Target " << candidates[i].id << " REJECT\n";
        }
    }

    std::cout << "\n[Active Targets]\n";

    // TODO 3에서 만든 PrintTargets() 호출
    // 현재 목표물 개수 출력
    PrintTargets(targets);
    std::cout << "Count: " << targets.size() << "\n";

    std::cout << "\n[Remove Last Target]\n";

    // TODO 5
    // targets가 비어 있지 않다면
    // 마지막 요소 제거
    // 제거 후 현재 목표물 개수 출력
    if (!targets.empty())
    {
        targets.pop_back();
    }
    std::cout << "Count: " << targets.size() << "\n";

    std::cout << "\n[Add Again]\n";

    // TODO 6
    // Target 4를 다시 추가
    // 성공 여부와 목표물 개수 출력
    if (AddTarget(targets, candidates[3]))
    {
        std::cout << "[ADD] Target " << candidates[3].id << " OK\n";
    }
    else
    {
        std::cout << "[ADD] Target " << candidates[3].id << " REJECT\n";
    }

    std::cout << "Count: " << targets.size() << "\n";

    return 0;
}

/*
[Fixed Array]
Samples: 400 500 600 700 800
Average: 600.00 mm

[Add Targets]
[ADD] Target 1 OK
[ADD] Target 2 OK
[ADD] Target 3 OK
[ADD] Target 4 REJECT

[Active Targets]
Target 1: (300, 400) mm, Distance: 0.50 m
Target 2: (-800, 1700) mm, Distance: 1.88 m
Target 3: (600, 800) mm, Distance: 1.00 m
Count: 3

[Remove Last Target]
Count: 2

[Add Again]
[ADD] Target 4 OK
Count: 3
*/