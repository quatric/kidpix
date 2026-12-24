/* Scripted input for the emulator tests, built only with KP_AUTOTEST=1. */
#ifndef KP_AUTOTEST_H
#define KP_AUTOTEST_H

#include "kidpix.h"

/* Call once per frame, after the real input was read. */
void autotest_update(Input *in);

#endif
