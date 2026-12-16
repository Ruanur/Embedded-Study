# Day 50 — Radar Monitoring System v1.0

## 1. 학습 목표

Day 31~49에서 학습한 C++ 기능을 통합하여 **PC 환경에서 레이더 목표물 수신을 모의하는 모니터링 시스템**을 구현한다.

- `enum class`를 활용한 장치 상태 머신
- 예외를 활용한 입력값 및 통신 오류 처리
- RAII 객체를 통한 스캔 처리 시작·종료 기록
- `std::map`에 목표물 ID별 데이터 저장
- `std::count_if`와 람다로 유효 목표물 개수 계산
- `std::optional`로 최근접 목표물의 존재 여부 표현
- 임시 컨테이너 및 `swap()`을 사용하여 실패한 스캔이 이전 정상 데이터를 변경하지 않도록 설계

## 2. 프로젝트 구조

```text
Embedded-Study/
└── 02_CPP_Basic/
    └── 50.Radar_Monitoring_System/
        ├── main.cpp
        └── README.md
```

## 3. 데이터 및 상태 모델

```cpp
enum class DeviceState { Idle, Running };

struct RadarTarget {
    int id;
    int distance_mm;
    int signal_strength;
};
```

`RadarMonitor`는 다음 내부 상태를 관리한다.

| 멤버 | 초기값 | 역할 |
|---|---|---|
| `state_` | `Idle` | 장치 실행·정지 상태 |
| `thresholdMm_` | `3000` | 목표물 유효 판정 거리 임계값 (mm) |
| `minSignal_` | `60` | 목표물 유효 판정 최소 신호 세기 |
| `targets_` | 빈 `std::map` | 가장 최근에 **정상 수신된 스캔**의 ID별 목표물 |

**입력 데이터의 허용 범위와 유효 목표물 판정 기준은 다르다.**

- 수신 허용 범위: 거리 `0~10000 mm`, 신호 `0~100` (양쪽 경계 포함)
- 유효 목표물 기준: 거리 `<= thresholdMm_` **그리고** 신호 `>= minSignal_`
- 임계값 설정 허용 범위: `100~5000 mm` (양쪽 경계 포함)

예를 들어 거리 `4200 mm`·신호 `75`는 정상 수신 데이터이지만, 기본 임계값 `3000 mm` 기준에서는 유효 목표물이 아니다.

## 4. 주요 기능

| 메서드 | 설명 |
|---|---|
| `Start()` | `Idle`에서 `Running`으로 전환하고 `true` 반환. 이미 실행 중이면 `false` |
| `Stop()` | `Running`에서 `Idle`로 전환하고 `true` 반환. 이미 정지했다면 `false` |
| `SetThreshold(value)` | `100~5000` 범위 검증 후에만 설정값 변경. 범위 밖이면 `std::invalid_argument` |
| `ProcessScan(scan, timeout)` | 상태·타임아웃·목표물 데이터·중복 ID 검증 후 전체 스캔 교체 |
| `CountValid()` | `std::count_if()`와 람다를 사용해 유효 목표물 수 계산 |
| `NearestValid()` | 유효 목표물 중 거리가 가장 가까운 목표물을 `std::optional`로 반환. 동률이면 ID가 작은 대상 우선 |
| `Size()` | 현재 저장된 목표물 수 반환 |

### ProcessScan(): 실패 시 기존 데이터 보존

처리 순서는 다음과 같다.

1. `ScanScope scope` 생성 → `[SCAN] Begin` 출력
2. 장치 상태가 `Running`인지 확인. 그렇지 않으면 `std::logic_error("device not running")`
3. 타임아웃이면 `std::runtime_error("UART timeout")`
4. 임시 `std::map<int, RadarTarget> nextTargets` 생성
5. 모든 목표물의 거리·신호 범위 확인. 오류 시 `std::invalid_argument("invalid target data")`
6. `nextTargets.emplace(target.id, target)` 반환값의 `.second`로 중복 ID 확인. 중복 시 `std::invalid_argument("duplicate target id")`
7. 모든 검증이 끝났을 때만 `targets_.swap(nextTargets)` 호출
8. 종료 또는 예외 전파 시 `ScanScope` 소멸자 실행 → `[SCAN] End` 출력

스캔 중간에 예외가 발생하면 `swap()`이 실행되지 않는다. 이 경우 임시 `nextTargets`는 정리되고, **이전 정상 스캔의 `targets_`는 그대로 유지된다.** 이 실습에서 말하는 *원자적 갱신*은 전체 스캔 반영 여부에 관한 것이며, 멀티스레드 원자 연산을 의미하지 않는다.

