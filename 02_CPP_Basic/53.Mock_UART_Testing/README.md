# Day 53 — Mock UART Testing

> **C++17 | 임베디드 SW 학습 | UART 인터페이스 · 의존성 주입 · 하드웨어 없는 자동화 테스트**

## 1. 학습 목표

실제 UART 하드웨어가 없는 PC 환경에서, UART 수신 기능을 인터페이스로 추상화하고 `MockUart`를 이용해 정상 패킷과 오류 상황을 재현한다. Day 51~52의 `RadarMonitor`를 재사용하면서 **UART 수신부와 레이더 데이터 관리부를 분리**하고, 실패 시 마지막 정상 목표물 데이터가 보존되는지 검증한다.

핵심 개념:
- 추상 클래스 및 순수 가상 함수: `IUart::ReadPacket()`
- 가상 소멸자, `override`, 다형성
- 생성자 의존성 주입: `RadarReceiver(IUart&, RadarMonitor&)`
- 고정 길이 바이트 패킷 검증 및 Big-endian 거리 디코딩
- `std::invalid_argument`, `std::runtime_error`, `std::logic_error` 예외 테스트
- Mock 객체를 통한 하드웨어 없는 테스트 및 UART 읽기 횟수 검증
- 정상 데이터 보존(실패 스캔이 기존 모니터 상태를 변경하지 않음)

## 2. 프로젝트 구조

```text
53.Mock_UART_Testing/
├── include/
│   ├── IUart.hpp
│   ├── RadarMonitor.hpp
│   └── RadarReceiver.hpp
├── src/
│   ├── RadarMonitor.cpp
│   └── RadarReceiver.cpp
├── tests/
│   └── test_radar_receiver.cpp
└── README.md
```

| 파일 | 역할 |
| --- | --- |
| `IUart.hpp` | `ReadPacket()` 순수 가상 함수를 제공하는 UART 인터페이스 |
| `RadarReceiver.hpp` | `IUart&`와 `RadarMonitor&`를 사용하는 `RadarReceiver` 선언 |
| `RadarReceiver.cpp` | 패킷 길이·헤더 검사, 거리 디코딩, `RadarMonitor::ProcessScan()` 호출 |
| `RadarMonitor.hpp/.cpp` | 목표물 저장, 유효성 검사, 상태 관리, 기존 데이터 보존 |
| `tests/test_radar_receiver.cpp` | `MockUart`, `TestRunner` 및 6개 자동화 테스트 |

## 3. 시스템 구조

```text
MockUart (테스트에서 패킷/타임아웃 지정)
   │ ReadPacket() — IUart 인터페이스
   ▼
RadarReceiver::Poll()
   ├─ 패킷 길이 검사: 정확히 5바이트
   ├─ Header 검사: 0xAA
   ├─ ID, 거리, 신호 세기 추출
   └─ RadarMonitor::ProcessScan({target}, false)
        ├─ Running 상태 검사
        ├─ 거리·신호 유효성 검사
        └─ 정상 수신 시 새 데이터로 교체
```

`MockUart`는 실제 시리얼 포트를 사용하지 않고 고정 패킷을 반환하거나 `std::runtime_error("UART timeout")`을 발생시킨다. `ReadCount()`로 호출 횟수를 확인한다.

**참고:** 이 과제의 `Poll()`은 **패킷 한 개를 스캔 한 개**로 처리한다. 정상 수신 시 기존 목표물 목록은 새 목표물 하나로 교체된다.

## 4. 학습용 UART 패킷 형식

| 인덱스 | 내용 | 예시 |
| --- | --- | --- |
| 0 | Header | `0xAA` |
| 1 | Target ID | `7` |
| 2 | 거리 상위 바이트 | `0x04` |
| 3 | 거리 하위 바이트 | `0xB0` |
| 4 | 신호 세기 | `80` |

예시 패킷:

```cpp
{0xAA, 7, 0x04, 0xB0, 80}
```

거리 계산(Big-endian):

```cpp
int distance =
    (static_cast<int>(packet[2]) << 8) |
    static_cast<int>(packet[3]);
// (4 * 256) + 176 = 1200 mm
```

패킷 길이는 정확히 5바이트, 헤더는 `0xAA`여야 한다. 레이더 모니터에 전달된 목표물은 거리 **0~10000mm**, 신호 **0~100**을 만족해야 한다.

## 5. 테스트 구성과 결과

