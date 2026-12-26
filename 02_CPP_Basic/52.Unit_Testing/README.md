# Day 52 — C++ 단위 테스트 및 레이더 모니터링 시스템 검증

## 1. 학습 목표

Day 51에서 모듈화한 `RadarMonitor` 클래스에 대해 C++ 표준 라이브러리만으로 자동화 단위 테스트를 작성한다.

- **Arrange–Act–Assert** 구조로 테스트를 설계한다.
- 정상 입력, 경계값, 예외 상황을 각각 검증한다.
- 오류 발생 이후 **기존 정상 데이터가 유지되는지** 확인한다.
- 테스트 결과를 `[PASS]` / `[FAIL]`로 집계하고, 종료 코드로 성공 여부를 전달한다.

## 2. 프로젝트 구조

```text
52.Unit_Testing/
├── include/
│   └── RadarMonitor.hpp       # RadarTarget, DeviceState, RadarMonitor 선언
├── src/
│   └── RadarMonitor.cpp       # 레이더 처리 기능 구현
├── tests/
│   └── test_radar_monitor.cpp # 단위 테스트 및 TestRunner
├── main.cpp                   # 일반 프로그램 실행 진입점
└── README.md
```

> Day 51의 `RadarMonitor.hpp`, `RadarMonitor.cpp`, `main.cpp`를 가져와 기능 구현과 테스트 코드를 분리하였다. `main.cpp`와 `tests/test_radar_monitor.cpp`는 각자 `main()`을 가지므로 **별도 실행 파일**로 빌드한다.

## 3. 테스트 대상 기능

| 기능 | 주요 동작 |
|---|---|
| `Start()` / `Stop()` | `Idle` ↔ `Running` 상태 전환, 잘못된 중복 호출 거부 |
| `SetThreshold()` | 100~5000mm 입력 허용, 잘못된 입력에 `std::invalid_argument` 발생 |
| `ProcessScan()` | Running 상태 및 UART 타임아웃 검사, 거리·신호 범위와 중복 ID 확인 |
| `CountValid()` | 임계 거리 이하이며 신호 세기 기준 이상인 목표물 개수 반환 |
| `NearestValid()` | 가장 가까운 유효 목표물 반환, 없으면 `std::nullopt` |
| `Size()` | 마지막 정상 스캔으로 저장된 목표물 개수 반환 |

`ProcessScan()`은 먼저 임시 `std::map`에 검증된 값을 쌓고, 전체 스캔이 성공했을 때만 `targets_.swap(nextTargets)`를 실행한다. 잘못된 데이터, 중복 ID 또는 UART 타임아웃이 발생하면 기존 데이터는 갱신되지 않는다.

## 4. 테스트 실행기 (`TestRunner`)

```cpp
struct TestRunner
{
    int passed = 0;
    int failed = 0;

    void Check(bool condition, const char* name)
    {
        if (condition)
        {
            ++passed;
            std::cout << "[PASS] " << name << '\n';
        }
        else
        {
            ++failed;
            std::cout << "[FAIL] " << name << '\n';
        }
    }

    void PrintSummary() const
    {
        std::cout << "\nSummary: " << passed << " passed, "
                  << failed << " failed\n";
    }
};
```

테스트 프로그램은 모든 테스트를 실행한 뒤 다음 코드로 종료 상태를 반환한다.

```cpp
return runner.failed == 0 ? 0 : 1;
```

- 종료 코드 `0`: 모든 검사 통과
- 종료 코드 `1`: 한 개 이상의 검사 실패

## 5. 테스트 케이스 및 결과

사용자가 제출한 **실제 실행 로그 기준**으로 총 9개 검사가 통과했다.

| 번호 | 테스트 함수 | 확인 내용 | 결과 |
|---:|---|---|---|
| 1 | `TestStateTransitions` | 최초 시작·중복 시작·최초 정지·중복 정지 | PASS |
| 2 | `TestThreshold` | 경계값 100, 5000mm 허용 | PASS |
| 3 | `TestThreshold` | 99, 5001mm 거부 및 기존 값 5000 유지 | PASS |
| 4 | `TestValidScan` | 저장 5개, 유효 3개, 최근접 ID 104 / 900mm | PASS |
| 5 | `TestInvalidRollback` | 거리 -10mm가 포함된 스캔 거부, 기존 데이터 유지 | PASS |
| 6 | `TestDuplicateRollback` | 중복 ID 201 거부, `what()` 메시지 확인, 기존 데이터 유지 | PASS |
| 7 | `TestTimeoutRollback` | UART 타임아웃 거부, ID·거리·신호·개수 보존 | PASS |
| 8 | `TestEmptyScan` | 빈 정상 스캔 후 저장 0개, 유효 0개, 최근접 없음 | PASS |
| 9 | `TestStoppedScan` | 정지 상태의 스캔을 `std::logic_error`로 거부 | PASS |

