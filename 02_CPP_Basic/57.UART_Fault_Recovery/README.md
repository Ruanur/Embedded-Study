# Day 57 — UART Fault Recovery and Exception Safety

## 학습 목표

Day 56에서 구현한 `UartRxPipeline`(RingBuffer + UartStreamParser)에 **오버플로우 오류 상태 유지(Fault Latching)**, **명시적 복구**, **Strong Exception Guarantee를 고려한 처리 흐름**을 추가한다.

- UART 수신 버퍼가 가득 차면 손상 가능성이 있는 수신 상태를 폐기하고 Fault 상태로 전환한다.
- Fault 상태에서 수신을 거부하고, `Recover()` 호출 전까지 파싱을 중단한다.
- 폐기된 데이터량을 `droppedBytes_`로 추적한다.
- `Process()`에서 복사본에 먼저 변경을 적용하고, 성공한 경우에만 원본 상태를 갱신한다.

## 프로젝트 구조

```text
02_CPP_Basic/
└── 57.UART_Fault_Recovery/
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
    │   └── test_uart_fault_recovery.cpp
    └── README.md
```

`RingBuffer`와 `UartStreamParser`는 이전 회차 구현을 재사용한다. 이번 회차에서는 `UartRxPipeline`을 확장한다.

## 주요 인터페이스

```cpp
bool ReceiveByte(std::uint8_t value);
std::vector<RadarTarget> Process();
std::size_t BufferedBytes() const;
std::size_t PendingParserBytes() const;
std::size_t DroppedBytes() const;
bool IsFaulted() const;
void Recover();
void Reset();
```

`UartRxPipeline`의 멤버에는 `RingBuffer rxBuffer_`, `UartStreamParser parser_`, `std::size_t droppedBytes_ = 0`, `bool faulted_ = false`가 포함된다.

## 구현 내용

### 1. ReceiveByte(): 오버플로우 및 Fault Latching

- 이미 `faulted_ == true`이면 `droppedBytes_`를 1 증가시키고 `false`를 반환한다.
- 정상 상태에서 `rxBuffer_.Push(value)`가 성공하면 `true`를 반환한다.
- `Push()` 실패 시 폐기량을 다음과 같이 누적한다.

```cpp
droppedBytes_ += rxBuffer_.Size() + parser_.PendingBytes() + 1;
```

이후 `rxBuffer_.Clear()`, `parser_.Reset()`으로 미처리 상태를 폐기하고 `faulted_ = true`로 전환한다. 이번 회차의 `droppedBytes_`는 단순한 하드웨어 수신 손실이 아니라 **수신 파이프라인에서 거부하거나 폐기한 바이트 총수**를 의미한다.

### 2. Process(): 복사 후 처리, 성공 시 커밋

```cpp
std::vector<RadarTarget> UartRxPipeline::Process()
{
    if (faulted_)
        return {};

    RingBuffer stagedRx = rxBuffer_;
    UartStreamParser stagedParser = parser_;
    std::vector<std::uint8_t> chunk;

    while (!stagedRx.IsEmpty())
    {
        auto value = stagedRx.Pop();
        if (value.has_value())
            chunk.push_back(*value);
    }

    std::vector<RadarTarget> completed = stagedParser.Feed(chunk);

    rxBuffer_ = std::move(stagedRx);
    parser_ = std::move(stagedParser);
    return completed;
}
```

복사 및 벡터 확장, 파싱이 예외를 발생시키더라도 상태 반영 전까지 원본 `rxBuffer_`와 `parser_`는 변하지 않는다. 현재 구성 요소의 이동 대입이 예외를 발생시키지 않는다는 전제에서 성공 시 커밋 단계까지 포함해 Strong Exception Guarantee를 의도한다. **테스트에서 실제 메모리 할당 실패를 주입하지는 않았다.**

### 3. Recover()와 Reset()

| 함수 | 링 버퍼 초기화 | 파서 초기화 | Fault 해제 | 손실 통계 초기화 |
|---|---|---|---|---|
| `Recover()` | O | O | O | X |
| `Reset()` | O | O | O | O |

## 테스트 결과

사용자가 제출한 실행 결과: **10 passed, 0 failed**.

