
#include <iostream>
#include <optional>
#include <stdexcept>
#include <cstddef>

struct RadarFrame
{
    int sequence;
    int distance_mm;
    int signal_strength;
};

// 프레임 처리 구간의 시작과 종료를 기록
class CycleScope
{
public:
    CycleScope()
    {
        std::cout << "[CYCLE] Begin\n";
    }

    ~CycleScope()
    {
        std::cout << "[CYCLE] End\n";
    }

    CycleScope(const CycleScope &) = delete;
    CycleScope &operator=(const CycleScope &) = delete;
};

class RadarDevice
{
private:
    int threshold_mm_ = 3000;
    std::optional<RadarFrame> lastFrame_ = std::nullopt;

public:
    // TODO 1: 임계값 설정
    void SetThreshold(int newThresholdMm)
    {
        // 100~5000 범위를 벗어나면
        // std::invalid_argument 발생
        //
        // 오류 발생 시 기존 threshold_mm_ 유지
        //
        if (newThresholdMm < 100 || newThresholdMm > 5000)
        {
            throw std::invalid_argument("threshold must be 100..5000 mm");
        }

        // 정상값이면 threshold_mm_ 갱신
        threshold_mm_ = newThresholdMm;
    }

    int GetThreshold() const
    {
        return threshold_mm_;
    }

    // TODO 2: 레이더 프레임 수신
    void ReceiveFrame(
        const RadarFrame &frame,
        bool timeout)
    {
        // 1. timeout이 true라면
        //    std::runtime_error("UART timeout") 발생
        //
        if (timeout)
        {
            throw std::runtime_error("UART timeout");
        }

        // 2. frame.distance_mm이 0~10000 범위를
        //    벗어나면 std::invalid_argument 발생
        //    메시지: "distance out of range"
        //
        if (frame.distance_mm < 0 || frame.distance_mm > 10000)
        {
            throw std::invalid_argument("distance out of range");
        }
        // 3. 정상적인 경우에만 lastFrame_ 갱신
        //
        // 반드시 오류 검사 이후에 데이터 저장!
        lastFrame_ = frame;
    }

    std::optional<RadarFrame> LastFrame() const
    {
        return lastFrame_;
    }
};

// TODO 3: 오류 기록 및 전파
void ProcessFrame(
    RadarDevice &device,
    const RadarFrame &frame,
    bool timeout)
{
    CycleScope scope;

    try
    {
        device.ReceiveFrame(frame, timeout);

        std::cout << "[PROCESS] Seq="
                  << frame.sequence
                  << " OK\n";
    }
    catch (const std::runtime_error &e)
    {
        // TODO
        // [PROCESS] Device error: UART timeout
        // 형식으로 오류 메시지 출력
        //
        // 이후 throw;를 이용해 상위로 예외 전파
        // [PROCESS] Device error: UART timeout
        std::cout << "[PROCESS] Device error: " << e.what() << "\n";
        throw;
    }
}

// TODO 4: 마지막 정상 프레임 출력
void PrintLastFrame(const RadarDevice &device)
{
    auto frame = device.LastFrame();

    // frame에 값이 존재하면:
    // Last frame: 1 / 1200 mm
    //
    if (frame)
    {
        std::cout << "Last frame: " << frame->sequence << " / " << frame->distance_mm << " mm\n";
    }
    // 값이 존재하지 않는다면:
    // Last frame: NONE
    else 
    {
        std::cout << "Last frame: NONE\n"; 
    }

    
}

int main()
{
    RadarDevice device;

    // 1. 정상 임계값 설정
    std::cout << "[Threshold]\n";

    device.SetThreshold(2500);

    std::cout << "Threshold: "
              << device.GetThreshold()
              << '\n';

    // 2. 잘못된 임계값 설정
    try
    {
        device.SetThreshold(9000);
    }
    catch (const std::invalid_argument &e)
    {
        std::cout << "[CONFIG ERROR] "
                  << e.what() << '\n';
    }

    std::cout << "Threshold after failure: "
              << device.GetThreshold()
              << '\n';

    // 3. 정상 프레임 수신
    std::cout << "\n[Frame 1: OK]\n";

    ProcessFrame(
        device,
        RadarFrame{1, 1200, 80},
        false);

    PrintLastFrame(device);

    // 4. UART 타임아웃 테스트
    std::cout << "\n[Frame 2: Timeout]\n";

    try
    {
        ProcessFrame(
            device,
            RadarFrame{2, 1600, 90},
            true);
    }
    catch (const std::exception &e)
    {
        std::cout << "[MAIN] "
                  << e.what() << '\n';
    }

    PrintLastFrame(device);

    // 5. 잘못된 거리 테스트
    std::cout << "\n[Frame 3: Invalid Distance]\n";

    try
    {
        ProcessFrame(
            device,
            RadarFrame{3, -100, 85},
            false);
    }
    catch (const std::exception &e)
    {
        std::cout << "[MAIN] "
                  << e.what() << '\n';
    }

    PrintLastFrame(device);

    // *경계값 테스트

    // 임계값 경계 테스트
    std::cout << "\n= Boundary Value Testing =\n";
    device.SetThreshold(100);
    std::cout << "Threshold MIN: "
              << device.GetThreshold() << '\n';
    // 출력 안됨 >> 거리 비교 검증 수정, 부호 오입력 - 경계값 테스트 통과

    device.SetThreshold(5000);
    std::cout << "Threshold MAX: "
              << device.GetThreshold() << '\n';
    // 출력 안됨 >> 거리 비교 검증 수정, 부호 오입력 - 경계값 테스트 통과

    // 거리 경계 테스트
    std::cout << "\n= Distance Boundary Testing =\n";
    ProcessFrame(device, RadarFrame{4, 0, 80}, false);
    PrintLastFrame(device);

    ProcessFrame(device, RadarFrame{5, 10000, 80}, false);
    PrintLastFrame(device);

    return 0;
}

/*
[Threshold]
Threshold: 2500
[CONFIG ERROR] threshold must be 100..5000 mm
Threshold after failure: 2500

[Frame 1: OK]
[CYCLE] Begin
[PROCESS] Seq=1 OK
[CYCLE] End
Last frame: 1 / 1200 mm

[Frame 2: Timeout]
[CYCLE] Begin
[PROCESS] Device error: UART timeout
[CYCLE] End
[MAIN] UART timeout
Last frame: 1 / 1200 mm

[Frame 3: Invalid Distance]
[CYCLE] Begin
[CYCLE] End
[MAIN] distance out of range
Last frame: 1 / 1200 mm
*/