### 핵심 테스트 구현 방식

**예외 유형 확인**

```cpp
bool rejected = false;
try
{
    monitor.ProcessScan({{301, 500, 95}}, true);
}
catch (const std::runtime_error&)
{
    rejected = true;
}
```

**예외 메시지 검증**

```cpp
catch (const std::invalid_argument& e)
{
    rejected = std::string(e.what()) == "duplicate target id";
}
```

**데이터 보존 확인**

```cpp
auto nearest = monitor.NearestValid();
bool preserved =
    monitor.Size() == 1 &&
    nearest.has_value() &&
    nearest->id == 101 &&
    nearest->distance_mm == 1200 &&
    nearest->signal_strength == 90;
```

**빈 스캔 확인**

```cpp
bool correct =
    monitor.Size() == 0 &&
    monitor.CountValid() == 0 &&
    !monitor.NearestValid();
```

## 6. 빌드 및 실행 (Windows 11 / CMD / MSYS2 UCRT64 g++)

`52.Unit_Testing` 디렉터리에서 실행한다.

### 일반 프로그램 빌드

```cmd
g++ -Wall -Wextra -Wpedantic -std=c++17 -O2 -Iinclude main.cpp src\RadarMonitor.cpp -o main.exe
main.exe
```

### 단위 테스트 빌드

```cmd
g++ -Wall -Wextra -Wpedantic -std=c++17 -O0 -g -Iinclude tests\test_radar_monitor.cpp src\RadarMonitor.cpp -o test_radar.exe
test_radar.exe
echo %errorlevel%
```

`-Iinclude`는 헤더 탐색 경로이며, `-O0 -g`는 테스트 중 디버깅을 돕는다. 테스트 파일과 일반 `main.cpp`를 한 실행 파일로 동시에 연결하지 않는다.

## 7. 제출된 실행 결과

다음은 사용자가 제공한 실행 로그이다.

```text
[PASS] State transitions
[PASS] Threshold accepts bounds
[PASS] Threshold rejects invalid values
[SCAN] Begin
[SCAN] End
[PASS] Valid scan summary
[SCAN] Begin
[SCAN] End
[SCAN] Begin
[SCAN] End
[PASS] Invalid scan rollback
[SCAN] Begin
[SCAN] End
[SCAN] Begin
[SCAN] End
[PASS] Duplicate scan rollback
[SCAN] Begin
[SCAN] End
[SCAN] Begin
[SCAN] End
[PASS] Timeout rollback
[SCAN] Begin
[SCAN] End
[SCAN] Begin
[SCAN] End
[PASS] Empty scan clears targets
[SCAN] Begin
[SCAN] End
Error: device not running
[PASS] Stopped device rejects scan

Summary: 9 passed, 0 failed
```

**결과:** 9 PASS / 0 FAIL. 종료 코드 `0`은 코드 구조상 모든 검사가 통과했을 때 반환되도록 구현되어 있다. `echo %errorlevel%`의 실제 콘솔 결과는 별도로 제출되지 않았다.

## 8. 테스트의 한계 및 향후 개선

- `TestInvalidRollback()`은 목표물 개수 및 최근접 목표물 ID를 검사하지만, 저장된 모든 목표물의 필드가 변하지 않았는지까지 확인하지는 않는다. 추후 ID별 조회 또는 스냅샷 비교를 추가할 수 있다.
- `TestStoppedScan()`은 빈 저장소의 스캔 거부를 검사한다. 기존 목표물이 존재하는 상태에서 정지한 뒤 데이터 보존을 테스트하면 더 강력하다.
- 추가 경계값 테스트: 거리 0/10000, 신호 0/100, 거리·ID 동률, 신호 임계값 60.
- 테스트는 현재 PC용 C++ 표준 라이브러리 환경을 전제로 한다. MCU에서는 예외 지원, 힙 사용, 테스트 실행 환경을 별도로 검토해야 한다.

## 9. Git 커밋 예시

저장소 루트에서:

```cmd
git add "02_CPP_Basic\52.Unit_Testing"
git commit -m "Day 52: Add automated unit tests for radar monitoring system"
git push origin main
```

---

**Day 52 학습 요약:** 기능이 동작하는지를 눈으로 확인하는 단계에서, 정상·오류·경계 조건을 코드로 반복 검증하는 단계로 확장했다. 특히 예외 발생과 데이터 보존을 별개의 조건으로 검사하는 방법을 연습했다.
