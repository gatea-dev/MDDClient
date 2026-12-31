#!/usr/bin/python3
#################################################################
#
#  ChartDB.py
#     Snap LVC Values : <LVC_filename> <Service> <Tickers> <tSnap>
#
#  REVISION HISTORY:
#      8 JUL 2025 jcs  Created
#
#  (c) 1994-2025, Gatea Ltd.
#################################################################
import sys, time
import libMDDirect

def Log( msg ):
   if msg:
      libMDDirect.Log( msg )
   return

Log( libMDDirect.Version() )


############################################
#
# main()
#
############################################
if __name__ == "__main__":
   #
   # Args : <ChartDB_file> <Service> <Ticker> <FID> [<Num>]
   #
   argc = len( sys.argv )
   mem0 = libMDDirect.MemSizeKb()
   py0  = libMDDirect.NumPyObjects()
   if argc > 1 and ( sys.argv[1] == '-help' ):
      help  = sys.argv[0] + ' <ChartDB_Filename> <Service> '
      help += '<Ticker> <FID> [<Num>]'
      print( help )
      sys.exit()
   try:    file = sys.argv[1]
   except: file = '/RAMDISK//ChartDB/DB/chart.db'
   try:    svc  = sys.argv[2]
   except: svc  = 'bybit'
   try:    tkr  = sys.argv[3]
   except: tkr  = 'BTCUSDT'
   try:    fid  = int( sys.argv[4] )
   except: fid  = 6
   try:    num  = int( sys.argv[5] )
   except: num  = 180
   #
   # Open ChartDB
   #
   Log( f'Querying {num} tix from ( {svc}, {tkr}, {fid} ) from {file}' )
   cdb = libMDDirect.ChartDB( file )
   t0  = time.time()
   fdb = cdb.Snap( svc, tkr, fid, num )
   t1  = time.time()
   vdb = fdb.Values()
   v60 = vdb[-60:]
   v0  = min( vdb )
   v1  = max( vdb )
   s0  = min( v60 )
   s1  = max( v60 )
   t2  = time.time()
   a1  = ( t1 - t0 ) * 1000.0
   a2  = ( t2 - t1 ) * 1000.0
   Log( '%3d : %.2f -> %.2f' % ( len( vdb ), v0, v1 ) )
   Log( '%3d : %.2f -> %.2f' % ( len( v60 ), s0, s1 ) )
   Log( 'Snap in %.2fms; Calc in %.2fms' % ( a1, a2 ) )
   mem1 = libMDDirect.MemSizeKb()
   py1  = libMDDirect.NumPyObjects()
   Log( 'MEM   : %6d vs %6d Kb  : Leak %6d Kb' % ( mem0, mem1, mem1-mem0 ) )
   Log( 'PyObj : %6d vs %6d obj : Leak %6d obj' % ( py0, py1, py1-py0 ) )
   Log( 'Done!!' )
