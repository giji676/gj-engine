#include <chrono>
#include "profile_scope.h"
#include "profiler.h"

ProfileScope::ProfileScope(const char* name)
    : name_(name),
    start_(std::chrono::steady_clock::now())
{
}

ProfileScope::~ProfileScope() {
    auto end = std::chrono::steady_clock::now();

    double ms =
        std::chrono::duration<double, std::milli>(
                end - start_
                ).count();

    Profiler::instance().addSample(name_, ms, start_, end);
}