아래는 **사용자가 제출한 실제 테스트 로그**를 바탕으로 정리한 결과이다.

| 테스트 함수 | 검증 내용 | 결과 |
| --- | --- | --- |
| `TestValidPacket` | 정상 패킷 ID 7·1200mm·신호 80 및 UART 1회 읽기 | PASS |
| `TestInvalidHeader` | 잘못된 Header 거부, 기존 ID 7 보존 | PASS |
| `TestShortPacket` | 3바이트 패킷 거부, 데이터 없음, UART 1회 읽기 | PASS |
| `TestTimeoutRollback` | 타임아웃 예외와 기존 ID 7·1200mm 보존, UART 2회 읽기 | PASS |
| `TestInvalidDataRollback` | 거리 10001mm / 신호 101 거부, 기존 데이터 보존 | PASS |
| `TestStoppedMonitor` | Idle 상태에서 수신 시 `device not running` 예외 | PASS |

### 제출된 실행 로그

```text
[SCAN] Begin
[SCAN] End
[PASS] Valid UART packet
[SCAN] Begin
[SCAN] End
invalid UART packet
[PASS] Invalid header rollback
[PASS] Short packet rejected
[SCAN] Begin
[SCAN] End
[PASS] Timeout rollback
[SCAN] Begin
[SCAN] End
[SCAN] Begin
[SCAN] End
[SCAN] Begin
[SCAN] End
[PASS] Invalid target data rollback
[SCAN] Begin
[SCAN] End
[PASS] Stopped monitor rejects packet

Summary: 6 passed, 0 failed
```

`invalid UART packet` 출력은 현재 `TestInvalidHeader()`의 `std::cerr`에서 발생한다. 표준 출력과 표준 오류의 표시 순서는 실행 환경에 따라 달라질 수 있다.

## 6. 빌드 및 실행 (Windows 11 / CMD / MSYS2 g++)

프로젝트의 `53.Mock_UART_Testing` 폴더에서 실행:

```cmd
g++ -Wall -Wextra -Wpedantic -std=c++17 -O0 -g -Iinclude tests\test_radar_receiver.cpp src\RadarReceiver.cpp src\RadarMonitor.cpp -o test_uart.exe

test_uart.exe

echo %errorlevel%
```

테스트 코드에서는 실패 시 `1`, 모두 성공하면 `0`을 반환하도록 구현했다. 제출 로그는 `6 passed, 0 failed`이며, `echo %errorlevel%`의 실제 출력은 별도로 제출되지 않았다.

## 7. 오류 처리와 데이터 일관성

- **잘못된 Header / 짧은 패킷:** `RadarReceiver`에서 `std::invalid_argument("invalid UART packet")` 발생. 모니터의 스캔 갱신 호출 전 차단.
- **UART 타임아웃:** `MockUart::ReadPacket()`에서 `std::runtime_error("UART timeout")` 발생. 기존 모니터 데이터 유지.
- **거리 / 신호 범위 오류:** 정상 형식 패킷을 `RadarMonitor`가 거부하며 `std::invalid_argument("invalid target data")` 발생. 기존 정상 데이터 유지.
- **정지 상태:** `RadarMonitor`가 `std::logic_error("device not running")` 발생. 데이터 저장 없음.

## 8. 선택적 개선 과제

1. `TestInvalidHeader()`에서도 `std::string(e.what()) == "invalid UART packet"`으로 메시지까지 검증하기.
2. 오류 후 기존 목표물의 ID뿐 아니라 거리 및 신호 세기를 모두 비교하기.
3. 패킷 ID·거리의 경계값(0, 10000mm)과 잘못된 Header/패킷 길이의 다양한 경우 추가하기.
4. 실제 하드웨어 연결 시 UART 드라이버 구현을 `IUart`에 연결하고, 타임아웃·프레이밍·부분 수신 등 하드웨어 특유의 오류 처리 추가하기.

## 9. 학습 정리

이번 회차에서는 **인터페이스 기반 설계와 의존성 주입**을 통해 실제 UART 장치가 없어도 데이터 수신과 오류 상황을 테스트했다. 6개 테스트가 모두 통과했으며, 특히 오류가 발생해도 마지막 정상 목표물 정보가 변경되지 않는지 확인했다. 다만 Mock 테스트 통과만으로 실제 UART 하드웨어의 통신 동작까지 검증된 것은 아니다.

**Git 커밋 메시지 예시**

```text
Day 53: Implement mock UART interface and radar receiver tests
```
