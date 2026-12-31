/******************************************************************************
*
*  DMADump.cpp
*
*  REVISION HISTORY:
*      8 DEC 2026 jcs  Created (from LVCDump.cpp)
*     25 DEC 2026 jcs  Build 80: L1 / L2 
*
*  (c) 1994-2026, Gatea Ltd.
******************************************************************************/
#include <librtEdge.h>

using namespace RTEDGE;

typedef std::vector<int>      Ints;
typedef hash_set<std::string> StringSet;

/////////////////////////////////////
// Version
/////////////////////////////////////
const char *DMADumpID()
{
   static std::string s;
   const char   *sccsid;

   // Once

   if ( !s.length() ) {
      char bp[K], *cp;

      cp  = bp;
      cp += sprintf( cp, "@(#)DMADump Build %s ", _MDD_LIB_BLD );
      cp += sprintf( cp, "%s %s Gatea Ltd.\n", __DATE__, __TIME__ );
      cp += sprintf( cp, rtEdge::Version() );
      s   = bp;
   }
   sccsid = s.data();
   return sccsid+4;
}

static const char *HMS( u_int64_t tNano, std::string &s )
{
   const char *ps = rtEdge::pDateTimeUs( s, _NANOs * tNano );

   s.assign( ps+11, 8 );
   return s.data();
}

static const char *HMSms( u_int64_t tNano, std::string &s )
{
   const char *ps = rtEdge::pDateTimeUs( s, _NANOs * tNano );

   s.assign( ps+11, 12 );
   return s.data();
}

static void _DumpBook( Message *msg )
{
   DMAL2Data  &l2  = msg->L2();
   DMAL2Stats &bs  = l2._stats;
   DMAPrcLvl   b, a;
   std::string tv;
   char       *cp, bp[K];

   printf( "[%06d] ( %s, %s )", l2._dbIdx, l2._pChan, l2._pTkr );
   printf( "; nUpd=%d; tUpd=%s\n", bs._nUpd, HMSms( bs._tUpd, tv ) );
   printf( "   nOrd Bid Time BidSz Bid Prc | Ask Prc AskSz Ask Time nOrd\n" );
   printf( "   ---- -------- ----- ------- | ------- ----- -------- ----\n" );
   for ( int i=0; i<10; i++ ) {
      b = l2._Bids[i];
      a = l2._Asks[i];
      if ( !b._TimeNs && !a._TimeNs )
         break;
      cp  = bp;
      cp += sprintf( cp, "   " );
      cp += sprintf( cp, "%4d ", b._NumOrd );
      cp += sprintf( cp, HMS( b._TimeNs, tv ) );
      cp += sprintf( cp, " " );
      cp += sprintf( cp, "%5d ", (int)b._Size );
      cp += sprintf( cp, "%7.3f ", b._Price );
      cp += sprintf( cp, "| " );
      cp += sprintf( cp, "%7.3f ", a._Price );
      cp += sprintf( cp, "%5d ", (int)a._Size );
      cp += sprintf( cp, HMS( a._TimeNs, tv ) );
      cp += sprintf( cp, " " );
      cp += sprintf( cp, "%4d ", a._NumOrd );
      cp += sprintf( cp, "\n" ); 
      printf( bp );
   }
}

