
#include <iostream>
#include <stdexcept>
#include <vector>

#include "RadarMonitor.hpp"

void PrintSummary(const RadarMonitor &monitor)
{
    std::cout << "Targets: "
              << monitor.Size() << '\n';

    std::cout << "Valid: "
              << monitor.CountValid() << '\n';

    auto nearest = monitor.NearestValid();

    if (nearest)
    {
        std::cout << "Nearest: ID="
                  << nearest->id
                  << " Distance="
                  << nearest->distance_mm
                  << " mm\n";
    }
    else
    {
        std::cout << "Nearest: NONE\n";
    }
}

void RunScan(
    RadarMonitor &monitor,
    const char *title,
    const std::vector<RadarTarget> &scan,
    bool timeout)
{
    std::cout << "\n[" << title << "]\n";

    try
    {
        monitor.ProcessScan(scan, timeout);
    }
    catch (const std::exception &e)
    {
        std::cout << "[ERROR] "
                  << e.what() << '\n';
    }

    PrintSummary(monitor);
}

int main()
{
    RadarMonitor monitor;

    std::cout << "[Device]\n";

    std::cout << "Start: "
              << (monitor.Start() ? "OK" : "FAILED")
              << '\n';

    monitor.SetThreshold(3000);

    // 정상 스캔
    RunScan(
        monitor,
        "Scan 1: Valid",
        {{101, 4200, 75},
         {102, 1500, 40},
         {103, 2600, 85},
         {104, 900, 70}},
        false);

    // ID 중복 테스트
    RunScan(
        monitor,
        "Scan 2: Duplicate",
        {{201, 700, 90},
         {201, 800, 80}},
        false);

    // 통신 타임아웃
    RunScan(
        monitor,
        "Scan 3: Timeout",
        {{301, 500, 95}},
        true);

    // 빈 스캔: 목표물이 없는 정상 상태
    RunScan(
        monitor,
        "Scan 4: Empty",
        {},
        false);

    std::cout << "\n[Stop]\n";
    std::cout << "Stop: "
              << (monitor.Stop() ? "OK" : "FAILED")
              << '\n';

    // 정지 상태에서 스캔 시도
    RunScan(
        monitor,
        "Scan 5: Stopped",
        {{401, 600, 90}},
        false);

    return 0;
}
