#!/bin/bash

SRCDIR=$4

DIFXDIR=$1
DESTDIR=$2
SOURCE=$3

if [ $# -ne 4 ] || [ $1 == "-h" ]; then
    echo "Usage: rundifxstruc.sh <DIFXDIR> <DESTDIR> <SOURCE> <SRCDIR>"
    echo
    echo "DIFXDIR  Root directory of the DiFX output"
    echo "DESTDIR  Destination directory for the corrected data"
    echo "SOURCE   Source to be corrected"
    echo "SRCDIR   Directory containing the model files"
    exit
fi

if [ ! -d $DESTDIR ]; then
    mkdir $DESTDIR
fi

for i in $DIFXDIR/*.input; do
    scan=$(basename --suffix .input $i)
    echo "Working on scan " $scan
    srcname=$(awk '($1 == "SOURCE" && $2 == "0" && $3 == "NAME:"){print $4;}' ${DIFXDIR}/${scan}.calc)
    if [ "$SOURCE" != "" ] && [ "$SOURCE" != "$srcname" ]; then
	continue;
    fi
    cp ${DIFXDIR}/${scan}.* ${DIFXDIR}/*.vex $DESTDIR &> /dev/null
    if [ -f ${SRCDIR}/${srcname}.src ]; then
	echo "Found source description file for source ${srcname}, applying correction to scan ${scan}." | fmt
	difxname=${DIFXDIR}/${scan}.difx/DIFX*
	if [ ! -d ${DESTDIR}/${scan}.difx ]; then
	    mkdir ${DESTDIR}/${scan}.difx
	fi
	difxstruc -i ${DIFXDIR}/${scan}.input -o ${DESTDIR}/${scan}.difx/$(basename $difxname) -s ${SRCDIR}/${srcname}.src -d $difxname
	cp ${DIFXDIR}/${scan}.difx/PCAL* ${DESTDIR}/${scan}.difx/
    else
	cp -r ${DIFXDIR}/${scan}.difx $DESTDIR/
    fi
    if [ ${DESTDIR:0:1} == "/" ]; then
	ABSDIR=$DESTDIR
    else
	ABSDIR=$(pwd)/$DESTDIR
    fi
    for j in input calc; do
	awk -v absdir=$ABSDIR 'function basename(path) { ret = path; if (!ret || ret == "\0") { return "."; } gsub(/\/*$/, "", ret); if (!ret) { return "/"; } gsub(/.*\//, "", ret); return ret; } {if ($2 == "FILENAME:" || $3 == "FILENAME:" || $2 == "FILE:"){filename=basename($NF); printf("%-21s%s\n", substr($0, 0, 20), absdir"/"filename);} else print $0;}' ${DIFXDIR}/${scan}.$j > $DESTDIR/${scan}.$j
    done
done
