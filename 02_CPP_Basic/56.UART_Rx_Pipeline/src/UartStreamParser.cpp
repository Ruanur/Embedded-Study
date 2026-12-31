
#include "UartStreamParser.hpp"

#include <cstdint>
#include <vector>

std::vector<RadarTarget> UartStreamParser::Feed(
    const std::vector<std::uint8_t> &chunk)
{
    std::vector<RadarTarget> completed;

    // TODO 1:
    // chunk의 모든 바이트를
    // buffer_ 끝에 추가
    buffer_.insert(
        buffer_.end(),
        chunk.begin(),
        chunk.end()
    );

    // TODO 2:
    // 버퍼에 데이터가 남아 있는 동안 반복
    //
    // 첫 번째 바이트가 0xAA가 아니라면
    // 해당 바이트 하나를 삭제하고 계속 진행
    while (!buffer_.empty())
    {
        // 1. Header 검사
        if (buffer_[0] != 0xAA)
        {
            buffer_.erase(buffer_.begin());
            continue;
        }

        // TODO 3:
        // Header가 정상이어도
        // 버퍼 크기가 5 미만이라면
        // 삭제하지 말고 반복 종료
        //
        // 다음 Feed() 호출까지 보관

        // 2. 패킷 길이 검사
        if (buffer_.size() < 5)
        {
            break;
        }

        // TODO 4:
        // 5바이트가 모였다면
        // ID, 거리, 신호 세기 추출
        //
        // 거리: 0~10000
        // 신호: 0~100
        //
        // 잘못된 값이라면
        // Header 바이트 하나를 삭제하고
        // 다시 Header 탐색

        int id = static_cast<int>(buffer_[1]);

        int distance = (static_cast<int>(buffer_[2]) << 8) | static_cast<int>(buffer_[3]);

        int signal = static_cast<int>(buffer_[4]);

        if ((distance < 0 || distance > 10000) || (signal < 0 || signal > 100))
        {
            buffer_.erase(buffer_.begin());
            continue;
        }

        // TODO 5:
        // 정상 패킷이면
        // RadarTarget을 completed에 추가
        //
        // 사용한 5바이트를 buffer_에서 삭제
        //
        // 다음 완성 패킷이 존재하는지 반복 검사
        RadarTarget target{id, distance, signal};
        completed.push_back(target);

        buffer_.erase(
            buffer_.begin(),
            buffer_.begin() + 5            
        );
    }
    return completed;
}
