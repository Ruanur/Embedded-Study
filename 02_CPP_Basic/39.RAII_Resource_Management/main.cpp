
#include <iostream>
#include <cstdio>
#include <stdexcept>

class RadarLogger
{
private:
    std::FILE *file_ = nullptr;

public:
    // 생성자
    explicit RadarLogger(const char *filename)
    {
        // TODO 1
        // std::fopen()으로 파일 열기
        // 모드: "w"
        file_ = std::fopen(filename, "w");

        //
        // 파일 열기에 실패했다면
        // std::runtime_error 예외 발생
        //
        // 성공하면 다음 형태로 출력
        // [OPEN] radar_log.txt

        if (file_ == nullptr)
        {
            throw std::runtime_error("Failed to open file");
        }
        
        std::cout << "[OPEN] " << filename << "\n";
    }

    // 소멸자
    ~RadarLogger()
    {
        // TODO 2
        // file_이 nullptr이 아니라면
        // std::fclose() 호출
        //
        if (file_ != nullptr)
        {
            std::fclose(file_);
        }
        // [CLOSE] File closed 출력
        std::cout << "[CLOSE] " << "File Closed" << "\n";
    }

    // TODO 3
    // 복사 생성자 및 복사 대입 연산자 금지
    // = delete 사용

    RadarLogger(const RadarLogger&) = delete;
    RadarLogger &operator=(const RadarLogger &) = delete;

    // TODO 4
    // 레이더 목표 좌표를 파일에 기록
    bool WriteTarget(int id, int x_mm, int y_mm)
    {
        // file_이 nullptr이면 false 반환
        //
        if (file_ == nullptr)
        {
            return false;
        }

        // std::fprintf()로 파일에 기록
        //
        // 기록 형식:
        // Target 1: X=300 Y=400
        //
        // fprintf의 반환값을 이용해
        // 성공 여부 반환
        int result = std::fprintf(
            file_,
            "Target %d: X=%d, Y=%d\n",
            id,
            x_mm,
            y_mm
        );

        return result >= 0;
    }
};

int main()
{
    std::cout << "[Scope Start]\n";

    int target[3][2] =
    {
        {300, 400},
        {-800, 1700},
        {600, 800}
    };

    try
    {
        {
            RadarLogger logger("radar_log.txt");

            // TODO 5
            // 다음 데이터를 기록
            //
            // Target 1: 300, 400
            // Target 2: -800, 1700
            // Target 3: 600, 800
            for (int i = 0; i < 3; i++)
            {
                bool success = logger.WriteTarget(i+1, target[i][0], target[i][1]);

                if (success)
                {
                    std::cout << "[WRITE] Target " << i+1 << " OK\n";
                }
                else
                {
                    std::cout << "[WRITE] Target " << i+1 << " FAIL\n";
                }
            }
            //
            // 각 WriteTarget()의 반환값 확인
            // 성공: [WRITE] Target 1 OK

            // 실패: [WRITE] Target 1 FAIL
        }

        std::cout << "[Scope End]\n";
    }
    catch (const std::exception &e)
    {
        std::cerr << "[ERROR] "
                  << e.what() << '\n';
        return 1;
    }

    return 0;
}

/*
[예상 출력]
[Scope Start]
[OPEN] radar_log.txt
[WRITE] Target 1 OK
[WRITE] Target 2 OK
[WRITE] Target 3 OK
[CLOSE] File closed
[Scope End]
*/