#pragma once
#include "../orca_core.h"

#ifdef ORCA_CORE_AVAILABLE
namespace orcaSpectrum {
bool probe();
void show(const uint8_t (&icon)[29 * 5]);
} // namespace orcaSpectrum
#endif
