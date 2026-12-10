
#include <iostream>
#include <map>
#include <array>
#include <cstddef>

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
    // TODO 1: 목표물 등록
    bool Add(const RadarTarget& target)
    {
        // targets_.emplace() 활용
        // 중복 ID이면 false 반환
        auto it = targets_.emplace(
            target.id,
            target
        );

        if (it.second)
        {
            return true;
        }

        return false;
    }

    // TODO 2: ID로 목표물 조회
    bool Get(int id, RadarTarget& output) const
    {
        // targets_.find(id) 사용
        // 없으면 false
        // 있으면 output에 목표물 정보 저장
        // 성공 시 true
        auto it = targets_.find(id);
        if (it == targets_.end())
        {
            return false;
        }

        output = it->second;
        return true;
    }

    // TODO 3: 목표물 거리 수정
    bool UpdateDistance(int id, int newDistanceMm)
    {
        // 음수 거리면 false
        // 해당 ID가 없으면 false
        // 있으면 distance_mm 변경
        // 성공 시 true
        auto it = targets_.find(id);
        if (newDistanceMm < 0)
        {
            return false;
        }
        else if (it == targets_.end())
        {
            return false;
        }

        it->second.distance_mm = newDistanceMm;
        return true;
    }

    // TODO 4: 목표물 삭제
    bool Remove(int id)
    {
        // targets_.erase(id) 활용
        // 삭제 성공 여부 반환
        bool success = (targets_.erase(id) == 1);
        if (success)
        {
            return true;
        }
        return false;
    }

    // TODO 5: 목표물 목록 출력
    void PrintAll() const
    {
        // targets_ 순회
        // ID, 거리, 신호 세기 출력
        for (const auto &[id, target] : targets_)
        {
            std::cout << "ID=" << id
                      << " Distance=" << target.distance_mm << " mm"
                      << " Signal=" << target.signal_strength << '\n';
        }
    }

    std::size_t Size() const
    {
        return targets_.size();
    }
};

int main()
{
    TargetRegistry registry;

    std::cout << "[Register]\n";

    // ID를 일부러 순서 없이 등록

    // TODO 6: 중복 ID 등록 테스트
    // ID=102, 거리=9999, 신호=90으로 등록 시도
    // 기존 ID 102 데이터가 유지되어야 함

    std::array<RadarTarget, 4> initialTargets{{
        {103, 2600, 85},
        {101, 4200, 75},
        {102, 1500, 40},
        {102, 9999, 90}
    }};

    for (const RadarTarget& target : initialTargets)
    {
        bool success = registry.Add(target);

        std::cout << "[ADD] ID=" << target.id
                  << (success ? " OK" : " DUPLICATE")
                  << '\n';
    }

    std::cout << "\n[Find]\n";

    RadarTarget found{};

    // TODO 7: ID=102 조회
    // 성공하면 정보 출력
    // 실패하면 NOT FOUND 출력
    /*
    [FOUND] ID=102 Distance=1500 mm Signal=40
    */
    if (registry.Get(102, found))
    {
        std::cout << "[FOUND] " << "ID=" << found.id 
        << " Distance=" << found.distance_mm << " mm"
        << " Signal=" << found.signal_strength << "\n";
    }
    else
    {
        std::cout << "[SEARCH" << found.id << "] " << "NOT FOUND\n";
    }

    // TODO 8: ID=103 거리 800mm로 갱신
    // 성공 여부 출력
    // [UPDATE] ID=103 OK
    if (registry.UpdateDistance(103, 800))
    {
        std::cout << "[UPDATE] " << "ID=103 OK\n";
    }
    else
    {
        std::cout << "[FAILED UPDATE]\n";
    }

    // TODO 9: ID=101 삭제
    // 성공 여부 출력
    // [REMOVE] ID=101 OK
    std::cout << "[REMOVE] " << "ID=101 " << (registry.Remove(101) ? "OK" : "REMOVE FAILED") << "\n";

    // TODO 10: 존재하지 않는 ID=999 조회
    // NOT FOUND 출력
    // 실패 시 출력 변수도 보존되는지 확인
    // [SEARCH 999] NOT FOUND
    RadarTarget Non_Data{999, -1, -1};

    if (registry.Get(Non_Data.id, Non_Data))
    {
        std::cout << "[FOUND] " << "ID=" << Non_Data.id
                  << " Distance=" << Non_Data.distance_mm
                  << " Signal=" << Non_Data.signal_strength
                  << "\n";
    }
    else
    {
        std::cout << "[SEARCH 999] " << "NOT FOUND\n";
    }
    std::cout << "[PRESERVED] ID=" << Non_Data.id
              << " Distance=" << Non_Data.distance_mm
              << " Signal=" << Non_Data.signal_strength
              << '\n';

    std::cout << "\n[Registry]\n";

    registry.PrintAll();

    std::cout << "Count: "
              << registry.Size() << '\n';

    return 0;
}

/*
[Register]
[ADD] ID=103 OK
[ADD] ID=101 OK
[ADD] ID=102 OK
[ADD] ID=102 DUPLICATE

[Find]
[FOUND] ID=102 Distance=1500 mm Signal=40
[UPDATE] ID=103 OK
[REMOVE] ID=101 OK
[SEARCH 999] NOT FOUND

[Registry]
ID=102 Distance=1500 mm Signal=40
ID=103 Distance=800 mm Signal=85
Count: 2
*/