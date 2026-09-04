/* main.c
 * Main file for project difxstruc
 * Part of the VieSOFT DiFX source structure correction software
 * Author: Frederic Jaron <frederic.jaron@tuwien.ac.at>
 */ 

#include <stdio.h>
#include "difxio.h"
#include "freqsetup.h"
#include "srcstruc.h"
#include "configuration.h"
#include <time.h>
#include <stdlib.h>

#define VERBOSE 0
#define TESTING 0

int main(int argc, char **argv)
{
  struct TFreqSetup freqsetup;
  struct TSrcStruc *srcstruc;
  struct TConfiguration conf;  

  srcstruc = (struct TSrcStruc*)malloc(sizeof(struct TSrcStruc));

  if (args2conf(argc-1, argv+1, &conf) != CONFIGURATION_OK) {
    printf("Error parsing command line arguments.\n");
    return -1;
  }

  if (VERBOSE)
    printconf(&conf);

  srand(time(0));
  
  file2struc(conf.srcfile, srcstruc);

  if (VERBOSE)
    print_src(srcstruc);
  
  parseinput(conf.inputfile, &freqsetup);

  if (VERBOSE)
    print_freq(&freqsetup);
    
  corrphases(conf.difxfile, conf.outfile, &freqsetup, srcstruc, conf.sim);

  free(freqsetup.f);
  free(freqsetup.sidebands);
  free(srcstruc->comp);
  free(srcstruc);
  free(conf.inputfile);
  free(conf.difxfile);
  free(conf.outfile);
  free(conf.srcfile);
  
  return 0;
}
