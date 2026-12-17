#pragma once
#include "filters.h"

#ifdef NF_BACKEND
#define NF_API extern "C" __declspec(dllexport)
#else
#define NF_API extern "C" __declspec(dllimport)
#endif

namespace nf {
enum State : int {
    Off, Original, Comparing, Locating, Waiting, Installing, Pending, Active,
    Unsupported, NoMatch, InvalidData, HookError, Changed
};
struct Sample { float game[varCount]; };

// Copies its inputs. The timecycle hook never calls into the reloadable ASI.
NF_API State nfApplyV1(void* game, const float* keep, Sample* sample);
NF_API void nfReleaseV1();
} // namespace nf