static void _DumpOne( Message *msg, Ints &fids )
{
   const char *svc = msg->Service();
   const char *tkr = msg->Ticker();
   const char *pt;
   Field      *fld;
   std::string tm, sm;
   char        hdr[4*K], *cp;
   size_t      i, nf;
   int         nd;

   // L2??

   if ( msg->IsL2() ) {
      _DumpBook( msg );
      return;
   }

   /*
    * 1) Header
    */
   DMAL1Data  &l1  = msg->L1();

   pt = msg->pDateTimeMs( tm, msg->MsgTime() );
   cp = hdr;
   nd = msg->NumFields();
   if ( (nf=fids.size()) ) {
      cp += sprintf( cp, "%s,%s,%s,", pt, svc, tkr );
      cp += sprintf( cp, "%.2f,%d,%d,", l1._dAge, l1._nUpd, nd );
   }
   else {
      cp += sprintf( cp, "[%s] (%s,%s); ", pt, svc, tkr );
      cp += sprintf( cp, "%d flds; %d upds; ", nd, l1._nUpd );
      cp += sprintf( cp, "Age=%.2fs\n", l1._dAge );
   }
   sm = hdr;
   /*
    * 2) Fields
    */
   if ( nf ) {
      for ( i=0; i<nf; i++ ) {
         fld = msg->GetField( fids[i] );
         sm += fld ? fld->GetAsString() : "-";
         sm += ",";
      }
   }
   else {
      for ( msg->reset(); (*msg)(); ) {
         fld = msg->field();
         sm += fld->Dump( true );
         sm += "\n";
      }
   }
   /*
    * 3) Dump
    */
   sm += nf ? "\n" : "";
   ::fwrite( sm.data(), sm.size(), 1, stdout );
   ::fflush( stdout );
}

