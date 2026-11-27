#pragma once

#include <cstddef>
#include <cstdint>
#include <new>
#include <vector>
#ifdef ARDUINO_ARCH_ESP32
#include <esp_heap_caps.h>
#endif

namespace Offline {
constexpr uint32_t kNone = UINT32_MAX;

template<class T>
struct RamAllocator {
    using value_type = T;
    RamAllocator() = default;
    template<class U> RamAllocator(const RamAllocator<U>&) {}
    T* allocate(size_t count) {
        if (count == 0) return nullptr;
        if (count > SIZE_MAX / sizeof(T)) throw std::bad_alloc();
#ifdef ARDUINO_ARCH_ESP32
        if (void* memory = heap_caps_malloc(count * sizeof(T), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT))
            return static_cast<T*>(memory);
        if (count * sizeof(T) <= 32768 && !heap_caps_get_total_size(MALLOC_CAP_SPIRAM))
            if (void* memory = heap_caps_malloc(count * sizeof(T), MALLOC_CAP_8BIT))
                return static_cast<T*>(memory);
        throw std::bad_alloc();
#else
        return static_cast<T*>(::operator new(count * sizeof(T)));
#endif
    }
    void deallocate(T* p, size_t) {
#ifdef ARDUINO_ARCH_ESP32
        heap_caps_free(p);
#else
        ::operator delete(p);
#endif
    }
    template<class U> bool operator==(const RamAllocator<U>&) const { return true; }
};

template<class T> using Array = std::vector<T, RamAllocator<T>>;

struct Point {
    float x = 0, y = 0;
};
struct Node {
    int16_t x, y;
    uint32_t first_edge;
};
struct Arc {
    uint32_t destination;
    uint16_t cost, street;
};
struct Turn {
    uint32_t incoming, outgoing;
    bool operator<(const Turn& rhs) const {
        return incoming < rhs.incoming || (incoming == rhs.incoming && outgoing < rhs.outgoing);
    }
};
static_assert(sizeof(Node) == 8 && sizeof(Arc) == 8 && sizeof(Turn) == 8);

class Graph {
public:
    Array<Node> nodes;
    Array<Arc> arcs;
    Array<Turn> forbidden;

    uint32_t Begin(uint32_t node) const { return nodes[node].first_edge; }
    uint32_t End(uint32_t node) const {
        return node + 1 < nodes.size() ? nodes[node + 1].first_edge : arcs.size();
    }
    uint32_t Nearest(Point point, float max_m, bool departure) const;
    bool Find(uint32_t from, uint32_t to, Array<uint32_t>& path) const;
    bool Valid(uint32_t streets) const;

private:
    bool FindWithoutRestrictions(uint32_t from, uint32_t to, Array<uint32_t>& path) const;
    uint32_t Estimate(uint32_t node, uint32_t to) const;
};
}  // namespace Offline
