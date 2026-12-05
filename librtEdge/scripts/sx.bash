#!/bin/bash

SVC=sx.bet
LVL=5
TBL=6715:10,730:12:1,436:10:2,441:10:2,735:12:1,6700:10
if [ -z "${1}" ]; then
   echo "Usage : ${0} <ticker> [<NumLvl> [<Service>]]; Exitting ..."
   exit
fi
TKR=${1}

mddSubscribe -u tuna-kal -s ${SVC} -t "${TKR}" -table ${TBL} -level2 ${LVL}
