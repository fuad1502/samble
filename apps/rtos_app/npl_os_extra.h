#ifndef NPL_OS_EXTRA_H
#define NPL_OS_EXTRA_H

#include "port_litex.h"

#define NPL_OS_IN_ISR() (litex_isr_depth != 0)

#endif /* NPL_OS_EXTRA_H */
