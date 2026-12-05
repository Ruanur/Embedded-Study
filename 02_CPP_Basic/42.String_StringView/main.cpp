
#include <iostream>
#include <string>
#include <string_view>
#include <array>
#include <charconv>
#include <system_error>

// 레이더 실행 상태
enum class RadarState
{
    Stopped,
    Running
};

// 레이더 설정
struct RadarController
{
    RadarState state = RadarState::Stopped;
    int threshold_mm = 1000;
};

// TODO 2
// 현재 레이더 상태 출력
void PrintStatus(const RadarController &radar)
{
    // 실행 상태를 RUNNING 또는 STOPPED로 출력
    // 임계값 출력
    //
    // 예시:
    // [STATUS] STOPPED, threshold=1000 mm
    const char* stateName = radar.state == RadarState::Running ? "RUNNING" : "STOPPED";
    std::cout << "[STATUS] " << stateName << ", threshold=" << radar.threshold_mm << " mm\n";
};

// TODO 3
// 문자열을 정수로 변환
bool ParseThreshold(
    std::string_view text,
    int &output)
{
    // 빈 문자열이면 false
    if (text.empty())
    {
        return false;
    }

    int value = 0;

    // std::from_chars() 사용
    auto result = std::from_chars(
        text.data(),
        text.data() + text.size(),
        value);

    // 숫자 변환 오류 확인
    // 문자열 전체가 변환되었는지 확인
    if (result.ec != std::errc{} ||
        result.ptr != text.data() + text.size())
    {
        return false;
    }
    

    // 변환값이 100~5000인지 확인
    if (!(value >= 100 && value <= 5000))
    {   
        return false;
    }

    // 성공하면 output에 저장하고 true 반환
    output = value;
    return true;
}

// 명령어 처리
void ExecuteCommand(
    RadarController &radar,
    std::string_view command)
{
    // TODO 1
    // START 명령어
    // radar.state = RadarState::Running
    // [STATE] RUNNING 출력
    if (command == "START")
    {
        radar.state = RadarState::Running;
        std::cout << "[STATE] RUNNING\n";
        return;
    }

    // STOP 명령어
    // radar.state = RadarState::Stopped
    // [STATE] STOPPED 출력
    if (command == "STOP")
    {
        radar.state = RadarState::Stopped;
        std::cout << "[STATE] STOPPED\n";

        return;
    }


    // TODO 2
    // STATUS 명령어
    // PrintStatus() 호출
    if (command == "STATUS")
    {
        PrintStatus(radar);
        return;
    }

    // TODO 4
    // SET_THRESHOLD 명령어
    //
    // 1. 접두어 확인
    // 2. substr()으로 숫자 부분 추출
    // 3. ParseThreshold() 호출
    // 4. 성공 시 threshold_mm 변경
    // 5. 실패 시 오류 출력
    //
    constexpr std::string_view prefix = "SET_THRESHOLD ";
    if (command.substr(0, prefix.size()) == prefix)
    {
        std::string_view valueText =
            command.substr(prefix.size());

        // ParseThreshold() 호출
        // 성공:
        // [THRESHOLD] 1500 mm
        //
        // 실패:
        // [ERROR] Invalid threshold

        if (ParseThreshold(valueText, radar.threshold_mm))
        {
            std::cout << "[THRESHOLD] " << radar.threshold_mm << " mm\n";
        }
        else
        {
            std::cout << "[ERROR] Invalid threshold\n";
        }

        return;
    }

    // 명령어를 인식하지 못하면:
    // [ERROR] Unknown command
    std::cout << "[ERROR] Unknown command\n";

}

int main()
{
    RadarController radar;

    // 테스트 명령어
    std::array<std::string, 10> commands{{"STATUS",
                                          "START",
                                          "STATUS",
                                          "SET_THRESHOLD 1500",
                                          "STATUS",
                                          "SET_THRESHOLD 15X",
                                          "SET_THRESHOLD 8000",
                                          "STOP",
                                          "STATUS",
                                          "REBOOT"}};

    // TODO 5
    // 범위 기반 for문으로 commands 순회
    //
    // 각 명령어 출력
    // [COMMAND] STATUS
    //
    // ExecuteCommand() 호출
    for (const std::string &command : commands)
    {
        std::cout << "\n[Command] " << command << "\n";
        ExecuteCommand(radar, command);
    }
    return 0;
}
/*
[예상 출력]
[COMMAND] STATUS
[STATUS] STOPPED, threshold=1000 mm

[COMMAND] START
[STATE] RUNNING

[COMMAND] STATUS
[STATUS] RUNNING, threshold=1000 mm

[COMMAND] SET_THRESHOLD 1500
[THRESHOLD] 1500 mm

[COMMAND] STATUS
[STATUS] RUNNING, threshold=1500 mm

[COMMAND] SET_THRESHOLD 15X
[ERROR] Invalid threshold

[COMMAND] SET_THRESHOLD 8000
[ERROR] Invalid threshold

[COMMAND] STOP
[STATE] STOPPED

[COMMAND] STATUS
[STATUS] STOPPED, threshold=1500 mm

[COMMAND] REBOOT
[ERROR] Unknown command
*/