/******************************************************************************
*
*  DMADb.h
*     DMACache shared memory (file) layout and reader
*
*  REVISION HISTORY:
*      5 DEC 2026 jcs  Created.
*     21 DEC 2026 jcs  Build 80: L1FileRec._OHLC
*
*  (c) 1994-2026, Gatea Ltd.
******************************************************************************/
#ifndef __EDGLIB_DMA_DB_H
#define __EDGLIB_DMA_DB_H
#include <EDG_Internal.h>
#include <EDG_GLmmap.h>

/*
 * Signatures : Previous and Current
 */
#define _DMA_SIG_001   "DMACache 001"
#define _DMA_SIG_002   "DMACache 002" // DMADbHdr._bL2
#define _DMA_SIG_CUR   _DMA_SIG_002

namespace RTEDGE_PRIVATE
{

/////////////////////////////////////////
// DMACache File layout
/////////////////////////////////////////

#pragma pack (push, 1)              // Byte Alignment

///////////////////////
// Channel Stats
///////////////////////
class ChanStats
{
   // Channel
public:
   char      _name[64];
   char      _mpac[64];
   int       _Num;
   int       _Share;   // ChanStats._Num of sharing channel
   u_int64_t _seqNum;
   u_int64_t _expSeq;  // Expected Sequence Number
   u_int64_t _nDrop;
   u_int64_t _tDrop;
   u_int64_t _tOS;     // Latency thru OS : wire-to-lib
   u_int64_t _tMsg;
   u_int64_t _tLib;
   u_int64_t _nByte;
   u_int64_t _nPkt;
   u_int64_t _nPktA;   // Num Pkts from Feed A
   u_int64_t _nPktB;   // Num Pkts from Feed B
   u_int64_t _nMsg;
   /*
    * Pub Only
    */
   u_int64_t _tConn;
   u_int64_t _tDisco;
   u_int64_t _nOpen;
   u_int64_t _nClose;
   u_int64_t _nImg;
   u_int64_t _nUpd;
   u_int64_t _nDead;
   /*
    * Cache Size; CPU Used
    */
   u_int64_t _nCache;
   u_int64_t lib_dbSz;
   double    _dCpu;
   bool      _bUP;

}; // class ChanStats


///////////////////////
// d/b Layout
///////////////////////
class DMADbHdr
{
public:
   u_int32_t      _version;
   u_int32_t      _fileSiz;
   struct timeval _tStart;
   char           _sig[64];
   char           _exe[256];
   char           _build[256];
   bool           _bL2;
   int            _nDMA;
   int            _nPub;
   double         _dCpu;
   u_int64_t      _MemSizeMb;
   u_int64_t      _MaxRecord;
   u_int64_t      _NumRecord;
   int            _pid;
   ChanStats      _dma[K];
   ChanStats      _pub[K];
// <T>            _recs[_MaxRecord];

}; // class DMADbHdr

class DMAL2DbHdr : public DMADbHdr
{
public:
   u_int32_t _NumPrcLvl;
// <T>       _recs[_MaxRecord];

}; // class DMAL2DbHdr


//////////////////////
// Cached Record
//////////////////////
class L1FileRec
{
public:
   /*
    * Security Definition
    */            
   char      _root[32];
   char      _Symbol[31]; // _root + _MktCtr
   char      _MktCtr;
   u_int32_t _dbIdx;
   u_int32_t _ChanID;
   u_int64_t _SecID;
   u_int64_t _tCreate;
   /*
    * Run-Time
    */
   ::DMAPrcLvl _Last;
   ::DMAPrcLvl _Open;
   ::DMAPrcLvl _High;
   ::DMAPrcLvl _Low;
   ::DMAPrcLvl _Close;
   ::DMAPrcLvl _Bid;
   ::DMAPrcLvl _Ask;
   int         _NumQte;
   int         _NumTrd;
   int         _NumUpd;
   int         _StreamID;
   double      _TnOvr;
   int         _AcVol;

}; // L1FileRec

//////////////////////
// Cached Record
//////////////////////
class L2FileRec
{
public:
   /*
    * Security Definition
    */
   char           _root[32];
   char           _Symbol[31]; // _root + _MktCtr
   char           _MktCtr;
   int            _nPrcLvl;
   u_int32_t      _dbIdx;
   u_int32_t      _ChanID;
   u_int64_t      _SecID;
   u_int64_t      _tCreate;
// dmaPrcLvl      _Bids[_nPrcLvl];
// dmaPrcLvl      _Asks[_nPrcLvl];

}; // L2FileRec

typedef struct {
   u_int64_t _tExch;
   u_int64_t unused[22];
} dmaTimestamp;

typedef char dmaPriceType;
typedef char dmaSide;

/**
 * \struct dmaPrice
 * \brief Parsed Price from any DMA channel
 */
typedef struct {
   /** \brief Converted price, if _bConverted */
   double   _dPrice;
   /** \brief Price Mantissa; Apply _exponent if _bExponent */
   int64_t  _mantissa;
   /** \brief Price Exponent */
   int8_t   _exponent;
   /** \brief 1 if Price = fcn( _mantissa, _exponent ); 0 if _mantissa only */
   char     _bExponent;
   /** \brief 1 if _dPrice set; 0 if not */
   char     _bDouble;
} dmaPrice;

/**
 * \struct dmaPrcLvl
 * \brief Parsed Price Level from any DMA channel
 */
typedef struct {
   /** \brief Timestamps */
   dmaTimestamp _Time;
   /** \brief Price Type  */
   dmaPriceType _Type;
   /** \brief Price */
   dmaPrice     _Price;
   /** \brief Side of Book - Bid, Ask */
   dmaSide      _side;
   /** \brief Total Quantity at Price Level */
   int32_t      _size;
   /** \brief Number of Orders at Price Level */
   int32_t      _nOrd;
   /** \brief Price Level depth */
   u_int8_t     _level;
   /** \brief Order ID to impact Price Level, if supplied */
   int64_t      _OrderID;
   /** \brief Wire Sequence Number */
   u_int64_t    _SeqNum;
   /** \brief Market Center Code; 0 = _BBO_MKTCTR */
   char         _MktCtr;
   /** \brief 1 for blank; 0 for value */
   char         _blank;
} dmaPrcLvl;

#pragma pack(pop)


/////////////////////////////////////////
// DMACache memory-mapped file
/////////////////////////////////////////
class DMADb : public RTEDGE_PRIVATE::GLmmap
{
protected:
	RecMap _recs;
	Mutex  _mtx;

	// Constructor / Destructor
public:
	DMADb( const char * );
	~DMADb();

	// Access

	DMADbHdr   &db();
	bool        IsL2();
	Mutex      &mtx();

	// L1 Access

	L1FileRec  *L1();
	::DMAL1Data GetL1Item( const char *, const char * );
	::DMAL1Data CopyL1Item( L1FileRec & );

	// L2 Access

	L2FileRec  *L2();
	::DMAL2Data GetL2Item( const char *, const char * );
	::DMAL2Data CopyL2Item( L2FileRec & );

	// Helpers
private:
	void    Load();
	string  MapKey( const char *, const char * );

}; // class DMADb

} // namespace RTEDGE_PRIVATE

#endif // __EDGLIB_DMA_DB_H
