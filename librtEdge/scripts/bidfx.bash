#!/bin/bash

SVC=bidfx
TBL=134:12:3,1025:10,22:10:3,25:10:3,1008:10
if [ -z "${1}" ]; then
   echo "Usage : ${0} <ticker_file>; Exitting ..."
   exit
fi
TKR=${1}

export _TKR_LEN=32
mddSubscribe -u shaffer -s ${SVC} -t ${TKR} -table ${TBL}
