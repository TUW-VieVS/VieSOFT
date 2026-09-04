/* difxio.c
 * Set of functions to read DiFX output
 * Author: Frederic Jaron <frederic.jaron@tuwien.ac.at.>
 * Created: 02/15/2024
 * Last modified: 03/13/2024
 */

#include "difxio.h"

/* Parses DiFX input file and returns freqsetup structure */
int parseinput(char *filename, struct TFreqSetup *freqsetup)
{
  int return_value = 0;
  FILE *handle;
  char line[1024];
  int found_entries = 0;
  int i, n;
  int got_numchannels = 0;
  int got_bandwidth = 0;
  int chanstoavg;
  int got_chanstoavg = 0;

  handle = fopen(filename, "r");

  if (handle == NULL)
    return -1;

  found_entries = 0;
  do {
    fgets(line, sizeof line, handle);
    for (i = 0; isspace(line[i]); i++)
      ;
    if (strncmp(line+i, "FREQ ENTRIES:", 13) == 0) {
      found_entries = 1;
      for (++i; line[i++] != ':';)
	;
      sscanf(line + i, "%d", &(freqsetup->N));
    }
  } while (!found_entries && !feof(handle));

  if (!found_entries)
    return -1;

  freqsetup->f = (double*)malloc((freqsetup->N)*sizeof(double));
  freqsetup->sidebands = (int*)malloc((freqsetup->N)*sizeof(int));

  n = 0;
  do {
    fgets(line, sizeof line, handle);
    for (i = 0; isspace(line[i]); i++)
      ;
    if (strncmp(line+i, "FREQ (MHZ)", 10) == 0 && n < freqsetup->N) {
      for (++i; line[i++] != ':';)
	;
      for (; isspace(line[i]); i++)
	;
      sscanf(line + i, "%lf", &(freqsetup->f[n]));
      freqsetup->f[n] *= 1e6;
    }
    else if (strncmp(line+i, "SIDEBAND", 8) == 0 && n < freqsetup->N) {
      for (++i; line[i++] != ':';)
	;
      for (; isspace(line[i]); i++)
	;
      freqsetup->sidebands[n++] = (line[i] == 'U' ? 0 : 1);
    }
    else if (strncmp(line+i, "NUM CHANNELS", 12) == 0 && !got_numchannels) {
      for (++i; line[i++] != ':';)
	;
      for (; isspace(line[i]); i++)
	;
      sscanf(line + i, "%d", &(freqsetup->numchannels));
      got_numchannels = 1;
    }
    else if (strncmp(line+i, "CHANS TO AVG", 12) == 0 && !got_chanstoavg) {
      for (++i; line[i++] != ':';)
	;
      for (; isspace(line[i]); i++)
	;
      sscanf(line + i, "%d", &chanstoavg);
      got_chanstoavg = 1;
    }
    else if (strncmp(line+i, "BW (MHZ)", 8) == 0 && !got_bandwidth) {
      for (++i; line[i++] != ':';)
	;
      for (; isspace(line[i]); i++)
	;
      sscanf(line + i, "%lf", &(freqsetup->bandwidth));
      freqsetup->bandwidth *= 1e6;
      got_bandwidth = 1;
      continue;
    }
  } while (!feof(handle));

  freqsetup->numchannels /= chanstoavg;

  fclose(handle);

  return return_value;  
}

