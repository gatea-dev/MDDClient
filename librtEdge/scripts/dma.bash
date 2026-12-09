#!/bin/bash

SVC=dmaL1
if [ -z "${1}" ]; then
   echo "Usage : ${0} <ticker_file>; Exitting ..."
   exit
fi
TDIR=${HOME}/devel/TREP/libUPA/DMA
TKR=${1}
if [ -n "${2}" ]; then
   SVC=${2}
fi

TBL=6:8:4,32:8,178:8,30:8,22:10:4,25:10:4,31:8,187:8

mddSubscribe -s ${SVC} -t ${TDIR}/${TKR}.tkr -table ${TBL}
