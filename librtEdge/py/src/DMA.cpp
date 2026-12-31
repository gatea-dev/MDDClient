/******************************************************************************
*
*  DMA.cpp
*     MD-Direct DMA - DMAL1Cache / DMAL2Book
*
*  REVISION HISTORY:
*     30 DEC 2026 jcs  Created.
*
*  (c) 1994-2026, Gatea, Ltd.
******************************************************************************/
#include <MDDirect.h>

/////////////////////////////
// Schema : HARD CODED (for now)
//
// TODO - DMAL1DbHdr._nFld / _flds
//
/////////////////////////////
/*
 *   [0003] DSPLY_NAME   : AAPL.B
 *   [0006] TRDPRC_1     : 0
 *   [0018] TRDTIM_1     : 1969-12-31 19:00:00
 *   [0022] BID          : 165.39
 *   [0025] ASK          : 165.43
 *   [0030] BIDSIZE      : 1
 *   [0031] ASKSIZE      : 1
 *   [0032] ACVOL_1      : 0
 *   [0077] NUM_MOVES    : 0
 *   [0100] TURNOVER     : 0
 *   [0178] TRDVOL_1     : 0
 *   [0187] TOT_MOVES    : 201048
 *   [0266] BID_TIME     : 2021-12-06 10:54:32.98565
 *   [0267] ASK_TIME     : 2021-12-06 10:54:32.98565
 *   [0955] QTE_CNT1     : 201048
 *   [1379] VOL_X_PRC1   : 0
 *   [14262] PRE_130_MS   : 1638806072985650642
 *   [14264] BID_TIM_NS   : 1638806072985650642
 *   [14266] SALTIM_NS    : 0
 */
static const char *pFld[] = { "DSPLY_NAME", "TRDPRC_1", "TRDTIM_1", "BID", "ASK", 
                              "BIDSIZE", "ASKSIZE", "ACVOL_1", "NUM_MOVES", 
                              "TURNOVER", "TRDVOL_1", "TOT_MOVES", 
                              "BID_TIME", "ASK_TIME", "QTE_CNT1", "VOL_X_PRC1", 
                              "PRE_130_MS", "BID_TIM_NS", "SALTIM_NS", NULL
                        };
static int         fids[] = { 3, 6, 18, 22, 25, 
                              30, 31, 32, 77, 
                              100, 178, 187, 
                              266, 267, 955, 1379, 
                              14262, 14264, 14266, 0
                            };

////////////////////////////////////////////////////////////////////////////////
//
//                 c l a s s      M D D p y D M A
//
////////////////////////////////////////////////////////////////////////////////

///////////////////////////////
// Constructor / Destructor
///////////////////////////////
MDDpyDMA::MDDpyDMA( const char *file ) :
   RTEDGE::DMA( file )
{ ; }


///////////////////////////////
// Operations
///////////////////////////////
PyObject *MDDpyDMA::PySchema()
{
   PyObject *rtn, *fld;
   int       i, nf;

   // Iterate

   for ( nf=0; pFld[nf]; nf++ );
   rtn = ::PyList_New( nf );
   for ( i=0; i<nf; i++ ) { 
      fld = ::mdd_PyList_Pack2( PyInt_FromLong( fids[i] ),
                                PyString_FromString( pFld[i] ) );
      ::PyList_SetItem( rtn, i, fld );
   }
   return rtn;
}

PyObject *MDDpyDMA::PyGetTickers()
{
   RTEDGE::DMAAll    all( *this );
   RTEDGE::Messages &mdb = ViewAll( all ).msgs();
   PyObjects         vdb;
   PyObject         *rtn, *pyS, *pyT;
   size_t            i, nm;

   // Pre-condition(s)

   if ( !(nm=mdb.size()) )
      return _PyReturn( Py_None );

   // Iterate

   for ( i=0; i<nm; i++ ) {
      pyS = PyString_FromString( mdb[i]->Service() );
      pyT = PyString_FromString( mdb[i]->Ticker() );
      vdb.push_back( ::mdd_PyList_Pack2( pyS, pyT ) );
   }
   rtn = ::PyList_New( nm );
   for ( i=0; i<nm; ::PyList_SetItem( rtn, i, vdb[i] ), i++ );
   return rtn;
}

