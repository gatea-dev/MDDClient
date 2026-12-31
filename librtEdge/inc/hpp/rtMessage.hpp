/******************************************************************************
*
*  rtMessage.hpp
*     librtEdge subscription Message
*
*  REVISION HISTORY:
*     15 SEP 2014 jcs  Created.
*     11 APR 2015 jcs  Build 31: arg(); rawData() / rawLen()
*      5 MAR 2016 jcs  Build 32: Dump(); edg_permQuery
*     12 OCT 2017 jcs  Build 36
*      8 FEB 2020 jcs  Build 42: IntMap for _dataLVC
*      3 SEP 2020 jcs  Build 44: IsRecovering(); StreamID()
*     17 SEP 2020 jcs  Build 45: SetParseOnly
*      3 DEC 2020 jcs  Build 47: TapePos()
*      5 APR 2022 jcs  Build 52: core : MsgTime() w/ LVC
*      1 SEP 2022 jcs  Build 56: RTL()
*     30 OCT 2022 jcs  Build 60: rtFld_vector
*      6 DEC 2023 jcs  Build 67: volatile GetField()
*      6 MAR 2026 jcs  Build 78: Dump() : flds / bytes
*     30 DEC 2026 jcs  Build 80: DMA - Deep Copy
*
*  (c) 1994-2026, Gatea Ltd.
******************************************************************************/
#ifndef __RTEDGE_Message_H
#define __RTEDGE_Message_H
#include <hpp/rtEdge.hpp>

typedef hash_map<int, int> IntMap;

namespace RTEDGE
{

// Forward Declarations

class DMA;
class DMAAll;
class LVC;
class LVCAll;
class Message;
class PubChannel;
class SubChannel;

typedef std::vector<Message *>     Messages;

#define _NUM_DMA_FLDS 20

////////////////////////////////////////////////
//
//         c l a s s   M e s s a g e
//
////////////////////////////////////////////////

/**
 * \class Message
 * \brief This class encapsulates the rtEdgeData message structure.
 *
 * This is a single market data update from the SubChannel subscription 
 * channel from rtEdgeCache3.
 */
class Message : public rtEdge
{
friend class DMA;
friend class DMAAll;
friend class LVC;
friend class LVCAll;
friend class PubChannel;
friend class SubChannel;

	////////////////////////////////////
	// Constructor / Destructor
	////////////////////////////////////
protected:
	/**
	 * \brief The (one) Message associated with a SubChannel.
	 *
	 * \param cxt - Context for our SubChannel
	 * \param bLVC - true if sourced from LVC; false if from Edge2 channel
	 */
	Message( rtEdge_Context cxt, bool bLVC=false ) :
	   _cxt( cxt ),
	   _fld(),
	   _itr( -1 ),
	   _data( (rtEdgeData *)0 ),
	   _dataLVC( (LVCData *)0 ),
	   _Lvl1( (DMAL1Data *)0 ),
	   _Lvl2( (DMAL2Data *)0 ),
	   _offsLVC(),
	   _schema( (mddFieldList *)0 ),
	   _dump(),
	   _parseFids( (IntMap *)0 )
	{
	   rtFIELD _z;

	   ::memset( &_z, 0, sizeof( _z ) );
	   _fld.Set( *this, IsLVC(), _cxt, _z, rtFld_undef );
	}

	virtual ~Message()
	{
	   _ClearFidMap();
	}

	/**
	 * \brief Called by SubChannel to reuse this message
	 *
	 * \param data - New rtEdgeData struct
	 * \param schema - New rtEdgeData struct
	 */ 
	Message &Set( rtEdgeData *data, mddFieldList *schema )
	{
	   _data    = data;
	   _dataLVC = (LVCData *)0;
	   _Lvl1      = (DMAL1Data *)0;
	   _Lvl2      = (DMAL2Data *)0;
	   _schema  = schema;
	   _offsLVC.clear();
	   _BuildFidMap();
	   reset();
	   return *this;
	}

