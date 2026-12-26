
#pragma once

#include <cstddef>
#include <map>
#include <optional>
#include <vector>

enum class DeviceState
{
    Idle,
    Running
};

struct RadarTarget
{
    int id;
    int distance_mm;
    int signal_strength;
};

class RadarMonitor
{
private:
    DeviceState state_ = DeviceState::Idle;

    int thresholdMm_ = 3000;
    int minSignal_ = 60;

    std::map<int, RadarTarget> targets_;

public:
    bool Start();
    bool Stop();

    void SetThreshold(int value);
    int Threshold() const;

    void ProcessScan(
        const std::vector<RadarTarget> &scan,
        bool timeout);

    std::size_t CountValid() const;

    std::optional<RadarTarget> NearestValid() const;

    std::size_t Size() const;
};
