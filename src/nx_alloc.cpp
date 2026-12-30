// operator new / delete on the Switch: a small-block allocator with a cache per thread (docs/SWITCH.md, "The render
// worker and the GS stage without newlib's malloc lock").
//
// newlib's malloc has one lock for the whole process (a libnx recursive mutex). The render worker and the GS stage
// allocate and free thousands of small blocks a frame (a vector per clipped triangle, the GS stage's upload block
// lists, deque nodes, std::function captures sent from one to the other), and the profile (run 13, 1020 MHz) had them
// fighting over that lock: svcArbitrateLock under _malloc_r / _free_r ~16% of the worker's busy time and ~13% of the
// stage's. Here a block of up to 4 KB comes from the calling thread's own free list for its size class (no lock, no
// atomic); a list that grows past its limit hands half of it to a global depot (a libnx mutex, taken once per batch),
// and an empty one takes a batch from there before it carves new blocks from a fresh chunk. Blocks freed on another
// thread than the one that allocated them (the worker's captures, run and freed on the GS stage) travel back through
// the depot in batches. Memory of the small classes is never given back to newlib; it stays at the peak a class needs.
//
// Every block carries a 16-byte header with its class (0xFF: a plain malloc block), so delete needs no size and
// NX_ALLOC=0 in env.txt (blocks from malloc only) can be set at any time. The aligned forms of new / delete are
// left to libstdc++ (they never meet these).
#include <switch.h>

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <new>

namespace
{
    constexpr size_t kHeader = 16u;
    constexpr size_t kMaxSmall = 4096u;   // payload bytes; larger requests go to malloc
    constexpr uint32_t kBig = 0xFFu;

    // payload sizes: 16-byte steps to 256, 32 to 512, 64 to 1024, 128 to 2048, 256 to 4096
    constexpr uint32_t kClasses = 16u + 8u + 8u + 8u + 8u;
    constexpr uint32_t classPayload(uint32_t c)
    {
        return c < 16u ? 16u * (c + 1u)
             : c < 24u ? 256u + 32u * (c - 15u)
             : c < 32u ? 512u + 64u * (c - 23u)
             : c < 40u ? 1024u + 128u * (c - 31u)
                       : 2048u + 256u * (c - 39u);
    }
    static_assert(classPayload(kClasses - 1u) == kMaxSmall, "classes");

    constexpr uint32_t blockBytes(uint32_t c) { return classPayload(c) + kHeader; }
    // a thread keeps at most this many free blocks of a class (~32 KB, 8..256 blocks); half go to the depot past it
    constexpr uint32_t cacheLimitOf(uint32_t c)
    {
        const uint32_t n = 32768u / blockBytes(c);
        return n < 8u ? 8u : n > 256u ? 256u : n;
    }

    struct ClassTable
    {
        uint8_t bySixteenths[kMaxSmall / 16u + 1u]; // (size + 15) / 16 -> class
        uint16_t limit[kClasses];                   // cacheLimitOf
        constexpr ClassTable() : bySixteenths{}, limit{}
        {
            for (uint32_t c = 0; c < kClasses; ++c)
                limit[c] = static_cast<uint16_t>(cacheLimitOf(c));
            uint32_t c = 0;
            for (uint32_t i = 0; i <= kMaxSmall / 16u; ++i)
            {
                while (classPayload(c) < i * 16u)
                    ++c;
                bySixteenths[i] = static_cast<uint8_t>(c);
            }
        }
    };
    constexpr ClassTable kTable{};
    inline uint32_t cacheLimit(uint32_t c) { return kTable.limit[c]; }

    struct FreeBlock
    {
        FreeBlock *next;      // within a list / batch
        FreeBlock *nextBatch; // the depot's batches (first block of a batch only)
        uint32_t count;       // blocks in the batch (first block only)
    };
    static_assert(sizeof(FreeBlock) <= kHeader + 16u, "a free block is at least header + 16 bytes");

    struct ThreadCache
    {
        FreeBlock *head[kClasses];
        uint32_t count[kClasses];
    };
    thread_local ThreadCache t_cache; // zero-initialised: no constructor, no TLS destructor

    struct Depot
    {
        Mutex lock; // libnx: 0 = unlocked
        FreeBlock *batches[kClasses];
    };
    Depot g_depot; // zero-initialised (constant init, ready before any constructor runs)

    int g_on = 1; // NX_ALLOC (nx::configureAllocator)

    inline void *payloadOf(void *block) { return static_cast<uint8_t *>(block) + kHeader; }
    inline uint8_t *blockOf(void *payload) { return static_cast<uint8_t *>(payload) - kHeader; }