PyObject *MDDpyDMA::PySnap( const char *svc, const char *tkr )
{
   RTEDGE::Message *msg;
   PyObject        *rc;

   rc = _PyReturn( Py_None );
   if ( (msg=L1Snap( svc, tkr )) )
      rc = _mdd2py( *msg );
   else if ( (msg=L2Snap( svc, tkr )) )
      rc = _mdd2py( *msg, msg->L2() );
   return rc;
}

PyObject *MDDpyDMA::PySnapAll()
{
   RTEDGE::DMAAll     all( *this );
   RTEDGE::DMAAll    &la = SnapAll( all );
   RTEDGE::Messages  &mdb = la.msgs();
   PyObject          *py;
   size_t             i, nm;

   // [ dSnap, [ data1, data2, ... ] ]

   if ( !(nm=mdb.size()) )
      return _PyReturn( Py_None );
   py = ::PyList_New( nm );
   for ( i=0; i<nm; ::PyList_SetItem( py, i, _mdd2py( *mdb[i] ) ), i++ );
   return ::mdd_PyList_Pack2( PyFloat_FromDouble( la.dSnap() ), py );
}


///////////////////////////////
// Helpers
///////////////////////////////
PyObject *MDDpyDMA::_mdd2py( RTEDGE::Message &msg )
{
   ::DMAL1Data &l1 = msg.L1();
   PyObjects    vdb;
   PyObject    *rtn;
   double       vwap;
   int          i, nf, xt;

   // Pre-condition(s)

   if ( IsL2() )
      return _mdd2py( msg, msg.L2() );
   if ( !l1._tUpd )
      return _PyReturn( Py_None );

   // Hard-coded (for now)

   i    = 0;
   vwap = l1._AcVol ? l1._Turnover / l1._AcVol : 0.0;  
   vdb.push_back( _mdd2py( fids[i++], l1._pTkr ) );
   vdb.push_back( _mdd2py( fids[i++], l1._Last._Price ) );
   vdb.push_back( _mdd2py( fids[i++], l1._Last._TimeNs ) );
   vdb.push_back( _mdd2py( fids[i++], l1._Bid._Price ) );
   vdb.push_back( _mdd2py( fids[i++], l1._Ask._Price ) );
   vdb.push_back( _mdd2py( fids[i++], l1._Bid._Size ) );
   vdb.push_back( _mdd2py( fids[i++], l1._Ask._Size ) );
   vdb.push_back( _mdd2py( fids[i++], l1._AcVol ) );
   vdb.push_back( _mdd2py( fids[i++], l1._nTrd ) );
   vdb.push_back( _mdd2py( fids[i++], l1._Turnover ) );
   vdb.push_back( _mdd2py( fids[i++], l1._Last._Size ) );
   vdb.push_back( _mdd2py( fids[i++], l1._nUpd ) );
   vdb.push_back( _mdd2py( fids[i++], l1._Bid._TimeNs ) );
   vdb.push_back( _mdd2py( fids[i++], l1._Ask._TimeNs ) );
   vdb.push_back( _mdd2py( fids[i++], l1._nQte ) );
   vdb.push_back( _mdd2py( fids[i++], vwap ) );
   vdb.push_back( _mdd2py( fids[i++], l1._Bid._TimeNs ) );
   vdb.push_back( _mdd2py( fids[i++], l1._Ask._TimeNs ) );
   vdb.push_back( _mdd2py( fids[i++], l1._tUpd ) );

   // [ True, tUpd, nUpd, Svc, Tkr, [ fid1, val1 ], [ fid2, val2 ], ... ] 

   xt  = 5;
   nf  = (int)vdb.size();
   rtn = ::PyList_New( nf+xt );
   ::PyList_SetItem( rtn, 0, _PyReturn( Py_True ) );
   ::PyList_SetItem( rtn, 1, PyFloat_FromDouble( _NANOs * l1._tUpd ) );
   ::PyList_SetItem( rtn, 2, PyInt_FromLong( l1._nUpd ) );
   ::PyList_SetItem( rtn, 3, PyString_FromString( msg.Service() ) );
   ::PyList_SetItem( rtn, 4, PyString_FromString( msg.Ticker() ) );
   for ( i=0; i<nf; ::PyList_SetItem( rtn, i+xt, vdb[i] ), i++ );
   return rtn;
}

