
#include <iostream>
#include <vector>
#include <utility>
#include <cstddef>

class RadarFrame
{
private:
    int frameId_;
    std::vector<int> samples_;

public:
    // 일반 생성자
    RadarFrame(int id, std::vector<int> samples)
        : frameId_(id),
          samples_(std::move(samples))
    {
        std::cout << "[CREATE] Frame "
                  << frameId_ << '\n';
    }

    // TODO 1
    // 복사 생성자
    RadarFrame(const RadarFrame &other)
        : frameId_(other.frameId_),
          samples_(other.samples_) // TODO: other.samples_를 복사
    {
        std::cout << "\n[COPY] Frame "
                  << frameId_ << '\n';
    }

    // TODO 2
    // 이동 생성자
    RadarFrame(RadarFrame &&other) noexcept
        : frameId_(other.frameId_),
          samples_(std::move(other.samples_)) // TODO: other.samples_를 이동
    {
        std::cout << "[MOVE] Frame "
                  << frameId_ << '\n';
    }

    // 특정 샘플 변경
    bool UpdateSample(std::size_t index, int value)
    {
        if (index >= samples_.size())
        {
            return false;
        }

        samples_[index] = value;
        return true;
    }

    // TODO 3
    // 프레임 정보 출력
    void PrintFrame() const
    {
        std::cout << "Frame ID: "
                  << frameId_ << '\n';

        std::cout << "Samples: ";

        // samples_의 모든 요소 출력
        // 범위 기반 for문 사용
        for (int i : samples_)
        {
            std::cout << i << " ";
        }

        std::cout << '\n';
    }
};

int main()
{
    RadarFrame original(1, {10, 20, 30});

    std::cout << "\n[Original]\n";
    original.PrintFrame();

    // TODO 4
    // original을 복사하여 copied 생성
    // copied.PrintFrame() 호출
    RadarFrame copied = original;
    copied.PrintFrame();

    std::cout << "\n[Original Updated]\n";

    // original의 첫 번째 샘플을 99로 변경
    original.UpdateSample(0, 99);
    original.PrintFrame();

    std::cout << "\n[Copied Unchanged]\n";

    // TODO 4-2
    // copied.PrintFrame() 호출
    // 복사본 값이 유지되는지 확인
    copied.PrintFrame();
    

    std::cout << "\n[Moved]\n";

    // TODO 5
    // std::move(copied)를 사용하여
    // 새로운 moved 객체 생성
    // moved.PrintFrame() 호출
    RadarFrame moved = std::move(copied);
    std::cout << "\n[Moved Object]\n";
    moved.PrintFrame();

    std::cout << "\n[Source After Move]\n";
    copied.PrintFrame();
    return 0;
}

// 예상 출력
/*
[CREATE] Frame 1

[Original]
Frame ID: 1
Samples: 10 20 30

[COPY] Frame 1

[Original Updated]
Frame ID: 1
Samples: 99 20 30

[Copied Unchanged]
Frame ID: 1
Samples: 10 20 30

[Moved]
[MOVE] Frame 1
Frame ID: 1
Samples: 10 20 30
*/