	/**
	 * \brief Called by LVC to reuse this message
	 *
	 * \param data - New LVCData struct
	 * \param schema - (Optional) Schema in a Field List
	 */ 
	Message &Set( LVCData *data, mddFieldList *schema=(mddFieldList *)0 )
	{
	   _data    = (rtEdgeData *)0;
	   _dataLVC = data;
	   _Lvl1      = (DMAL1Data *)0;
	   _Lvl2      = (DMAL2Data *)0;
	   _schema  = schema;
	   _offsLVC.clear();
	   reset();
	   return *this;
	}

	/**
	 * \brief Called by DMAl1 to reuse this message
	 *
	 * \param data - New DMAL1Data struct
	 */ 
	Message &Set( DMAL1Data *data )
	{
	   _data    = (rtEdgeData *)0;
	   _dataLVC = (LVCData *)0;
	   _Lvl1      = data;
	   _Lvl2      = (DMAL2Data *)0;
	   _schema  = (mddFieldList *)0;
	   _offsLVC.clear();
	   reset();
	   _BuildDMA();
	   return *this;
	}

	/**
	 * \brief Called by DMAl2 to reuse this message
	 *
	 * \param data - New DMAL2Data struct
	 */ 
	Message &Set( DMAL2Data *data )
	{
	   _data    = (rtEdgeData *)0;
	   _dataLVC = (LVCData *)0;
	   _Lvl1      = (DMAL1Data *)0;
	   _Lvl2      = data;
	   _schema  = (mddFieldList *)0;
	   _offsLVC.clear();
	   reset();
	   _BuildDMA();
	   return *this;
	}

	/**
	 * \brief Called by Tape-based SubChannel.Parse() 
	 *
	 * \param bParseOnly - true to set; false to disable 
	 */ 
	void SetParseOnly( bool bParseOnly )
	{
	   if ( _parseFids )
	      delete _parseFids;
	   _parseFids = bParseOnly ? new IntMap() : (IntMap *)0;
	}


	////////////////////////////////////
	// Access - Channel / Message
	////////////////////////////////////
public:
	/**
	 * \brief Returns rtEdge_Context from SubChannel supplying this Message
	 *
	 * \return rtEdge_Context from SubChannel supplying this Message
	 */
	rtEdge_Context cxt()
	{
	   return _cxt;
	}

	/**
	 * \brief Returns true if sourced from LVC
	 *
	 * \return true if source from LVC
	 */
	bool IsLVC()
	{
	   return( _dataLVC != (LVCData *)0 );
	}

	/**
	 * \brief Returns true if sourced from DMACache
	 *
	 * \return true if source from DMACache
	 */
	bool IsDMA()
	{
	   return( _Lvl1 || _Lvl2 );
	}

	/**
	 * \brief Returns Message time
	 *
	 * \return Message Time
	 */
	double MsgTime()
	{
	   double    rc;
	   u_int64_t i64;

	   if ( IsLVC() ) {
	      rc  = dataLVC()._tUpdUs;
	      rc *= 0.000001;
	      rc += dataLVC()._tUpd;
	   }
	   else if ( _Lvl1 ) {
	      i64 = gmax( _Lvl1->_Bid._TimeNs, _Lvl1->_Ask._TimeNs );
	      rc  = _NANOs * i64;
	   }
	   else if ( _Lvl2 ) {
	      i64 = _Lvl2->_TimeNs;
	      rc  = _NANOs * i64;
	   }
	   else
	      rc = data()._tMsg;
	   return rc;
	}

	/**
	 * \brief Returns Stream ID
	 *
	 * \return Stream ID
	 */
	int StreamID()
	{
	   return data()._StreamID;
	}

	/**
	 * \brief Returns Record Transaction Level (RTL) if available
	 *
	 * This is always non-zero from the tape
	 *
	 * \return Record Transaction Level (RTL) if available
	 */
	int RTL()
	{
	   return data()._RTL;
	}

