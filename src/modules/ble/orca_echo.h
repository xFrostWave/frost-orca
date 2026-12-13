#pragma once

#if defined(USE_TFT_ESPI) && defined(HAS_2_BUTTONS) && TFT_WIDTH == 170 && TFT_HEIGHT == 320
#define ORCA_ECHO_AVAILABLE
void orcaEcho();
#endif
