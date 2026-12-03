
#include <iostream>
#include <memory>
#include <utility>
#include <cmath>
#include <iomanip>

class RadarTarget
{
private:
    int id_;
    int x_mm_;
    int y_mm_;

public:
    RadarTarget(int id, int x, int y)
        : id_(id), x_mm_(x), y_mm_(y)
    {
        std::cout << "[CREATE] Target "
                  << id_ << '\n';
    }

    ~RadarTarget()
    {
        std::cout << "[DESTROY] Target "
                  << id_ << '\n';
    }

    void PrintTarget() const
    {
        double distance = std::hypot(
                              static_cast<double>(x_mm_),
                              static_cast<double>(y_mm_)) /
                          1000.0;

        std::cout << "Target " << id_
                  << ": (" << x_mm_
                  << ", " << y_mm_
                  << ") mm, Distance: "
                  << distance << " m\n";
    }
};

// 소유권을 갖지 않고 객체를 조회하는 함수
void InspectTarget(const RadarTarget &target)
{
    // TODO 6
    // target.PrintTarget() 호출
    target.PrintTarget();
}

int main()
{
    std::cout << std::fixed
              << std::setprecision(2);

    std::cout << "[Unique Ownership]\n";

    {
        auto uniqueOwner =
            std::make_unique<RadarTarget>(
                1, 300, 400);

        uniqueOwner->PrintTarget();

        // TODO 1
        // 소유권을 movedOwner로 이전
        std::unique_ptr<RadarTarget> movedOwner;
        movedOwner = std::move(uniqueOwner);
                
        // TODO 2
        // 이전 후 uniqueOwner가 nullptr인지 검사
        // nullptr이면 다음 메시지 출력:
        // Original unique_ptr: nullptr
        if (uniqueOwner == nullptr)
        {
            std::cout << "Original unique_ptr: nullptr\n"; 
        }

        // movedOwner->PrintTarget() 호출
        movedOwner->PrintTarget();
    }

    std::cout << "\n[Shared Ownership]\n";

    {
        // TODO 3
        // Target ID = 2
        // X = -800, Y = 1700
        // make_shared로 객체 생성
        std::shared_ptr<RadarTarget> sharedOwner;
        sharedOwner = std::make_shared<RadarTarget>(2, -800, 1700);

        // TODO 4
        // sharedOwner.use_count() 출력
        // Owners: 1
        std::cout << "Owners: " << sharedOwner.use_count() << "\n";

        {
            // TODO 5
            // sharedOwner를 복사해서
            // secondOwner 생성
            //
            auto secondOwner = sharedOwner;

            // 소유자 수 출력
            // Owners after copy: 2
            //
            // secondOwner->PrintTarget() 호출
            std::cout << "Owners after copy: " << secondOwner.use_count() << "\n";

            secondOwner->PrintTarget();
        }

        // 내부 스코프 종료 후
        // 소유자 수 출력
        // Owners after inner scope: 1
        std::cout << "Owners after inner scope: " << sharedOwner.use_count() << "\n"; 

        // TODO 6
        // InspectTarget(*sharedOwner) 호출
        // 호출 전후 소유자 수 비교
        InspectTarget(*sharedOwner);

        std::cout << "Owners after borrow: " << sharedOwner.use_count() << "\n";
    }

    return 0;
}

/*
[예상 출력]

[Unique Ownership]
[CREATE] Target 1
Target 1: (300, 400) mm, Distance: 0.50 m
Original unique_ptr: nullptr
Target 1: (300, 400) mm, Distance: 0.50 m
[DESTROY] Target 1

[Shared Ownership]
[CREATE] Target 2
Owners: 1
Owners after copy: 2
Target 2: (-800, 1700) mm, Distance: 1.88 m
Owners after inner scope: 1
Target 2: (-800, 1700) mm, Distance: 1.88 m
Owners after borrow: 1
[DESTROY] Target 2
*/
