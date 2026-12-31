#!/usr/bin/python3
#################################################################
#
#  MDDMon.py
#     Subscribe to MDDirect
#
#  REVISION HISTORY:
#     20 JAN 2022 jcs  Created (Sub.py)
#     12 OCT 2026 jcs  Created (from Sub.py)
#     20 OCT 2026 jcs  SMTP
#     30 OCT 2026 jcs  bMailAlways
#      2 NOV 2026 jcs  to : list
#
#  (c) 1994-2026, Gatea Ltd.
#################################################################
import json, math, os, subprocess, statistics, sys, time
import libMDDirect
import SMTP

## \cond

## \brief Flow Rate Output Config

c_hdr   = 'Num,Name,NumRec,NumByte,NumMsg,Rate'
c_hdrP  = c_hdr + ',qMsg,qByte,qPct'
c_cWid  = [ 3,-40,6,7,6,5 ]
c_cWidP = c_cWid + [ 5,5,4 ]
c_HDB   = { True : c_hdrP.split(','), False : c_hdr.split(',') }
c_WDB   = { True : c_cWidP,           False : c_cWid }

## \brief Channel types
_CHAN_SUB = 0 
_CHAN_PUB = 1 
_CHAN_PMP = 2 

## \brief Alert Types
_ALERT_NONE   = 0  ## No Alert
_ALERT_SVC_UP = 1  ## Service UP
_ALERT_CV     = 2  ## Coefficient of Variance
_ALERT_QPCT   = 3  ## Pump Queue Pct
_ALERTS       = { 'SvcUP' : _ALERT_SVC_UP,
                  'CV'    : _ALERT_CV,
                  'qPct'  : _ALERT_QPCT,
                }

###############################
# Format row of tabular data
#
# @param cols : Values in  to  : Messge to log 
# @param cWid : Column Widths; negative to left justify
# @return Formatted row as string
###############################
def FmtRow( cols, cWid ):
   nc  = min( len( cols ), len( cWid ) )
   row = ''
   for c in range( nc ):
      col  = cols[c]
      wid  = cWid[c]
      cSz  = int( math.fabs( wid ) )
      row += f'%{wid}s ' % str( col )[:cSz]
   return row

###############################
# Format row of tabular data
#
# @param cWid : Column Widths
# @return Formatted row as string
###############################
def FmtUL( cWid ):
   nc = len( cWid )
   ul = ''
   for c in range( nc ):
      cSz = int( math.fabs( cWid[c] ) )
      ul += '-' * cSz
      ul += ' '
   return ul

###############################
# Log message w/ time
#
# @param msg : Messge to log
###############################
def Log( msg ):
   if msg:
      libMDDirect.Log( msg )
   return

###############################
# Return string-ified time as YYYY-MM-DD HH:MM:SS
#
# @param t - (optional) UnixTime; Default now
# @return string-ified time as YYYY-MM-DD HH:MM:SS
###############################
def DateTime( t=time.time() ):
   l   = time.localtime( t )
   rc  = '%04d-%02d-%02d' % ( l.tm_year, l.tm_mon, l.tm_mday )
   rc += ' '
   rc += '%02d:%02d:%02d' % ( l.tm_hour, l.tm_min, l.tm_sec )
   return rc


###############################
# Open and read file as ASCII
#
# @param pFile : Filename
# @return [ line1, line2, ... ]
###############################
def ReadFile( pFile ):
   try:
      fp = open( pFile, encoding='ascii' )
      s  = fp.readlines()
      fp.close()
   except:
      s  = []
   return s

## \endcond


