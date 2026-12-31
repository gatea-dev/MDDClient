/******************************************************************************
*
*  DMADb.h
*     DMACache shared memory (file) layout and reader
*
*  REVISION HISTORY:
*      5 DEC 2026 jcs  Created.
*     31 DEC 2026 jcs  Build 80: L1FileRec._OHLC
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
#define _DMA_SIG_003   "DMACache 003" // Packed libDMA
#define _DMA_SIG_004   "DMACache 004" // BookStats
#define _DMA_SIG_CUR   _DMA_SIG_004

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

class L1PrcLvl
{
public:
   double    _Price;
   double    _Size;
   u_int64_t _TimeNs;

}; // L1PrcLvl


//////////////////////
// L1 Cached Record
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
   u_int64_t _tUpd;
   /*
    * Run-Time
    */
   L1PrcLvl    _Last;
   L1PrcLvl    _Open;
   L1PrcLvl    _High;
   L1PrcLvl    _Low;
   L1PrcLvl    _Close;
   L1PrcLvl    _Bid;
   L1PrcLvl    _Ask;
   int         _NumQte;
   int         _NumTrd;
   int         _NumUpd;
   int         _StreamID;
   double      _TnOvr;
   int         _AcVol;

}; // L1FileRec


///////////////////////////////
// Book Stats
///////////////////////////////
class BookStats
{
public:
   u_int64_t _tUpd;
   int       _nUpd;
   int       _nTrd;
   int       _nBidUpd;
   int       _nAskUpd;
   int       _nIns;
   int       _nDel;

}; // class BookStats

//////////////////////
// L2 Cached Record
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
   BookStats      _stats;
// dmaPrcLvl      _Bids[_nPrcLvl];
// dmaPrcLvl      _Asks[_nPrcLvl];

}; // L2FileRec

typedef struct {
   u_int64_t _tExch;
   u_int64_t unused[10];
} dmaTimestamp;

typedef u_int32_t dmaPriceType;
typedef u_int32_t dmaSide;

typedef struct {
   double   _dPrice;    /* iff _bDouble */
   int64_t  _mantissa;  /* iff !_bDouble */
   int8_t   _exponent;
   char     _bExponent;
   char     _bDouble;
} dmaPrice;

typedef struct {
   dmaTimestamp _Time;
   dmaPriceType _Type;
   dmaPrice     _Price;
   dmaSide      _side;
   int32_t      _size;
   int32_t      _nOrd;
   u_int8_t     _level;
   int64_t      _OrderID;
   u_int64_t    _SeqNum;
   char         _MktCtr;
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
	DMAL2DbHdr &db2();
	bool        IsL2();
	Mutex      &mtx();

	// L1 Access

	L1FileRec  *L1();
	::DMAL1Data GetL1Item( const char *, const char * );
	::DMAL1Data CopyL1Item( L1FileRec & );
	::DMAPrcLvl CopyL1PrcLvl( L1PrcLvl & );

	// L2 Access

	L2FileRec   *L2( int dbIdx=0 );
	size_t       L2RecSz();
	::DMAL2Data  GetL2Item( const char *, const char * );
	::DMAL2Data  CopyL2Item( L2FileRec & );
	::DMAL2Stats CopyL2Stats( BookStats & );

	// Helpers
private:
	void    Load();
	string  MapKey( const char *, const char * );

}; // class DMADb

} // namespace RTEDGE_PRIVATE

#endif // __EDGLIB_DMA_DB_H
