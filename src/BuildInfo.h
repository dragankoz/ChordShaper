#pragma once
// Filled in by cmake/BuildInfo.cmake at every build.
namespace buildinfo
{
extern const char* const version;
extern const int number;                                           // the GitHub build number, or 0 when built by hand
extern const long long seconds;                                    // when it was built, since 1970
}
