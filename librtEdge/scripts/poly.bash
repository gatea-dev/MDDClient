#!/bin/bash

SVC=polymarket
LVL=5
TBL=2498:10:1,6715:10,730:10:2,436:10:2,441:10:2,735:10:2,6700:10,2473:10:1
if [ -z "${1}" ]; then
   echo "Usage : ${0} <ticker> [<NumLvl> [<Service>]]; Exitting ..."
   exit
fi
TKR=${1}

mddSubscribe -u tuna-kal -s ${SVC} -t ${TKR} -table ${TBL} -level2 ${LVL}
