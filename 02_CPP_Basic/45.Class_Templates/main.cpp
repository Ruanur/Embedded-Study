
#include <iostream>
#include <array>
#include <numeric>
#include <cstddef>
#include <type_traits>
#include <iomanip>

// 범용 센서 버퍼
template <typename T, std::size_t N>
class SensorBuffer
{
private:
    static_assert(
        std::is_arithmetic_v<T>,
        "T must be an arithmetic type");

    std::array<T, N> data_{};
    std::size_t count_ = 0;

public:
    // TODO 1
    // 센서 데이터 추가
    bool Add(const T &value)
    {
        // count_가 N 이상이면 false 반환
        //
        if (count_ >= N)
        {
            return false;
        }
        // 공간이 있다면 data_에 값 저장
        // count_ 증가
        //
        data_[count_] = value;
        ++count_;
        // 성공 시 true 반환
        return true;
    }

    // TODO 2
    // 센서 데이터 조회
    bool Get(std::size_t index, T &output) const
    {
        // index가 count_ 이상이면 false
        //
        if (index >= count_)
        {
            return false;
        }
        // 정상 인덱스면 output에 값 저장
        // true 반환
        //
        output = data_[index];
        // 실패 시 output 변경 금지
        return true;
    }

    // TODO 3
    // 저장된 데이터 평균 계산
    bool GetAverage(double &output) const
    {
        // count_가 0이면 false
        //
        if (count_ == 0)
        {
            return false;
        }
        // 저장된 데이터 count_개만 합산
        //
        double sum = std::accumulate(data_.begin(), data_.begin() + count_, 0.0);
        // double 자료형으로 평균 계산
        //
        double avg = sum / count_;

        // 성공 시 output 변경 후 true 반환
        output = avg;

        return true;
    }

    std::size_t Size() const
    {
        return count_;
    }

    constexpr std::size_t Capacity() const
    {
        return N;
    }

    bool IsEmpty() const
    {
        return count_ == 0;
    }
};

// TODO 4
// 범용 버퍼 출력 함수
template <typename T, std::size_t N>
void PrintBuffer(
    const SensorBuffer<T, N> &buffer,
    const char *unit)
{
    // Size()와 Capacity() 출력
    // Size: 3 / Capacity: 3
    //
    std::cout << "Size: " << buffer.Size() << " / " << "Capacity: " << buffer.Capacity() << "\n";
    // 범위 기반 for 대신 인덱스 반복문 사용
    //
    // Get()으로 데이터 조회
    //
    // [0] 1000 mm
    // [1] 1200 mm
    // ...
    for (std::size_t i = 0; i < buffer.Size(); ++i)
    {
        T value{};

        if (buffer.Get(i, value))
        {
            std::cout << "[" << i << "] "
                      << value << " "
                      << unit << '\n';
        }
    }
}

int main()
{
    std::cout << std::fixed
              << std::setprecision(2);

    std::cout << "[Distance Buffer]\n";

    SensorBuffer<int, 3> distance;
    // TODO 5-1
    // 다음 거리값 추가
    //
    // 1000, 1200, 1400
    /*
    [ADD] 1000 mm OK
    [ADD] 1200 mm OK
    [ADD] 1400 mm OK
    [ADD] 1600 mm FULL
    */
    //
    // 1600을 추가해 용량 초과 확인
    // 실패 시 FULL 출력
    // 추가 성공 여부 출력
    //
    std::array<int, 4> values{1000, 1200, 1400, 1600};

    for (int value : values)
    {
        bool success = distance.Add(value);

        std::cout << "[ADD] " << value << " mm " << (success ? "OK" : "FULL") << "\n";
    }
    // TODO 5-2
    // PrintBuffer(distance, "mm") 호출
    //
    PrintBuffer(distance, "mm");
    // GetAverage()로 평균 계산
    // 예상 평균: 1200.00 mm
    // Average: 1200.00 mm
    double avg = 0.0;
    if (distance.GetAverage(avg))
    {
        std::cout << "Average: " << avg << " mm\n";
    }

    // TODO 5-3
    // 인덱스 5 조회 시도
    //
    // 출력 변수 초기값: -1
    // 실패 이후에도 -1이 유지되는지 확인
    // [GET 5] INVALID, preserved=-1
    int invalidResult = -1;
    bool success = distance.Get(5, invalidResult);
    std::cout << "[GET 5] " << (success ? "OK, " : "INVALID, ") << "preserved=" << invalidResult << "\n"; 

    std::cout << "\n[Temperature Buffer]\n";

    SensorBuffer<float, 2> temperature;

    // TODO 5-4
    // 22.5f, 25.0f 추가
    //
    // 30.0f 추가 시도
    // 용량 초과 거부
    //
    // PrintBuffer(temperature, "C") 호출
    // 평균: 23.75 C
    /*
    [Temperature Buffer]
    [ADD] 22.50 C OK
    [ADD] 25.00 C OK
    [ADD] 30.00 C FULL
    Size: 2 / Capacity: 2
    [0] 22.50 C
    [1] 25.00 C
    Average: 23.75 C
    */
    std::array<double, 3> values_tem{22.50, 25.00, 30.00};

    for (double value_tem : values_tem)
    {
        bool success = temperature.Add(value_tem);

        std::cout << "[ADD] " << value_tem << " C " << (success ? "OK" : "FULL") << "\n";
    }

    PrintBuffer(temperature, "C");

    double avg_tem = 0.0;
    if (temperature.GetAverage(avg_tem))
    {
        std::cout << "Average: " << avg_tem << " C\n";
    }

    std::cout << "\n[Empty Buffer]\n";

    SensorBuffer<double, 4> emptyBuffer;

    // TODO 5-5
    // 빈 버퍼의 GetAverage() 호출
    //
    double avg_Empty = -1;
    bool success_EmptyAvg = emptyBuffer.GetAverage(avg_Empty);
    // false 반환 여부 확인
    // 평균 계산 불가능 메시지 출력
    // Average: UNAVAILABLE
    std::cout << "Average: " << (success_EmptyAvg ? "OK" : "UNAVAILABLE") << "\n";

    return 0;
}

/*
[Distance Buffer]
[ADD] 1000 mm OK
[ADD] 1200 mm OK
[ADD] 1400 mm OK
[ADD] 1600 mm FULL
Size: 3 / Capacity: 3
[0] 1000 mm
[1] 1200 mm
[2] 1400 mm
Average: 1200.00 mm
[GET 5] INVALID, preserved=-1

[Temperature Buffer]
[ADD] 22.50 C OK
[ADD] 25.00 C OK
[ADD] 30.00 C FULL
Size: 2 / Capacity: 2
[0] 22.50 C
[1] 25.00 C
Average: 23.75 C

[Empty Buffer]
Average: UNAVAILABLE
*/