	/**
	 * \brief Returns Tape Position, if pumping from tape
	 *
	 * \return Tape Position, if pumping from tape
	 */
	u_int64_t TapePos()
	{
	   return data()._TapePos;
	}

	/**
	 * \brief Returns service associated with this message
	 *
	 * \return Service associated with this message
	 */
	const char *Service()
	{
	   if ( IsLVC() )
	      return dataLVC()._pSvc;
	   else if ( _Lvl1 )
	      return _Lvl1->_pChan;
	   else if ( _Lvl2 )
	      return _Lvl2->_pChan;
	   return data()._pSvc;
	}

	/**
	 * \brief Returns ticker associated with this message
	 *
	 * \return Ticker associated with this message
	 */
	const char *Ticker()
	{
	   if ( IsLVC() )
	      return dataLVC()._pTkr;
	   else if ( _Lvl1 )
	      return _Lvl1->_pTkr;
	   else if ( _Lvl2 )
	      return _Lvl2->_pTkr;
	   return data()._pTkr;
	}

	/**
	 * \brief Returns error associated with this message
	 *
	 * \return Error associated with this message
	 */
	const char *Error()
	{
	   return IsLVC() ? dataLVC()._pErr : data()._pErr;
	}

	/**
	 * \brief Returns the user-supplied argument for this message
	 *
	 * \return The user-supplied argument for this message
	 */
	void *arg()
	{
	   return IsLVC() ? (void *)0 : data()._arg;
	}

	/**
	 * \brief Returns Message type - edg_image, etc.
	 *
	 * \return Message type - edg_image, etc.
	 */
	rtEdgeType mt()
	{
	   return IsLVC() ? dataLVC()._ty : data()._ty;
	}

	/**
	 * \brief  Returns textual name of this message
	 *
	 * \return Textual name of this message
	 */
	const char *MsgType()
	{
	   rtEdgeType ty;

	   ty = mt();
	   switch( ty ) {
	      case edg_image:      return "IMAGE  ";
	      case edg_update:     return "UPDATE ";
	      case edg_stale:      return "STALE  ";
	      case edg_recovering: return "RECOVER";
	      case edg_dead:       return "DEAD   ";
	      case edg_permQuery:  return "QUERY  ";
	      case edg_streamDone: return "DONE   ";
	   }
	   return "UNKNOWN";
	}

	/**
	 * \brief Returns Field List in this message
	 *
	 * \return Field Field List in this message
	 */
	rtFIELD *Fields()
	{
	   return IsLVC() ? dataLVC()._flds : data()._flds;
	}

	/**
	 * \brief Returns size of Field List in this message
	 *
	 * \return Size of Field List in this message
	 */
	int NumFields()
	{
	   if ( IsLVC() )
	      return dataLVC()._nFld;
	   else if ( IsDMA() )
	      return _NUM_DMA_FLDS;
	   return data()._nFld;
	}

	/**
	 * \brief Returns raw size of this message on the wire
	 *
	 * \return Raw size of this message on the wire
	 */
	int Size()
	{
	   return rawData()._dLen;
	}

	/**
	 * \brief Returns the raw data contents
	 *
	 * \return The user-supplied argument for this message
	 */
	rtBUF rawData()
	{
	   rtBUF b;

	   ::memset( &b, 0, sizeof( b ) );
	   if ( !IsLVC() ) {
	      b._data = (char *)data()._rawData;
	      b._dLen = data()._rawLen;
	   }
	   return b;
	}

	/**
	 * \brief Returns underlying rtEdgeData struct
	 *
	 * \return Underlying rtEdgeData struct
	 */
	rtEdgeData &data()
	{
	   return *_data;
	}

	/**
	 * \brief Returns underlying LVCData struct
	 *
	 * \return Underlying LVCData struct
	 */
	LVCData &dataLVC()
	{
	   return *_dataLVC;
	}

