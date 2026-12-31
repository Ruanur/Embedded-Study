# Day 56 — UART Rx Pipeline 통합

## 1. 학습 목표

Day 54의 `UartStreamParser`와 Day 55의 `RingBuffer`를 조합하여, UART로 수신한 바이트를 임시 저장하고 완성된 레이더 목표물 패킷으로 변환하는 파이프라인을 구현한다.

- `ReceiveByte()`와 `Process()`를 분리한다.
- 고정 크기 링 버퍼를 통한 FIFO 수신 데이터를 처리한다.
- 분할 수신과 연속 패킷을 처리한다.
- 오버플로우 시 저장 실패를 기록한다.
- 수신 상태를 조회하고 초기화한다.

## 2. 프로젝트 구조

```text
02_CPP_Basic/
└── 56.UART_Rx_Pipeline/
    ├── include/
    │   ├── RadarMonitor.hpp
    │   ├── RingBuffer.hpp
    │   ├── UartStreamParser.hpp
    │   └── UartRxPipeline.hpp
    ├── src/
    │   ├── RingBuffer.cpp
    │   ├── UartStreamParser.cpp
    │   └── UartRxPipeline.cpp
    ├── tests/
    │   └── test_uart_rx_pipeline.cpp
    └── README.md
```

`RingBuffer`는 Day 55, `UartStreamParser`와 `RadarTarget` 선언은 Day 54에서 작성한 코드를 재사용한다.

## 3. 데이터 처리 구조

```text
UART 수신 바이트
    │ ReceiveByte(value)
    ▼
RingBuffer (고정 크기 8바이트)
    │ Process(): Pop()을 반복하여 읽기
    ▼
std::vector<std::uint8_t> chunk
    │ parser_.Feed(chunk)
    ▼
UartStreamParser (부분 패킷 보관 및 검증)
    │
    ▼
std::vector<RadarTarget> (완성된 목표물 목록)
```

### 두 버퍼의 차이

| 구분 | 역할 |
| --- | --- |
| 링 버퍼 | 수신 후 아직 `Process()`로 꺼내지 않은 바이트 보관 |
| 파서 내부 버퍼 | 파서에 전달됐지만 아직 완성되지 않은 패킷 바이트 보관 |

예를 들어 `AA 07 04`를 수신하고 `Process()`를 호출하면 링 버퍼는 비지만 파서는 3바이트를 보관한다. 이어서 `B0 50`을 수신한 뒤 다시 `Process()`를 호출하면 완성된 목표물 한 개가 반환된다.

## 4. UART 패킷 규격

이번 교육용 프로토콜은 고정 길이 5바이트다.

| 위치 | 필드 | 설명 |
| --- | --- | --- |
| 0 | Header | `0xAA` |
| 1 | Target ID | 1바이트 ID |
| 2 | Distance High | 거리 상위 바이트 |
| 3 | Distance Low | 거리 하위 바이트 |
| 4 | Signal | 신호 세기 |

예시: `{0xAA, 7, 0x04, 0xB0, 80}` → ID 7, 거리 1200mm, 신호 세기 80.

- 거리 계산: `(high << 8) | low` (Big-endian)
- 유효 거리: 0~10000mm (양 끝 포함)
- 유효 신호: 0~100 (양 끝 포함)
- 잘못된 Header나 데이터는 파서가 다음 Header를 탐색하며 복구를 시도한다.

## 5. UartRxPipeline API

| 함수 | 구현 내용 |
| --- | --- |
| `bool ReceiveByte(std::uint8_t value)` | `rxBuffer_.Push(value)` 결과를 반환. 저장 실패 시 `droppedBytes_` 증가 |
| `std::vector<RadarTarget> Process()` | 링 버퍼의 바이트를 전부 꺼내 `chunk`에 넣고 `parser_.Feed(chunk)` 결과 반환 |
| `std::size_t BufferedBytes() const` | `rxBuffer_.Size()` 반환 |
| `std::size_t PendingParserBytes() const` | `parser_.PendingBytes()` 반환 |
| `std::size_t DroppedBytes() const` | 누적된 저장 실패 바이트 수 반환 |
| `void Reset()` | 링 버퍼, 파서 및 손실 카운터 초기화 |

### 핵심 구현

```cpp
bool UartRxPipeline::ReceiveByte(std::uint8_t value)
{
    bool success = rxBuffer_.Push(value);
    if (success)
    {
        return true;
    }

    droppedBytes_++;
    return false;
}

std::vector<RadarTarget> UartRxPipeline::Process()
{
    std::vector<std::uint8_t> chunk;

    while (!rxBuffer_.IsEmpty())
    {
        auto value = rxBuffer_.Pop();
        if (value.has_value())
        {
            chunk.push_back(*value);
        }
    }

    return parser_.Feed(chunk);
}
```

`std::optional<std::uint8_t>`의 `has_value()`를 확인함으로써 `0x00` 값과 빈 버퍼를 구분한다.

