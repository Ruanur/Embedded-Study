
#include <iostream>
#include <stdexcept>

// 오류 코드
enum class StatusCode
{
    Ok,
    OutOfRange,
    NotRunning,
    InvalidDistance
};

// 레이더 상태
struct RadarController
{
    bool running = false;
    int threshold_mm = 1000;
};

// TODO 1
// 오류 코드를 문자열로 변환
const char* StatusToString(StatusCode status)
{
    // switch 문 사용
    //
    // Ok              -> "OK"
    // OutOfRange      -> "OutOfRange"
    // NotRunning      -> "NotRunning"
    // InvalidDistance -> "InvalidDistance"
    switch (status)
    {
    case StatusCode::Ok:
        /* code */
        return "OK";
        
    case StatusCode::OutOfRange:
        return "OutOfRange";
        
    case StatusCode::NotRunning:
        return "NotRunning";
        
    case StatusCode::InvalidDistance:
        return "InvalidDistance";

    default:
        return "Unknown";
    }
}

// TODO 2
// 레이더 임계값 변경
StatusCode SetThreshold(
    RadarController& radar,
    int newThreshold)
{
    // 100~5000 범위를 벗어나면
    // StatusCode::OutOfRange 반환
    //
    // 실패 시 기존 임계값 유지
    //
    // 성공하면 값 변경 후
    // StatusCode::Ok 반환
    if (newThreshold >= 100 && newThreshold <= 5000)
    {
        radar.threshold_mm = newThreshold;
        return StatusCode::Ok;
    }
    else
    {
        return StatusCode::OutOfRange;
    }
}

// TODO 3
// 레이더 거리 측정
StatusCode ReadDistance(
    const RadarController& radar,
    int rawDistance_mm,
    int& output_mm)
{
    // 레이더가 정지 상태라면
    // StatusCode::NotRunning 반환
    //
    // rawDistance_mm가
    // 0보다 작거나 10000보다 크면
    // StatusCode::InvalidDistance 반환
    //
    // 성공하면 output_mm에 값 저장
    // StatusCode::Ok 반환
    //
    // 실패 시 output_mm 변경 금지
    if (!(radar.running))
    {
        return StatusCode::NotRunning;
    }

    //std::cout << "[DEBUG] Arrive Checked rader.running\n";
    if (rawDistance_mm < 0 || rawDistance_mm > 10000)
    {
        //std::cout << "[DEBUG] InvalidDistance Checked Status\n";
        return StatusCode::InvalidDistance;
    }

    output_mm = rawDistance_mm;
    return StatusCode::Ok;
}

// RAII 동작 확인용 모의 세션
class RadarSession
{
public:
    RadarSession()
    {
        std::cout << "[SESSION] Opened\n";
    }

    ~RadarSession()
    {
        std::cout << "[SESSION] Closed\n";
    }

    RadarSession(const RadarSession&) = delete;
    RadarSession& operator=(const RadarSession&) = delete;
};

// TODO 4
// 통신 실패 시 예외 발생
void SimulateCommunication(bool timeout)
{
    // timeout이 true라면
    // std::runtime_error 발생
    //
    // 오류 내용:
    // "UART communication timeout"
    //
    // 정상이라면
    // [COMM] OK 출력
    //std::cout << "[DEBUG] Arrived SimulateCommunication\n";
    if (timeout)
    {
        /* code */
        throw std::runtime_error("UART communication timeout");
    }

    std::cout << "[COMM] OK\n";
    
}

int main()
{
    RadarController radar;
    int distance_mm = -1;

    try
    {
        RadarSession session;

        // TODO 5
        // 1. 임계값 50 설정 시도
        StatusCode result = SetThreshold(radar, 50);

        std::cout << "[SET 50] "
                  << StatusToString(result)
                  << ", threshold="
                  << radar.threshold_mm
                  << " mm\n";

        // 2. 임계값 1500 설정
        result = SetThreshold(radar, 1500);

        std::cout << "[SET 1500] "
                  << StatusToString(result)
                  << ", threshold="
                  << radar.threshold_mm
                  << " mm\n";

        // 3. 정지 상태에서 거리 읽기
        result = ReadDistance(
            radar, 700, distance_mm);

        std::cout << "[READ STOPPED] "
                  << StatusToString(result)
                  << ", distance="
                  << distance_mm << " mm\n";

        // 4. 레이더 실행
        radar.running = true;

        // 5. 정상 거리 700mm 읽기
        result = ReadDistance(
            radar, 700, distance_mm);

        std::cout << "[READ 700] "
                  << StatusToString(result)
                  << ", distance="
                  << distance_mm << " mm\n";

        // 6. 비정상 거리 -10mm 읽기
        result = ReadDistance(
            radar, -10, distance_mm);

        std::cout << "[READ -10] "
                  << StatusToString(result)
                  << ", distance="
                  << distance_mm << " mm\n";

        // 7. TODO 4의 함수 호출
        // 먼저 정상 통신을 실행
        // 그다음 timeout=true로 오류 발생
        SimulateCommunication(false);
        SimulateCommunication(true);

        std::cout << "[END OF TRY]\n";
    }
    catch (const std::exception& e)
    {
        std::cout << "[EXCEPTION] "
                  << e.what() << '\n';
    }

    std::cout << "[PROGRAM] Continued\n";

    return 0;
}
/*
[예상 결과]

[SESSION] Opened
[SET 50] OutOfRange, threshold=1000 mm
[SET 1500] OK, threshold=1500 mm
[READ STOPPED] NotRunning, distance=-1 mm
[READ 700] OK, distance=700 mm
[READ -10] InvalidDistance, distance=700 mm
[COMM] OK
[SESSION] Closed
[EXCEPTION] UART communication timeout
[PROGRAM] Continued
*/