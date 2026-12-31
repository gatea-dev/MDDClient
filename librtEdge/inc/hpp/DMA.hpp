/******************************************************************************
*
*  DMA.hpp
*     libMDDirect DMAL1Cache / DMAL2Book read-only access
*
*  REVISION HISTORY:
*      6 DEC 2026 jcs  Created.
*     25 DEC 2026 jcs  Build 80: DMAL2Book
*
*  (c) 1994-2026, Gatea Ltd.
******************************************************************************/
#ifndef __RTEDGE_DMA_H
#define __RTEDGE_DMA_H
#include <librtEdge.h>
#include <vector>

namespace RTEDGE
{

// Forward declarations

class DMA;
class Message;

typedef std::vector<DMAL1Data>  DMAL1DataList; 
typedef std::vector<DMAL2Data>  DMAL2DataList; 

////////////////////////////////////////////////
//
//        c l a s s   D M A L 1 A l l
//
////////////////////////////////////////////////

/**
 * \class DMAAll
 * \brief Wrapper around DMADataAll
 *
 */
class DMAAll
{
	////////////////////////////////////
	// Constructor / Destructor
	////////////////////////////////////
public:
	/** 
	 * \brief Constructor - Initializes DMA internals
	 *
	 * \param dma - DMA instance
	 */
	DMAAll( DMA &dma ):
	   _dma( dma ),
	   _msgs(),
	   _Lvl1(),
	   _Lvl2()
	{
	   ::memset( &_all, 0, sizeof( _all ) );
	}

	virtual ~DMAAll()
	{
	   reset();
	}


	////////////////////////////////////
	// Access / Mutator
	////////////////////////////////////
	/** 
	 * \brief Return DMA sourcing us
	 *
	 * \return DMA sourcing us
	 */
	DMA &native_dma()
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
	 * \brief Return array of ::DMAL1Data
	 *
	 * \return Array of ::DMAL1Data
	 */
	DMAL1DataList &L1()
	{
	   return _Lvl1;
	}

	/** 
	 * \brief Return array of ::DMAL2Data
	 *
	 * \return Array of ::DMAL2Data
	 */
	DMAL2DataList &L2()
	{
	   return _Lvl2;
	}

	/**
	 * \brief Return result size
	 *
	 * \return Result size
	 */
	size_t Size()
	{
	   return gmax( _Lvl1.size(), _Lvl2.size() );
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
	   _Lvl1.clear();
	   _Lvl2.clear();
	   ::DMADb_FreeAll( &_all );
	   ::memset( &_all, 0, sizeof( _all ) );
	}

