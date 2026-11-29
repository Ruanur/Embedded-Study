
#include <iostream>

// 장비 상태
enum class DeviceState
{
    Idle,
    Running,
    Error
};

// 입력 이벤트
enum class DeviceEvent
{
    Start,
    Stop,
    Fault,
    Reset
};

// 상태 이름 출력
const char *StateToString(DeviceState state)
{
    switch (state)
    {
    case DeviceState::Idle:
        return "IDLE";

    case DeviceState::Running:
        return "RUNNING";

    case DeviceState::Error:
        return "ERROR";
    }

    return "UNKNOWN";
}

// 이벤트 이름 출력
const char *EventToString(DeviceEvent event)
{
    switch (event)
    {
    case DeviceEvent::Start:
        return "START";

    case DeviceEvent::Stop:
        return "STOP";

    case DeviceEvent::Fault:
        return "FAULT";

    case DeviceEvent::Reset:
        return "RESET";
    }

    return "UNKNOWN";
}

class Device
{
private:
    DeviceState state_ = DeviceState::Idle;

public:
    // TODO 1
    // 현재 상태 반환
    DeviceState GetState() const
    {
        return state_;
    }

    // 장비 이벤트 처리
    bool HandleEvent(DeviceEvent event)
    {
        switch (state_)
        {
        case DeviceState::Idle:

            // START -> RUNNING
            if (event == DeviceEvent::Start)
            {
                state_ = DeviceState::Running;
                return true;
            }

            // TODO 2
            // FAULT -> ERROR
            // 상태 변경 후 true 반환
            if (event == DeviceEvent::Fault)
            {
                state_ = DeviceState::Error;
                return true;
            }

            return false;

        case DeviceState::Running:

            // TODO 3
            // STOP -> IDLE
            // FAULT -> ERROR
            // 두 이벤트 각각 처리
            if (event == DeviceEvent::Stop)
            {
                state_ = DeviceState::Idle;
                return true;
            }

            if (event == DeviceEvent::Fault)
            {
                state_ = DeviceState::Error;
                return true;
            }

            return false;

        case DeviceState::Error:

            // TODO 4
            // RESET -> IDLE
            // 다른 이벤트는 거부
            if (event == DeviceEvent::Reset)
            {
                state_ = DeviceState::Idle;
                return true;
            }
            return false;
        }

        return false;
    }
};

// 이벤트 실행 및 결과 출력
void RunEvent(Device &device, DeviceEvent event)
{
    DeviceState before = device.GetState();

    bool success = device.HandleEvent(event);

    std::cout << "["
              << (success ? "OK" : "REJECT")
              << "] "
              << EventToString(event)
              << " : "
              << StateToString(before)
              << " -> "
              << StateToString(device.GetState())
              << '\n';
}

int main()
{
    Device device;

    std::cout << "[Initial State]\n";
    std::cout << StateToString(device.GetState())
              << "\n\n";

    std::cout << "[FSM Test]\n";

    RunEvent(device, DeviceEvent::Start);

    // TODO 5
    // 아래 이벤트를 순서대로 전달
    //
    // START : RUNNING 상태에서 중복 시작
    RunEvent(device, DeviceEvent::Start);
    // FAULT : 오류 발생
    RunEvent(device, DeviceEvent::Fault);
    // STOP  : 오류 상태에서 정지 시도
    RunEvent(device, DeviceEvent::Stop);
    // RESET : 오류 초기화
    RunEvent(device, DeviceEvent::Reset);
    // START : 다시 시작
    RunEvent(device, DeviceEvent::Start);
    // STOP  : 정상 정지
    RunEvent(device, DeviceEvent::Stop);
    // RESET : IDLE 상태에서 초기화 시도
    RunEvent(device, DeviceEvent::Reset);

    return 0;

    // 예상 출력
    /*
    [Initial State]
    IDLE

    [FSM Test]
    [OK] START : IDLE -> RUNNING
    [REJECT] START : RUNNING -> RUNNING
    [OK] FAULT : RUNNING -> ERROR
    [REJECT] STOP : ERROR -> ERROR
    [OK] RESET : ERROR -> IDLE
    [OK] START : IDLE -> RUNNING
    [OK] STOP : RUNNING -> IDLE
    [REJECT] RESET : IDLE -> IDLE
    */
}
