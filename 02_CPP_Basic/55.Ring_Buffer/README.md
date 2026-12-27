# Day 55 — Fixed-Size UART Ring Buffer

## 1. 학습 목표

Day 54의 `std::vector` 기반 UART 스트림 파서에 이어, 이번에는 **고정 크기 링 버퍼(Circular Buffer)**를 C++17로 구현했다.

- 동적 메모리 할당 없이 바이트를 저장한다.
- `head_`, `tail_`, `count_`로 FIFO 읽기·쓰기 상태를 관리한다.
- 배열 끝에서 인덱스를 처음으로 순환시킨다.
- 버퍼가 가득 차면 새 쓰기를 거부하고, 비어 있으면 `std::nullopt`를 반환한다.
- 8개의 자동 테스트로 정상 동작, 경계 상황, 인덱스 순환을 확인한다.

## 2. 프로젝트 구조

```text
02_CPP_Basic/
└── 55.Ring_Buffer/
    ├── include/
    │   └── RingBuffer.hpp
    ├── src/
    │   └── RingBuffer.cpp
    ├── tests/
    │   └── test_ring_buffer.cpp
    └── README.md
```

## 3. 설계

### 내부 데이터

| 멤버 | 역할 |
| --- | --- |
| `std::array<std::uint8_t, kCapacity> data_` | 고정 크기 바이트 저장소 |
| `kCapacity = 8` | 버퍼 용량 (바이트) |
| `head_` | 다음에 읽을 위치 |
| `tail_` | 다음에 쓸 위치 |
| `count_` | 현재 저장된 바이트 개수 |

인덱스는 `(index + 1) % kCapacity`로 순환한다. `head_ == tail_`인 경우에도 `count_`를 사용하여 빈 상태(`count_ == 0`)와 가득 찬 상태(`count_ == kCapacity`)를 구별한다.

### 공개 API

| 함수 | 동작 |
| --- | --- |
| `bool Push(std::uint8_t value)` | 빈 공간에 1바이트를 저장하면 `true`, 가득 차면 `false` |
| `std::optional<std::uint8_t> Pop()` | 가장 오래된 바이트 반환, 비어 있으면 `std::nullopt` |
| `std::size_t Size() const` | 저장된 바이트 수 반환 |
| `std::size_t Capacity() const` | 최대 용량 반환 |
| `bool IsEmpty() const` | `count_ == 0` 확인 |
| `bool IsFull() const` | `count_ == kCapacity` 확인 |
| `void Clear()` | 논리적 상태 초기화 |

### Push() 처리 순서

1. `IsFull()`이면 `false` 반환한다.
2. `data_[tail_] = value`로 바이트를 저장한다.
3. `tail_ = (tail_ + 1) % kCapacity`로 쓰기 위치를 이동한다.
4. `count_`를 증가시키고 `true`를 반환한다.

### Pop() 처리 순서

1. `IsEmpty()`이면 `std::nullopt`를 반환한다.
2. `data_[head_]` 값을 지역 변수에 **먼저 저장**한다.
3. `head_ = (head_ + 1) % kCapacity`로 읽기 위치를 이동한다.
4. `count_`를 감소시키고 저장한 바이트를 반환한다.

`0x00`도 유효한 데이터이므로, 빈 상태를 `0`이 아니라 `std::nullopt`로 표시한다.

## 4. 테스트

사용자가 제출한 실제 실행 결과:

```text
[PASS] Initial state
[PASS] Single byte push/pop
[PASS] FIFO order
[PASS] Full buffer rejects overflow
[PASS] Index wraparound
[PASS] Clear and reuse
[PASS] Zero byte is valid data
[PASS] Repeated push/pop cycles

Summary: 8 passed, 0 failed
```

| 테스트 | 검증 내용 |
| --- | --- |
| Initial state | 초기 버퍼는 비어 있으며 용량은 8바이트 |
| Single byte push/pop | 단일 바이트 저장·읽기 |
| FIFO order | 먼저 입력한 데이터를 먼저 반환 |
| Full buffer rejects overflow | 최대 8바이트 저장, 초과 쓰기 거부 및 기존 데이터 보존 |
| Index wraparound | 배열 끝을 지나 인덱스 0부터 공간 재사용 |
| Clear and reuse | 상태 초기화 후 정상 재사용 |
| Zero byte is valid data | `0x00`과 빈 상태의 구분 |
| Repeated push/pop cycles | 반복적인 쓰기·읽기의 일관성 |

**결과: 8개 테스트 통과, 0개 실패.**

## 5. 컴파일 및 실행 (Windows CMD)

`02_CPP_Basic\55.Ring_Buffer` 폴더에서 실행한다.

```cmd
g++ -Wall -Wextra -Wpedantic -std=c++17 -O0 -g -Iinclude tests\test_ring_buffer.cpp src\RingBuffer.cpp -o test_ring.exe
test_ring.exe
echo %errorlevel%
```

정상 종료 시 `%errorlevel%`은 `0`이다.

## 6. 구현 과정에서 수정한 오류

초기 `Pop()` 구현에서는 다음 표현식을 사용했었다.

```cpp
data_[head_];
return std::nullopt;
```

이렇게 하면 값을 실제로 보관하거나 반환하지 못한다. 아래와 같이 **현재 값을 먼저 복사한 뒤** 인덱스를 이동하도록 수정했다.

```cpp
std::uint8_t value = data_[head_];
head_ = (head_ + 1) % kCapacity;
--count_;
return value;
```

## 7. 시간 복잡도 및 한계

- `Push()`, `Pop()`, `Size()`, `Capacity()`, `IsEmpty()`, `IsFull()`, `Clear()`는 모두 **O(1)** 이다.
- 내부 저장소는 `std::array`로 고정되어 있어 버퍼 저장 과정에서 동적 메모리를 할당하지 않는다.
- 가득 찬 상태에서 쓰기는 **덮어쓰지 않고 실패**한다. 실장 시 호출자는 `false`를 확인하고 오버플로우를 기록하거나 복구해야 한다.
- `Clear()`는 논리적 초기화이며 기존 메모리를 보안 목적으로 삭제하지 않는다.
- 현재 구현은 **단일 실행 흐름용**으로, UART 인터럽트·DMA·RTOS 작업 간 동시 접근에는 별도의 동기화 또는 검증된 SPSC 설계가 필요하다.
- 다음 단계에서는 수신 버퍼와 UART 패킷 파서의 연결을 고려할 수 있다.

## 8. Git 커밋

프로젝트 루트에서 실행:

```cmd
git status
git add "02_CPP_Basic\55.Ring_Buffer"
git commit -m "Day 55: Implement fixed-size UART ring buffer"
git push origin main
```

다른 장치에서도 동일한 저장소를 사용한다면 작업 전 `git status`를 확인하고 깨끗한 작업 트리에서 `git pull --ff-only origin main`으로 동기화한다.

## 9. 복습 질문

1. `head_ == tail_`인 상황에서 `count_`가 필요한 이유는 무엇인가?
2. 링 버퍼에서 `% kCapacity`를 사용하는 이유는 무엇인가?
3. `Pop()`에서 값을 복사하기 전에 `head_`를 이동시키면 어떤 문제가 생길 수 있는가?
4. 버퍼가 가득 찼을 때 데이터를 거부하는 정책의 장단점은 무엇인가?
5. `std::optional<std::uint8_t>`가 `0x00` 데이터와 빈 버퍼를 어떻게 구별하는가?
6. 인터럽트에서 쓰고 메인 루프에서 읽는 경우 왜 추가적인 동시성 설계가 필요한가?
