/* SPDX-License-Identifier: GPL-3.0-only */
/* (written by tests/mutable_waves.py --write and --write-tilt, with --timed for the second pair: do not edit by hand) each MUTABLE engine's level in the place of each of
   FM-ARCAVE's waves, in quarters of a dB: its held A3 as loud as that wave's (the middle of A1, A3 and A5) */
#define MV_LEVEL_WAVES 19
static const int8_t MV_LEVEL[MVM_N][MV_LEVEL_WAVES] = {
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},   /* NONE */
    {0, -7, 2, -12, 0, 0, 16, 11, -19, -2, -10, -15, 0, 0, 0, -29, -30, -48, -24},   /* HARMONIC */
    {38, 25, 15, 7, 0, 0, 42, 38, -14, 24, 16, 11, 0, 0, 0, -3, -3, -21, 3},   /* ANALOG */
    {-7, -19, -25, -38, 0, 0, 0, -6, -36, -18, -28, -33, 0, 0, 0, -47, -47, -65, -41},   /* FM */
    {-20, -37, -38, -54, 0, 0, -19, -36, -65, -42, -57, -60, 0, 0, 0, -76, -74, -98, -64},   /* MODAL */
    {19, -1, 2, -7, 0, 0, 21, 12, -11, -10, -3, -15, 0, 0, 0, -32, -33, -51, -23},   /* RINGS */
    {62, 31, 26, 10, 0, 0, 33, 58, 15, 25, 21, 7, 0, 0, 0, -3, -13, -18, 14},   /* ELEMENTS */
    {33, 19, 14, 0, 0, 0, 36, 31, -1, 16, 8, 3, 0, 0, 0, -11, -12, -29, -5},   /* FORMANT */
    {43, 28, 25, 10, 0, 0, 51, 45, 15, 32, 22, 18, 0, 0, 0, 3, 2, -16, 11},   /* SWARM */
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},   /* KICK */
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},   /* SNARE */
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},   /* HAT */
};
/* and how that level leans with pitch, in quarters of a dB an octave away from A3, below and above: each engine's own
   (its rows, the middle of the waves), then each wave's own (its rows, the middle of the engines that do not ring by
   themselves); both added */
static const int8_t MV_TILT[MVM_N + MV_LEVEL_WAVES][2] = {
    {0, 0},   /* NONE */
    {0, 1},   /* HARMONIC */
    {0, 0},   /* ANALOG */
    {0, 0},   /* FM */
    {-24, -16},   /* MODAL */
    {-17, -2},   /* RINGS */
    {13, 37},   /* ELEMENTS */
    {1, -1},   /* FORMANT */
    {0, 0},   /* SWARM */
    {0, 0},   /* KICK */
    {0, 0},   /* SNARE */
    {0, 0},   /* HAT */
    {0, 0},   /* wave SINE */
    {0, 0},   /* wave TRI */
    {0, 0},   /* wave SQUARE */
    {0, 0},   /* wave SAW */
    {0, 0},   /* wave NOISE */
    {0, 0},   /* wave HATW */
    {0, 0},   /* wave FMW */
    {0, 0},   /* wave PD */
    {0, 0},   /* wave SYNC */
    {0, 0},   /* wave RING */
    {0, 0},   /* wave FOLD */
    {0, 0},   /* wave SUB */
    {0, 0},   /* wave NES */
    {0, 0},   /* wave METAL */
    {0, 0},   /* wave CRACK */
    {-12, -27},   /* wave STRING */
    {-1, 1},   /* wave PIPE */
    {2, -14},   /* wave VOICE */
    {5, -1},   /* wave SWARMW */
};
/* the same for a note that is not held (MV_LEVEL_T, MV_TILT_T: tests/mutable_waves.py --timed): the engines that are
   struck, struck once under the note's envelope, ring and lean with pitch otherwise than when bowed or blown */
static const int8_t MV_LEVEL_T[MVM_N][MV_LEVEL_WAVES] = {
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},   /* NONE timed */
    {0, -7, 2, -12, 0, 0, 16, 11, -19, -2, -10, -15, 0, 0, 0, -17, -31, -48, -31},   /* HARMONIC timed */
    {38, 25, 15, 7, 0, 0, 42, 38, -15, 24, 16, 11, 0, 0, 0, 9, -5, -22, -5},   /* ANALOG timed */
    {-7, -19, -25, -38, 0, 0, 0, -6, -36, -17, -27, -33, 0, 0, 0, -35, -48, -65, -48},   /* FM timed */
    {39, 26, 21, 7, 0, 0, 48, 40, 9, 29, 18, 12, 0, 0, 0, 11, -3, -20, -3},   /* MODAL timed */
    {43, 32, 26, 14, 0, 0, 26, 33, 5, -4, 10, 7, 0, 0, 0, 6, -10, -28, -9},   /* RINGS timed */
    {72, 60, 55, 41, 0, 0, 75, 69, 39, 58, 49, 43, 0, 0, 0, 40, 8, -17, 28},   /* ELEMENTS timed */
    {31, 17, 13, -2, 0, 0, 36, 30, -1, 17, 9, 3, 0, 0, 0, 2, -12, -29, -12},   /* FORMANT timed */
    {48, 32, 21, 11, 0, 0, 49, 39, 14, 32, 24, 19, 0, 0, 0, 17, 4, -15, 1},   /* SWARM timed */
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},   /* KICK timed */
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},   /* SNARE timed */
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},   /* HAT timed */
};
static const int8_t MV_TILT_T[MVM_N + MV_LEVEL_WAVES][2] = {
    {0, 0},   /* NONE timed */
    {0, 0},   /* HARMONIC timed */
    {0, 0},   /* ANALOG timed */
    {0, 0},   /* FM timed */
    {0, 4},   /* MODAL timed */
    {-25, -12},   /* RINGS timed */
    {-6, 13},   /* ELEMENTS timed */
    {0, -1},   /* FORMANT timed */
    {0, 0},   /* SWARM timed */
    {0, 0},   /* KICK timed */
    {0, 0},   /* SNARE timed */
    {0, 0},   /* HAT timed */
    {-1, 0},   /* wave SINE timed */
    {-1, 0},   /* wave TRI timed */
    {0, 0},   /* wave SQUARE timed */
    {0, 0},   /* wave SAW timed */
    {0, 0},   /* wave NOISE timed */
    {0, 0},   /* wave HATW timed */
    {-1, 0},   /* wave FMW timed */
    {0, 0},   /* wave PD timed */
    {-1, 0},   /* wave SYNC timed */
    {0, -1},   /* wave RING timed */
    {0, -1},   /* wave FOLD timed */
    {0, 0},   /* wave SUB timed */
    {0, 0},   /* wave NES timed */
    {0, 0},   /* wave METAL timed */
    {0, 0},   /* wave CRACK timed */
    {-10, -22},   /* wave STRING timed */
    {-1, 2},   /* wave PIPE timed */
    {2, -15},   /* wave VOICE timed */
    {4, 6},   /* wave SWARMW timed */
};
