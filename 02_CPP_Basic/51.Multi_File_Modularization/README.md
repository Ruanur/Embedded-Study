# Day 51 — C++ 다중 파일 프로젝트와 모듈화

## 학습 목표

Day 50에 구현한 **Radar Monitoring System**을 헤더 파일과 구현 파일로 분리하고, 여러 번역 단위를 함께 컴파일·링크하는 과정을 학습한다. 내부 동작을 변경하지 않는 리팩터링을 수행하면서 기존 예외 처리, 유효성 검증, 상태 관리 및 마지막 정상 스캔 보존 기능을 유지한다.

## 프로젝트 구조

```text
51.Multi_File_Modularization/
├── include/
│   └── RadarMonitor.hpp   # 외부 인터페이스, 자료형, 클래스 선언
├── src/
│   └── RadarMonitor.cpp   # 멤버 함수 구현, 내부 RAII 클래스
├── main.cpp               # 테스트 시나리오 및 콘솔 출력
└── README.md
```

## 파일별 역할

### `include/RadarMonitor.hpp`
- `DeviceState` (`Idle`, `Running`), `RadarTarget` 정의
- `RadarMonitor`의 공개 인터페이스 선언
- `std::map<int, RadarTarget>`을 이용한 스캔 데이터 보관
- `#pragma once`로 동일 번역 단위 내 헤더 중복 포함 방지

### `src/RadarMonitor.cpp`
- `RadarMonitor::Start()`, `Stop()`, `SetThreshold()` 등 멤버 함수 정의
- 이름 없는 `namespace` 안에 `ScanScope`를 배치해 구현 세부사항 숨김
- `ScanScope`의 생성자·소멸자로 `[SCAN] Begin`/`[SCAN] End` 출력
- 예외 발생 시에도 RAII에 의해 종료 로그 출력
- `ProcessScan()`에서 임시 `std::map`을 구축하고 전체 검사 성공 시 `swap()`으로 반영

### `main.cpp`
- `PrintSummary()`와 `RunScan()`을 통해 기능 및 오류 출력
- 정상 스캔, ID 중복, 타임아웃, 빈 스캔, 정지 상태 스캔 테스트

## 핵심 구현

### 1. 장치 상태 머신
- `Start()`는 `Idle`에서 `Running`으로 변경할 때만 `true` 반환
- `Stop()`은 `Running`에서 `Idle`로 변경할 때만 `true` 반환
- 정지 상태의 스캔은 `std::logic_error("device not running")` 발생

### 2. 임계값 설정

```cpp
void RadarMonitor::SetThreshold(int value)
{
    if (value < 100 || value > 5000)
    {
        throw std::invalid_argument("threshold must be 100..5000 mm");
    }
    thresholdMm_ = value;
}
```

허용 범위는 **100~5000mm(양 끝 포함)**이며, 검증 후에만 멤버 변수를 갱신한다. 리팩터링 과정에서 갱신 대입문 누락을 발견해 수정했다.

### 3. 스캔 전체 검증 후 교체

1. 장치가 `Running` 상태인지 확인
2. UART 타임아웃이면 `std::runtime_error("UART timeout")` 발생
3. `nextTargets` 임시 맵 생성
4. 거리 **0~10000mm**, 신호 세기 **0~100** 범위 검사
5. `emplace()`의 `.second`로 같은 스캔 내 중복 ID 검사
6. 모든 목표물이 통과했을 때만 `targets_.swap(nextTargets)` 실행

잘못된 데이터 또는 중복 ID 때문에 예외가 발생하면 `swap()`이 실행되지 않아 이전의 정상 스캔 데이터가 보존된다. 정상적인 빈 스캔은 이전 데이터를 빈 목록으로 교체한다.

### 4. 목표물 조회
- `CountValid()`는 `std::count_if()`로 **임계 거리 이하 && 신호 세기 60 이상**인 목표물 수를 계산
- `NearestValid()`는 `std::optional<RadarTarget>`을 사용해 유효한 목표물이 없는 상태를 표현
- 거리가 같으면 **ID가 작은 목표물** 우선

## 빌드 및 실행 (Windows CMD, MSYS2 UCRT64 g++)

프로젝트 폴더(`51.Multi_File_Modularization`)에서 실행:

```cmd
g++ -Wall -Wextra -Wpedantic -std=c++17 -O2 -Iinclude main.cpp src\RadarMonitor.cpp -o main.exe
main.exe
```

`-Iinclude`는 헤더 검색 경로를 추가한다. `main.cpp`와 `src\RadarMonitor.cpp`를 모두 빌드에 포함해야 한다. `RadarMonitor.cpp`를 생략하면 선언만 있고 정의를 링킹하지 않아 `undefined reference` 오류가 발생할 수 있다.

## 실행 결과 (제출된 기존 테스트 로그)

```text
[Device]
Start: OK

[Scan 1: Valid]
[SCAN] Begin
[SCAN] End
Targets: 4
Valid: 2
Nearest: ID=104 Distance=900 mm

[Scan 2: Duplicate]
[SCAN] Begin
[SCAN] End
[ERROR] duplicate target id
Targets: 4
Valid: 2
Nearest: ID=104 Distance=900 mm

[Scan 3: Timeout]
[SCAN] Begin
[SCAN] End
[ERROR] UART timeout
Targets: 4
Valid: 2
Nearest: ID=104 Distance=900 mm

[Scan 4: Empty]
[SCAN] Begin
[SCAN] End
Targets: 0
Valid: 0
Nearest: NONE

[Stop]
Stop: OK

[Scan 5: Stopped]
[SCAN] Begin
[SCAN] End
[ERROR] device not running
Targets: 0
Valid: 0
Nearest: NONE
```

위 로그는 **임계값 갱신문을 추가하기 전** 사용자가 제출한 기능 테스트 출력이다. 갱신문 수정 후 별도의 `SetThreshold(2500)` 테스트 결과는 아직 제출되지 않았다.

## 추가 확인 사항

리팩터링 중 `SetThreshold()`에서 멤버 변수 갱신이 누락되었으나 수정했다. 다음 테스트로 초기값과 다른 임계값을 설정했을 때의 결과를 확인한다.

```cpp
monitor.SetThreshold(2500);
std::cout << "Threshold Test: " << monitor.Threshold() << " mm\n";
monitor.SetThreshold(3000); // 이후 테스트의 기존 조건 복원
```

기대 출력: `Threshold Test: 2500 mm`

불필요해진 `(void)scan;`, `(void)timeout;`와 완료된 TODO 주석은 선택적으로 삭제할 수 있다.

## 학습 정리

- 함수 **선언**과 **정의**의 차이, `RadarMonitor::` 범위 지정 연산자를 이해했다.
- `.hpp`의 인터페이스와 `.cpp`의 구현을 분리했다.
- 개별 컴파일 단위와 링커의 역할을 이해했다.
- RAII와 예외 처리로 오류 경로에서도 정리 동작을 유지했다.
- 임시 맵과 `swap()`을 사용해 부분 갱신을 방지했다.
- 리팩터링 이후에도 기능 회귀 테스트가 필요함을 확인했다.

## Git 커밋 예시

```cmd
git add "02_CPP_Basic\51.Multi_File_Modularization"
git commit -m "Day 51: Refactor radar monitoring system into multiple C++ modules"
git push origin main
```

> Git 명령어는 `Embedded-Study` 저장소 루트에서 실행한다.
