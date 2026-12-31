#!/usr/bin/python
#################################################################
#
#  Pub.py
#     Publish to MDDirect
#
#  REVISION HISTORY:
#     18 MAY 2025 jcs  Created
#
#  (c) 1994-2025, Gatea Ltd.
#################################################################
import os, sys, time
import libMDDirect

def Log( msg ):
   if msg:
      libMDDirect.Log( msg )
   return

class Pub( libMDDirect.rtEdgePublisher ):
   #################################
   ## Constructor
   #################################
   def __init__( self ):
      libMDDirect.rtEdgePublisher.__init__( self )
      self._wl   = {}
      self._nUpd = 0

   #################################
   ## @overrides
   #################################
   def OnConnect( self, msg, bUP ):
      Log( 'CONN.{%s} : %s' % ( bUP, msg ) )

   def OnPubOpen( self, tkr, StreamID ):
      Log( 'OPEN.{%s} : %d' % ( tkr, StreamID ) )
      wdb      = self._wl
      wdb[tkr] = StreamID
      self._Publish( tkr, StreamID, True )

   def OnPubClose( self, tkr, StreamID ):
      Log( 'CLOSE.{%s} : %d' % ( tkr, StreamID ) )
      wdb = self._wl
      if tkr in wdb:
         wdb.pop( tkr )
      return

   def OnIdle( self ):
      wdb = self._wl
      tdb = list( wdb.keys() )
      [ self._Publish( tkr, wdb[tkr] ) for tkr in wdb ]

   #################################
   ## Helpers
   #################################
   def _Publish( self, tkr, StreamID, bImg=False ):
      flds = [ [   5, time.time() ],
               [   6, self._nUpd ],
               [ 215, 'benop ' + tkr ], 
             ]
      nf   = len( flds )
      self.Publish( tkr, StreamID, flds, bImg )
      self._nUpd += 1


############################################
#
# main()
#
############################################
if __name__ == "__main__":
   #
   # -h <hostname> -s <service>
   #
   argc = len( sys.argv )
   svr  = 'localhost:9997'
   svc  = 'mdm'
   if argc < 2:
      fmt  = 'Usage : %s -h <hostname> -s <service> '
      print( fmt % sys.argv[0] )
      sys.exit()
   for i in range( 1,argc,2 ):
      cmd = sys.argv[i]
      try:    val = sys.argv[i+1]
      except: break ## for-i
      low = val.lower()
      if cmd == '-h':     svr  = val
      elif cmd == '-s':   svc  = val
   #
   # Rock and Roll
   #
   Log( libMDDirect.Version() )
   pub = Pub()
   pub.Start( svr, svc )
   try:
      Log( 'Hit <CTRL-C> to quit ...' )
      while True:
         time.sleep( 0.25 )
   except KeyboardInterrupt:
      Log( 'Shutting down ...' )
   pub.Stop()
   Log( 'Done!!' )
