#pragma once

#include <cstdint>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

struct ProfileSample {
    double currentMs = 0.0;
    double averageMs = 0.0;
    double maxMs = 0.0;
    uint32_t calls = 0;
};

class Profiler {
public:
    static Profiler& instance();

    void addSample(const char* name, double ms);

    void beginFrame();
    void endFrame();

    const std::unordered_map<std::string, ProfileSample>& samples() const {
        return samples_;
    }

private:
    struct ThreadSamples {
        std::unordered_map<std::string, ProfileSample> samples;
    };

    std::unordered_map<std::string, ProfileSample> samples_;

    std::vector<std::shared_ptr<ThreadSamples>> threadBuffers_;
    std::mutex buffersMutex_;

    static thread_local std::unordered_map<const Profiler*,
        std::shared_ptr<ThreadSamples>> localBuffers_;

    void print();
};
