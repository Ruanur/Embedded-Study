# Day 49 — C++ 예외 처리와 오류 전파 설계

## 1. 학습 목표

C++17의 예외 처리(`throw`, `try`, `catch`)와 RAII를 결합하여, 레이더 프레임 처리 중 오류가 발생하더라도 **기존 정상 데이터가 유지되는 프로그램**을 구현한다.

- `std::invalid_argument`와 `std::runtime_error`의 사용 상황 구분
- 예외를 기록한 뒤 `throw;`로 호출자에게 재전파
- 스택 되감기(stack unwinding) 중 RAII 객체의 소멸자 실행 확인
- `std::optional<RadarFrame>`을 통한 마지막 정상 프레임 관리
- 양 끝값을 포함하는 범위 검사 및 경계값 테스트

## 2. 개발 환경

- **운영체제:** Windows 11
- **언어:** C++17
- **컴파일러:** MSYS2 UCRT64 GCC/G++
- **개발 도구:** Visual Studio Code, Windows CMD

컴파일 및 실행:

```cmd
g++ -Wall -Wextra -Wpedantic -std=c++17 -O2 main.cpp -o main.exe
main.exe
```

## 3. 프로그램 구조

```text
main()
 ├─ RadarDevice::SetThreshold()
 │   ├─ 유효한 임계값이면 설정
 │   └─ 잘못된 값이면 std::invalid_argument
 ├─ ProcessFrame()
 │   ├─ CycleScope 생성 → [CYCLE] Begin
 │   ├─ RadarDevice::ReceiveFrame()
 │   │   ├─ UART timeout → std::runtime_error
 │   │   ├─ 거리 범위 오류 → std::invalid_argument
 │   │   └─ 검사 통과 → lastFrame_ 갱신
 │   ├─ runtime_error를 기록하고 throw;로 재전파
 │   └─ CycleScope 소멸 → [CYCLE] End
 └─ PrintLastFrame()
     ├─ 정상 프레임 존재 → 시퀀스/거리 출력
     └─ 정상 프레임 없음 → NONE 출력
```

### 핵심 자료형

```cpp
struct RadarFrame
{
    int sequence;
    int distance_mm;
    int signal_strength;
};
```

`RadarDevice`는 `std::optional<RadarFrame> lastFrame_`에 **마지막으로 정상 수신한 프레임 하나**를 저장한다. `std::nullopt`는 아직 정상 프레임이 없음을 의미한다.

## 4. 주요 구현

### 4.1 임계값 검증 — `SetThreshold()`

- 유효 범위: **100 ~ 5000 mm (경계 포함)**
- 범위를 벗어나면 `std::invalid_argument("threshold must be 100..5000 mm")` 발생
- 정상 범위를 통과했을 때만 `threshold_mm_`를 갱신하므로 실패 시 기존 설정을 유지

```cpp
if (newThresholdMm < 100 || newThresholdMm > 5000)
{
    throw std::invalid_argument("threshold must be 100..5000 mm");
}
threshold_mm_ = newThresholdMm;
```

### 4.2 프레임 검증 — `ReceiveFrame()`

1. `timeout == true`이면 `std::runtime_error("UART timeout")` 발생
2. 거리값이 **0 ~ 10000 mm (경계 포함)** 범위 밖이면 `std::invalid_argument("distance out of range")` 발생
3. 두 검사를 통과한 경우에만 `lastFrame_ = frame;` 수행

```cpp
if (timeout)
{
    throw std::runtime_error("UART timeout");
}
if (frame.distance_mm < 0 || frame.distance_mm > 10000)
{
    throw std::invalid_argument("distance out of range");
}
lastFrame_ = frame;
```

따라서 이번 구현에서는 타임아웃이나 유효하지 않은 거리로 인해 기존에 저장된 정상 프레임이 덮어써지지 않는다.

### 4.3 오류 기록 및 재전파 — `ProcessFrame()`

```cpp
catch (const std::runtime_error& e)
{
    std::cout << "[PROCESS] Device error: " << e.what() << '\n';
    throw;
}
```

