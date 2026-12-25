#pragma once
#include "SjezdSim/Run.h"
#include <cstdint>

/** FNV-1a over the exact bits of the final state. */
uint64_t fingerprint(const sjezd::RunResult& r);
/** Returns the process exit code. */
int selftest();
