/***************************************************************************** 
*
*  DMADb.cpp
*     DMAL1Cache shared memory (file) layout and reader
*
*  REVISION HISTORY:
*      5 DEC 2026 jcs  Created.
*     30 DEC 2026 jcs  Build 80: BookStats
*
*  (c) 1994-2026, Gatea Ltd.
******************************************************************************/
#include <EDG_Internal.h>

using namespace RTEDGE_PRIVATE;

static int _hSz  = sizeof( DMADbHdr );
static int _hSz2 = sizeof( DMAL2DbHdr );

/////////////////////////////////////////////////////////////////////////////
//
//                   c l a s s      D M A D b
//
/////////////////////////////////////////////////////////////////////////////

////////////////////////////////////////////
// Constructor / Destructor
////////////////////////////////////////////
DMADb::DMADb( const char *file ) :
   GLmmap( (char *)file, (char *)0, 0, _hSz ),
   _recs(),
   _mtx()
{
   struct stat st;
 
   // Remap to file size

   if ( ::stat( file, &st ) || !isValid() )
      return;
   map( 0, st.st_size );
   if ( !isValid() )
      return;
   if ( !::strcmp( _DMA_SIG_CUR, db()._sig ) )
      Load();
   else
      unmap();
}

DMADb::~DMADb()
{
   _recs.clear();
   GLmmap::Shutdown();
}


////////////////////////////////////////////
// Access
////////////////////////////////////////////
DMADbHdr &DMADb::db()
{
   DMADbHdr *rtn;

   rtn = (DMADbHdr *)data();
   return *rtn;
}

DMAL2DbHdr &DMADb::db2()
{
   DMAL2DbHdr *rtn;

   rtn = (DMAL2DbHdr *)data();
   return *rtn;
}

bool DMADb::IsL2()
{
   return db()._bL2;
}

Mutex &DMADb::mtx()
{
   return _mtx;
}


////////////////////////////////////////////
// L1 Access
////////////////////////////////////////////
L1FileRec *DMADb::L1()
{
   L1FileRec *rdb;
   char      *cp;

   rdb = (L1FileRec *)0;
   if ( !IsL2() ) {
      cp  = data();
      cp += _hSz;
      rdb = (L1FileRec *)cp;
   }
   return rdb;
}

::DMAL1Data DMADb::GetL1Item( const char *chan, const char *tkr )
{
   Locker           lck( _mtx );
   ::DMAL1Data      d;
   L1FileRec       *rdb;
   int              nr;
   string           s;
   RecMap::iterator it;

   // 1) Initialize return shit

   s   = MapKey( chan, tkr );
   ::memset( &d, 0, sizeof( d ) );
   if ( (rdb=L1()) && (it=_recs.find( s )) != _recs.end() ) {
      nr = (*it).second;
      d  = CopyL1Item( rdb[nr] ); 
   }
   return d;
}

::DMAL1Data DMADb::CopyL1Item( L1FileRec &r )
{
   DMADbHdr   &h = db();
   ::DMAL1Data d;
   u_int64_t   tNs;
   int         nc;

   ::memset( &d, 0, sizeof( d ) );
   nc          = r._ChanID;
   tNs         = gmax( r._Bid._TimeNs, r._Ask._TimeNs );
   tNs         = gmax( tNs, r._Last._TimeNs );
   d._pChan    = h._dma[nc]._name;
   d._pTkr     = r._Symbol;
   d._tCreate  = r._tCreate;
   d._tUpd     = r._tUpd;
   d._MktCtr   = r._MktCtr;
   d._dbIdx    = r._dbIdx;
   d._dAge     = 0.0; // TODO : dNow() - tNs
   d._nUpd     = r._NumUpd;
   d._nQte     = r._NumQte;
   d._nTrd     = r._NumTrd;
   d._Last     = CopyL1PrcLvl( r._Last );
   d._Open     = CopyL1PrcLvl( r._Open );
   d._High     = CopyL1PrcLvl( r._High );
   d._Low      = CopyL1PrcLvl( r._Low );
   d._Close    = CopyL1PrcLvl( r._Close );
   d._Bid      = CopyL1PrcLvl( r._Bid );
   d._Ask      = CopyL1PrcLvl( r._Ask );
   d._AcVol    = r._AcVol;
   d._Turnover = r._TnOvr;
   return d;
}

::DMAPrcLvl DMADb::CopyL1PrcLvl( L1PrcLvl &r )
{
   ::DMAPrcLvl d;

   d._Price  = r._Price;
   d._Size   = r._Size;
   d._TimeNs = r._TimeNs;
   d._NumOrd = 0;
   return d;
}


////////////////////////////////////////////
// L2 Access
////////////////////////////////////////////
L2FileRec *DMADb::L2( int dbIdx )
{
   L2FileRec *l2;
   char      *cp;

   l2 = (L2FileRec *)0;
   if ( IsL2() ) {
      cp  = data();
      cp += _hSz2;
      cp += ( dbIdx * L2RecSz() );
      l2  = (L2FileRec *)cp;
   }
   return l2;
}

size_t DMADb::L2RecSz()
{
   DMAL2DbHdr &h = db2();
   size_t      rSz;

   rSz  = sizeof( L2FileRec );
   rSz += ( h._NumPrcLvl * sizeof( dmaPrcLvl ) ); // _Bids
   rSz += ( h._NumPrcLvl * sizeof( dmaPrcLvl ) ); // _Asks
   return rSz;
}

