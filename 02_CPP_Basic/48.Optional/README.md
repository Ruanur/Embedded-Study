# Day 48 — `std::optional`을 활용한 레이더 목표물 안전 조회

## 1. 학습 목표

C++17의 `std::optional<T>`로 **값이 존재하는 경우**와 **값이 없는 경우**를 구분하고, 레이더 목표물 조회·선별·평균 계산 과정에서 오류를 안전하게 처리한다.

- `std::optional<T>`와 `std::nullopt` 사용
- `std::map::find()` 결과를 `optional`로 변환
- 거리·신호 조건을 만족하는 목표물 중 최적 후보 선정
- 결과가 없는 경우를 정상적인 수치(예: 0mm)와 구별
- 비어 있는 컨테이너에서 평균 계산 방지

## 2. 개발 환경

- 언어: C++17
- 컴파일러: GCC/G++ (MSYS2 UCRT64)
- 운영체제: Windows 11
- 주요 헤더: `<iostream>`, `<map>`, `<optional>`, `<cstddef>`, `<iomanip>`

## 3. 프로젝트 개요

`TargetRegistry` 클래스는 목표물 ID를 키로 하는 `std::map<int, RadarTarget>`을 관리한다.

```cpp
struct RadarTarget
{
    int id;
    int distance_mm;
    int signal_strength;
};
```

초기 목표물 데이터:

| ID | 거리 (mm) | 신호 세기 |
|---:|---:|---:|
| 101 | 4200 | 75 |
| 102 | 1500 | 40 |
| 103 | 2600 | 85 |
| 104 | 900 | 70 |
| 105 | 1500 | 90 |

> 거리 3000mm 이하, 신호 세기 60 이상이라는 기준은 학습용 가상 조건이다.

## 4. 주요 구현 함수

### `Add(const RadarTarget& target)`

```cpp
return targets_.emplace(target.id, target).second;
```

동일 ID를 중복 등록하지 않으며, 삽입 성공 시 `true`, 실패 시 `false`를 반환한다.

### `FindById(int id) const`

반환형: `std::optional<RadarTarget>`

1. `targets_.find(id)`로 ID 검색
2. 검색 결과가 `end()`라면 `std::nullopt` 반환
3. 검색에 성공하면 `it->second`를 값으로 반환

`RadarTarget& output` 같은 별도 출력 매개변수가 필요하지 않다. 반환된 목표물은 원본 객체의 복사본이다.

### `FindNearestValid(int maxDistanceMm, int minSignal) const`

반환형: `std::optional<RadarTarget>`

1. 거리 `<= maxDistanceMm` 및 신호 세기 `>= minSignal` 조건으로 유효성 검사
2. 최초 유효 목표물을 후보(`nearest`)로 저장
3. 더 가까운 목표물이 발견되면 후보 교체
4. 거리가 같으면 ID가 더 작은 목표물을 우선
5. 유효 목표물이 전혀 없다면 `std::nullopt` 반환

핵심 비교식:

```cpp
if (!nearest ||
    nearest->distance_mm > target.distance_mm ||
    (nearest->distance_mm == target.distance_mm &&
     target.id < nearest->id))
{
    nearest = target;
}
```

`||`의 단락 평가 덕분에 `nearest`가 비어 있을 때는 이후의 `nearest->...` 표현식을 실행하지 않는다.

### `GetAverageDistance() const`

반환형: `std::optional<double>`

1. Registry가 비었다면 `std::nullopt` 반환
2. `std::map`을 순회해 각 목표물의 `distance_mm`을 `double` 변수에 누적
3. 누적 거리를 `targets_.size()`로 나누어 평균 반환

```cpp
double sum = 0.0;
for (const auto& [id, target] : targets_)
{
    sum += target.distance_mm;
}
return sum / targets_.size();
```

`std::map`의 원소는 키와 값의 쌍이므로 단순히 `std::accumulate(begin, end, 0.0)`로 합산할 수 없다. 본 실습에서는 반복문으로 필요한 거리 필드만 누적했다.

## 5. 테스트 및 결과

제출한 `main()` 코드로 확인한 사례:

| 테스트 | 기대 결과 | 확인 결과 |
|---|---|---|
| ID 102 조회 | 거리 1500mm | 일치 |
| ID 999 조회 | `NOT FOUND` | 일치 |
| 거리 3000mm 이하, 신호 60 이상 중 가장 가까운 목표물 | ID 104, 900mm | 일치 |
| 신호 95 이상 목표물 조회 | `NONE` | 일치 |
| 전체 목표물 평균 거리 | 2140.00mm | 일치 |
| 비어 있는 Registry 평균 | `UNAVAILABLE` | 일치 |

사용자가 제출한 실행 출력:

```text
[Find By ID]
ID=102 Distance=1500 mm
[SEARCH 999] NOT FOUND

[Nearest Valid Target]
ID=104 Distance=900 mm
[SIGNAL >= 95] NONE

[Average Distance]
Average: 2140.00 mm

[Empty Registry]
Average: UNAVAILABLE
```

평균 계산 검산: `(4200 + 1500 + 2600 + 900 + 1500) / 5 = 2140.00`mm.

## 6. 배운 점

- `std::optional`은 실패 상태를 임의의 숫자(`0`, `-1`)로 표현하지 않고 명확하게 구분한다.
- `if (result)` 또는 `result.has_value()`로 존재 여부를 검사한 뒤 `*result`, `result->member`로 값에 접근해야 한다.
- **선별 조건**(거리·신호 기준)과 **우선순위 조건**(가까운 거리, 동률 시 낮은 ID)을 구별해 작성해야 한다.
- `std::map`을 순회할 때 원소는 키·값 쌍이다. 특정 필드를 합산하려면 값을 꺼내야 한다.
- 데이터가 없을 때는 평균을 계산하지 않아 0으로 나누는 상황을 방지한다.

## 7. 추가 검증 과제

- 유효한 목표물이 전혀 없는 경우 `FindNearestValid()`가 `std::nullopt`를 반환하는지 확인
- ID 106, 거리 900mm, 신호 80인 목표물을 추가했을 때 동률 우선순위로 ID 104가 선택되는지 확인
- `FindById()`의 반환 복사본을 수정해도 Registry 내부 원본 데이터는 유지되는지 확인

위 항목은 선택적 추가 테스트이며, 제출된 실행 출력에 포함되어 있지 않다.

## 8. 빌드 및 실행

프로젝트 폴더: `02_CPP_Basic/48.Optional/`

Windows CMD:

```cmd
g++ -Wall -Wextra -Wpedantic -std=c++17 -O2 main.cpp -o main.exe
main.exe
```

## 9. Git 커밋

```cmd
git add main.cpp README.md
git commit -m "Day 48: Implement safe radar target queries using std::optional"
git push origin main
```
