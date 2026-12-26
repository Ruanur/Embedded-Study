#include "RadarReceiver.hpp"

#include <cstdint>
#include <stdexcept>
#include <vector>

RadarReceiver::RadarReceiver(
    IUart &uart,
    RadarMonitor &monitor)
    : uart_(uart),
      monitor_(monitor)
{
}

// TODO 1: UART 패킷 수신 및 처리
void RadarReceiver::Poll()
{
    // 1. UART 인터페이스를 통해 패킷 수신
    std::vector<std::uint8_t> packet =
        uart_.ReadPacket();

    // 2. 길이 검증
    // 정확히 5바이트가 아니라면
    // invalid_argument 발생
    //
    // 메시지: "invalid UART packet"
    // 3. Header 검증
    // packet[0]이 0xAA가 아니라면
    // 동일한 예외 발생
    if (packet.size() != 5 || packet[0] != 0xAA)
    {
        throw std::invalid_argument("invalid UART packet");
    }

    // 4. 목표물 ID 추출
    // packet[1]
    int id = static_cast<int>(packet[1]);

    // 5. 거리 계산
    // packet[2]: 상위 바이트
    // packet[3]: 하위 바이트
    //
    // Big-endian 방식으로 변환
    int distance = (static_cast<int>(packet[2]) << 8) | static_cast<int>(packet[3]);

    // 6. 신호 세기 추출
    // packet[4]
    int signal = static_cast<int>(packet[4]);

    // 7. RadarTarget 객체 생성
    RadarTarget target{id, distance, signal};

    // 8. RadarMonitor에 전달
    // monitor_.ProcessScan(..., false);
    monitor_.ProcessScan({target},false);
    // 잘못된 패킷 또는 UART 타임아웃 발생 시
    // 기존 정상 데이터가 변경되지 않아야 함

    (void)packet;
}
