#!/usr/bin/env python3

# Fit Gaussian models to fits image
# Originally developed by Victor Perez-Diez
# Modified by Frederic Jaron

import numpy as np
import matplotlib.pyplot as plt
from astropy.io import fits
from scipy.optimize import curve_fit
from scipy.interpolate import RegularGridInterpolator
import argparse
from pathlib import Path
from matplotlib.gridspec import GridSpec
from mpl_toolkits.axes_grid1 import ImageGrid
import math

###################### NEW #########################################
WHICH_CONTOURS = [True, True, False] #if you want contours in the residuals map, change last parameter to True


def plot_contours(ax, image, extent, levels=None, color='black'):   #you can change the colours or the levels as you prefer
    absmax = np.nanmax(np.abs(image))

    scaled_image = image * 1e3

    if levels is None:
        #levels = np.array([0.05, 0.1, 0.2, 0.4, 0.8]) * np.nanmax(scaled_image)
        levels = np.array([0.005, 0.01, 0.05, 0.1, 0.2, 0.4, 0.8]) * np.nanmax(scaled_image)

    ax.contour(scaled_image, levels=levels, colors=color, linewidths=0.5, origin='lower', extent=extent)

####################################################################




def n_gaussians(xy, amps, xos, yos, sigma_xs, sigma_ys, thetas):
    x, y = xy

    n = len(amps)
    
    def gaussian(x, y, amp, xo, yo, sigma_x, sigma_y, theta):
        x_prime =  (x - xo) * np.cos(theta) + (y - yo) * np.sin(theta)
        y_prime = -(x - xo) * np.sin(theta) + (y - yo) * np.cos(theta)
        return amp * np.exp(-((x_prime**2) / (2 * sigma_x**2) + (y_prime**2) / (2 * sigma_y**2)))

    gs = 0
    for i in range(n):    
        gs += gaussian(x, y, amps[i], xos[i], yos[i], sigma_xs[i], sigma_ys[i], thetas[i])
    
    return gs.ravel()

def wrapper_fit_func(xy, N, *args):
    amps, xos, yos, sigma_xs, sigma_ys, thetas = list(args[0][:N]), list(args[0][N:2*N]), list(args[0][2*N:3*N]), list(args[0][3*N:4*N]), list(args[0][4*N:5*N]), list(args[0][5*N:6*N])

    return n_gaussians(xy, amps, xos, yos, sigma_xs, sigma_ys, thetas)

# Conversion factor (FWHM to sigma). Sigma is the standard deviation -> FWHM = 2.35482 * sigma
FWHM_to_sigma = 1 / (2 * np.sqrt(2 * np.log(2)))

# Parse command line arguments

parser = argparse.ArgumentParser(description='Fit n Gaussian components to FITS image')

parser.add_argument('--bandfile', type=str, help='Band configuration file')
parser.add_argument('--srcfile', type=str, help='Input source configuration file')
parser.add_argument('--srcoutfile', type=str, help='Output source configuration file')
parser.add_argument('--fitsdir', type=str, help='Directory where FITS files are stored')

args = parser.parse_args()

bandfile = args.bandfile
srcfile = args.srcfile
srcname = Path(srcfile).stem
fitsdir = args.fitsdir

# Read band definitions from file

bands = []

with open(bandfile) as file:
    for line in file:
        fields = line.split()
        if fields[0] == "BAND":
            bands.append([fields[1], fields[2], fields[3]])


f = open(srcfile+".new", "w")
f.write("")
f.close()
with open(srcfile) as file:
    for line in file:
        fields = line.split()
        if fields[0] != "COMP":
            f = open(srcfile+".new", "a")
            f.write(line)
            f.close()

# Loop over all bands in bands file