`throw;`는 현재 처리 중인 예외를 다시 전달한다. `std::invalid_argument`는 `std::runtime_error`에서 파생된 예외가 아니므로 이 `catch`에서는 잡히지 않고, 본 실습에서는 `main()`의 `catch (const std::exception&)`에서 처리한다.

### 4.4 RAII — `CycleScope`

`ProcessFrame()`의 지역 객체인 `CycleScope`는 생성 시 `[CYCLE] Begin`, 소멸 시 `[CYCLE] End`를 출력한다. 예외가 상위 함수로 전파되면서 스택이 되감길 때도 소멸자가 호출되는 것을 확인한다.

### 4.5 결과 조회 — `PrintLastFrame()`

`device.LastFrame()`으로 `std::optional<RadarFrame>`을 받은 뒤, 값의 존재 여부를 확인하고 `frame->sequence`, `frame->distance_mm`를 출력한다. 출력의 `/`는 나눗셈 기호가 아닌 구분 문자이다.

## 5. 실행 및 검증 결과

사용자가 제출한 실행 로그를 기준으로 아래 동작을 확인했다.

| 테스트 | 입력 | 확인 결과 |
|---|---|---|
| 정상 임계값 설정 | 2500 | 2500 출력 |
| 잘못된 임계값 | 9000 | 예외 메시지 출력, 기존 2500 유지 |
| 정상 프레임 수신 | `{1, 1200, 80}`, timeout=false | 정상 저장 |
| UART 타임아웃 | `{2, 1600, 90}`, timeout=true | `runtime_error` 기록·전파, 프레임 1 유지 |
| 잘못된 거리 | `{3, -100, 85}`, timeout=false | `invalid_argument`, 프레임 1 유지 |
| 임계값 최소 경계 | 100 | 정상 허용 |
| 임계값 최대 경계 | 5000 | 정상 허용 |
| 거리 최소 경계 | 0 | 정상 허용, 프레임 4 저장 |
| 거리 최대 경계 | 10000 | 정상 허용, 프레임 5 저장 |

### 제출된 실행 결과

```text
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

= Boundary Value Testing =
Threshold MIN: 100
Threshold MAX: 5000

= Distance Boundary Testing =
[CYCLE] Begin
[PROCESS] Seq=4 OK
[CYCLE] End
Last frame: 4 / 0 mm
[CYCLE] Begin
[PROCESS] Seq=5 OK
[CYCLE] End
Last frame: 5 / 10000 mm
```

## 6. 학습 중 수정한 오류

- 임계값 검사에 `<= 100`, `>= 3000`을 사용해 정상 경계값을 거부하던 문제를 `< 100`, `> 5000`으로 수정
- 거리 검사에 `<= 0`, `>= 10000`을 사용하던 문제를 `< 0`, `> 10000`으로 수정
- 수정 이후 경계값 테스트를 추가하여 실제 출력으로 허용 범위 확인

## 7. 핵심 정리

1. 오류가 발생한 뒤 데이터를 되돌리기보다 **검사를 모두 마친 후에 상태를 갱신**하면 데이터 보존을 구현하기 쉽다.
2. `throw;`는 예외를 새로 만드는 것이 아니라 **현재 예외를 그대로 재전파**한다.
3. 예외 전파 중 지역 RAII 객체의 소멸자가 호출되므로 자원 정리에 활용할 수 있다.
4. `std::optional`은 정상 프레임이 아직 없다는 상태를 임의의 숫자 대신 명확하게 표현한다.
5. 정상 범위의 **최솟값과 최댓값도 테스트**해야 비교 연산자 오류를 발견할 수 있다.

> 참고: 이 실습은 PC 환경에서 예외 전파를 학습하는 시뮬레이션이다. 실제 MCU/RTOS 프로젝트는 예외 사용 가능 여부, 메모리와 실시간성 제약에 따라 상태 코드 기반 오류 처리 등을 검토해야 한다.

## 8. Git 커밋

프로젝트 경로: `02_CPP_Basic/49.Exception_Propagation/`

```cmd
git add "02_CPP_Basic\49.Exception_Propagation\main.cpp" "02_CPP_Basic\49.Exception_Propagation\README.md"
git commit -m "Day 49: Implement radar error propagation and exception-safe frame handling"
git push origin main
```
