#ifndef ZSYS_BENCH_H
#define ZSYS_BENCH_H
#include "zsys.h"

/* The prototype's frame-timing and render-count statics (CCoreState::Tick 0x17ccd0 stamped
 * them, the render functions counted, CHUD::StatusLine printed them) and CBench::Reset
 * (0x2f3730). release: the class is empty: Reset, the eleven timing stamps, the six render
 * counters, the four particle counters and drawTimeX[10] are all removed (zsys_bench.cpp). */
class CBench
{
public:
	/* @socom-skeleton decl 6CBench */
	/* In the release no member is left (the prototype's statics are removed) */
	/* @socom-skeleton end 6CBench */
};
#endif
