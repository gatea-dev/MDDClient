#!/usr/bin/python
#################################################################
#
#  DMADump.py
#     Snap DMA Values : <DMA_filename> <Service> <Tickers> <tSnap>
#
#  REVISION HISTORY:
#     30 DEC 2026 jcs  Created
#
#  (c) 1994-2026, Gatea Ltd.
#################################################################
import sys, time
import libMDDirect

_ALL        = '*'
_ANSI_CLEAR = '\033[H\033[m\033[J'

def Log( msg ):
   if msg:
      libMDDirect.Log( msg )
   return

Log( libMDDirect.Version() )

## Hard-Coded Stuff

#######################
# Dump one rtEdgeData
#
# @param rtData : rtEdgeData instance
# @param fids : CSV list of fieds to dump; None for all
# @return string-ified dump of 1 ticker 
#######################
def Dump( rtData, fids=None ):
   dmp = 'None'
   if rtData:
      if fids:
         dmp = '%s,%s,' % ( rtData._svc, rtData._tkr )
         for fid in fids:
            try:    val = rtData.GetField( fid ).GetAsString()
            except: val = '-'
            dmp += val + ','
      else:
         dmp = rtData.Dump( bFldTy=True )
   return dmp

############################################
#
# main()
#
############################################
if __name__ == "__main__":
   #
   # Args : <DMA_filename> -s <Service> -t <Tickers : CSV,file or __ALL__>
   #
   argc = len( sys.argv )
   mem0 = libMDDirect.MemSizeKb()
   py0  = libMDDirect.NumPyObjects()
   if argc < 3:
      help  = 'Usage : ' + sys.argv[0] 
      help += ' -h <hostname> -s <service> -t <tickers CSV,file or *>'
      print( help )
      sys.exit()
   file = sys.argv[1]
   svc  = _ALL
   tkrs = _ALL
   tdb  = []
   for i in range( 2,argc,2 ):
      cmd = sys.argv[i]
      try:    val = sys.argv[i+1]
      except: break ## for-i
      try:    r64 = float( val )
      except: r64 = None
      low = val.lower()
      if cmd == '-s':   svc  = val
      elif cmd == '-t': tkrs = val
   try:
      fp  = open( tkrs, 'rb' )
      tdb = [ tkr.strip('\n').strip('\r') for tkr in fp.readlines() ]
      fp.close()
   except:
      tdb = [ tkr.strip('\n').strip('\r') for tkr in tkrs.split(',') ]
   nt = len( tdb )
   if not nt:
      nt = 'ALL'
   #
   # Open LVC
   #
   dma  = libMDDirect.DMA()
   dma.Open( file )
   bL2  = dma.IsL2()
   bAll = ( tdb[0] == _ALL )
   #
   # Rock and Roll
   #
   if bAll:
      Log( f'Snapping {nt} tkrs from {file}' )
      rdb = dma.SnapAll()
      d0  = int( 1000.0 * dma.dSnap() )
      nr  = len( rdb )
      print( f'{nr} snapped in {d0}ms' )
      if bL2: [ Log( bk.Dump() ) for bk in rdb ]
      else:   [ Log( Dump( rtData ) ) for rtData in rdb ]
   else:
      try:
         run = True;
         while run:
            print( _ANSI_CLEAR )
            for tkr in tdb:
               rc = dma.Snap( svc, tkr )
               if not rc: Log( f'( {svc},{tkr} ) not found' )
               elif bL2:  Log( rc.Dump() )
               else:      Log( Dump( rc ) )
            inp = input( f'Hit <ENTER> to refresh; <CTRL-C> to exit ...' )
      except KeyboardInterrupt:
         Log( 'Shutting down ...' )
   Log( dma.Close() )
   mem1 = libMDDirect.MemSizeKb()
   py1  = libMDDirect.NumPyObjects()
   Log( 'MEM   : %6d vs %6d Kb  : Leak %6d Kb' % ( mem0, mem1, mem1-mem0 ) )
   Log( 'PyObj : %6d vs %6d obj : Leak %6d obj' % ( py0, py1, py1-py0 ) )
   Log( 'Done!!' )
