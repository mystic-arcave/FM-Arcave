/* The sine routines measured (docs/reports/own-sine/REPORT.md): writes each one's output as int32 for
     a) one cycle at 2^20 evenly spaced phases (ph = k << 12)           -> NAME.cycle
     b) a low note, 27.5 Hz at 44.1 kHz, 2^20 samples, the phase counted on as a voice counts it -> NAME.low
   for NAME = old (the routine at the branch's starting commit, given as OLD_SINE_H, a header defining old_sine),
   and new (the routine as now in firmware/src/arcave/ac_synth.h, copied in as NEW_SINE_H, defining sy_sine).
   analyse.py reads them.
   cc -O2 -DOLD_SINE_H='"old_sine.h"' -DNEW_SINE_H='"new_sine.h"' -o measure measure.c && ./measure OUTDIR */
#include <stdint.h>
#include <stdio.h>
#include OLD_SINE_H
#include NEW_SINE_H

static void dump(const char *dir, const char *name, const char *kind, int32_t (*f)(uint32_t))
{
    char p[1024];
    FILE *o;
    uint32_t k, ph = 0, inc = (uint32_t)(27.5 / 44100.0 * 4294967296.0);
    snprintf(p, sizeof p, "%s/%s.%s", dir, name, kind);
    o = fopen(p, "wb");
    for (k = 0; k < (1u << 20); k++) {
        int32_t y;
        if (kind[0] == 'c') y = f(k << 12); else { y = f(ph); ph += inc; }
        fwrite(&y, 4, 1, o);
    }
    fclose(o);
}

int main(int argc, char **argv)
{
    const char *d = argc > 1 ? argv[1] : ".";
    dump(d, "old", "cycle", old_sine); dump(d, "old", "low", old_sine);
    dump(d, "new", "cycle", sy_sine); dump(d, "new", "low", sy_sine);
    return 0;
}
