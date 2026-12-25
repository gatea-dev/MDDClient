#!/bin/bash

SVC=dmaL2
LVL=5
## TBL=6715:10,730:10:2,436:10:2,441:10:2,735:10:2,6700:10
TBL=24601:8,6715:10,730:10,436:10:2,441:10:2,735:10,6700:10,24701:8
if [ -z "${1}" ]; then
   echo "Usage : ${0} <ticker> [<NumLvl>]; Exitting ..."
   exit
fi
TKR=${1}
if [ -n "${2}" ]; then
   LVL=${2}
fi

mddSubscribe -u shaffer -s ${SVC} -t ${TKR}.BOOK -table ${TBL} -level2 ${LVL}