	/** 
	 * \brief Set internal guts from DMADataAll
	 *
	 * \param cxt - DMA context
	 * \param la - DMADataAll sampled from live cache
	 * \return this
	 */
	DMAAll &Set( DMADb_Context cxt, ::DMADataAll la )
	{
	   ::DMAL1Data *L1 = la._Lvl1;
	   ::DMAL2Data *L2 = la._Lvl2;
	   Message     *msg;

	   reset();
	   _all = la;
	   for ( int i=0; i<la._nTkr; i++ ) {
	      msg = new Message( cxt );
	      if ( L1 ) {
	         _Lvl1.push_back( L1[i] );
	         msg->Set( &L1[i] );
	      }
	      else {
	         _Lvl2.push_back( L2[i] );
	         msg->Set( &L2[i] );
	      }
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
	DMA          &_dma;
	Messages      _msgs;
	DMAL1DataList _Lvl1;
	DMAL2DataList _Lvl2;
	::DMADataAll  _all;

};  // class DMAAll



////////////////////////////////////////////////
//
//           c l a s s   D M A 
//
////////////////////////////////////////////////

/**
 * \class DMA
 * \brief Read-only view on DMAL1Cache / DMAL2Book file
 *
 */
class DMA : public rtEdge
{
	////////////////////////////////////
	// Constructor / Destructor
	////////////////////////////////////
public:
	/**
	 * \brief Constructor.  Initializes DMA internals
	 * 
	 * \param pFile - DMA filename
	 */
	DMA( const char *pFile ) :
	   _file( pFile ),
	   _cxt( (DMADb_Context)0 ),
	   _qryMtx(),
	   _msg( (Message *)0 )
	{
	   ::memset( &_l1, 0, sizeof( _l1 ) );
	   ::memset( &_l2, 0, sizeof( _l2 ) );
	   _cxt = ::DMADb_Initialize( pFile );
	   _msg = new Message( _cxt, true );
	}

	virtual ~DMA()
	{
	   if ( _cxt )
	      ::DMADb_Destroy( _cxt );
	   if ( _msg )
	       delete _msg;
	   _cxt = (DMADb_Context)0;
	   _msg = (Message *)0;
	}


	////////////////////////////////////
	// Access
	////////////////////////////////////
	/**
	 * \brief Returns DMADb_Context associated with this read-only viewer
	 *
	 * \return DMADb_Context associated with this read-only viewer
	 */
	DMADb_Context cxt()
	{
	   return _cxt;
	}

	/**
	 * \brief Returns DMA filename
	 *
	 * \return DMA filename
	 */
	const char *pFilename()
	{
	   return _file.data();
	}

	/**
	 * \brief Return true if DMA d/b file is DMAL2Book; false if DMAL1Cache
	 *
	 * \return true if DMA d/b file is DMAL2Book; false if DMAL1Cache
	 */
	bool IsL2()
	{
	   return ::DMADb_IsL2( _cxt );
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
	 */
	Message *L1Snap( const char *chan, const char *tkr )
	{
	   Message *rtn;

	   _l1 = ::DMAL1_Snap( _cxt, chan, tkr );
	   rtn = (Message *)0;
	   if ( _l1._pTkr )
	      rtn = &_msg->Set( &_l1 );
	   return rtn;
	}

	/**
	 * \brief Query DMAL2Book for current values for spcecific ticker.
	 *
	 * \param chan - Channel name (e.g. UQDF.1)
	 * \param tkr - Ticker name (e.g. AAPL)
	 * \return Current values in Message
	 */
	Message *L2Snap( const char *chan, const char *tkr )
	{
	   Message *rtn;

	   _l2 = ::DMAL2_Snap( _cxt, chan, tkr );
	   rtn = (Message *)0;
	   if ( _l2._pTkr )
	      rtn = &_msg->Set( &_l2 );
	   return rtn;
	}

	////////////////////////////////////
	// Query - All
	////////////////////////////////////
	/**
	 * \brief Query DMAL1Cache / DMAL2Book for current values for ALL tickers
	 *
	 * This method may be called simultaneously by multiple threads. 
	 *
	 * \param dst : User-supplied DMAAll instance to hold DMA Values
	 * \return dst
	 * \see ViewAll()
	 */
	DMAAll &SnapAll( DMAAll &dst )
	{
	   return ViewAll( dst );
	}

	/**
	 * \brief Query DMAL1Cache / DMAL2Book for current values for ALL tickers
	 *
	 * This method may be called simultaneously by multiple threads. 
	 *
	 * \param dst : User-supplied DMAAll instance to hold DMA Values
	 * \return dst
	 */
	DMAAll &ViewAll( DMAAll &dst )
	{
	   Locker lck( _qryMtx );

	   dst.reset();
	   return dst.Set( _cxt, ::DMADb_ViewAll( _cxt ) );
	}

	////////////////////////
	// Private Members
	////////////////////////
private:
	std::string   _file;
	DMADb_Context _cxt;
	DMAL1Data     _l1;
	DMAL2Data     _l2;
	Mutex         _qryMtx;
	Message      *_msg;

};  // class DMA

} // namespace RTEDGE

#endif // __RTEDGE_DMA_H 
