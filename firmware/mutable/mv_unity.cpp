/* SPDX-License-Identifier: GPL-3.0-only */
/* The MUTABLE engine as one unit, for each of the three builds (the FM-1's tools/build.py, the computer's
 * tests/run_arcave.sh, the browser's web/emu/build.sh), so that the list of Mutable Instruments' files is kept here
 * only. Each file keeps its own notice (MIT, Emilie Gillet; the Mutable Dreams changes, MIT / GPL-3.0). Flags (all
 * three): -std=c++11 -fno-exceptions -fno-rtti -fno-threadsafe-statics -ffp-contract=off -DTEST
 * -Ifirmware/mutable/compat -Ifirmware/mutable/third_party -Ifirmware/mutable; the FM-1 adds -mcpu=r3 -mfprev1 (its
 * single-precision FPU). compat/ is the maths with no libm (fastmath.h), the same on all three, so a note made on the
 * computer is the note the FM-1 makes. */
#include "mv.cpp"
#include "plaits/dsp/engine/additive_engine.cc"
#include "plaits/dsp/engine/fm_engine.cc"
#include "plaits/dsp/engine/virtual_analog_engine.cc"
#include "plaits/dsp/engine/modal_engine.cc"
#include "plaits/dsp/engine/grain_engine.cc"
#include "plaits/dsp/engine/swarm_engine.cc"
#include "plaits/dsp/physical_modelling/modal_voice.cc"
#include "plaits/dsp/physical_modelling/resonator.cc"
#include "plaits/resources.cc"
#include "rings/dsp/resonator.cc"
#include "rings/resources.cc"
#include "elements/dsp/exciter.cc"
#include "elements/dsp/resonator.cc"
#include "elements/resources.cc"
#include "stmlib/dsp/units.cc"
#include "stmlib/utils/random.cc"