## \cond
######################################
#                                    #
#           T i c k e r              #
#                                    #
######################################
## \endcond
## @class Ticker
#
# MDD Subscription Stream
#
class Ticker:
   #################################
   # Constructor
   #
   # @param js - Config dict
   # @param now - Current UnixTime 
   #################################
   def __init__( self, js, now ):
      try:    self._svc    = js['service']
      except: self._svc    = None
      try:    self._tkr    = js['ticker']
      except: self._tkr    = None
      try:    self._fid    = js['field']
      except: self._fid    = None
      try:    self._tWait  = js['waitSec']
      except: self._tWait  = None
      try:    self._action = js['action']
      except: self._action = None
      self._tStart   = now
      self._StreamID = 0
      self._nUpd     = 0

   """ ############## Access / Mutator ############## """

   #################################
   # Return True if updates received or aged out
   #
   # @param now - Current UnixTime 
   # @return True if updates received or aged out
   #################################
   def IsDone( self, now ):
      age = now - self._tStart 
      return( self.IsOK() or ( age > self._tWait ) )

   #################################
   # Return True if updates received
   #
   # @return True if updates received
   #################################
   def IsOK( self ):
      return( self._nUpd > 1 )

   #################################
   # Return True if valid
   #
   # @return True if valid
   #################################
   def IsValid( self ):
      return( self._svc and self._tkr and self._tWait )

""" Ticker """


## \cond
######################################
#                                    #
#            S u b                   #
#                                    #
######################################
## \endcond
## @class Sub
#
# MDD Subscription Channel
#
class Sub( libMDDirect.rtEdgeSubscriber ):
   #################################
   # Constructor
   #
   # @param js - Config dict
   #################################
   def __init__( self, js ):
      libMDDirect.rtEdgeSubscriber.__init__( self )
      try:    self._host = js['host']
      except: self._host = 'localhost:9998'
      try:    self._user = js['usr']
      except: self._user = sys.argv[0]
      try:    tdb = js['tkrs']
      except: tdb = []
      self._tkrs     = []
      self._tkrsByID = {}
      now            = time.time()
      for ts in tdb:
         tkr = Ticker( ts, now )
         if tkr.IsValid():
            self._tkrs += [ tkr ]
      return

   """ ############## Access / Operations ############## """

   #################################
   # Fire it up
   #################################
   def RunMDD( self ):
      self.Start( self._host, self._user )
      sid = 6120
      IDB = self._tkrsByID
      for tkr in self._tkrs:
         tkr._StreamID = sid
         IDB[sid]      = tkr
         Log( f'Subscribe( {tkr._svc}, {tkr._tkr}, {sid} )' )
         self.Subscribe( tkr._svc, tkr._tkr, sid )
         sid += 1
      return

   #################################
   # Return list of [ svc, tkr, nUpd ]
   #
   # @return [ [ svc1, tkr1, nUpd1 ], [ svc2, tkr2, nUpd2 ], ... ]
   #################################
   def Results( self ):
      return [ [ t._svc, t._tkr, t._nUpd ] for t in self._tkrs ]

   #################################
   # Return True if all Tickers are Done
   #
   # @param now - Current UnixTime 
   # @return True if all Tickers are Done
   #################################
   def IsDone( self, now ):
      bdb = [ tkr.IsDone( now ) for tkr in  self._tkrs ]
      return( False not in bdb )

   """ ############## libMDDirect.rtEdgeSubscriber Notifications ############## """

   #################################
   # @overload
   #################################
   def OnConnect( self, msg, bUP ):
      Log( 'CONN.{%s} : %s' % ( bUP, msg ) )

   def OnService( self, svc, bUP ):
      pass ## Log( 'SVC.{%s} : %s' % ( bUP, svc ) )

   def OnData( self, mddMsg ):
      IDB = self._tkrsByID
      sid = mddMsg.UserArg()
      svc = mddMsg.Service()
      tkr = mddMsg.Ticker()
      if sid in IDB:
         tkr = IDB[sid]
         fid = tkr._fid
         if not fid or mddMsg.GetField( fid ):
            tkr._nUpd += 1
      return

""" class Sub """