//////////////////////////
// main()
//////////////////////////
int main( int argc, char **argv )
{
   Strings     tkrs;
   StringSet   tdb;
   Ints        fids;
   std::string s;
   char        sTkr[4*K], *cp, *rp;
   bool        aOK, bCfg, bAllS, bAllT;
   size_t      nt;
   int         i, fid;
   FILE       *fp;
   const char *cmd, *svr, *svc, *tkr, *flds;

   /////////////////////
   // Quickie checks
   /////////////////////
   if ( argc > 1 && !::strcmp( argv[1], "--version" ) ) {
      printf( "%s\n", DMADumpID() );
      return 0;
   }

   // cmd-line args

   cmd  = "DUMP";
   svc  = "*";
   tkr  = "*";
   flds = "";
   bCfg = ( argc < 2 ) || ( argc > 1 && !::strcmp( argv[1], "--config" ) );
   if ( bCfg ) {
      s  = "Usage: <DMACache filename>s \\ \n";
      s += "       [ -ty      <DUMP   LATENCY> ] \\ \n";
      s += "       [ -s       <Service> ] \\ \n";
      s += "       [ -t       <Ticker : CSV, filename or * for all> ] \\ \n";
      s += "       [ -f       <CSV Fids or empty for all> ] \\ \n";
      printf( s.data(), argv[0] );
      printf( "   Defaults:\n" );
      printf( "      -ty      : %s\n", cmd );
      printf( "      -s       : %s\n", svc );
      printf( "      -t       : %s\n", tkr );
      printf( "      -f       : <empty>\n" );
      return 0;
   }
   svr = argv[1];

   /////////////////////
   // cmd-line args
   /////////////////////
   for ( i=2; i<argc; i++ ) {
      aOK = ( i+1 < argc );
      if ( !aOK )
         break; // for-i
      if ( !::strcmp( argv[i], "-ty" ) )
         cmd = argv[++i];
      else if ( !::strcmp( argv[i], "-s" ) )
         svc = argv[++i];
      else if ( !::strcmp( argv[i], "-t" ) )
         tkr = argv[++i];
      else if ( !::strcmp( argv[i], "-f" ) )
         flds = argv[++i];
   }

   /////////////////////
   // Tickers
   /////////////////////
   if ( (fp=::fopen( tkr, "r" )) ) {
      while( ::fgets( (cp=sTkr), K, fp ) ) {
         ::strtok( sTkr, "#" );
         cp += ( strlen( sTkr ) - 1 );
         for ( ; cp > sTkr; ) {
            if ( ( *cp == '\r' ) ||
                 ( *cp == '\n' ) ||
                 ( *cp == '\t' ) ||
                 ( *cp == ' ' ) )
            {
               cp--;
               continue; // for-i
            }
            break; // for-cp
         }
         cp[1] = '\0';
         if ( strlen( sTkr ) )
            tkrs.push_back( std::string( sTkr ) );
      }
      ::fclose( fp );
   }
   else {
      s   = tkr;
      tkr = ::strtok_r( (char *)s.data(), ",", &rp );
      for ( ; tkr && strlen( tkr ); tkr=::strtok_r( NULL, ",", &rp ) )
         tkrs.push_back( std::string( tkr ) );
   }
   if ( !(nt=tkrs.size()) ) {
      ::fprintf( stdout, "No ticker specified; Exitting ...\n" );
      ::fflush( stdout );
   }
   for ( size_t i=0; i<nt; tdb.insert( std::string( tkrs[i] ) ), i++ );
   bAllS = !::strcmp( svc, "*" );
   bAllT = !::strcmp( tkrs[0].data(), "*" );

   /////////////////////
   // LATENCY is special
   /////////////////////
   DMA      dma( svr );
   DMAAll   dstAll( dma );
   bool     bL2 = dma.IsL2(); 
   Message *msg;

   if ( !::strcmp( cmd, "LATENCY" ) ) {
      double    d0 = rtEdge::TimeNs();
      double    d1  = dma.TimeNs();
      DMAAll   &all = dma.ViewAll( dstAll );
      Messages &mdb = all.msgs();
      double    d2  = dma.TimeNs();
      double    a1  = 1000.0 * ( d1-d0 );
      double    a2  = 1000.0 * ( d2-d1 );
      int       nb  = all.Size();
      size_t    nt  = mdb.size();
      double    tMs = 1000.0 * all.dSnap();

      printf( "Load %s LVC in %.2fmS\n", svr, a1 );
      printf( "SnapAll %s LVC in %.2fmS\n", svr, a2 );
      printf( "[%d bytes] : %ld tickers in %.2fmS\n", nb, nt, tMs );
      return 0;
   }

   /////////////////////
   // Do it
   /////////////////////
   /*
    * CSV : Field ID
    */
   s   = flds;
   tkr = ::strtok_r( (char *)s.data(), ",", &rp );
   for ( ; tkr && strlen( tkr ); tkr=::strtok_r( NULL, ",", &rp ) ) {
      if ( (fid=atoi( tkr )) )
         fids.push_back( fid );
   }
   if ( (nt=fids.size()) ) {
      cp  = sTkr;
      cp += sprintf( cp, "Time,Service,Ticker,Active,Age,NumUpd,NumFld," );
      for ( size_t i=0; i<nt; i++ )
         cp += sprintf( cp, "%d,", fids[i] );
      cp += sprintf( cp, "\n" );
      ::fprintf( stdout, sTkr );
      ::fflush( stdout );
   }

   /*
    * Dump All, else Pick 'em
    */
   if ( bAllS || bAllT ) {
      DMAAll   &all = dma.ViewAll( dstAll );
      Messages &mdb = all.msgs();
      int       nb  = all.Size();
      size_t    nt  = mdb.size();
      double    tMs = 1000.0 * all.dSnap();

      printf( "[%d bytes] : %ld tickers in %.2fmS\n", nb, nt, tMs );
      if ( bAllS && bAllT )
         for ( size_t i=0; i<nt; _DumpOne( mdb[i], fids ), i++ );
      else if ( bAllS ) {
         for ( size_t i=0; i<nt; i++ ) {
            s = mdb[i]->Ticker();
            if ( tdb.find( s ) != tdb.end() )
               _DumpOne( mdb[i], fids );
         }
      }
      else if ( bAllT ) {
         for ( size_t i=0; i<nt; i++ ) {
            if ( !::strcmp( svc, mdb[i]->Service() ) )
               _DumpOne( mdb[i], fids );
         }
      }
   }
   else { 
      for ( size_t i=0; i<tkrs.size() && !bL2; i++ ) {
         tkr = tkrs[i].data();
         if ( (msg=dma.L1Snap( svc, tkr )) )
            _DumpOne( msg, fids );
         else
            ::fprintf( stdout, "(%s,%s) NOT FOUND\n", svc, tkr );
      }
   }
   ::fprintf( stdout, "Done!!\n " );
   ::fflush( stdout );
   return 1;
}
