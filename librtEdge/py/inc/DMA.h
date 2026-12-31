/******************************************************************************
*
*  DMA.h
*     MD-Direct DMA - DMAL1Cache / DMAL2Book
*
*  REVISION HISTORY:
*     30 DEC 2026 jcs  Created.
*
*  (c) 1994-2026, Gatea, Ltd.
******************************************************************************/
#ifndef __MDDPY_DMA_H
#define __MDDPY_DMA_H
#include <MDDirect.h>

/////////////////////////////////////////
// DMAL1Cache / DMAL2Book
/////////////////////////////////////////
class MDDpyDMA : public RTEDGE::DMA
{
	// Constructor / Destructor
public:
	MDDpyDMA( const char * );

	// Operations
public:
	PyObject *PySchema();
	PyObject *PyGetTickers();
	PyObject *PySnap( const char *, const char * );
	PyObject *PySnapAll();

	// Helpers
private:
	PyObject *_mdd2py( RTEDGE::Message & );
	PyObject *_mdd2py( RTEDGE::Message &, ::DMAL2Data & );
	PyObject *_mdd2py( int, const char * );
	PyObject *_mdd2py( int, double );
	PyObject *_mdd2py( int, int );
	PyObject *_mdd2py( int, u_int64_t );
	PyObject *_mdd2py( DMAPrcLvl & );

};  // class MDDpyDMA

#endif // __MDDPY_DMA_H