## \cond
######################################
#                                    #
#        F l o w S t a t             #
#                                    #
######################################
## \endcond
## @class FlowStat
#
# MDD Subscription Channel Flow Stats
#
# Member | Description
# --- | ---
# _nChan | Channel Number
# _mon0 | libMDDirect.EdgMon - Snap 1
# _mon1 | libMDDirect.EdgMon - Snap 2
# _tSlp | Snap Interval
# _name | Snap Interval
# _numRec | Num Records
# _nByte | Num Byte Interval
# _nMsg | Num Msg in Interval
# _mps | Msg/Sec
#
class FlowStat:
   ###########################
   # Constructor
   #
   # @param nChan - Channel Number
   # @param mon0 - 1st EdgChanStats Snap
   # @param mon1 - 2nd EdgChanStats Snap
   # @param tSlp - Snap Interval
   # @param bDst - True if by destination
   ###########################
   def __init__( self, nChan, mon0, mon1, tSlp, bDst ):
      self._nChan  = nChan
      self._mon0   = mon0
      self._mon1   = mon1
      self._tSlp   = tSlp
      pn           = mon0.objname
      pd           = mon0.dstConn
      NDB          = { True : pd, False : f'{pn}@{pd[:40]}' }
      self._name   = NDB[bDst]
      self._numRec = mon0.numRec
      self._nByte  = mon1.nByte - mon0.nByte
      self._nMsg   = mon1.nMsg  - mon0.nMsg
      self._mps    = int( self._nMsg / self._tSlp )
      self.qMsg    = None
      self.qByte   = None
      self.qPct    = None
      self.bPmp    = False
      try:
         self.qMsg  = max( mon0.qMsg,  mon1.qMsg  )
         self.qByte = max( mon0.qByte, mon1.qByte )
         self.qPct  = max( mon0.qPct,  mon1.qPct  )
         self.bPmp  = True
      except:
         pass
      return


   """ ############## Access / Operations  ############## """

   ###########################
   # Return list of values
   #
   # @return list of values [ nChan, name, numRec, ... ]
   ###########################
   def Get( self ):
      rc = [ self._nChan,
             self._name,
             self._numRec,
             self._nByte,
             self._nMsg,
             self._mps,
             self.qMsg,
             self.qByte,
             self.qPct
           ]
      return rc

   ###########################
   # Dump to string
   #
   # @return Stats in string
   ###########################
   def Dump( self ):
      n   = self._nChan
      pn  = self._name
      nr  = self._numRec
      nb  = self._nByte
      nm  = self._nMsg
      mps = self._mps
      qm  = self.qMsg
      qb  = self.qByte
      qp  = self.qPct
      rc  =  f'[{n}] {pn} : numRec={nr}; nb={nb}; nm={nm}; mps={mps}'
      if self.bPmp:
         rc +=  f'; qMsg={qm}; qByte={qb}; qPct={qp}%'
      return rc

""" class FlowStat """


## \cond
######################################
#                                    #
#        F l o w A l e r t           #
#                                    #
######################################
## \endcond
## @class FlowAlert
#
# ChanFlowMon Alert Definition
#
# Member | Description
# --- | ---
# _FlowMon | ChanFlowMon
# _Type | _ALERT_XXX Type
# _Trigger | Trigger
#
class FlowAlert:
   ###########################
   # Constructor
   #
   # @param mon - ChanFlowMon
   # @param js - Config dict : { 'type' : 'qPct', 'Trigger' : 25.0 }
   ###########################
   def __init__( self, mon, js ):
      self._FlowMon = mon
      try:    self._Type    = _ALERTS[js['type']]
      except: self._Type    = None
      try:    self._Trigger = js['Trigger']
      except: self._Trigger = None

   """ ############## Access / Operations  ############## """

   ###########################
   # Run Alert; Return None if OK; Error String if Alert
   #
   # @param fdb - [ FlowStat1, FlowStat2, ... ]
   # @return None if OK; Error String if Alert
   ###########################
   def Execute( self, fdb ):
      rc  = None
      aTy = self._Type
      if aTy == _ALERT_SVC_UP:
         rc = self._SvcCheck( fdb )
      elif aTy == _ALERT_CV:
         rc = self._CV( fdb )
      elif aTy == _ALERT_QPCT:
         rc = self._qPct( fdb )
      return rc

   """ ############## (private) Helpers ############## """
