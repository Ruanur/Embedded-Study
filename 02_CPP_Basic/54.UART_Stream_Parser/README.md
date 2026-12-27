# Day 54 — UART Stream Parser: 부분 수신과 패킷 재동기화

## 1. 학습 목표

Day 53에서는 UART에서 완성된 **5바이트 패킷**을 한 번에 받는 상황을 가정했다. Day 54에서는 UART가 바이트 스트림이라는 점을 고려해, 데이터가 여러 번에 나뉘어 오거나 여러 패킷이 붙어서 오는 상황을 처리하는 **상태를 유지하는 스트림 파서**를 구현한다.

핵심 학습 내용:
- `std::vector<std::uint8_t>`를 활용한 수신 버퍼 누적
- 부분 수신 시 데이터 보관과 다음 `Feed()` 호출에서 이어서 처리
- 연속으로 도착한 여러 패킷 추출
- 잘못된 헤더 및 유효하지 않은 데이터에 대한 재동기화
- 정상 범위의 **경계값**을 포함한 자동 테스트

## 2. 디렉터리 구조

```text
02_CPP_Basic/
└── 54.UART_Stream_Parser/
    ├── include/
    │   ├── RadarMonitor.hpp       # 이전 회차의 RadarTarget 정의 재사용
    │   └── UartStreamParser.hpp
    ├── src/
    │   └── UartStreamParser.cpp
    ├── tests/
    │   └── test_uart_stream.cpp
    └── README.md
```

`RadarMonitor.hpp`는 Day 53에서 복사해 `RadarTarget` 구조체 정의를 재사용한다. 이번 테스트는 `RadarMonitor`의 동작을 호출하지 않으므로 `RadarMonitor.cpp`를 별도로 링크하지 않는다.

## 3. UART 패킷 구조

학습용 프로토콜은 **고정 길이 5바이트**, **Big-endian 거리값**을 사용한다.

| 인덱스 | 필드 | 설명 |
|---|---|---|
| 0 | Header | `0xAA` |
| 1 | ID | 목표물 ID, 1바이트 |
| 2 | Distance High | 거리 상위 바이트 |
| 3 | Distance Low | 거리 하위 바이트 |
| 4 | Signal | 신호 세기 |

예시: `{0xAA, 7, 0x04, 0xB0, 80}` → ID **7**, 거리 **1200 mm**, 신호 **80**.

거리 복원 방식:

```cpp
int distance =
    (static_cast<int>(buffer_[2]) << 8) |
    static_cast<int>(buffer_[3]);
```

프로토콜에서 인정하는 범위는 다음과 같다.

- 거리: **0~10000 mm** (0과 10000 포함)
- 신호: **0~100** (0과 100 포함)

검증 조건은 `distance < 0 || distance > 10000 || signal < 0 || signal > 100`이다. 현재 두 필드는 부호 없는 바이트로부터 계산되므로 음수는 나오지 않지만, 허용 범위를 코드에 명확히 표현한다.

## 4. `UartStreamParser` 구조와 동작

### 공개 인터페이스

```cpp
class UartStreamParser
{
private:
    std::vector<std::uint8_t> buffer_;

public:
    std::vector<RadarTarget> Feed(
        const std::vector<std::uint8_t>& chunk
    );

    std::size_t PendingBytes() const;
    void Reset();
};
```

- **`Feed(chunk)`**: 새 바이트를 버퍼에 추가한 뒤 완성된 정상 패킷을 모두 해석하여 반환한다.
- **`PendingBytes()`**: 아직 처리하지 못해 버퍼에 남아 있는 바이트 수를 반환한다.
- **`Reset()`**: 수신 버퍼를 비운다. 일부만 도착한 패킷도 폐기된다.

### 파싱 순서

1. `buffer_.insert(buffer_.end(), chunk.begin(), chunk.end())`로 데이터를 누적한다.
2. 버퍼가 비어 있지 않은 동안 반복한다.
3. 첫 바이트가 `0xAA`가 아니면 해당 바이트를 삭제하고 `continue`한다.
4. 헤더가 맞지만 5바이트 미만이면 데이터를 **보존**하고 `break`한다.
5. 5바이트가 모이면 ID·거리·신호를 추출한다.
6. 거리 또는 신호가 범위를 벗어나면 **헤더 1바이트만 제거**하고 다시 헤더를 탐색한다.
7. 정상 패킷이면 `RadarTarget`을 결과 벡터에 추가하고, 사용한 **5바이트를 제거**한다.
8. 버퍼에 데이터가 남아 있으면 반복하여 후속 패킷까지 처리한다.

> `buffer_[4]` 등 인덱스 접근은 반드시 `buffer_.size() >= 5` 확인 후 실행해야 한다. 길이 검사 없이 접근하면 정의되지 않은 동작(Undefined Behavior)이 발생할 수 있다.

### 부분 수신 예시

```cpp
UartStreamParser parser;
auto first  = parser.Feed({0xAA, 7, 0x04}); // 반환 0개, 대기 3바이트
auto second = parser.Feed({0xB0, 80});      // 반환 1개, 대기 0바이트
```

### 연속 수신 예시