	/**
	 * \brief Returns true if DMAL2Data
	 *
	 * \return true if DMAL2Data
	 */
	bool IsL2()
	{
	   return( _Lvl2 != (DMAL2Data *)0 );
	}

	/**
	 * \brief Returns DMAL1Data
	 *
	 * \return DMAL1Data
	 */
	DMAL1Data &L1()
	{
	   return *_Lvl1;
	}

	/**
	 * \brief Returns DMAL2Data
	 *
	 * \return DMAL2Data
	 */
	DMAL2Data &L2()
	{
	   return *_Lvl2;
	}

	/**
	 * \brief Returns true if this mesage is an IMAGE
	 *
	 * \return true if Message is an IMAGE
	 */
	bool IsImage()
	{
	   rtEdgeType ty;

	   ty = IsLVC() ? dataLVC()._ty : data()._ty;
	   return( ty == edg_image );
	}

	/**
	 * \brief Returns true if this mesage is an UPDATE
	 *
	 * \return true if Message is an UPDATE
	 */
	bool IsUpdate()
	{
	   rtEdgeType ty;

	   ty = IsLVC() ? dataLVC()._ty : data()._ty;
	   return( ty == edg_update );
	}

	/**
	 * \brief Returns true if the stream is RECOVERING
	 *
	 * \return true if the stream is RECOVERING
	 */
	bool IsRecovering()
	{
	   rtEdgeType ty;

	   ty = IsLVC() ? dataLVC()._ty : data()._ty;
	   return( ty == edg_recovering );
	}

	/**
	 * \brief Returns true if the stream is STALE
	 *
	 * \return true if the stream is STALE
	 */
	bool IsStale()
	{
	   rtEdgeType ty;

	   ty = IsLVC() ? dataLVC()._ty : data()._ty;
	   return( ty == edg_stale );
	}

	/**
	 * \brief Returns true if this mesage is DEAD
	 *
	 * \return true if Message is DEAD
	 */
	bool IsDead()
	{
	   rtEdgeType ty;

	   ty = IsLVC() ? dataLVC()._ty : data()._ty;
	   return( ty == edg_dead );
	}

	/**
	 * \brief Returns true if the stream is completed / closed
	 *
	 * \return true if the stream is completed / closed
	 */
	bool IsStreamDone()
	{
	   rtEdgeType ty;

	   ty = IsLVC() ? dataLVC()._ty : data()._ty;
	   return( ty == edg_streamDone );
	}


	////////////////////////////////////
	// Access - Iterate All Fields
	////////////////////////////////////
public:
	/**
	 * \brief Resets the iterator to the beginning
	 *
	 * \include Message_iterate.hpp
	 **/
	void reset()
	{
	   _itr = -1;
	}

	/**
	 * \brief Advances the iterator to the next field and returns it. 
	 *
	 * \include Message_iterate.hpp
	 *
	 * \return Next field in the message, else NULL if end of message. 
	 **/
	Field *operator()()
	{
	   _itr++;
	   return field();
	}

	/**
	 * \brief Return Field at the current iterator position
	 *
	 * \include Message_iterate.hpp
	 *
	 * \return Field at current iterator position; NULL if end of message.
	 **/
	Field *field()
	{
	   rtFIELD   *fdb;
	   mddField  *sdb;
	   rtFIELD    f;
	   mddFldType ty;

	   // DMA, LVC or Streaming

	   if ( IsDMA() )
	      fdb = _fldsDMA; 
	   else if ( IsLVC() )
	      fdb = dataLVC()._flds;
	   else
	      fdb = data()._flds;
	   sdb = _schema ? _schema->_flds : (mddField *)0;
	   if ( _itr < NumFields() ) {
	      f  = fdb[_itr];
	      ty = sdb ? sdb[_itr]._type : (mddFldType)f._type;
	      return &_fld.Set( *this, IsLVC(), _cxt, f, (rtFldType)ty );
	   }
	   return (Field *)0;
	}