## \cond
   ###########################
   # Check if all Publication Channel Services are UP
   #
   # @param fdb - [ FlowStat1, FlowStat2, ... ]
   # @return None if all Pub Services are UP; Error string if not
   ###########################
   def _SvcCheck( self, fdb ):
      flo  = self._FlowMon
      svcs = flo._chanIDs
      ns   = len( svcs )
      if not flo.IsPub() or not ns:
         return None
      live = [ fs._name.split('@')[0] for fs in fdb ]
      err  = []
      for svc in svcs:
         if svc not in live:
            err += [ f'{svc} DOWN' ]
      return self._Return( err )

   ###########################
   # Check if Subscription Channel CV is within tolerance
   #
   # @param fdb - [ FlowStat1, FlowStat2, ... ]
   # @return None if Subscription CV's are in tolerance; Error string if not
   ###########################
   def _CV( self, fdb ):
      flo = self._FlowMon
      if not flo.IsSub():
         return None
      cdb = flo.CV( fdb )
      hdr = c_hdr.split(',')[2:]
      cv  = flo.CV( fdb )
      ns  = min( len( hdr ), len( cv ) )
      err = []
      tgr = self._Trigger
      for i in range( ns ):
         h = hdr[i]
         v = cv[i]
         if v > tgr:
            err += [ f'CV.{h} ; {v} > {tgr}' ]
      return self._Return( err )

   ###########################
   # Check if Pump Channel qPct are within tolerance
   #
   # @param fdb - [ FlowStat1, FlowStat2, ... ]
   # @return None if Pump qPct within tolerance; Error string if not
   ###########################
   def _qPct( self, fdb ):
      flo  = self._FlowMon
      if not flo.IsPump():
         return None
      err = [] 
      tgr = self._Trigger
      for fs in fdb:
         pn = fs._name
         if fs.qPct > tgr:
            err += [ f'{pn} Queue {fs._qPct}% > {tgr}%' ] 
      return self._Return( err )

   ###########################
   # Format Return Value from Error list
   #
   # @param err - Error list; Empty if no error
   # @return Formatted Error String
   ###########################
   def _Return( self, err ):
      if len( err ):
         return err ## '\n'.join( err )
      return None

## \endcond

""" class FlowAlert """


