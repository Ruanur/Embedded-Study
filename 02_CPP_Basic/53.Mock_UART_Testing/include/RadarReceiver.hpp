#pragma once

#include "IUart.hpp"
#include "RadarMonitor.hpp"

class RadarReceiver
{
private:
    IUart &uart_;
    RadarMonitor &monitor_;

public:
    RadarReceiver(
        IUart &uart,
        RadarMonitor &monitor);

    void Poll();
};