```text
[PASS] Initial state
[PASS] Valid packet
[PASS] Fragmented packet
[PASS] Capacity boundary
[PASS] Overflow flushes receive buffer
[PASS] Overflow flushes parser state
[PASS] Fault state rejects further bytes
[PASS] Recover resumes reception
[PASS] Reset clears all state
[PASS] Parser recovery across reads

Summary: 10 passed, 0 failed
```

테스트가 다루는 핵심 조건:

1. 초기 상태에서 빈 결과와 정상 상태 확인
2. 5바이트 정상 패킷 처리
3. 나뉘어 수신된 패킷 재조립
4. 링 버퍼 용량(8바이트) 경계
5. 오버플로우 발생 시 미처리 바이트 폐기
6. 파서 미완성 데이터까지 함께 폐기
7. Fault 상태에서 추가 수신 거부
8. Recover 이후 정상 수신 재개 및 통계 유지
9. Reset 이후 전체 상태 초기화
10. 잘못된 패킷 이후 정상 패킷 재탐색

## 컴파일 및 실행 (Windows CMD)

`02_CPP_Basic\57.UART_Fault_Recovery` 폴더에서:

```cmd
g++ -Wall -Wextra -Wpedantic -std=c++17 -O0 -g -Iinclude tests\test_uart_fault_recovery.cpp src\UartRxPipeline.cpp src\RingBuffer.cpp src\UartStreamParser.cpp -o test_fault.exe
test_fault.exe
echo %errorlevel%
```

테스트를 모두 통과하면 마지막 출력은 `Summary: 10 passed, 0 failed`이며 종료 코드는 `0`이다.

## 진행 중 발견하고 수정한 문제

- `faulted_`는 `UartRxPipeline.hpp`에 클래스 멤버로 선언되어야 하며, VS Code IntelliSense의 빨간 밑줄은 실제 컴파일 성공 여부와 구분해서 확인한다.
- Fault 상태에서 `droppedBytes_`만 증가시키면 수신을 계속 시도하게 되므로 즉시 `return false`가 필요하다.
- 오버플로우 시 수신·파서 버퍼를 초기화하기 **전**에 폐기량을 계산해야 한다.
- 반환형이 `std::vector<RadarTarget>`인 `Process()`에서 `return;`은 사용할 수 없고 `return {};` 또는 실제 결과 벡터를 반환해야 한다.
- `Pop()`이 돌려주는 `std::optional<std::uint8_t>`는 `has_value()`로 검사하고 `*value`로 실제 바이트를 추출한다.
- `stagedParser.Feed(chunk)`의 반환값을 `completed`에 저장하고 `return completed;` 해야 정상 목표물이 호출자에게 전달된다.

## 실무 고려사항 및 한계

- 이번 구현은 **단일 실행 흐름**을 가정한다. 실제 UART ISR과 메인 루프에서 버퍼를 공유할 경우 동시성 및 원자성 보장이 필요하다.
- 복사본 기반 처리에서 `std::vector` 동적 할당이 발생할 수 있다. MCU에서는 메모리 용량 및 최악 실행 시간을 고려해 고정 크기 버퍼·할당 제한 방식으로 발전시킬 수 있다.
- 손실 이후 단순히 `Recover()`를 호출한다고 실제 패킷 경계가 항상 복구되는 것은 아니다. 프로토콜에 길이, CRC, 시퀀스 번호, 재동기화 규칙을 추가하는 것이 바람직하다.
- `droppedBytes_`는 `std::size_t`이며 매우 장시간 누적 시 오버플로우 가능성을 별도 정책으로 다룰 수 있다.

## 복습 질문

1. Fault 상태를 유지하고 추가 수신을 거부하는 이유는 무엇인가?
2. `Recover()`가 손실 통계를 지우지 않는 이유는 무엇인가?
3. 수신 버퍼뿐 아니라 파서의 미완성 데이터까지 폐기해야 하는 이유는 무엇인가?
4. 원본 대신 복사본에서 `Pop()` 및 `Feed()`를 실행하는 이유는 무엇인가?
5. 테스트 10개가 성공해도 예외 안전성을 완전히 증명했다고 할 수 없는 이유는 무엇인가?

## Git 커밋

프로젝트 루트에서:

```cmd
git status
git add "02_CPP_Basic\57.UART_Fault_Recovery"
git commit -m "Day 57: Add UART overflow recovery and exception-safe processing"
git push origin main
```