	/**
	 * \brief Dumps message contents as string
	 *
	 * \return Field contents as string
	 */
	const char *Dump()
	{
	   char        buf[16*K], *bp, *cp;
	   const char *pd, *pm;
	   int         nAlloc, vSz, mSz, estSz;
	   Field      *f;
	   rtFldType   ty;
	   rtFIELD     ff;
	   rtBUF      &b = ff._val._buf;
	   std::string dt;

	   nAlloc = 0;
	   bp     = buf;
	   cp     = bp;
	   pd     = pDateTimeMs( dt, MsgTime() );
	   pm     = MsgType();
	   cp    += sprintf( cp, "%s {%s} (%s,%s)", pd, pm, Service(), Ticker() ); 
	   cp    += sprintf( cp, " [%04d flds; %05d bytes]\n", NumFields(), Size() );
	   for ( reset(); (*this)(); ) {
	      f   = field();
	      ty  = f->TypeFromMsg();
	      /*
	       * Ensure there is sizeof( buf ) room at end of buffer
	       */
	      if ( ty == rtFld_vector ) {
	         ff     = f->field();
	         vSz    = ::mddWire_vectorSize( (mddBuf)b );
	         mSz    = ( cp-bp );
	         estSz  = mSz + ( vSz * 64 ); // 64 bytes to sprintf( double )
	         estSz += sizeof( buf );      // sizeof( buf ) padding at end
	         if ( nAlloc < estSz ) {
	            cp = bp;
	            bp = new char[estSz];
	            ::memcpy( bp, cp, mSz );
	            if ( nAlloc )
	               delete[] cp;
	            nAlloc = estSz;
	            cp     = bp;
	            cp    += mSz;
	         } 
	      }
	      cp += field()->Dump( cp, true );
	      cp += sprintf( cp, "\n" );
	   }
	   cp   += sprintf( cp, "\n" );
	   _dump = bp;
	   if ( nAlloc )
	      delete[] bp;
	   return _dump.data();
	}


	////////////////////////////////////
	// Access - Specific Field
	////////////////////////////////////
public:
	/**
	 * \brief Determine if this message contains requested field (by name)
	 *
	 * \param fieldName - Schema name of field to retrieve
	 * \return true if found
	 */
	bool HasField( const char *fieldName )
	{
	   return _fld.Has( fieldName );
	}

	/**
	 * \brief Determine if this message contains requested field (by ID)
	 *
	 * \param fid -  ID of field to retrieve 
	 * \return true if found
	 */
	bool HasField( int fid )
	{
	   return _fld.Has( fid );
	}

	/**
	 * \brief Retrieve and return requested field by FID
	 *
	 * The returned Field is volatile and is valid until the next call to 
	 * GetField().  This is done for performance reasons.  Internally, the 
	 * Message instance creates and maintains a single Field instance that is 
	 * populated and returned on each call to GetField().
	 *
	 * For example, the following both return the ASK field (FID 25):
	 *
	 * \code
	 *    virtual void OnData( Message &msg )
	 *    {
	 *       //////////////////////////////////////////////////////////
	 *       // Both the bid and ask refer to the same Field
	 *       // instance which is set to the ASK (field 25) value
	 *       //////////////////////////////////////////////////////////
	 *       Field *bid = msg.GetField( "BID" );
	 *       Field *ask = msg.GetField( "ASK" );
	 *    }
	 * \endcode
	 *
	 * You may make a deep copy by using the Field::Copy() method as follows:
	 *
	 * \code
	 *    virtual void OnData( Message &msg )
	 *    {
	 *       //////////////////////////////////////////////////////////
	 *       // Both bid and ask are deep copies and refer to the
	 *       // correct fields
	 *       //////////////////////////////////////////////////////////
	 *       Field bid, ask, *f;
	 *
	 *       if ( (f=msg.GetField( "BID" )) )
	 *          bimsg.Copy( *f );
	 *       if ( (f=d.GetField( "ASK" )) )
	 *          ask.Copy( *f );
	 *    }
	 * \endcode
	 *
	 * For best performance, use the GetField() instance before calling
	 * GetField() again:
	 *
	 * \code
	 *    virtual void OnData( Message &msg )
	 *    {
	 *       double bid, ask;
	 *       Field *f;
	 *
	 *       bid = (f=d.GetField( "BID" )) ? f->GetAsDouble() : 0.0;
	 *       ask = (f=d.GetField( "ASK" )) ? f->GetAsDouble() : 0.0;
	 *    }
	 * \endcode
	 *
	 * \param fieldName - Schema name of field to retrieve
	 * \return Field if found; Else null
	 */
	Field *GetField( const char *fieldName )
	{
	   bool bOK;

	   bOK = !_dataLVC && ( _fld.Get( fieldName ).Fid() != 0 );
	   return bOK ? &_fld : (Field *)0;
	}

