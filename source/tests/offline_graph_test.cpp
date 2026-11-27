#include "offline_graph.h"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstring>
#include <fstream>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

using namespace Offline;

template<class T>
bool ReadArray(std::ifstream& f, Array<T>& values, size_t size) {
    values.resize(size);
    return static_cast<bool>(f.read(reinterpret_cast<char*>(values.data()), size * sizeof(T)));
}

void TestOneWayAndTurnRestriction() {
    Graph g;
    // 0 -> 1 -> 2 is shorter, but that turn is forbidden; 1 -> 3 -> 2 works.
    g.nodes = {{0, 0, 0}, {10, 0, 1}, {20, 0, 3}, {10, 10, 3}};
    g.arcs = {{1, 10, 0}, {2, 10, 0}, {3, 10, 0}, {2, 15, 0}};
    g.forbidden = {{0, 1}};
    assert(g.Valid(1));
    Array<uint32_t> p;
    assert(g.Find(0, 2, p));
    assert((p == Array<uint32_t>{0, 2, 3}));
    assert(!g.Find(2, 0, p));
    assert(g.Nearest({20, 0}, 20, true) == 1);
    g.forbidden.clear();
    assert(g.Find(0, 2, p));
    assert((p == Array<uint32_t>{0, 1}));
    g.arcs[0].destination = 99;
    assert(!g.Valid(1));
}

void TestPack(const char* path) {
    struct Header {
        char magic[4];
        uint32_t version;
        int32_t lat, lon;
        uint32_t radius, segments, places, nodes, arcs, streets, turns;
    } h{};
    static_assert(sizeof(Header) == 44);
    struct Place {
        int16_t x, y;
        uint8_t type, pad[3];
        char label[68];
    };
    static_assert(sizeof(Place) == 76);
    std::ifstream f(path, std::ios::binary);
    assert(f.read(reinterpret_cast<char*>(&h), sizeof(h)));
    assert(memcmp(h.magic, "NVM1", 4) == 0 && h.version == 1 && h.radius == 20000);
    assert(h.lat == 116862222 && h.lon == 1083364722);
    f.seekg(h.segments * 10, std::ios::cur);
    Array<Place> places;
    assert(ReadArray(f, places, h.places));
    Graph g;
    assert(ReadArray(f, g.nodes, h.nodes) && ReadArray(f, g.arcs, h.arcs));
    f.seekg(h.streets * 68, std::ios::cur);
    assert(ReadArray(f, g.forbidden, h.turns));
    assert(f.peek() == EOF && g.Valid(h.streets));

    int routed = 0;
    double longest = 0;
    // Sample 15 distributed named places and try nearby alternatives for disconnected pockets.
    for (size_t i = 0; i < places.size(); i += std::max<size_t>(1, places.size() / 15)) {
        const auto& a = places[i];
        const uint32_t source = g.Nearest({float(a.x), float(a.y)}, 180, true);
        if (source == kNone) continue;
        for (size_t j = i + 1; j < places.size() && j < i + 25; ++j) {
            const auto& b = places[j];
            const uint32_t dest = g.Nearest({float(b.x), float(b.y)}, 180, false);
            if (dest == kNone || dest == source || hypot(a.x - b.x, a.y - b.y) < 750) continue;
            Array<uint32_t> path;
            if (!g.Find(source, dest, path)) continue;
            uint32_t node = source, prev = kNone;
            double length = 0;
            for (uint32_t edge : path) {
                assert(edge >= g.Begin(node) && edge < g.End(node));
                assert(!std::binary_search(g.forbidden.begin(), g.forbidden.end(), Turn{prev, edge}));
                const uint32_t next = g.arcs[edge].destination;
                length += hypot(g.nodes[node].x - g.nodes[next].x, g.nodes[node].y - g.nodes[next].y);
                node = next;
                prev = edge;
            }
            assert(node == dest && length > 0 && path.size() < 8192);
            if (routed < 4) std::cout << a.label << " -> " << b.label << " : " << length << " m\n";
            longest = std::max(longest, length);
            ++routed;
            break;
        }
    }
    assert(routed >= 3);
    std::cout << "Validated " << routed << " real routes; longest " << longest / 1000 << " km\n";
}

int main(int argc, char** argv) {
    TestOneWayAndTurnRestriction();
    if (argc > 1) TestPack(argv[1]);
}
