#!/bin/bash

SVC=factset
if [ -z "${1}" ]; then
   echo "Usage : ${0} <ticker_file>; Exitting ..."
   exit
fi
TDIR=${HOME}/devel/TREP/libUPA/FSET
TKR=${1}
if [ -n "${2}" ]; then
   SVC=${2}
fi

TBL=6:8:2,32:8,178:8,30:8,22:10:2,25:10:2,31:8,1021:8

mddSubscribe -s ${SVC} -t ${TDIR}/${TKR}.tkr -table ${TBL}
