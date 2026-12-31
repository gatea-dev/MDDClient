#!/usr/bin/python3
#################################################################
#
#  PerpSpread.py
#     Crypto: Perpetual.MID - Spot.MID
#
#  REVISION HISTORY:
#     19 JUL 2025 jcs  Created
#
#  (c) 1994-2025, Gatea Ltd.
#################################################################
import math, sys, time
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
   # Args : <LVC_filename> <Svc,SpotTkr> <Svc,PerpTkr>
   #
   argc = len( sys.argv )
   if argc < 3:
      help  = sys.argv[0] + ' <LVC_filename> <Svc,SpotTkr> <Svc,PerpTkr>'
      print( help )
      sys.exit()
   try:    file = sys.argv[1]
   except: file = './cache.lvc'
   try:    spot = sys.argv[2]
   except: spot = 'bybit,BTCUSDT'
   try:    perp = sys.argv[3]
   except: perp = 'bybit-perpetual,BTCUSDT'
   try:
      ( svcS, tkrS ) = spot.split(',')
      ( svcP, tkrP ) = perp.split(',')
   except Exception as x:
      Log( 'ERROR : ' + str( s ) )
      sys.exit()
   #
   # Open LVC
   #
   lvc  = libMDDirect.LVC()
   lvc.Open( file )
   #
   # Rock and Roll
   #
   spot = lvc.Snap( svcS, tkrS )
   perp = lvc.Snap( svcP, tkrP )
   try:
      bidS = spot.GetField( 22 ).GetAsDouble() 
      askS = spot.GetField( 25 ).GetAsDouble() 
      midS = math.sqrt( bidS*askS )
   except Exception as x:
      Log( 'SPOT.ERROR : ' + str( x ) )
      Log( lvc.Close() )
      sys.exit()
   try:
      bidP = perp.GetField( 22 ).GetAsDouble() 
      askP = perp.GetField( 25 ).GetAsDouble() 
      midP = math.sqrt( bidP*askP )
   except Exception as x:
      Log( 'PERP.ERROR : ' + str( x ) )
      Log( lvc.Close() )
      sys.exit()
   Log( 'Spread = %.4f' % ( midP - midS ) )
   Log( 'Done!!' )
