/* freqsetup.h
 * Data structures for VGOS frequency setup
 * Author: Frederic Jaron <frederic.jaron@tuwien.ac.at.>
 * Created: 02/20/2024
 * Last modified: 02/20/2024
 */

#ifndef __FREQSETUP__
#define __FREQSETUP__

#include <stdio.h>

struct TFreqSetup {
  double *f;        /* Array of frequencies in Hz */
  int N;            /* Number of sub-bands */
  double bandwidth; /* Bandwidth of sub-bands in Hz. Assumed to be the same for all sub-bands. */
  int *sidebands;   /* 1 for U and -1 for L */
  int numchannels;  /* Assumed to be the same for all sub-bands. */
};

int print_freq(struct TFreqSetup*);

#endif
