/* freqsetup.c
 * Data structures for VLBI frequency setup
 * Author: Frederic Jaron <frederic.jaron@tuwien.ac.at.>
 * Created: 02/20/2024
 * Last modified: 03/13/2024
 */

#include "freqsetup.h"

int print_freq(struct TFreqSetup *freqsetup)
{
  int i;
  
  printf("Number of frequencies: %d\n", freqsetup->N);
  printf("Number of channels   : %d\n", freqsetup->numchannels);
  printf("Bandwidth [Hz]       : %lf\n", freqsetup->bandwidth);

  printf("Frequencies [Hz] = [");
  for (i = 0; i < freqsetup->N - 1; i++)
    printf("%lf%c, ", freqsetup->f[i], freqsetup->sidebands[i] == 0 ? 'U' : 'L');
  printf("%lf%c]\n", freqsetup->f[i], freqsetup->sidebands[i] == 0 ? 'U' : 'L');

  return 0;
}
