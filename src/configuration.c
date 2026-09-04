/* configuration.h
 * Handle configuration for difxstruc
 * Author: Frederic Jaron <frederic.jaron@tuwien.ac.at.>
 * Created: 02/21/2024
 * Last modified: 05/29/2024
 */

#include "configuration.h"

int args2conf(int argc, char **argv, struct TConfiguration *conf)
{
  int i;
  
  conf->sim = 0;

  /* TODO: Make command line parsing more robust! */

  for (i = 0; i < argc; i++) {
    if (strcmp(argv[i], "--inputfile") == 0 || strcmp(argv[i], "-i") == 0) {
      conf->inputfile = (char*)malloc((strlen(argv[i+1])+1)*sizeof(char));
      strcpy(conf->inputfile, argv[++i]);
    } else if (strcmp(argv[i], "--outfile") == 0 || strcmp(argv[i], "-o") == 0) {
      conf->outfile = (char*)malloc((strlen(argv[i+1])+1)*sizeof(char));
      strcpy(conf->outfile, argv[++i]);
    } else if (strcmp(argv[i], "--srcfile") == 0 || strcmp(argv[i], "-s") == 0) {
      conf->srcfile = (char*)malloc((strlen(argv[i+1])+1)*sizeof(char));
      strcpy(conf->srcfile, argv[++i]);
    } else if (strcmp(argv[i], "--difxfile") == 0 || strcmp(argv[i], "-d") == 0) {
      conf->difxfile = (char*)malloc((strlen(argv[i+1])+1)*sizeof(char));
      strcpy(conf->difxfile, argv[++i]);
    } else if (strcmp(argv[i], "--sim") == 0 || strcmp(argv[i], "--simulate") == 0) {
      conf->sim = 1;
    } else {
      printf("Unkown command line argument \"%s\". Quitting.\n", argv[i]);
      return CONFIGURATION_UNKNOWN_ARGUMENT;
    }
  }

  return CONFIGURATION_OK;
}

int printconf(struct TConfiguration *conf)
{
  printf("Inputfile : %s\n", conf->inputfile);
  printf("DiFXfile  : %s\n", conf->difxfile);
  printf("Outfile   : %s\n", conf->outfile);
  printf("Srcfile   : %s\n", conf->srcfile);  

  return 0;
}
