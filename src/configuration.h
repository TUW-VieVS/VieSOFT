/* configuration.h
 * Handle configuration for difxstruc
 * Author: Frederic Jaron <frederic.jaron@tuwien.ac.at.>
 * Created: 02/21/2024
 * Last modified: 05/29/2024
 */

#ifndef __CONFIGURATION__
#define __CONFIGURATION__

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#define CONFIGURATION_OK 0
#define CONFIGURATION_NOT_ENOUGH_ARGUMENTS -1
#define CONFIGURATION_TOO_MANY_ARGUMENTS -2
#define CONFIGURATION_UNKNOWN_ARGUMENT -3
#define CONFIGURATION_NUMBER_OF_ARGUMENTS 8

struct TConfiguration {
  char *inputfile;
  char *difxfile;
  char *outfile;
  char *srcfile;
  int sim;
};

int args2conf(int, char**, struct TConfiguration*);
int printconf(struct TConfiguration*);

#endif