    void *bigAlloc(size_t size)
    {
        if (size > SIZE_MAX - kHeader)
            return nullptr;
        auto *b = static_cast<uint8_t *>(std::malloc(size + kHeader)); // newlib: 16-byte aligned on AArch64
        if (!b)
            return nullptr;
        *reinterpret_cast<uint32_t *>(b) = kBig;
        return b + kHeader;
    }

    // An empty thread list: a batch from the depot, else a fresh chunk carved into blocks.
    bool refill(ThreadCache &tc, uint32_t c)
    {
        mutexLock(&g_depot.lock);
        FreeBlock *batch = g_depot.batches[c];
        if (batch)
            g_depot.batches[c] = batch->nextBatch;
        mutexUnlock(&g_depot.lock);
        if (batch)
        {
            tc.head[c] = batch;
            tc.count[c] = batch->count;
            return true;
        }
        const uint32_t bytes = blockBytes(c);
        uint32_t n = cacheLimit(c);
        size_t chunk = static_cast<size_t>(bytes) * n;
        if (chunk < 16384u)
        {
            n = static_cast<uint32_t>(16384u / bytes);
            chunk = static_cast<size_t>(bytes) * n;
        }
        auto *mem = static_cast<uint8_t *>(std::malloc(chunk));
        if (!mem)
            return false;
        FreeBlock *list = nullptr;
        for (uint32_t i = n; i-- > 0;)
        {
            auto *f = reinterpret_cast<FreeBlock *>(mem + static_cast<size_t>(i) * bytes);
            f->next = list;
            list = f;
        }
        tc.head[c] = list;
        tc.count[c] = n;
        return true;
    }

    // A full thread list: its first half to the depot as one batch.
    void spill(ThreadCache &tc, uint32_t c)
    {
        const uint32_t give = tc.count[c] / 2u;
        FreeBlock *first = tc.head[c], *last = first;
        for (uint32_t i = 1; i < give; ++i)
            last = last->next;
        tc.head[c] = last->next;
        tc.count[c] -= give;
        last->next = nullptr;
        first->count = give;
        mutexLock(&g_depot.lock);
        first->nextBatch = g_depot.batches[c];
        g_depot.batches[c] = first;
        mutexUnlock(&g_depot.lock);
    }

    inline void *allocate(size_t size)
    {
        if (size > kMaxSmall || !g_on)
            return bigAlloc(size);
        const uint32_t c = kTable.bySixteenths[(size + 15u) >> 4];
        ThreadCache &tc = t_cache;
        if (__builtin_expect(!tc.head[c], 0) && !refill(tc, c))
            return nullptr;
        FreeBlock *f = tc.head[c];
        tc.head[c] = f->next;
        --tc.count[c];
        *reinterpret_cast<uint32_t *>(f) = c;
        return payloadOf(f);
    }

    inline void release(void *p)
    {
        if (!p)
            return;
        uint8_t *b = blockOf(p);
        const uint32_t c = *reinterpret_cast<const uint32_t *>(b);
        if (c == kBig)
        {
            std::free(b);
            return;
        }
        ThreadCache &tc = t_cache;
        auto *f = reinterpret_cast<FreeBlock *>(b);
        f->next = tc.head[c];
        tc.head[c] = f;
        if (__builtin_expect(++tc.count[c] > cacheLimit(c), 0))
            spill(tc, c);
    }

    void *allocateOrThrow(size_t size)
    {
        if (size == 0u)
            size = 1u;
        for (;;)
        {
            if (void *p = allocate(size))
                return p;
            std::new_handler h = std::get_new_handler();
            if (!h)
                throw std::bad_alloc();
            h();
        }
    }
}

namespace nx
{
    void configureAllocator()
    {
        const char *v = std::getenv("NX_ALLOC");
        g_on = !(v && v[0] == '0');
    }
}

void *operator new(size_t size) { return allocateOrThrow(size); }
void *operator new[](size_t size) { return allocateOrThrow(size); }
void *operator new(size_t size, const std::nothrow_t &) noexcept
{
    try
    {
        return allocateOrThrow(size);
    }
    catch (...)
    {
        return nullptr;
    }
}
void *operator new[](size_t size, const std::nothrow_t &) noexcept { return operator new(size, std::nothrow); }
void operator delete(void *p) noexcept { release(p); }
void operator delete[](void *p) noexcept { release(p); }
void operator delete(void *p, size_t) noexcept { release(p); }
void operator delete[](void *p, size_t) noexcept { release(p); }
void operator delete(void *p, const std::nothrow_t &) noexcept { release(p); }
void operator delete[](void *p, const std::nothrow_t &) noexcept { release(p); }