## 5. 빌드 및 실행 (Windows CMD / GCC, C++17)

다음 명령은 프로젝트 루트 `C:\Develop Environment\Embedded-Study`에서 실행한다.

```cmd
cd /d "C:\Develop Environment\Embedded-Study\02_CPP_Basic\50.Radar_Monitoring_System"
g++ -Wall -Wextra -Wpedantic -std=c++17 -O2 main.cpp -o main.exe
main.exe
```

## 6. 실행 결과 (사용자가 제출한 실제 출력)

```text
[Device]
Start: OK
[CONFIG ERROR] threshold must be 100..5000 mm
Threshold: 3000 mm

[Scan 1: Valid]
[SCAN] Begin
[SCAN] End
Targets: 5
Valid: 3
Nearest: ID=104 Distance=900 mm

[Scan 2: Invalid]
[SCAN] Begin
[SCAN] End
[ERROR] invalid target data
Targets: 5
Valid: 3
Nearest: ID=104 Distance=900 mm

[Scan 3: Timeout]
[SCAN] Begin
[SCAN] End
[ERROR] UART timeout
Targets: 5
Valid: 3
Nearest: ID=104 Distance=900 mm

[Scan 4: Replace]
[SCAN] Begin
[SCAN] End
Targets: 3
Valid: 3
Nearest: ID=104 Distance=900 mm

[Stop]
Stop: OK

[Scan 5: Stopped]
[SCAN] Begin
[SCAN] End
[ERROR] device not running
Targets: 3
Valid: 3
Nearest: ID=104 Distance=900 mm
```

### 검증된 시나리오

| 테스트 | 예상 동작 | 제출 실행 결과 |
|---|---|---|
| 스캔 1: 정상 수신 | 5개 저장, 유효 3개, 최근접 ID 104 | 일치 |
| 스캔 2: 잘못된 거리 | 오류 발생, 기존 5개 유지 | 일치 |
| 스캔 3: UART 타임아웃 | 오류 발생, 기존 5개 유지 | 일치 |
| 스캔 4: 정상 스캔 교체 | 3개로 교체, 거리 동률 시 ID 104 선택 | 일치 |
| 스캔 5: 정지 상태 수신 | 오류 발생, 기존 3개 유지 | 일치 |
| 잘못된 임계값 `9000` | 설정 거부, 임계값 `3000` 유지 | 일치 |

## 7. 추가 테스트 제안 (미실행)

아래 항목은 필수 시나리오 외 추가 검증 대상으로, 위 실행 로그에서 확인된 항목은 아니다.

- 동일 스캔에 중복 ID 두 개 전달 → `duplicate target id` 예외와 이전 데이터 유지
- 빈 스캔 `{}` 전달 → 정상 교체 후 `Targets: 0`, `Valid: 0`, `Nearest: NONE`
- `Start()`를 두 번 호출 → 두 번째는 `false`
- `Stop()`을 두 번 호출 → 두 번째는 `false`
- 거리 `0`, `10000`, 신호 `0`, `100` 등 입력값 경계 테스트
- 임계값 `100`, `5000`과 그 바깥값 `99`, `5001` 테스트

## 8. 학습 정리

1. **상태 머신**: 장치 상태를 먼저 검사하여 허용되지 않은 동작을 거부한다.
2. **입력 유효성 검사**: 수신 가능한 범위와 분석에 유효한 목표물 조건을 구분한다.
3. **예외 안전성**: 임시 컨테이너에서 먼저 처리하고 마지막에 교체해, 실패한 스캔이 정상 데이터를 손상하지 않도록 한다.
4. **STL 알고리즘**: `std::count_if()`와 `[this]` 람다로 멤버 임계값을 이용해 필터링한다.
5. **optional**: 유효 목표물이 없을 때 `std::nullopt`를 반환한다.
6. **RAII**: 함수가 예외로 종료되어도 지역 `ScanScope` 소멸자가 호출된다.

> **적용 범위:** 이 프로젝트는 PC 기반 시뮬레이션이다. 실제 MCU/RTOS 프로젝트에서는 메모리 할당, 컨테이너 사용, 예외 지원과 실시간성 제약을 별도로 검토해야 한다.

## 9. Git 커밋

프로젝트 루트에서 실행한다.

```cmd
git add "02_CPP_Basic\50.Radar_Monitoring_System\main.cpp" "02_CPP_Basic\50.Radar_Monitoring_System\README.md"
git commit -m "Day 50: Integrate radar monitoring system with safe scan processing"
git push origin main
```
