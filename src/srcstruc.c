/* srcstruc.h
 * Data structures for VLBI source structure
 * Author: Frederic Jaron <frederic.jaron@tuwien.ac.at.>
 * Created: 02/20/2024
 * Last modified: 04/25/2024
 */

#include "srcstruc.h"

int file2struc(char *filename, struct TSrcStruc *srcstruc)
{
  FILE *fh;
  int found_ref;
  int found_dec;
  int i, j;
  char line[1024];

  fh = fopen(filename, "r");

  if (fh == NULL)
    return -1;

  srcstruc->num_comp = 0;
  found_ref = 0;
  while (fgets(line, sizeof line, fh)) {
    for (i = 0; isspace(line[i]); i++)
      ;
    if (strncmp(line+i, "REF", 3) == 0) {
      found_ref = 1;
      sscanf(line+i+3, "%lf %lf", &(srcstruc->ref[0]), &(srcstruc->ref[1]));
      srcstruc->ref[0] *= mas2rad;
      srcstruc->ref[1] *= mas2rad;
    }
    if (strncmp(line+i, "DEC", 3) == 0) {
      found_dec = 1;
      sscanf(line+i+3, "%lf", &(srcstruc->dec));
      srcstruc->dec *= deg2rad;
      }
    if (strncmp(line+i, "COMP", 4) == 0)
      srcstruc->num_comp++;
  }

  if (!found_ref)
    return -2;
  if (!found_dec)
      return -4;

  /* Multiply reference point by cos(DEC) */
  srcstruc->ref[0] = srcstruc->ref[0]*cos(srcstruc->dec);

  if (srcstruc->num_comp == 0)
    return -3;

  srcstruc->comp = (double*)malloc(NUMBER_OF_PARAMETERS*srcstruc->num_comp*sizeof(double));

  fseek(fh, 0, SEEK_SET);

  j = 0;
  do {
    fgets(line, sizeof line, fh);
    for (i = 0; isspace(line[i]); i++)
      ;
    if (strncmp(line+i, "COMP", 4) == 0) {
      sscanf(line+i+4, "%lf %lf %lf %lf %lf %lf %lf %lf %lf %lf",
	     &(srcstruc->comp[j+PARAM_MINFREQ]),   /* Minimum frequency  */
	     &(srcstruc->comp[j+PARAM_MAXFREQ]),   /* Maximum frequency  */
	     &(srcstruc->comp[j+PARAM_FLUX]),      /* Brightness         */
	     &(srcstruc->comp[j+PARAM_RA]),        /* RA                 */
	     &(srcstruc->comp[j+PARAM_DEC]),       /* DEC                */
	     &(srcstruc->comp[j+PARAM_MIN]),       /* Minor axis         */
	     &(srcstruc->comp[j+PARAM_MAJ]),       /* Major axis         */
	     &(srcstruc->comp[j+PARAM_PA]),        /* Position angle     */
	     &(srcstruc->comp[j+PARAM_ALPHA]),     /* Spectral index     */
	     &(srcstruc->comp[j+PARAM_BETA])       /* Spectral curvature */
	     );

      /* Convert units */
      srcstruc->comp[j+PARAM_MINFREQ]   *= 1e6;
      srcstruc->comp[j+PARAM_MAXFREQ] *= 1e6;
      srcstruc->comp[j+PARAM_RA] *= mas2rad*cos(srcstruc->dec);
      srcstruc->comp[j+PARAM_DEC] *= mas2rad;
      srcstruc->comp[j+PARAM_MIN] *= mas2rad;
      srcstruc->comp[j+PARAM_MAJ] *= mas2rad;
      srcstruc->comp[j+PARAM_PA] *= deg2rad;
      
      j += NUMBER_OF_PARAMETERS;
    }      
  } while (!feof(fh) && j < NUMBER_OF_PARAMETERS*srcstruc->num_comp);

  fclose(fh);
  
  return 0;  
}

/* Print source structure configuration */
int print_src(struct TSrcStruc *srcstruc)
{
  int i;

  printf("Declination    : %f\n", srcstruc->dec);
  printf("Reference point: (%le, %le)\n", srcstruc->ref[0], srcstruc->ref[1]);
  printf("Number of components: %d\n", srcstruc->num_comp);
  printf("Components: [");
  for (i = 0; i < srcstruc->num_comp; i++)
    printf(i < srcstruc->num_comp - 1 ? "(%le, %le, %le, %le, %le, %le, %le, %le, %le), " : "(%le, %le, %le, %le, %le, %le, %le, %le, %le)]\n",
	   srcstruc->comp[NUMBER_OF_PARAMETERS*i+PARAM_MINFREQ],
	   srcstruc->comp[NUMBER_OF_PARAMETERS*i+PARAM_MAXFREQ],
	   srcstruc->comp[NUMBER_OF_PARAMETERS*i+PARAM_FLUX],
	   srcstruc->comp[NUMBER_OF_PARAMETERS*i+PARAM_RA],
	   srcstruc->comp[NUMBER_OF_PARAMETERS*i+PARAM_DEC],
	   srcstruc->comp[NUMBER_OF_PARAMETERS*i+PARAM_MIN],
	   srcstruc->comp[NUMBER_OF_PARAMETERS*i+PARAM_MAJ],
	   srcstruc->comp[NUMBER_OF_PARAMETERS*i+PARAM_PA],
	   srcstruc->comp[NUMBER_OF_PARAMETERS*i+PARAM_ALPHA]
	   );

  return 0;
}