	/**
	 * \brief Retrieve and return requested field by FID
	 *
	 * The returned Field is volatile and is valid until the next call to 
	 * GetField().  This is done for performance reasons.  Internally, the 
	 * Message instance creates and maintains a single Field instance that is 
	 * populated and returned on each call to GetField().
	 *
	 * For example, the following both return the ASK field (FID 25):
	 *
	 * \code
	 *    virtual void OnData( Message &msg )
	 *    {
	 *       //////////////////////////////////////////////////////////
	 *       // Both the bid and ask refer to the same Field
	 *       // instance which is set to the ASK (field 25) value
	 *       //////////////////////////////////////////////////////////
	 *       Field *bid = msg.GetField( 22 );
	 *       Field *ask = msg.GetField( 25 );
	 *    }
	 * \endcode
	 *
	 * You may make a deep copy by using the Field::Copy() method as follows:
	 *
	 * \code
	 *    virtual void OnData( Message &msg )
	 *    {
	 *       //////////////////////////////////////////////////////////
	 *       // Both bid and ask are deep copies and refer to the
	 *       // correct fields
	 *       //////////////////////////////////////////////////////////
	 *       Field bid, ask, *f;
	 *
	 *       if ( (f=msg.GetField( 22 )) )
	 *          bimsg.Copy( *f );
	 *       if ( (f=d.GetField( 25 )) )
	 *          ask.Copy( *f );
	 *    }
	 * \endcode
	 *
	 * For best performance, use the GetField() instance before calling
	 * GetField() again:
	 *
	 * \code
	 *    virtual void OnData( Message &msg )
	 *    {
	 *       double bid, ask;
	 *       Field *f;
	 *
	 *       bid = (f=d.GetField( 22 )) ? f->GetAsDouble() : 0.0;
	 *       ask = (f=d.GetField( 25 )) ? f->GetAsDouble() : 0.0;
	 *    }
	 * \endcode
	 *
	 * \param fid - Requested Field ID
	 * \return Field if found; null otherwise
	 */
	Field *GetField( int fid )
	{
	   IntMap          &odb = _offsLVC;
	   IntMap::iterator it;
	   bool             bOK;
	   rtFIELD         *fdb, f;
	   size_t           no;
	   int              i, nf, off, ix;

	   // Build _offsLVC once, then search

	   bOK = false;
	   if ( _data ) {
	      if ( _parseFids ) {
	         IntMap &idb = *_parseFids;

	         bOK = ( (it=idb.find( fid )) != idb.end() );
	         if ( bOK ) {
	            off = (*it).second;
	            fdb = _data->_flds;
	            nf  = _data->_nFld;
	            f   = fdb[off];
	            _fld.Set( *this, false, _cxt, f, f._type );
	         }
	      }
	      else
	         bOK = ( _fld.Get( fid ).Fid() != 0 );
	   }
	   else if ( _dataLVC ) {
	      /*
	       * Once per message
	       */
	      fdb = _dataLVC->_flds;
	      nf  = _dataLVC->_nFld;
	      no  = odb.size();
	      for ( i=0; !no && i<nf; i++ ) {
	         ix      = fdb[i]._fid;
	         odb[ix] = i;
	      }
	      /*
	       * Query
	       */
	      bOK = ( (it=odb.find( fid )) != odb.end() );
	      if ( bOK ) {
	         off = (*it).second;
	         f   = fdb[off];
	         _fld.Set( *this, true, f );
	      }
	   }
	   else if ( _Lvl1 ) {
	      /*
	       * Once per message
	       */
	      fdb = _fldsDMA;
	      nf  = _NUM_DMA_FLDS;
	      no  = odb.size();
	      for ( i=0; !no && i<nf; i++ ) {
	         ix      = fdb[i]._fid;
	         odb[ix] = i;
	      }
	      /*
	       * Query
	       */
	      bOK = ( (it=odb.find( fid )) != odb.end() );
	      if ( bOK ) {
	         off = (*it).second;
	         f   = fdb[off];
	         _fld.Set( *this, true, f );
	      }
	   }
	   return bOK ? &_fld : (Field *)0;
	}