## \cond
######################################
#                                    #
#       C h a n F l o w M o n        #
#                                    #
######################################
## \endcond
## @class ChanFlowMon
#
# MDD Channel Flow Monitor from Edge3 Stats
#
# Member | Description
# --- | ---
# _file  | Edge3 Stat File
# _tSlp  | Snap Interval
# _bDst  | True to use dstConn; False for objname
# _chTy  | Channel Type : _CHAN_XXX
# _nChan | List of Channel Numbers of interest
#
class ChanFlowMon:
   ###########################
   # Constructor
   #
   # @param file - Stat Filename
   # @param tSlp - Snap Interval
   # @param js - Config dict
   # @param chTy - Channel Type : _CHAN_XXX
   ###########################
   def __init__( self, file, tSlp, js, chTy ):
      self._file  = file
      self._tSlp  = tSlp
      try:    self._bDst = js['bDstConn']
      except: self._bDst = False
      try:    self._chanIDs = js['channels']
      except: self._chanIDs = []
      self._Alert = None
      try:    self._Alert   = FlowAlert( self, js['Alert'] )
      except: self._Alert   = None
      self._chTy  = chTy
      self._nChan = []
      #
      # OK, figure out which channels to monitor
      #
      mon0  = libMDDirect.EdgMon( self._file )
      CDB   = { _CHAN_PUB : mon0._Pub, 
                _CHAN_SUB : mon0._Sub,
                _CHAN_PMP : mon0._Pump }
      chans = CDB[chTy]
      ns    = len( chans )
      mon0.Close()
      chanIDs = self._chanIDs
      if not len( chanIDs ):
         self._nChan = list( range( ns ) )
         return
      bPmp = self.IsPump()
      for i in range( ns ):
         ch  = chans[i]
         NDB = { True : ch.dstConn, False : ch.objname }
         pn  = NDB[self._bDst]
         for id in chanIDs:
            BDB = { True : id in pn, False : pn.startswith( id ) }
            if BDB[bPmp]:
               self._nChan += [ i ]
               break ## for-id
      return

   """ ############## Access  ############## """

   ###########################
   # Return True if Subscription Channels
   #
   # @return True if Subscription Channels
   ###########################
   def IsSub( self ):
      return( self._chTy == _CHAN_SUB )

   ###########################
   # Return True if Publication Channels
   #
   # @return True if Publication Channels
   ###########################
   def IsPub( self ):
      return( self._chTy == _CHAN_PUB )

   ###########################
   # Return True if Pump Channels
   #
   # @return True if Pump Channels
   ###########################
   def IsPump( self ):
      return( self._chTy == _CHAN_PMP )

   """ ############## Operations  ############## """

   ###########################
   # Check Flow
   #
   # @return [ FlowStat1, FlowStat2, ... ]
   ###########################
   def FlowCheck( self ):
      nChan = self._nChan
      chTy  = self._chTy
      mon0  = libMDDirect.EdgMon( self._file )
      CDB   = { _CHAN_PUB : mon0._Pub, 
                _CHAN_SUB : mon0._Sub, 
                _CHAN_PMP : mon0._Pump }
      cdb   = CDB[chTy]
      FDB   = []
      nl    = len( nChan )
      #
      # 1st Snap
      #
      mon0.Snap()
      ch0 = [ cdb[n] for n in nChan ]
      nb0 = [ ch.nByte for ch in ch0 ]
      time.sleep( 1.0 )
      #
      # 2nd Snap
      #
      mon1 = libMDDirect.EdgMon( self._file )
      CDB   = { _CHAN_PUB : mon1._Pub,
                _CHAN_SUB : mon1._Sub,
                _CHAN_PMP : mon1._Pump }
      cdb   = CDB[chTy]
      time.sleep( self._tSlp )
      mon1.Snap()
      ch1 = [ cdb[n] for n in nChan ]
      for i in range( nl ):
         FDB += [ FlowStat( nChan[i], ch0[i], ch1[i], self._tSlp, self._bDst ) ]
      mon0.Close()
      mon1.Close()
      return FDB

   ###########################
   # Calc and Return Std Dev : [ numRec, nByte, nMsg, mps ]
   #
   # @param fdb - [ FlowStat1, FlowStat2, ... ]
   # @return StDev as [ numRec, nByte, nMsg, mps ]
   ###########################
   def StDev( self, fdb ):
      return [ int( statistics.stdev( [ fs._numRec for fs in fdb ] ) ),
               int( statistics.stdev( [ fs._nByte  for fs in fdb ] ) ),
               int( statistics.stdev( [ fs._nMsg   for fs in fdb ] ) ),
               int( statistics.stdev( [ fs._mps    for fs in fdb ] ) )
             ]

   ###########################
   # Calc and Return Coefficient of Variation = StDev / mean
   #
   # @param fdb - [ FlowStat1, FlowStat2, ... ]
   # @return CV as [ numRec, nByte, nMsg, mps ]
   ###########################
   def CV( self, fdb ):
      sdb = self.StDev( fdb )
      ns  = len( sdb )
      udb = [ statistics.mean( [ fs._numRec for fs in fdb ] ),
              statistics.mean( [ fs._nByte  for fs in fdb ] ),
              statistics.mean( [ fs._nMsg   for fs in fdb ] ),
              statistics.mean( [ fs._mps    for fs in fdb ] )
            ]
      cv = []
      for i in range( ns ):
         try:    cv += [ round( 100.0 * sdb[i] / udb[i], 2 ) ]
         except: cv += [ 0.0 ]
      return cv

""" class ChanFlowMon """


