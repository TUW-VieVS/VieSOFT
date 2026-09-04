#!/bin/bash

rm configuration.o difxio.o freqsetup.o srcstruc.o difxstruc

gcc -c -o configuration.o configuration.c
gcc -c -o difxio.o difxio.c -lm
gcc -c -o freqsetup.o freqsetup.c
gcc -c -o srcstruc.o srcstruc.c
gcc -o difxstruc main.c configuration.o difxio.o freqsetup.o srcstruc.o -lm