	////////////////////////////////////
	// Helpers
	////////////////////////////////////
private:
	void _BuildDMA()
	{
	   rtFIELD    f;
	   rtVALUE   &v = f._val;
	   mddBuf    &b = v._buf;
	   DMAL1Data &d = *_Lvl1;

	  /*******************************************************
	   *
	   *  [0003] DSPLY_NAME   : AAPL
	   *  [0004] RDN_EXCHID   : UQDF.2
	   *  [0006] TRDPRC_1     : 0
	   *  [0018] TRDTIM_1     : 1969-12-31 19:00:00
	   *  [0022] BID          : 163.7
	   *  [0025] ASK          : 163.7
	   *  [0030] BIDSIZE      : 1
	   *  [0031] ASKSIZE      : 5
	   *  [0032] ACVOL_1      : 0
	   *  [0077] NUM_MOVES    : 0
	   *  [0100] TURNOVER     : 0
	   *  [0178] TRDVOL_1     : 0
	   *  [0187] TOT_MOVES    : 8173
	   *  [0266] BID_TIME     : 2021-12-06 08:02:03.868555
	   *  [0267] ASK_TIME     : 2021-12-06 08:02:03.868555
	   *  [0955] QTE_CNT1     : 8173
	   *  [14263] ASK_TIM_NS   : 1638795723868554951
	   *  [14264] BID_TIM_NS   : 1638795723868554951
	   *  [14266] SALTIM_NS    : 0
	   *
	   ******************************************************/

	   for ( int i=0; _Lvl1 && i<_NUM_DMA_FLDS; i++ ) {
	      switch( i ) {
	         case  0: 
	            f._fid  =   3;
	            f._name = "DSPLY_NAME";
	            b._data = (char *)d._pTkr;
	            b._dLen = strlen( b._data ); 
	            f._type = rtFld_string;
	            break;
	         case  1: 
	            f._fid  =   4;
	            f._name = "RDN_EXCHID";
	            b._data = (char *)d._pChan;
	            b._dLen = strlen( b._data ); 
	            f._type = rtFld_string;
	            break;
	         case  2: 
	            f._fid  =   6;
	            f._name = "TRDPRC_1";
	            v._r64  = d._Last._Price;
	            f._type = rtFld_double;
	            break;
	         case  3: 
	            f._fid  =  18;
	            f._name = "TRDTIM_1";
	            v._i64  = d._Last._TimeNs;
	            f._type = rtFld_unixTime;
	            break;
	         case  4: 
	            f._fid  =  22;
	            f._name = "BID";
	            v._r64  = d._Bid._Price;
	            f._type = rtFld_double;
	            break;
	         case  5: 
	            f._fid  =  25;
	            f._name = "ASK";
	            v._r64  = d._Ask._Price;
	            f._type = rtFld_double;
	            break;
	         case  6: 
	            f._fid  =  30;
	            f._name = "BIDSIZE";
	            v._r64  = d._Bid._Size;
	            f._type = rtFld_double;
	         case  7: 
	            f._fid  =  31;
	            f._name = "ASKSIZE";
	            v._r64  = d._Ask._Size;
	            f._type = rtFld_double;
	            break;
	         case  8: 
	            f._fid  =  32;
	            f._name = "ACVOL_1";
	            v._i64  = d._AcVol;
	            f._type = rtFld_int64;
	            break;
	         case  9: 
	            f._fid  =  77;
	            f._name = "NUM_MOVES";
	            v._i64  = d._nTrd;
	            f._type = rtFld_int64;
	            break;
	         case 10: 
	            f._fid  = 100;
	            f._name = "TURNOVER";
	            v._r64  = d._Turnover;
	            f._type = rtFld_double;
	            break;
	         case 11: 
	            f._fid  = 178;
	            f._name = "TRDVOL_1";
	            v._r64  = d._Last._Size;
	            f._type = rtFld_double;
	            break;
	         case 12: 
	            f._fid  = 187;
	            f._name = "TOT_MOVES";
	            v._i64  = d._nUpd;
	            f._type = rtFld_int64;
	            break;
	         case 13: 
	            f._fid  = 266;
	            f._name = "BID_TIME";
	            v._i64  = d._Bid._TimeNs;
	            f._type = rtFld_unixTime;
	            break;
	         case 14: 
	            f._fid  = 267;
	            f._name = "ASK_TIME";
	            v._i64  = d._Ask._TimeNs;
	            f._type = rtFld_unixTime;
	            break;
	         case 15: 
	            f._fid  = 955;
	            f._name = "QTE_CNT1";
	            v._i64  = d._nQte;
	            f._type = rtFld_int64;
	            break;
	         case 16: 
	            f._fid  = 4233;
	            f._name = "CNTCT_ID";
	            v._i64  = d._dbIdx;
	            f._type = rtFld_int64;
	            break;
	         case 17: 
	            f._fid  = 14263;
	            f._name = "ASK_TIM_NS";
	            v._i64  = d._Ask._TimeNs;
	            f._type = rtFld_int64;
	            break;
	         case 18: 
	            f._fid  = 14264;
	            f._name = "BID_TIM_NS";
	            v._i64  = d._Bid._TimeNs;
	            f._type = rtFld_int64;
	            break;
	         case 19: 
	            f._fid  = 14266;
	            f._name = "SALTIM_NS";
	            v._i64  = d._Last._TimeNs;
	            f._type = rtFld_int64;
	            break;
	      }
	      _fldsDMA[i] = f;
	   }
	}

	void _BuildFidMap()
	{
	   int i, fid;

	   // Pre-condition

	   if ( !_parseFids || !_data )
	      return;

	   // OK to continue

	   IntMap     &idb = *_parseFids;
	   rtEdgeData &d  = *_data;

	   _ClearFidMap();
	   for ( i=0; i<d._nFld; i++ ) {
	      fid      = d._flds[i]._fid;
	      idb[fid] = i;
	   }
	}

	void _ClearFidMap()
	{
	   if ( _parseFids )
	      _parseFids->clear();
	}


	////////////////////////
	// private Members
	////////////////////////
private:
	rtEdge_Context _cxt;
	Field          _fld;
	int            _itr;
	rtEdgeData    *_data;
	LVCData       *_dataLVC;
	DMAL1Data     *_Lvl1;
	DMAL2Data     *_Lvl2;
	rtFIELD        _fldsDMA[_NUM_DMA_FLDS];
	IntMap         _offsLVC;
	mddFieldList  *_schema;
	std::string    _dump;
	IntMap        *_parseFids;

};  // class Message

} // namespace RTEDGE

#endif // __LIBRTEDGE_Message_H 