############################################
#
# main()
#
############################################
if __name__ == "__main__":
   #
   # <json_cfg_file> [bMailAlways]
   #
   argc = len( sys.argv )
   try:    js = json.loads( ''.join( ReadFile( sys.argv[1] ) ) )
   except Exception as x: Log( x )
   bMailAlways = ( argc > 2 )
   #
   # Subscription Flow
   #
   alerts = []
   summ   = []
   Log( DateTime() )
   if 'Edge3Stats' in js:
      es  = js['Edge3Stats']
      try:    cout = es['stdout']
      except: cout = False
      pf  = es['StatFile']
      slp = es['Interval']
      pn  = 'Consumer,Producer,Pump'.split(',')
      np  = len( pn )
      for i in range( np ):
         k = pn[i]
         if k not in es:
            continue ## for-k
         chTy = i 
         flo  = ChanFlowMon( pf, slp, es[k], chTy )
         bPmp = flo.IsPump()
         pf   = flo._file
         wip  = [ f'============= {slp}s {k} Flow Check from {pf} =============' ]
         fdb  = flo.FlowCheck()
         nf   = len( fdb )
         hdr  = c_HDB[bPmp]
         wid  = c_WDB[bPmp]
         wip += [ FmtRow( hdr, wid ) ]
         wip += [ FmtUL( wid ) ]
         wip += [ FmtRow( fs.Get(), wid ) for fs in fdb ]
         if flo.IsSub() and nf:
            std = 'xx,Standard Deviation'.split(',') + flo.StDev( fdb )
            cv  = 'xx,Coefficient of Variation (%)'.split(',') + flo.CV( fdb )
            wid = c_WDB[False]
            wip += [ FmtRow( std, wid ) ]
            wip += [ FmtRow( cv, wid ) ]
         if flo._Alert:
            alerts += [ [ flo._Alert, fdb ] ]
         if cout: Log( '\n'.join( wip ) )
         summ += wip
   #
   # Flow Errors
   #
   errs = [ a.Execute( fdb ) for ( a, fdb ) in alerts ]
   smtp = []
   for edb in errs:
      if edb:
         smtp += [ f'ALERT : {e}' for e in edb ]
   #
   # Actual Updates from Publishers
   #
   if 'Subscribe' in js:
      sub = Sub( js['Subscribe'] )
      pu  = sub._user
      ph  = sub._host
      Log( f'============= Real-Time Check from {pu}@{ph} =============' )
      sub.RunMDD()
      try:
         while not sub.IsDone( time.time() ):
            time.sleep( 0.250 )
      except KeyboardInterrupt:
         Log( 'Shutting down ...' )
      sub.Stop()
      tdb = sub._tkrs
      adb = []
      for t in tdb:
         svc = t._svc
         tkr = t._tkr
         fid = t._fid
         nu  = t._nUpd
         if not t.IsOK():
            err  = f'ALERT : ( {svc},{tkr},{fid} ) : {nu} updates'
            err += f'; Action = {t._action}'
            Log( err )
            smtp += [ err ]
            adb  += [ t._action ]
      adb = list( set( adb ) )
      if None in adb: adb.remove( None )
      for cmd in adb:
         Log( f'ACTION : {cmd}' )
         smtp += [ f'ACTION : {cmd}' ]
         res  = subprocess.run( cmd.split( ' ' ), timeout=10 )
   #
   # Fire Alerts
   #
   tm = DateTime()
   na = len( smtp )
   smtp.insert( 0, f'{tm} ============= {na} ALERTS =============' )
   if ( bMailAlways or na ) and ( 'SMTP' in js ):
      ss = js['SMTP']
      try:
         host = ss['server']
         port = ss['port']
         try:    usr = ss['user']
         except: usr = None
         try:    pwd = ss['password']
         except: pwd = None
         try:    dst = ss['to']
         except: dst = ''
         if type( dst ) == type( '' ):
            dst = dst.split( ',' )
         src  = ss['from']
         body = '\n'.join( smtp[1:] ) + '\n' + '\n'.join( summ )
         sTy  = 'ALERTS'
         subj = f'MDDMon {sTy} @ {tm}'
         nb   = len( body )
         for to in dst:
            mail = SMTP.SendText( host, port, usr, pwd )
            rtn = mail.SendText( src, to, body, subj )
            Log( f'SendText( {src}, {to} ) [{nb} bytes] : {rtn}' )
            mail.Quit()
      except Exception as x:
         Log( x )
   if cout: Log( '\n'.join( smtp ) )
   Log( 'Done!!' )
