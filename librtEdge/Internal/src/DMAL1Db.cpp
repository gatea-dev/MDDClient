/***************************************************************************** 
*
*  DMAL1Db.cpp
*     DMAL1Cache shared memory (file) layout and reader
*
*  REVISION HISTORY:
*      5 DEC 2026 jcs  Created.
*
*  (c) 1994-2026, Gatea Ltd.
******************************************************************************/
#include <EDG_Internal.h>

using namespace RTEDGE_PRIVATE;

static int _hSz  = sizeof( DMADbHdr );

/////////////////////////////////////////////////////////////////////////////
//
//               c l a s s      D M A L 1 D b
//
/////////////////////////////////////////////////////////////////////////////

////////////////////////////////////////////
// Constructor / Destructor
////////////////////////////////////////////
DMAL1Db::DMAL1Db( const char *file ) :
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

DMAL1Db::~DMAL1Db()
{
   _recs.clear();
   GLmmap::Shutdown();
}


////////////////////////////////////////////
// Access
////////////////////////////////////////////
DMADbHdr &DMAL1Db::db()
{
   DMADbHdr *rtn;

   rtn = (DMADbHdr *)data();
   return *rtn;
}

L1FileRec *DMAL1Db::recs()
{
   char *cp;

   cp  = data();
   cp += _hSz;
   return (L1FileRec *)cp;
}

::DMAData DMAL1Db::GetItem( const char *chan, const char *tkr )
{
   Locker           lck( _mtx );
   ::DMAData        d;
   L1FileRec       *rdb;
   int              nr;
   string           s;
   RecMap::iterator it;

   // 1) Initialize return shit

   s   = MapKey( chan, tkr );
   rdb = recs();
   ::memset( &d, 0, sizeof( d ) );
   if ( (it=_recs.find( s )) != _recs.end() ) {
      nr = (*it).second;
      d  = CopyItem( rdb[nr] ); 
   }
   return d;
}

::DMAData DMAL1Db::CopyItem( L1FileRec &r )
{
   DMADbHdr &h = db();
   ::DMAData d;
   u_int64_t tNs;
   int       nc;

   ::memset( &d, 0, sizeof( d ) );
   nc          = r._ChanID;
   tNs         = gmax( r._Bid._TimeNs, r._Ask._TimeNs );
   tNs         = gmax( tNs, r._Last._TimeNs );
   d._pChan    = h._dma[nc]._name;
   d._pTkr     = r._Symbol;
   d._tCreate  = r._tCreate;
   d._MktCtr   = r._MktCtr;
   d._dbIdx    = r._dbIdx;
   d._dAge     = 0.0; // TODO : dNow() - tNs
   d._nUpd     = r._NumUpd;
   d._nQte     = r._NumQte;
   d._nTrd     = r._NumTrd;
   d._Last     = r._Last;
   d._Open     = r._Open;
   d._High     = r._High;
   d._Low      = r._Low;
   d._Close    = r._Close;
   d._Bid      = r._Bid;
   d._Ask      = r._Ask;
   d._AcVol    = r._AcVol;
   d._Turnover = r._TnOvr;
   return d;
}

Mutex &DMAL1Db::mtx()
{
   return _mtx;
}


////////////////////////////////////////////
// Helpers
////////////////////////////////////////////
void DMAL1Db::Load()
{
   Locker           lck( _mtx );
   DMADbHdr        &h = db();
   L1FileRec       *rdb, r;
   string           s;
   char            *pc, *pt;
   u_int32_t        nc;
   int              i, nd;
   RecMap::iterator it;

   // Walk thru L1FileRec's, storing Record Location

   rdb = recs();
   for ( i=0; i<(int)h._NumRecord; i++ ) {
      r  = rdb[i];
      nc = r._ChanID;
      pc = h._dma[nc]._name;
      pt = r._Symbol;
      s  = MapKey( pc, pt );
      if ( (it=_recs.find( s )) != _recs.end() )
         nd = (*it).second;
      _recs[s] = i;
   }
}

string DMAL1Db::MapKey( const char *chan, const char *tkr )
{
   string s;

   s   = chan;
   s  += LVC_SVCSEP;
   s  += tkr;
   return s;
}