PyObject *MDDpyDMA::_mdd2py( RTEDGE::Message &msg, ::DMAL2Data &l2 )
{
   ::DMAL2Stats &st = l2._stats;
   PyObject     *rtn, *bid, *ask;
   int           i, nf, xt;

   // [ False, tUpd, nUpd, Svc, Tkr, [ BidLvl1, AskLvl1 ], [ BidLvl2, AskLvl2 ], ... ]

   xt  = 5;
   nf  = l2._nPrcLvl;
   rtn = ::PyList_New( nf+xt );
   ::PyList_SetItem( rtn, 0, _PyReturn( Py_False ) );
   ::PyList_SetItem( rtn, 1, PyFloat_FromDouble( _NANOs * st._tUpd ) );
   ::PyList_SetItem( rtn, 2, PyInt_FromLong( st._nUpd ) );
   ::PyList_SetItem( rtn, 3, PyString_FromString( msg.Service() ) );
   ::PyList_SetItem( rtn, 4, PyString_FromString( msg.Ticker() ) );
   for ( i=0; i<nf; i++ ) {
      bid = _mdd2py( l2._Bids[i] );
      ask = _mdd2py( l2._Asks[i] );
      ::PyList_SetItem( rtn, i+xt, ::mdd_PyList_Pack2( bid, ask ) );
   }
   return rtn;
}

PyObject *MDDpyDMA::_mdd2py( int fid, const char *val )
{
   return ::mdd_PyList_Pack3( PyInt_FromLong( fid ),
                              PyString_FromString( val ),
                              PyInt_FromLong( _MDDPY_STR ) );
}

PyObject *MDDpyDMA::_mdd2py( int fid, double val )
{
   return ::mdd_PyList_Pack3( PyInt_FromLong( fid ),
                              PyFloat_FromDouble( val ),
                              PyInt_FromLong( _MDDPY_DBL ) );
}

PyObject *MDDpyDMA::_mdd2py( int fid, int val )
{
   return ::mdd_PyList_Pack3( PyInt_FromLong( fid ),
                              PyInt_FromLong( val ),
                              PyInt_FromLong( _MDDPY_INT ) );
}

 
PyObject *MDDpyDMA::_mdd2py( int fid, u_int64_t val )
{
   return ::mdd_PyList_Pack3( PyInt_FromLong( fid ),
                              PyInt_FromLong( val ),
                              PyInt_FromLong( _MDDPY_INT64 ) );
}

PyObject *MDDpyDMA::_mdd2py( DMAPrcLvl &l )
{
   PyObject *pl;

   // [ Price, Size, Time, NumOrds ]

   pl = ::PyList_New( 4 );
   ::PyList_SetItem( pl, 0, PyFloat_FromDouble( l._Price ) );
   ::PyList_SetItem( pl, 1, PyFloat_FromDouble( l._Size ) );
   ::PyList_SetItem( pl, 2, PyFloat_FromDouble( _NANOs * l._TimeNs ) );
   ::PyList_SetItem( pl, 3, PyInt_FromLong( l._NumOrd ) );
   return pl;
}
