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
   MDDPY::Field fld;
   mddField    *fdb;
   PyObject    *rtn, *pyF, *pyV, *pyT;
   int          i, nf, ty, xt;

   // Pre-condition(s)

   if ( IsL2() )
      return _mdd2py( msg, msg.L2() );
   if ( !l1._tUpd )
      return _PyReturn( Py_None );
   if ( !(nf=msg.NumFields()) )
      return _PyReturn( Py_None );

   // [ True, tUpd, nUpd, Svc, Tkr, [ fid1, val1 ], [ fid2, val2 ], ... ] 

   xt  = 5;
   rtn = ::PyList_New( nf+xt );
   fdb = (mddField *)msg.Fields();
   ::PyList_SetItem( rtn, 0, _PyReturn( Py_True ) );
   ::PyList_SetItem( rtn, 1, PyFloat_FromDouble( _NANOs * l1._tUpd ) );
   ::PyList_SetItem( rtn, 2, PyInt_FromLong( l1._nUpd ) );
   ::PyList_SetItem( rtn, 3, PyString_FromString( msg.Service() ) );
   ::PyList_SetItem( rtn, 4, PyString_FromString( msg.Ticker() ) );
   for ( i=0; i<nf; i++ ) {
      fld.Update( fdb[i] );
      pyF = PyInt_FromLong( fld.Fid() );
      pyV = fld.GetValue( ty );
      pyT = PyInt_FromLong( ty );
      ::PyList_SetItem( rtn, i+xt, ::mdd_PyList_Pack3( pyF, pyV, pyT ) );
   }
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
