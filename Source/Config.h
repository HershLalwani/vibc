#pragma once

namespace vibc
{
namespace Config
{
    static constexpr int kDefaultPort = 12345;
    static constexpr double kSampleRate = 44100.0;
    static constexpr float kLiveVolumeScale = 0.2f;
    static constexpr float kOfflineNormalizationTarget = 0.9f;
    static constexpr double kLoopTailBeats = 4.0;
    
    static constexpr int kMainThreadSleepMs = 100;
    static constexpr int kWatcherPollIntervalMs = 500;
    static constexpr int kConnectionTimeoutMs = 5000;
    static constexpr int kWatcherStopTimeoutMs = 2000;
}
} // namespace vibc