/******************************************************************************
*
*  DMAL1.hpp
*     libMDDirect DMAL1Cache read-only access
*
*  REVISION HISTORY:
*      6 DEC 2026 jcs  Created.
*
*  (c) 1994-2026, Gatea Ltd.
******************************************************************************/
#ifndef __RTEDGE_DMAL1_H
#define __RTEDGE_DMAL1_H
#include <librtEdge.h>
#include <vector>

namespace RTEDGE
{

// Forward declarations

class DMAL1;
class Message;

typedef std::vector<DMAData>  DMADataList; 

////////////////////////////////////////////////
//
//        c l a s s   D M A L 1 A l l
//
////////////////////////////////////////////////

/**
 * \class DMAL1All
 * \brief Wrapper around DMAL1DataAll
 *
 */
class DMAL1All
{
	////////////////////////////////////
	// Constructor / Destructor
	////////////////////////////////////
public:
	/** 
	 * \brief Constructor - Initializes DMAL1 internals
	 *
	 * \param dma - DMAL1 instance
	 */
	DMAL1All( DMAL1 &dma ):
	   _dma( dma ),
	   _msgs(),
	   _dList()
	{
	   ::memset( &_all, 0, sizeof( _all ) );
	}

	virtual ~DMAL1All()
	{
	   reset();
	}


	////////////////////////////////////
	// Access / Mutator
	////////////////////////////////////
	/** 
	 * \brief Return DMAL1 sourcing us
	 *
	 * \return DMAL1 sourcing us
	 */
	DMAL1 &native_dma()
	{
	   return _dma;
	}

	/**
	 * \brief Return array of Message's
	 *
	 * \return Array of Message's
	 */
	Messages &msgs()
	{
	   return _msgs;
	}

	/** 
	 * \brief Return array of ::DMAData
	 *
	 * \return Array of ::DMAData
	 */
	DMADataList &native()
	{
	   return _dList;
	}

	/**
	 * \brief Return result size
	 *
	 * \return Result size
	 */
	size_t Size()
	{
	   return _dList.size();
	}

	/**
	 * \brief Return snap time in seconds
	 *
	 * \return Snap time in seconds
	 */
	double dSnap()
	{
	   return _all._dSnap;
	}

	/** \brief Reset guts */
	void reset()
	{
	   for ( size_t i=0; i<Size(); delete _msgs[i++] );
	   _msgs.clear();
	   _dList.clear();
	   ::DMAL1_FreeAll( &_all );
	   ::memset( &_all, 0, sizeof( _all ) );
	}

	/** 
	 * \brief Set internal guts from DMAL1DataAll
	 *
	 * \param cxt - DMAL1 context
	 * \param la - DMADataAll sampled from live cache
	 * \return this
	 */
	DMAL1All &Set( DMAL1_Context cxt, ::DMADataAll la )
	{
	   ::DMAData *ddb = la._tkrs;
	   Message   *msg;

	   reset();
	   _all = la;
	   for ( int i=0; i<la._nTkr; i++ ) {
	      _dList.push_back( ddb[i] );
	      msg = new Message( cxt );
	      msg->Set( &ddb[i] );
	      _msgs.push_back( msg );
	   }
	   return *this;
	}

	////////////////////////
	// Helpers
	////////////////////////
private:
	std::string _Key( const char *chan, const char *tkr )
	{
	   std::string rc;

	   rc  = chan;
	   rc += "|";
	   rc += tkr;
	   return rc;
	}


	////////////////////////
	// Private Members
	////////////////////////
private:
	DMAL1       &_dma;
	Messages     _msgs;
	DMADataList  _dList;
	::DMADataAll _all;

};  // class DMAL1All



////////////////////////////////////////////////
//
//        c l a s s   D M A L 1
//
////////////////////////////////////////////////

/**
 * \class DMAL1
 * \brief Read-only view on DMAL1Cache file
 *
 */
class DMAL1 : public rtEdge
{
	////////////////////////////////////
	// Constructor / Destructor
	////////////////////////////////////
public:
	/**
	 * \brief Constructor.  Initializes DMAL1 internals
	 * 
	 * \param pFile - DMAL1 filename
	 */
	DMAL1( const char *pFile ) :
	   _file( pFile ),
	   _cxt( (DMAL1_Context)0 ),
	   _qryMtx(),
	   _msg( (Message *)0 )
	{
	   _cxt = ::DMAL1_Initialize( pFile );
	   _msg = new Message( _cxt, true );
	}

	virtual ~DMAL1()
	{
	   if ( _cxt )
	      ::DMAL1_Destroy( _cxt );
	   if ( _msg )
	       delete _msg;
	   _cxt = (DMAL1_Context)0;
	   _msg = (Message *)0;
	}


	////////////////////////////////////
	// Access
	////////////////////////////////////
	/**
	 * \brief Returns DMAL1_Context associated with this read-only viewer
	 *
	 * \return DMAL1_Context associated with this read-only viewer
	 */
	DMAL1_Context cxt()
	{
	   return _cxt;
	}

	/**
	 * \brief Returns DMAL1 filename
	 *
	 * \return DMAL1 filename
	 */
	const char *pFilename()
	{
	   return _file.data();
	}

	/**
	 * \brief Returns Query Mutex
	 *
	 * \return Query Mutex
	 */
	Mutex &QueryMtx()
	{
	   return _qryMtx;
	}

	////////////////////////////////////
	// Query - One Ticker
	////////////////////////////////////
	/**
	 * \brief Query DMAL1Cache for current values for spcecific ticker.
	 *
	 * \param chan - Channel name (e.g. UQDF.1)
	 * \param tkr - Ticker name (e.g. AAPL)
	 * \return Current values in Message
	 * \see View()
	 */
	Message *Snap( const char *chan, const char *tkr )
	{
	   return View( chan, tkr );
	}

	/**
	 * \brief Query DMAL1Cache for current values for spcecific ticker.
	 *
	 * \param chan - Channel name (e.g. UQDF.1)
	 * \param tkr - Ticker name (e.g. AAPL)
	 * \return Current values in Message
	 */
	Message *View( const char *chan, const char *tkr )
	{
	   DMAData  dma;
	   Message *rtn;

	   dma = ::DMAL1_View( _cxt, chan, tkr );
	   rtn = (Message *)0;
	   if ( dma._pTkr )
	      rtn = &_msg->Set( &dma );
	   return rtn;
	}

	////////////////////////////////////
	// Query - All
	////////////////////////////////////
	/**
	 * \brief Query DMAL1Cache for current values for ALL tickers
	 *
	 * This method may be called simultaneously by multiple threads. 
	 *
	 * \param dst : User-supplied DMAL1All instance to hold DMAL1Cache Values
	 * \return dst
	 * \see ViewAll()
	 */
	DMAL1All &SnapAll( DMAL1All &dst )
	{
	   return ViewAll( dst );
	}

	/**
	 * \brief Query DMAL1Cache for current values for ALL tickers
	 *
	 * This method may be called simultaneously by multiple threads. 
	 *
	 * \param dst : User-supplied DMAL1All instance to hold DMAL1Cache Values
	 * \return dst
	 */
	DMAL1All &ViewAll( DMAL1All &dst )
	{
	   Locker lck( _qryMtx );

	   dst.reset();
	   return dst.Set( _cxt, ::DMAL1_ViewAll( _cxt ) );
	}

	////////////////////////
	// Private Members
	////////////////////////
private:
	std::string _file;
	DMAL1_Context _cxt;
	Mutex         _qryMtx;
	Message      *_msg;

};  // class DMAL1

} // namespace RTEDGE

#endif // __RTEDGE_DMAL1_H 
