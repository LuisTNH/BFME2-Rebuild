#pragma once

#include "Common/GameMemory.h"

namespace EA
{
namespace Allocator
{

int PPMMutexLock(void *mutex);		// 0x00030DD0
int PPMMutexUnlock(void *mutex);	// 0x00030DF0

// Holds the allocator's mutex, if it has one, for the enclosing scope.
class PPMAutoMutex
{
public:
    PPMAutoMutex(void *mutex) : mpMutex(mutex)
    {
        if (mpMutex)
            PPMMutexLock(mpMutex);
    }
    ~PPMAutoMutex()
    {
        if (mpMutex)
            PPMMutexUnlock(mpMutex);
    }

private:
    void *mpMutex;
};

class GeneralAllocatorDebug : public GeneralAllocator
{
public:
    struct Metrics
    {
        unsigned __int64 mnAllocationCount;
        unsigned __int64 mnAllocationCountTotal;
        unsigned __int64 mnAllocationCountMax;
        unsigned __int64 mnAllocationVolume;
        unsigned __int64 mnAllocationVolumeTotal;
        unsigned __int64 mnAllocationVolumeMax;
        unsigned __int64 mnFreeCountTotal;
        unsigned __int64 mnFreeVolumeTotal;
    };

    enum MetricType
    {
        kMetricTypeAll,
        kMetricTypeOverhead,
        kMetricTypeDebugData,
        kMetricTypeUserData
    };

    enum DebugDataLocation
    {
        kDebugDataLocationInternal, // at the end of the allocation itself
        kDebugDataLocationExternal, // in mDebugDataTable
        kDebugDataLocationDefault   // mDefaultDebugDataLocation
    };

    // Debug data kept apart from the allocations: maps an allocation to a data
    // block. The table, the nodes and the data all come from the two functions.
    // The ledger names the methods; the member names are mine.
    class HashTable
    {
    public:
        typedef void *(*AllocationFunction)(unsigned int size, void *context);
        typedef void (*FreeFunction)(void *data, void *context);

        ~HashTable();
        void Clear(bool freeTable, bool freeData);
        void Nuke();
        bool Find(const void *key, char ***data) const;
        bool Insert(const void *key, char *data);
        bool Remove(const void *key, bool freeData);
        bool ReHash(unsigned int tableSize);

    private:
        struct Node
        {
            const void *mpKey;
            char *mpData;
            Node *mpNext;
        };

        unsigned int GetIndex(const void *key) const
        {
            return (reinterpret_cast<unsigned int>(key) >> 3) % mnTableSize;
        }

        Node **mpTable;                             // +0x00
        bool mbReHashing;                           // +0x04 an allocation inside ReHash must not start another one
        unsigned int mnTableSize;                   // +0x08
        unsigned int mnMinTableSize;                // +0x0C
        unsigned int mnCount;                       // +0x10
        AllocationFunction mpAllocationFunction;    // +0x14
        FreeFunction mpFreeFunction;                // +0x18
        void *mpContext;                            // +0x1C
    };

    void SetAllocator(GeneralAllocator *allocator);
    unsigned __int64 GetAllocationCount() const;
    unsigned int GetUsableSize(const void *data);
    const Metrics &GetMetrics(MetricType metricType);
    void *MallocDebug(unsigned int size, int flags, unsigned int debugFlags, const char *name, const char *file, int line);
    void *MallocAlignedDebug(unsigned int size, unsigned int alignment, unsigned int alignmentOffset, int flags,
        unsigned int debugFlags, const char *name, const char *file, int line);
    void *CallocDebug(unsigned int count, unsigned int size, int flags, unsigned int debugFlags,
        const char *name, const char *file, int line);
    void *Malloc(unsigned int size, int flags);
    void *MallocAligned(unsigned int size, unsigned int alignment, unsigned int alignmentOffset, int flags);
    void *Calloc(unsigned int count, unsigned int size, int flags);
    unsigned int GetDebugDataLength(const void *data, DebugDataLocation location, void **debugData);
    void *GetDebugData(const void *data, unsigned short id, void *debugData, unsigned int debugDataCapacity,
        unsigned int *debugDataLength, DebugDataLocation location) const;
    bool rva006C1D60(const void *data, bool freeData);
    bool rva006C1DC0(const void *data) const;
    unsigned int rva006C1F60(unsigned int size);
    void SetGuardSize(float guardSizeRatio, unsigned int minGuardSize, unsigned int maxGuardSize);

protected:
    bool VerifyDelayedFreeFill(const Chunk *chunk);
    int CheckDelayedFreeChunk(const Chunk *chunk);
    void CollectMetrics(const Chunk *chunk, bool allocated);
    unsigned int GetDebugDataLengthInternal(const char *data, unsigned int dataLength, void **debugData) const;
    void *GetDebugDataInternal(const char *data, unsigned int dataLength, unsigned short id,
        void *debugData, unsigned int debugDataCapacity, unsigned int *debugDataLength) const;
    void *SetDebugDataInternal(char *data, unsigned int dataLength, unsigned short id,
        const void *debugData, unsigned int debugDataLength);

private:
    // Size of a chunk's data and header. Unless it is mapped, a chunk also owns the next one's mnPriorSize.
    static unsigned int GetUsedChunkSize(const Chunk *chunk)
    {
        if (!(chunk->mnSize & 2))
            return (chunk->mnSize & 0x7ffffff8) + 4;
        return chunk->mnSize & 0x7ffffff8;
    }
    static unsigned int GetDataLength(const void *data)
    {
        return GetUsedChunkSize(reinterpret_cast<const Chunk *>(static_cast<const char *>(data) - 8)) - 8;
    }

    bool mbDebugInitialized;
    unsigned int mnDebugDataFlags;
    unsigned int mnNextDebugDataFlags;
    const char *mpNextAllocationName;
    const char *mpNextAllocationFile;
    int mnNextAllocationLine;
    unsigned char mReservedDebugState[8];
    int mnDelayedFreeLockCount;
    float mfGuardSizeRatio;
    unsigned int mnMinGuardSize;
    unsigned int mnMaxGuardSize;
    unsigned int mnDelayedFreePolicy;
    int mnDelayedFreePolicyValue;
    Chunk mDelayedFreeList;
    unsigned int mnDelayedFreeCount;
    unsigned int mnDelayedFreeVolume;
    bool mbMetricsEnabled;
    unsigned __int64 mnAllocationCount;
    Metrics mMetrics[4];
    unsigned int mnLastAllocationTime;
    unsigned int mnLastFreeTime;
    GeneralAllocator *mpDebugAllocator;
    DebugDataLocation mDefaultDebugDataLocation;
    bool mbDebugDataTableEnabled;
    HashTable mDebugDataTable;
};

}
}
