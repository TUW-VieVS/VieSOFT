/* readdifx.h
 * Set of functions to read DiFX output
 * Author: Frederic Jaron <frederic.jaron@tuwien.ac.at.>
 * Created: 02/15/2024
 * Last modified: 02/19/2024
 */

#ifndef __DIFXIO__
#define __DIFXIO__

#define SPEED_OF_LIGHT 299792458.0
#define sqr(x) ((x)*(x))

#include <stdio.h>
#include <ctype.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include "freqsetup.h"
#include "srcstruc.h"

#define DIFX_SYNC_WORD (int)0xFF00FF00

int parseinput(char*, struct TFreqSetup*);
int corrphases(char*, char*, struct TFreqSetup*, struct TSrcStruc*, const int);

#endif