## 6. 통합 테스트

사용자가 제출한 실제 실행 결과 기준으로 9개 테스트 모두 PASS.

| 테스트 | 검증 목적 | 결과 |
| --- | --- | --- |
| Initial state | 초기 수신/파서/손실 상태 | PASS |
| Valid UART packet | 정상 5바이트 패킷 파싱 | PASS |
| Fragmented packet | 두 차례 나뉜 수신 데이터 결합 | PASS |
| Multiple packets across drains | 8바이트 처리 후 나머지 2바이트로 다음 패킷 완성 | PASS |
| Noise recovery | 잘못된 선행 바이트 제거 | PASS |
| Invalid packet recovery | 거리 10001mm 거부 후 정상 패킷 처리 | PASS |
| Buffer overflow and recovery | 용량 초과 2바이트 거부 및 `DroppedBytes()==2` 확인 | PASS |
| Zero values are valid | ID/거리/신호가 0인 정상 패킷 수용 | PASS |
| Reset clears receive state | 링 버퍼·파서·손실 카운터 초기화 | PASS |

```text
[PASS] Initial state
[PASS] Valid UART packet
[PASS] Fragmented packet
[PASS] Multiple packets across drains
[PASS] Noise recovery
[PASS] Invalid packet recovery
[PASS] Buffer overflow and recovery
[PASS] Zero values are valid
[PASS] Reset clears receive state

Summary: 9 passed, 0 failed
```

> 위 로그는 사용자가 실제 실행하여 제출한 결과를 기록한 것이다. README 생성 과정에서 프로젝트 소스를 별도로 빌드·재실행하지는 않았다.

## 7. 빌드 및 실행 (Windows 11 CMD)

프로젝트의 `02_CPP_Basic\56.UART_Rx_Pipeline` 폴더에서 실행한다.

```cmd
g++ -Wall -Wextra -Wpedantic -std=c++17 -O0 -g -Iinclude tests\test_uart_rx_pipeline.cpp src\UartRxPipeline.cpp src\RingBuffer.cpp src\UartStreamParser.cpp -o test_pipeline.exe

test_pipeline.exe

echo %errorlevel%
```

테스트가 전부 통과하면 마지막 요약은 `Summary: 9 passed, 0 failed`이고, 정상 종료 코드 예상값은 `0`이다.

## 8. 설계상 제약과 향후 개선점

1. **동적 메모리:** `RingBuffer` 자체는 고정 크기이지만 `Process()`의 `chunk`와 `UartStreamParser`는 `std::vector`를 사용한다. 파이프라인 전체가 동적 메모리 할당을 배제하는 것은 아니다.
2. **예외 안전성:** `Process()`는 링 버퍼의 데이터를 제거한 다음 벡터에 추가한다. 메모리 할당이나 파싱 중 예외가 발생할 경우 이미 제거된 데이터는 복구되지 않을 수 있다.
3. **오버플로우 정책:** 저장 실패는 `DroppedBytes()`로 관찰할 수 있지만, 패킷 경계가 손상되었을 때의 복구까지 보장하지 않는다. 현재 테스트의 오버플로우 입력은 잡음 바이트다.
4. **인터럽트 동시성:** 현재 링 버퍼는 단일 실행 흐름에 적합하다. UART ISR(생산자)과 메인 루프(소비자)에서 공유할 때는 동시성, 원자성 및 메모리 접근 규칙을 별도로 검토해야 한다.
5. **프로토콜 신뢰성:** 실제 시스템에서는 수신 타임아웃, 길이 검증, 체크섬 또는 CRC, 버퍼 용량 및 오류 처리 정책이 추가로 필요할 수 있다.

## 9. Git 업로드

저장소 최상위 폴더에서:

```cmd
git status
git add "02_CPP_Basic\56.UART_Rx_Pipeline"
git commit -m "Day 56: Integrate UART ring buffer and stream parser"
git push origin main
```

다른 컴퓨터와 작업을 번갈아 진행한다면, 작업 시작 시 `git status`와 `git pull --ff-only origin main`으로 동기화 상태를 확인한다.

## 10. 복습 질문

1. 링 버퍼와 스트림 파서가 서로 다른 버퍼를 관리하는 이유는?
2. `ReceiveByte()`와 `Process()`를 분리한 이유는?
3. 링 버퍼 오버플로우를 기록만 할 때 남는 위험은?
4. `0x00`과 `std::nullopt`를 구분해야 하는 이유는?
5. 고정 크기 링 버퍼를 사용했는데도 파이프라인에서 동적 메모리가 발생할 수 있는 이유는?
6. 인터럽트와 메인 루프에서 링 버퍼를 공유할 때 무엇을 추가로 설계해야 하는가?

---

**Day 56 결과:** 필수 코드 검토 완료, 사용자 제공 테스트 9개 모두 PASS.