/* Correct visibility phases */
int corrphases(char *infile, char *outfile, struct TFreqSetup *freqsetup, struct TSrcStruc *srcstruc, const int sim)
{
  FILE *infh, *outfh;
  int syncword = 0;
  char buffer[74];
  int freq_index;
  double u, v;
  float *vis, *vis_out;
  int i, j;
  double lambda;
  double f_chan;
  double ul, vl;
  double phi_s, Zc, Zs;
  double a;
  double uk, vk;
  double *cos_psi_k, *sin_psi_k;
  double cos_phi_s, sin_phi_s;
  double S;
  int baseline_num;
  double n;
  double U1, U2, c, d;

  cos_psi_k = (double*)malloc(srcstruc->num_comp*sizeof(double));
  sin_psi_k = (double*)malloc(srcstruc->num_comp*sizeof(double));

  /* Pre-compute cosine and sine of psi_k for efficiency */
  for (j = 0; j < srcstruc->num_comp; j++) {
    cos_psi_k[j] = cos(srcstruc->comp[NUMBER_OF_PARAMETERS*j+PARAM_PA]);
    sin_psi_k[j] = sin(srcstruc->comp[NUMBER_OF_PARAMETERS*j+PARAM_PA]);
  }
  
  vis = (float*)malloc(2*freqsetup->numchannels*sizeof(float));
  vis_out = (float*)malloc(2*freqsetup->numchannels*sizeof(float));

  infh = fopen(infile, "r");

  if (!infh) {
    printf("Error opening DiFXfile \"%s\".\n", infile);
    return -1;
  }

  fread((char*)&syncword, 4, 1, infh);

  if (syncword != DIFX_SYNC_WORD) {
    fclose(infh);
    printf("Error: DiFX file corrupt. Aborting.\n");
    return -1;
  }

  fseek(infh, 0, SEEK_SET);

  /* From here on we assume that the DiFX file is in the correct order */

  outfh = fopen(outfile, "w");
  
  while(!feof(infh)) {
    fread(buffer, 32, 1, infh);
    if (!feof(infh)) {
      fwrite(buffer, 32, 1, outfh);
      memcpy((char*)&baseline_num, buffer+8, 4);
      fread((char*)&freq_index, 4, 1, infh);
      fwrite((char*)&freq_index, 4, 1, outfh);
      fread(buffer, 14, 1, infh);
      fwrite(buffer, 14, 1, outfh);
      fread((char*)&u, 8, 1, infh);
      fwrite((char*)&u, 8, 1, outfh);
      fread((char*)&v, 8, 1, infh);
      fwrite((char*)&v, 8, 1, outfh);
      fread(buffer, 8, 1, infh);
      fwrite(buffer, 8, 1, outfh);
      fread((char*)vis, 2*(freqsetup->numchannels)*sizeof(float), 1, infh);
      for (i = 0; i < freqsetup->numchannels; i++) {
	/* Compute frequency of current spectral channel */
	f_chan = freqsetup->f[freq_index] /* Sky frequency of current sub-band. U: Lower bound, L: Upper bound. */
	  - (double)(freqsetup->sidebands[freq_index])*freqsetup->bandwidth /* L: Begin at lower bound */
	  + (double)(i)*freqsetup->bandwidth/(double)(freqsetup->numchannels);

	/* Translate frequency to wavelength */
	lambda = SPEED_OF_LIGHT/f_chan;

	/* Express (u,v) coordinates in terms of wavelength */
	ul = u/lambda;
	vl = v/lambda;

	/* Computation of source structure phase for Gaussian components (Sect. II c in Charlot 1990). */
	Zc = 0.0;
	Zs = 0.0;
	for (j = 0; j < srcstruc->num_comp; j++)
	  /* Check if current component is in frequency range of current spectral channel */
	  if (f_chan >= srcstruc->comp[NUMBER_OF_PARAMETERS*j+PARAM_MINFREQ] && f_chan <= srcstruc->comp[NUMBER_OF_PARAMETERS*j+PARAM_MAXFREQ]) {	  
	    uk =  ul*sin_psi_k[j] + vl*cos_psi_k[j]; /* !!! Check: Multiply by cos(delta) here ??? */
	    vk = -ul*cos_psi_k[j] + vl*sin_psi_k[j];
	    
	    /* Exponential term in Eqs (17) and (18) */
 	    a = exp(-2.*sqr(M_PI)*(sqr(srcstruc->comp[NUMBER_OF_PARAMETERS*j+PARAM_MAJ])*sqr(uk) + sqr(srcstruc->comp[NUMBER_OF_PARAMETERS*j+PARAM_MIN])*sqr(vk)));
	    
	    /* For the calculation of the structure phase in terms of (u, v) coordinates see p. 72 in Charlot (1989, PhD thesis). */
	    S = srcstruc->comp[NUMBER_OF_PARAMETERS*j+PARAM_FLUX]*pow(f_chan/(srcstruc->comp[NUMBER_OF_PARAMETERS*j+PARAM_MINFREQ] + srcstruc->comp[NUMBER_OF_PARAMETERS*j+PARAM_MAXFREQ])*2., srcstruc->comp[NUMBER_OF_PARAMETERS*j+PARAM_ALPHA] + srcstruc->comp[NUMBER_OF_PARAMETERS*j+PARAM_BETA]*log(f_chan/(srcstruc->comp[NUMBER_OF_PARAMETERS*j+PARAM_MINFREQ] + srcstruc->comp[NUMBER_OF_PARAMETERS*j+PARAM_MAXFREQ])*2.));
	    
 	    Zc += a*S*cos(2.*M_PI*(ul*srcstruc->comp[NUMBER_OF_PARAMETERS*j+PARAM_RA] + vl*srcstruc->comp[NUMBER_OF_PARAMETERS*j+PARAM_DEC]));
	    Zs += a*S*sin(2.*M_PI*(ul*srcstruc->comp[NUMBER_OF_PARAMETERS*j+PARAM_RA] + vl*srcstruc->comp[NUMBER_OF_PARAMETERS*j+PARAM_DEC]));
	  }

	phi_s = 2.*M_PI*(ul*srcstruc->ref[0] + vl*srcstruc->ref[1]) + atan2(-Zs, Zc); /* Eq. (9) in Charlot (1990), replaced tan^-1 by atan2 (correct? yes!) */

	/* Pre-compute cosine and sine of phi_s */
	cos_phi_s = cos(phi_s);
	sin_phi_s = sin(phi_s);

	if (sim) {
	  /* Simulation mode: Output visibilities will just contain structure phase */
	  /*	  phi_s += 2.5*(2.*((double)rand())/((double)RAND_MAX) - 1.); 
		  a = 1e6*((double)rand())/((double)RAND_MAX); */
	  a = 1e-7;
	  n = 1.5;
	  U1 = ((double)rand())/((double)RAND_MAX);
	  U2 = ((double)rand())/((double)RAND_MAX);
	  c = sqrt(-2.*log(U1));
	  d = 2.*M_PI*U2;
	  vis_out[2*i]   = a*cos(phi_s + n*c*sin(d));
	  vis_out[2*i+1] = a*sin(phi_s + n*c*sin(d));
	} else {
	  /* Counter-rotate visibility by structure phase ph */
	  vis_out[2*i]   =  vis[2*i]*cos_phi_s + vis[2*i+1]*sin_phi_s;
	  vis_out[2*i+1] = -vis[2*i]*sin_phi_s + vis[2*i+1]*cos_phi_s;
	}
	/*	printf("f = %lf, r = %lf, phi = %lf\n", f_chan, sqrt(sqr(vis[i]) + sqr(vis[i+1])), atan2(vis[i+1], vis[i])); */
      }
      fwrite((char*)vis_out, 2*freqsetup->numchannels*sizeof(float), 1, outfh);
    }
  }

  fclose(infh);
  fclose(outfh);
  
  free(vis);
  free(vis_out);
  free(cos_psi_k);
  free(sin_psi_k);
  
  return 0;
}