::DMAL2Data DMADb::GetL2Item( const char *chan, const char *tkr )
{
   Locker           lck( _mtx );
   ::DMAL2Data      d;
   L2FileRec       *l2;
   int              nr;
   string           s;
   RecMap::iterator it;

   // 1) Initialize return shit

   s   = MapKey( chan, tkr );
   ::memset( &d, 0, sizeof( d ) );
   if ( L2() && (it=_recs.find( s )) != _recs.end() ) {
      nr = (*it).second;
      l2 = L2( nr );
      d  = CopyL2Item( *l2 );
   }
   return d;
}

static double _prc2dbl( dmaPrice &p )
{
   int8_t    exp = p._exponent;
   double    r64, mul;
   static double _muls[] = { 0.0000000001,
                             0.000000001,
                             0.00000001,
                             0.0000001,
                             0.000001,
                             0.00001,
                             0.0001,
                             0.001,
                             0.01,
                             0.1,
                             1.0,
                             10.0,
                             100.0,
                             1000.0,
                             10000.0,
                             100000.0,
                             1000000.0,
                             10000000.0,
                             100000000.0,
                             1000000000.0,
                             10000000000.0 };

   // Handle exp between -10 and 10

   exp += 10;
   r64  = p._mantissa;
   mul  = InRange( 0, (::int8_t)exp, 20 ) ? _muls[exp] : 1.0;
   r64 *= mul;
   return r64;
}

static DMAPrcLvl _dma2mdd( dmaPrcLvl d )
{
   dmaTimestamp &t = d._Time;
   dmaPrice     &p = d._Price;
   DMAPrcLvl     m;

   m._Price  = p._bDouble ? p._dPrice : _prc2dbl( p );
   m._Size   = d._size;
   m._TimeNs = t._tExch;
   m._NumOrd = d._nOrd;
   return m;
}

::DMAL2Data DMADb::CopyL2Item( L2FileRec &r )
{
   DMADbHdr   &h  = db();
   ::DMAL2Data d;
   DMAPrcLvl   b, a;
   dmaPrcLvl  *bdb, *adb;
   char       *cp;
   int         i, nc;

   ::memset( &d, 0, sizeof( d ) );
   nc          = r._ChanID;
   d._pChan    = h._dma[nc]._name;
   d._pTkr     = r._Symbol;
   d._tCreate  = r._tCreate;
   d._stats    = CopyL2Stats( r._stats );
   d._MktCtr   = r._MktCtr;
   d._dbIdx    = r._dbIdx;
   d._nPrcLvl  = gmin( r._nPrcLvl, _MAX_DMA_PRCLVL );
   /*
    * Elastic in File; TOOD : Elastic in DMAL2Data
    */
   cp   = (char *)&r;
   cp  += sizeof( L2FileRec );
   bdb  = (dmaPrcLvl *)cp;
   cp  += ( r._nPrcLvl * sizeof( dmaPrcLvl ) );
   adb  = (dmaPrcLvl *)cp;
   for ( i=0; i<d._nPrcLvl; i++ ) {
      b          = _dma2mdd( bdb[i] );
      a          = _dma2mdd( adb[i] );
      d._Bids[i] = b;
      d._Asks[i] = a;
      d._TimeNs  = gmax( d._TimeNs, gmax( b._TimeNs, a._TimeNs ) );
   }
   d._dAge     = 0.0; // TODO : dNow() - d._TimeNs
   return d;
}

::DMAL2Stats DMADb::CopyL2Stats( BookStats &bk )
{
   ::DMAL2Stats st;

   st._tUpd    = bk._tUpd;
   st._nUpd    = bk._nUpd;
   st._nTrd    = bk._nTrd;
   st._nBidUpd = bk._nBidUpd;
   st._nAskUpd = bk._nAskUpd;
   st._nIns    = bk._nIns;
   st._nDel    = bk._nDel;
   return st;
}


////////////////////////////////////////////
// Helpers
////////////////////////////////////////////
void DMADb::Load()
{
   Locker           lck( _mtx );
   DMADbHdr        &h = db();
   L1FileRec       *db1, l1;
   L2FileRec       *l2;
   string           s;
   char            *pc, *pt;
   u_int32_t        nc;
   int              i, nd;
   RecMap::iterator it;

   // Walk thru L1FileRec's, or L2FileRec's storing Record Location

   db1 = L1();
   for ( i=0; ( db1 || L2() ) && i<(int)h._NumRecord; i++ ) {
      if ( db1 ) {
         l1 = db1[i];
         nc = l1._ChanID;
         pc = h._dma[nc]._name;
         pt = l1._Symbol;
      }
      else {
         l2 = L2( i );
         nc = l2->_ChanID;
         pc = h._dma[nc]._name;
         pt = l2->_Symbol;
      }
      s  = MapKey( pc, pt );
      if ( (it=_recs.find( s )) != _recs.end() )
         nd = (*it).second;
      _recs[s] = i;
   }
}

string DMADb::MapKey( const char *chan, const char *tkr )
{
   string s;

   s   = chan;
   s  += LVC_SVCSEP;
   s  += tkr;
   return s;
}