for b in range(len(bands)):

    print("Processing band "+bands[b][0])

    # Read components from source file

    amps = []
    xos = []
    yos = []
    sigma_xs = []
    sigma_ys = []
    thetas = []

    n = 0
        
    with open(srcfile) as file:
        for line in file:
            fields = line.split()
            if fields[0] == "COMP" and fields[1] == bands[b][1] and fields[2] == bands[b][2]:
                amps.append(float(fields[3]))
                xos.append(float(fields[4]))
                yos.append(float(fields[5]))
                sigma_xs.append(float(fields[6]))
                sigma_ys.append(float(fields[7]))
                thetas.append(float(fields[8])*np.pi/180.0)
                n += 1
                
    # Reading FITS
    # Expecting: fitsdir/sourcename_band.fits
    hdul = fits.open(fitsdir+"/"+srcname+"_"+bands[b][0]+".fits")
    data = hdul[0].data

    for i in range(len(data)):
        for j in range(len(data[i])):
            if math.isnan(data[i][j]) or math.isinf(data[i][j]):
                data[i][j] = 0.0

    header = hdul[0].header
    pixel_scale_x = header['CDELT1'] * 3600000  # in mas
    pixel_scale_y = header['CDELT2'] * 3600000  # in mas

    # Axes in mas
    x_mas = (np.arange(data.shape[1]) - data.shape[1] / 2) * pixel_scale_x
    y_mas = (np.arange(data.shape[0]) - data.shape[0] / 2) * pixel_scale_y

    x, y = np.meshgrid(x_mas, y_mas)
    xy = (x.ravel(), y.ravel())    

    initial_guess = []
    lower_bounds = []
    upper_bounds = []

    for i in range(n):
        initial_guess.append(amps[i])
        lower_bounds.append(0)
        upper_bounds.append(100)
    for i in range(n):
        initial_guess.append(xos[i])
        lower_bounds.append(-4)
        upper_bounds.append(4)
    for i in range(n):
        initial_guess.append(yos[i])
        lower_bounds.append(-4)
        upper_bounds.append(4)
    for i in range(n):
        initial_guess.append(sigma_xs[i])
        lower_bounds.append(0)
        upper_bounds.append(4)
    for i in range(n):
        initial_guess.append(sigma_ys[i])
        lower_bounds.append(0)
        upper_bounds.append(4)
    for i in range(n):
        initial_guess.append(thetas[i])
        lower_bounds.append(0)
        upper_bounds.append(np.pi)



    # Fitting the model
    popt, pcov = curve_fit(lambda xy, *initial_guess : wrapper_fit_func(xy, n, initial_guess), xy, data.ravel(), p0=initial_guess, bounds=(lower_bounds, upper_bounds))

    # Output new COMP lines to new source description file

    f = open(srcfile+".new", "a")
    for i in range(n):
        f.write(f"COMP {bands[b][1]} {bands[b][2]} {popt[i]:.6f} {popt[n + i]:.3f} {popt[2*n + i]:.3f} {popt[3*n + i]:.3f} {popt[4*n + i]:.3f} {np.degrees(popt[5*n + i]):.2f} 0 0\n")
    f.close()

    # Preparing the plot
    data_fitted = wrapper_fit_func(xy, n, popt).reshape(data.shape)
    residuals = data - data_fitted

    vmin = min(data.min(), data_fitted.min(), residuals.min())
    vmax = max(data.max(), data_fitted.max(), residuals.max())

    fig = plt.figure(figsize=(6*.9, 2*.9))

    plt.rcParams.update({'font.size': 8})

    grid = ImageGrid(fig, 111,
                     nrows_ncols=(1,3),
                     axes_pad=0.15,
                     share_all=True,
                     cbar_location="right",
                     cbar_mode="single",
                     cbar_size="7%",
                     cbar_pad=0.15,
                     )


    # Original image
    im = grid[0].imshow(data*1e3, cmap='coolwarm', origin='lower', extent=[x_mas[0], x_mas[-1], y_mas[0], y_mas[-1]], vmin=vmin*1e3, vmax=vmax*1e3)


########################## NEW ###############################
    grid[0].invert_xaxis()
    if WHICH_CONTOURS[0]:
        extent = [x_mas[0], x_mas[-1], y_mas[0], y_mas[-1]]
        plot_contours(grid[0], data, extent)
##############################################################

    grid[0].set_xlabel('Relative RA (mas)')
    grid[0].set_ylabel('Relative Dec (mas)')
    grid[0].set_title('Original Image')
    # 1849+670
    grid[0].set_xlim( 3, -3)
    grid[0].set_ylim(-3,  3)
    # 3C418
    #grid[0].set_xlim( 1.5, -1.5)
    #grid[0].set_ylim(-1.5,  1.5)
    # OJ287
    #grid[0].set_xlim( 2, -2)
    #grid[0].set_ylim(-2,  2)


    # Gaussian models image
    im = grid[1].imshow(data_fitted*1e3, cmap='coolwarm', origin='lower', extent=[x_mas[0], x_mas[-1], y_mas[0], y_mas[-1]], vmin=vmin*1e3, vmax=vmax*1e3)
    
########################## NEW ###############################
    grid[1].invert_xaxis()
    if WHICH_CONTOURS[1]:
        extent = [x_mas[0], x_mas[-1], y_mas[0], y_mas[-1]]
        plot_contours(grid[1], data_fitted, extent)
############################################################## 
  
    grid[1].set_xlabel('Relative RA (mas)')
    grid[1].set_ylabel('Relative Dec (mas)')
    grid[1].set_title('Gaussian Model')

    # Residuals (original - fit)
    im = grid[2].imshow(residuals*1e3, cmap='coolwarm', origin='lower', extent=[x_mas[0], x_mas[-1], y_mas[0], y_mas[-1]], vmin=vmin*1e3, vmax=vmax*1e3)
    
########################## NEW ###############################
    grid[2].invert_xaxis()
    if WHICH_CONTOURS[2]:
        extent = [x_mas[0], x_mas[-1], y_mas[0], y_mas[-1]]
        plot_contours(grid[2], residuals, extent)
##############################################################

    grid[2].set_xlabel('Relative RA (mas)')
    grid[2].set_ylabel('Relative Dec (mas)')
    grid[2].set_title('Residuals')

    grid[2].cax.colorbar(im, label='Flux density [Jy/beam]', format='%1.2f')

    plt.tight_layout()
    plt.savefig(srcname+"_resid_"+bands[b][0]+".pdf")
