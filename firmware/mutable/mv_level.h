/* SPDX-License-Identifier: GPL-3.0-only */
/* (written by tests/mutable_waves.py --write and --write-tilt, with --timed for the second pair: do not edit by hand) each MUTABLE engine's level in the place of each of
   FM-ARCAVE's waves, in quarters of a dB: its held A3 as loud as that wave's (the middle of A1, A3 and A5) */
#define MV_LEVEL_WAVES 19
#define MV_LEVEL_MODELS 7                       /* HARMONIC .. BREATH (MVM_ 1..7): the drums stand in for no wave */
static const int8_t MV_LEVEL[MV_LEVEL_MODELS][MV_LEVEL_WAVES] = {
    {0, -7, 2, -12, 0, 0, 16, 11, -19, -2, -10, -15, 0, 0, 0, -29, -30, -48, -24},   /* HARMONIC */
    {38, 25, 15, 7, 0, 0, 42, 38, -14, 24, 16, 11, 0, 0, 0, -3, -3, -21, 3},   /* ANALOG */
    {33, 20, 14, 0, 0, 0, 36, 31, -1, 16, 8, 3, 0, 0, 0, -11, -12, -29, -5},   /* FORMANT */
    {43, 28, 25, 10, 0, 0, 51, 45, 15, 32, 22, 18, 0, 0, 0, 3, 2, -16, 11},   /* SWARM */
    {22, 9, 4, -10, 0, 0, 26, 21, -8, 8, 0, -5, 0, 0, 0, -19, -20, -37, -13},   /* SILK */
    {16, 4, -1, -15, 0, 0, 21, 16, -14, 3, -5, -11, 0, 0, 0, -24, -25, -42, -18},   /* AERO */
    {32, 20, 14, 1, 0, 0, 37, 32, 2, 19, 10, 5, 0, 0, 0, -9, -9, -27, -3},   /* BREATH */
};
/* and how that level leans with pitch, in quarters of a dB an octave away from A3, below and above: each engine's own
   (its rows, the middle of the waves), then each wave's own (its rows, the middle of the engines that do not ring by
   themselves); both added */
static const int8_t MV_TILT[MV_LEVEL_MODELS + MV_LEVEL_WAVES][2] = {
    {0, 1},   /* HARMONIC */
    {0, 0},   /* ANALOG */
    {1, -1},   /* FORMANT */
    {0, 0},   /* SWARM */
    {1, -2},   /* SILK */
    {0, 0},   /* AERO */
    {0, 0},   /* BREATH */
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
static const int8_t MV_LEVEL_T[MV_LEVEL_MODELS][MV_LEVEL_WAVES] = {
    {0, -8, 2, -12, 0, 0, 16, 11, -19, -2, -10, -16, 0, 0, 0, -17, -31, -48, -31},   /* HARMONIC timed */
    {38, 25, 14, 7, 0, 0, 42, 38, -13, 24, 16, 11, 0, 0, 0, 10, -5, -22, -5},   /* ANALOG timed */
    {32, 18, 12, 0, 0, 0, 36, 30, 0, 17, 9, 3, 0, 0, 0, 2, -12, -29, -12},   /* FORMANT timed */
    {46, 30, 20, 9, 0, 0, 48, 40, 13, 31, 24, 17, 0, 0, 0, 16, 5, -19, 1},   /* SWARM timed */
    {35, 23, 18, 4, 0, 0, 40, 36, 6, 23, 14, 8, 0, 0, 0, 7, -7, -23, -6},   /* SILK timed */
    {16, 4, -1, -15, 0, 0, 21, 16, -14, 3, -5, -11, 0, 0, 0, -12, -26, -43, -26},   /* AERO timed */
    {32, 19, 15, 1, 0, 0, 37, 31, 2, 18, 10, 5, 0, 0, 0, 4, -10, -27, -10},   /* BREATH timed */
};
static const int8_t MV_TILT_T[MV_LEVEL_MODELS + MV_LEVEL_WAVES][2] = {
    {0, 1},   /* HARMONIC timed */
    {0, 0},   /* ANALOG timed */
    {1, -1},   /* FORMANT timed */
    {1, 1},   /* SWARM timed */
    {13, -9},   /* SILK timed */
    {0, 0},   /* AERO timed */
    {0, 0},   /* BREATH timed */
    {0, 0},   /* wave SINE timed */
    {-1, 0},   /* wave TRI timed */
    {0, 0},   /* wave SQUARE timed */
    {0, 0},   /* wave SAW timed */
    {0, 0},   /* wave NOISE timed */
    {0, 0},   /* wave HATW timed */
    {0, 0},   /* wave FMW timed */
    {0, 0},   /* wave PD timed */
    {0, 0},   /* wave SYNC timed */
    {0, -1},   /* wave RING timed */
    {0, 0},   /* wave FOLD timed */
    {0, 0},   /* wave SUB timed */
    {0, 0},   /* wave NES timed */
    {0, 0},   /* wave METAL timed */
    {0, 0},   /* wave CRACK timed */
    {-10, -22},   /* wave STRING timed */
    {-1, 2},   /* wave PIPE timed */
    {2, -14},   /* wave VOICE timed */
    {4, 6},   /* wave SWARMW timed */
};
