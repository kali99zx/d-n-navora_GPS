#include "offline_graph.h"

#include <algorithm>
#include <cmath>
#ifdef ARDUINO_ARCH_ESP32
#include <Arduino.h>
#endif

namespace Offline {
namespace {
class Frontier {
public:
    Frontier(size_t n, const Array<uint32_t>& priorities)
        : position_(n, kNone), priorities_(priorities) {}

    bool Empty() const { return heap_.empty(); }

    void Improve(uint32_t id) {
        if (position_[id] == kNone) {
            position_[id] = heap_.size();
            heap_.push_back(id);
        }
        size_t i = position_[id];
        while (i > 0) {
            const size_t parent = (i - 1) / 2;
            if (Priority(parent) <= Priority(i)) break;
            Swap(parent, i);
            i = parent;
        }
    }

    uint32_t Pop() {
        const uint32_t best = heap_[0];
        Swap(0, heap_.size() - 1);
        heap_.pop_back();
        position_[best] = kNone;
        size_t i = 0;
        while (i < heap_.size()) {
            size_t child = 2 * i + 1;
            if (child >= heap_.size()) break;
            if (child + 1 < heap_.size() && Priority(child + 1) < Priority(child)) ++child;
            if (Priority(i) <= Priority(child)) break;
            Swap(i, child);
            i = child;
        }
        return best;
    }

private:
    Array<uint32_t> heap_, position_;
    const Array<uint32_t>& priorities_;
    uint32_t Priority(size_t i) const { return priorities_[heap_[i]]; }
    void Swap(size_t i, size_t j) {
        std::swap(heap_[i], heap_[j]);
        position_[heap_[i]] = i;
        position_[heap_[j]] = j;
    }
};
}  // namespace

uint32_t Graph::Nearest(Point point, float max_m, bool departure) const {
    uint32_t best = kNone;
    float best_d = max_m * max_m;
    for (uint32_t i = 0; i < nodes.size(); ++i) {
        if (departure && Begin(i) == End(i)) continue;
        const float dx = nodes[i].x - point.x, dy = nodes[i].y - point.y;
        const float d = dx * dx + dy * dy;
        if (d < best_d) {
            best = i;
            best_d = d;
        }
    }
    return best;
}

bool Graph::Find(uint32_t from, uint32_t to, Array<uint32_t>& path) const {
    path.clear();
    if (from >= nodes.size() || to >= nodes.size() || from == to) return false;
    if (forbidden.empty()) return FindWithoutRestrictions(from, to, path);
    // Weight and predecessors are keyed by incoming arc, not by vertex, so turns can be restricted.
    Array<uint32_t> costs(arcs.size(), UINT32_MAX), rank(arcs.size()), parents(arcs.size(), kNone);
    Frontier queue(arcs.size(), rank);
    auto relax = [&](uint32_t edge, uint32_t cost, uint32_t parent) {
        if (cost >= costs[edge]) return;
        costs[edge] = cost;
        parents[edge] = parent;
        rank[edge] = cost + Estimate(arcs[edge].destination, to);
        queue.Improve(edge);
    };
    for (uint32_t edge = Begin(from); edge < End(from); ++edge)
        relax(edge, arcs[edge].cost, kNone);
#ifdef ARDUINO_ARCH_ESP32
    uint32_t iterations = 0;
#endif
    while (!queue.Empty()) {
        const uint32_t incoming = queue.Pop();
#ifdef ARDUINO_ARCH_ESP32
        if ((++iterations & 1023) == 0) delay(1);
#endif
        const uint32_t node = arcs[incoming].destination;
        if (node == to) {
            for (uint32_t edge = incoming; edge != kNone; edge = parents[edge])
                path.push_back(edge);
            std::reverse(path.begin(), path.end());
            return true;
        }
        auto restriction = std::lower_bound(forbidden.begin(), forbidden.end(), Turn{incoming, 0});
        for (uint32_t outgoing = Begin(node); outgoing < End(node); ++outgoing) {
            if (restriction != forbidden.end() && restriction->incoming == incoming &&
                restriction->outgoing == outgoing) {
                ++restriction;
                continue;
            }
            relax(outgoing, costs[incoming] + arcs[outgoing].cost, incoming);
        }
    }
    return false;
}

uint32_t Graph::Estimate(uint32_t node, uint32_t goal) const {
    const float dx = nodes[node].x - nodes[goal].x, dy = nodes[node].y - nodes[goal].y;
    return static_cast<uint32_t>(std::sqrt(dx * dx + dy * dy) * (36.0f / 70.0f));
}

bool Graph::FindWithoutRestrictions(uint32_t from, uint32_t to, Array<uint32_t>& path) const {
    // With no applicable turn pairs, index search state by node to save PSRAM.
    Array<uint32_t> costs(nodes.size(), UINT32_MAX), rank(nodes.size()), parent(nodes.size(), kNone);
    Frontier queue(nodes.size(), rank);
    costs[from] = 0;
    rank[from] = Estimate(from, to);
    queue.Improve(from);
#ifdef ARDUINO_ARCH_ESP32
    uint32_t iterations = 0;
#endif
    while (!queue.Empty()) {
        const uint32_t node = queue.Pop();
#ifdef ARDUINO_ARCH_ESP32
        if ((++iterations & 1023) == 0) delay(1);
#endif
        if (node == to) {
            for (uint32_t cur = node; cur != from;) {
                const uint32_t edge = parent[cur];
                if (edge == kNone) return false;
                path.push_back(edge);
                const auto it = std::upper_bound(nodes.begin(), nodes.end(), edge,
                    [](uint32_t e, const Node& n) { return e < n.first_edge; });
                cur = static_cast<uint32_t>(it - nodes.begin() - 1);
            }
            std::reverse(path.begin(), path.end());
            return true;
        }
        for (uint32_t edge = Begin(node); edge < End(node); ++edge) {
            const auto& a = arcs[edge];
            const uint32_t cost = costs[node] + a.cost;
            if (cost >= costs[a.destination]) continue;
            costs[a.destination] = cost;
            rank[a.destination] = cost + Estimate(a.destination, to);
            parent[a.destination] = edge;
            queue.Improve(a.destination);
        }
    }
    return false;
}

bool Graph::Valid(uint32_t streets) const {
    if (nodes.empty() || arcs.empty() || nodes.front().first_edge != 0) return false;
    uint32_t prev = 0;
    for (const auto& n : nodes) {
        if (n.first_edge < prev || n.first_edge > arcs.size()) return false;
        prev = n.first_edge;
    }
    for (uint32_t n = 0; n < nodes.size(); ++n) {
        for (uint32_t e = Begin(n); e < End(n); ++e) {
            const auto& a = arcs[e];
            if (a.destination >= nodes.size() || a.street >= streets || a.cost == 0) return false;
            const float dx = nodes[n].x - nodes[a.destination].x, dy = nodes[n].y - nodes[a.destination].y;
            if (a.cost + 0.0001f < std::sqrt(dx * dx + dy * dy) * (36.0f / 70.0f)) return false;
        }
    }
    Turn last{kNone, kNone};
    for (const auto& turn : forbidden) {
        if (turn.incoming >= arcs.size() || turn.outgoing >= arcs.size()) return false;
        if (last.incoming != kNone && !(last < turn)) return false;
        const uint32_t via = arcs[turn.incoming].destination;
        if (turn.outgoing < Begin(via) || turn.outgoing >= End(via)) return false;
        last = turn;
    }
    return true;
}
}  // namespace Offline
