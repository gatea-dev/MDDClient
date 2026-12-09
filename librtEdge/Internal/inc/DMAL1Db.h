/******************************************************************************
*
*  DMAL1Db.h
*     DMAL1Cache shared memory (file) layout and reader
*
*  REVISION HISTORY:
*      5 DEC 2026 jcs  Created.
*
*  (c) 1994-2026, Gatea Ltd.
******************************************************************************/
#ifndef __EDGLIB_DMAL1_DB_H
#define __EDGLIB_DMAL1_DB_H
#include <EDG_Internal.h>
#include <EDG_GLmmap.h>

#define _DMAL1_SIG_001   "DMAL1Cache 001"
#define _DMAL1_SIG_002   "DMAL1Cache 002"

namespace RTEDGE_PRIVATE
{

/////////////////////////////////////////
// DMAL1Cache File layout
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
   double    _dCpu;
   bool      _bUP;

}; // class ChanStats


///////////////////////
// d/b Layout
///////////////////////
class DMAL1DbHdr
{
public: 
   u_int32_t      _version;
   u_int32_t      _fileSiz;
   struct timeval _tStart;
   char           _sig[64];
   char           _exe[256];
   char           _build[256];
   int            _nDMA;
   int            _nPub;
   double         _dCpu;
   u_int64_t      _MemSizeMb;
   u_int64_t      _MaxRecord;
   u_int64_t      _NumRecord;
   u_int64_t      _NumField;
   int            _pid;
   ChanStats      _dma[K];
   ChanStats      _pub[K];
// L1FileRec      _recs[_MaxRecord];

}; // class DMAL1DbHdr

//////////////////////
// Cached Record
//////////////////////
class L1FileRec
{
public:
   /*
    * Security Definition
    */
   char           _root[32];
   char           _Symbol[31];
   char           _MktCtr;
   u_int32_t      _dbIdx;
   u_int32_t      _ChanID;
   u_int32_t      _SecID;
   u_int64_t      _tCreate;
   /*
    * Run-Time
    */
   ::DMAPrcLvl    _Last;
   ::DMAPrcLvl    _Bid;
   ::DMAPrcLvl    _Ask;
   int            _NumQte;
   int            _NumTrd;
   int            _NumUpd;
   int            _StreamID;
   double         _TnOvr;
   int            _AcVol;

}; // L1FileRec

#pragma pack(pop)


/////////////////////////////////////////
// DMAL1Cache memory-mapped file
/////////////////////////////////////////
class DMAL1Db : public RTEDGE_PRIVATE::GLmmap
{
protected:
	RecMap _recs;
	Mutex  _mtx;

	// Constructor / Destructor
public:
	DMAL1Db( const char * );
	~DMAL1Db();

	// Access

	DMAL1DbHdr  &db();
	L1FileRec   *recs();
	::DMAData    GetItem( const char *, const char * );
	::DMAData    CopyItem( L1FileRec & );
	Mutex       &mtx();

	// Helpers
private:
	void    Load();
	string  MapKey( const char *, const char * );

}; // class DMAL1Db

} // namespace RTEDGE_PRIVATE

#endif // __EDGLIB_DMAL1_DB_H
