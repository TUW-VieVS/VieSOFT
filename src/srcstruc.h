/* srcstruc.h
 * Data structures for VLBI source structure
 * Author: Frederic Jaron <frederic.jaron@tuwien.ac.at.>
 * Created: 02/20/2024
 * Last modified: 04/17/2024
 */

#ifndef __SRCSTRUC__
#define __SRCSTRUC__

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define mas2rad 4.8481368E-9
#define deg2rad (M_PI/180.0)
#define NUMBER_OF_PARAMETERS 10
#define PARAM_MINFREQ 0
#define PARAM_MAXFREQ 1
#define PARAM_FLUX    2
#define PARAM_RA      3
#define PARAM_DEC     4
#define PARAM_MAJ     5
#define PARAM_MIN     6
#define PARAM_PA      7
#define PARAM_ALPHA   8
#define PARAM_BETA    9

struct TSrcStruc {
  double dec;    /* Source declination [rad] */
  double ref[2]; /* Source reference point, relative to ICRF position (?) [rad] */
  double *comp;  /* Array of source components in rad */
  int num_comp;
};

int file2struc(char*, struct TSrcStruc*);
int print_src(struct TSrcStruc*);

#endif