```cpp
auto targets = parser.Feed({
    0xAA, 7, 0x04, 0xB0, 80,
    0xAA, 8, 0x02, 0x58, 90
});
// targets.size() == 2
```

## 5. 테스트 결과

사용자가 제출한 Day 54 검증 결과에서 기존 **7개 테스트는 전부 `[PASS]`**였으며, 이후 잘못된 경계값 비교(`<=`, `>=`)를 수정하고 **추가 경계값 테스트도 통과했다고 보고**했다.

| 번호 | 테스트 | 확인 내용 | 결과 |
|---|---|---|---|
| 1 | Fragmented packet | 3+2바이트로 나뉜 패킷 결합 | PASS |
| 2 | Concatenated packets | 10바이트에서 패킷 2개 추출 | PASS |
| 3 | Noise recovery | 선행 잡음 제거 후 정상 파싱 | PASS |
| 4 | Invalid distance recovery | 거리 10001 mm 거부 후 후속 패킷 처리 | PASS |
| 5 | Invalid signal recovery | 신호 101 거부 후 후속 패킷 처리 | PASS |
| 6 | Reset partial packet | 부분 수신 상태 초기화 | PASS |
| 7 | Empty chunk preserves buffer | 빈 입력에도 누적 데이터 유지 | PASS |
| 8 | Boundary values accepted | 거리 0/10000, 신호 0/100 허용 | PASS (사용자 확인) |

**최종 결과: 8 tests passed (사용자 보고 기준).**

### 경계값 관련 버그 수정 이력

초기 조건문:

```cpp
if ((distance <= 0 || distance >= 10000) ||
    (signal <= 0 || signal >= 100))
```

이 조건문은 **유효한** 거리 0/10000, 신호 0/100도 거부한다. 다음과 같이 수정했다.

```cpp
if ((distance < 0 || distance > 10000) ||
    (signal < 0 || signal > 100))
```

기존 7개 테스트에서 놓친 버그를 **경계값 테스트** 추가로 검출·방지할 수 있다는 점이 이번 회차의 핵심 교훈이다.

## 6. 빌드 및 실행 (Windows CMD)

프로젝트 디렉터리에서 실행:

```cmd
cd /d "C:\Develop Environment\Embedded-Study\02_CPP_Basic\54.UART_Stream_Parser"

g++ -Wall -Wextra -Wpedantic -std=c++17 -O0 -g -Iinclude tests\test_uart_stream.cpp src\UartStreamParser.cpp -o test_stream.exe

test_stream.exe
echo %errorlevel%
```

테스트에 성공하면 종료 코드는 `0`이다.

예상 요약:

```text
[PASS] Fragmented packet
[PASS] Concatenated packets
[PASS] Noise recovery
[PASS] Invalid distance recovery
[PASS] Invalid signal recovery
[PASS] Reset partial packet
[PASS] Empty chunk preserves buffer
[PASS] Boundary values accepted

Summary: 8 passed, 0 failed
```

## 7. 현재 구현의 한계와 다음 학습 방향

- 고정된 5바이트 구조에 **CRC/체크섬이 없어** 손상된 데이터나 우연한 `0xAA`를 완전히 판별할 수 없다.
- 버퍼 크기 제한이 없어 지속적인 부분 패킷 입력 등에 대한 **메모리 상한 관리**가 필요하다.
- `std::vector::erase()`는 원소를 앞으로 이동시키므로 대량·고속 데이터에서는 비용이 커질 수 있다.
- 현재 파서는 패킷을 모아 반환할 뿐, UART 드라이버나 `RadarMonitor`와의 **통합 처리**는 별도 작업이다.
- 임베디드 환경에서는 고정 크기 **링 버퍼(Ring Buffer)**, 수신 타임아웃, CRC, 오류 통계 등을 확장 대상으로 고려한다.

## 8. Git 커밋

프로젝트 루트에서 작업 내역과 원격 변경을 확인한 후 커밋한다.

```cmd
cd /d "C:\Develop Environment\Embedded-Study"
git status
git add "02_CPP_Basic\54.UART_Stream_Parser"
git commit -m "Day 54: Implement UART stream buffer and partial packet parsing"
git push origin main
```

다른 PC나 GitHub에서 커밋이 진행된 경우, `git status`로 작업 상태를 확인하고 필요하면 `git fetch origin` 및 `git pull --rebase origin main` 등으로 안전하게 동기화한다. **충돌이 발생하면 먼저 해결하며, 강제 push는 피한다.**

## 9. 복습 질문

1. UART 데이터를 정확히 5바이트씩 읽는다고 가정하면 어떤 문제가 생기는가?
2. 부분 수신 상태에서 `Feed()`가 빈 벡터를 반환하는 것은 반드시 오류를 의미하는가?
3. 헤더를 찾을 때 `erase()` 후 `continue`를 사용하는 이유는 무엇인가?
4. `break`로 반복을 종료해도 `buffer_`의 내용이 유지되는 이유는 무엇인가?
5. 정상 패킷 처리 후 5바이트를 제거해야 하는 이유는 무엇인가?
6. 범위 검증에서 `&&`와 `||`, `<`와 `<=`의 차이를 어떻게 구별할 수 있는가?
7. 실제 MCU에서 링 버퍼와 CRC가 유용한 이유는 무엇인가?
