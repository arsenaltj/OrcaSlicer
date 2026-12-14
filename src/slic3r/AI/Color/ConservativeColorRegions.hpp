#pragma once
#include "ModelPreviewPalette.hpp"

#include <functional>
#include <utility>

namespace Slic3r::GUI::PreviewPalette::ColorRegions {

// Transient source slots, never manual paint or part of the native partition.
struct Change {
    uint32_t face;
    uint8_t slot;
};
struct Corrections {
    std::vector<Color> centers;
    std::vector<Change> changes;

    bool matches(const std::vector<Color>& mapping, const std::vector<Color>& targets,
                 const std::array<bool, max_preview_colors>& locks) const
    {
        return !changes.empty() && centers == mapping && targets.size() == centers.size() &&
            std::none_of(locks.begin(), locks.end(), [](bool locked) { return locked; });
    }
};

namespace detail {
constexpr size_t slots = default_ai_palette_colors;
struct Edge {
    uint32_t lo, hi, face;
    bool operator<(const Edge& rhs) const {
        return lo != rhs.lo ? lo < rhs.lo : hi < rhs.hi;
    }
};
struct Contact {
    uint32_t a, b;
    float length;
};
inline float chroma(const Color& a, const Color& b = {})
{
    const float x = a[1] - b[1], y = a[2] - b[2];
    return std::sqrt(x*x + y*y);
}

struct Components {
    std::vector<int> parent;
    explicit Components(size_t count) : parent(count, -1) {}
    int root(int i) { return parent[i] < 0 ? i : parent[i] = root(parent[i]); }
    void join(int a, int b) {
        a = root(a);
        b = root(b);
        if (a == b) return;
        if (parent[a] > parent[b]) std::swap(a, b);
        parent[a] += parent[b];
        parent[b] = a;
    }
};

struct Region {
    double area = 0, perimeter = 0;
    std::array<double, 3> sum {};
    std::array<float, slots> border {}, soft {};
    std::array<uint32_t, slots> largest {};
    uint8_t slot = 0;
    bool protected_face = false;

    Color mean() const {
        return {float(sum[0]/area), float(sum[1]/area), float(sum[2]/area)};
    }

    uint8_t destination(const std::vector<Region>& regions, double total, const std::vector<Color>& palette) const
    {
        // Absolute sizes are in mm². Reject slivers, ambiguous borders and
        // anything larger than 1% of the model before testing the material.
        if (protected_face || area < .07 || area > total * .01 || perimeter <= 0 ||
            perimeter * perimeter > 195 * area) return slot;
        const auto to = uint8_t(std::max_element(border.begin(), border.end()) - border.begin());
        if (border[to] < .77 * perimeter || soft[to] < .75 * perimeter) return slot;
        const auto& other = regions[largest[to]];
        if (other.area < std::max(1., 6 * area)) return slot;

        const Color here = mean(), there = other.mean();
        const float lightness = std::abs(here[0] - there[0]);
        const float cost = std::sqrt(distance(here, palette[to]));
        if (lightness > .28f || chroma(here, there) > .030f || cost > .126f ||
            cost - std::sqrt(distance(here, palette[slot])) > .015f) return slot;

        // A chromatic material must regain its hue. For two near-neutrals
        // only remove a false bright highlight, never a dark line.
        const float current = chroma(here, palette[slot]);
        const bool hue = current > .045f && chroma(here, palette[to]) + .018f < current && chroma(here) > .044f;
        const bool highlight = chroma(here) < .018f && chroma(there) < .018f &&
            lightness < .09f && palette[slot][0] - palette[to][0] > .23f;
        return hue || highlight ? to : slot;
    }
};

inline bool pass(const std::vector<Contact>& contacts, const std::vector<double>& area,
                 const std::vector<Color>& samples, const std::vector<Color>& palette,
                 const std::vector<uint8_t>& protect, std::vector<uint8_t>& labels,
                 const std::function<bool()>& canceled)
{
    Components groups(labels.size());
    for (const auto& edge : contacts)
        if (labels[edge.a] == labels[edge.b]) groups.join(edge.a, edge.b);
    if (canceled && canceled()) return false;

    std::vector<int> ids(labels.size(), -1);
    std::vector<Region> regions;
    double total = 0;
    for (size_t f = 0; f < labels.size(); ++f) {
        const int root = groups.root(int(f));
        if (ids[root] < 0) {
            // A highly fragmented texture is not a reliable cleanup input.
            if (regions.size() == 65536) return false;
            ids[root] = int(regions.size());
            regions.emplace_back();
        }
        auto& r = regions[ids[f] = ids[root]];
        r.slot = labels[f];
        r.protected_face |= protect[f] != 0;
        r.area += area[f];
        total += area[f];
        for (size_t i = 0; i < 3; ++i) r.sum[i] += area[f] * samples[f][i];
    }

    for (const auto& edge : contacts) {
        if (labels[edge.a] == labels[edge.b]) continue;
        const auto& a = samples[edge.a];
        const auto& b = samples[edge.b];
        const float dl = a[0] - b[0], dc = chroma(a,b);
        const bool soft = dc < .0105f && dl*dl + dc*dc < .023f*.023f;
        auto vote = [&](uint32_t from, uint32_t to) {
            auto& r = regions[ids[from]];
            const auto slot = labels[to];
            if (r.border[slot] == 0 || regions[ids[to]].area > regions[r.largest[slot]].area)
                r.largest[slot] = uint32_t(ids[to]);
            r.perimeter += edge.length;
            r.border[slot] += edge.length;
            if (soft) r.soft[slot] += edge.length;
        };
        vote(edge.a, edge.b);
        vote(edge.b, edge.a);
    }
    if (canceled && canceled()) return false;
    // Decide from a frozen snapshot. No walk-order dependent flood fill.
    std::vector<uint8_t> next;
    next.reserve(regions.size());
    for (const auto& r : regions) next.push_back(r.destination(regions, total, palette));
    for (size_t f = 0; f < labels.size(); ++f) labels[f] = next[ids[f]];
    return true;
}
} // namespace detail

// The welded native mesh supplies adjacency. Samples come from the original
// texture, in the identical face order, even when UV seams split vertices.
template<class Mesh, class ExactFace>
Corrections prepare(const Mesh& mesh, const AutomaticColorUnits& units, const std::vector<Color>& centers,
                    ExactFace exact, const std::function<bool()>& canceled = {})
{
    using namespace detail;
    const size_t count = mesh.indices.size();
    // Bound temporary memory in the background preview worker.
    if (!count || count > 1100000 || centers.size() != slots || units.colors.size() != count ||
        (canceled && canceled()) || !units.valid()) return {};
    std::vector<Color> palette, samples(count);
    std::vector<uint8_t> original(count), protect(count);
    for (auto color : centers) {
        for (float c : color) if (!(c >= 0 && c <= 1)) return {};
        palette.push_back(to_lab(color));
    }
    std::vector<Contact> contacts;
    {
        std::vector<Edge> edges;
        edges.reserve(3 * count);
        for (uint32_t f = 0; f < count; ++f) {
            if ((f & 4095) == 0 && canceled && canceled()) return {};
            samples[f] = to_lab(units.colors[f]);
            original[f] = uint8_t(nearest_lab_index(samples[f], palette));
            protect[f] = !exact(f) || units.area[f] <= 0;
            const auto& tri = mesh.indices[f];
            for (size_t i = 0; i < 3; ++i) {
                uint32_t a = uint32_t(tri[i]), b = uint32_t(tri[(i + 1) % 3]);
                if (a >= mesh.vertices.size() || b >= mesh.vertices.size() || a == b) return {};
                edges.push_back({std::min(a,b), std::max(a,b), f});
            }
        }
        std::sort(edges.begin(), edges.end());
        if (canceled && canceled()) return {};
        contacts.reserve(3 * count / 2);
        for (size_t i = 0, end; i < edges.size(); i = end) {
            const auto& e = edges[i];
            end = i + 1;
            while (end < edges.size() && edges[end].lo == e.lo && edges[end].hi == e.hi) ++end;
            if (end - i != 2) {
                for (size_t k = i; k < end; ++k) protect[edges[k].face] = 1;
                continue;
            }
            float length2 = 0;
            for (size_t j = 0; j < 3; ++j) {
                const float d = mesh.vertices[e.lo][j] - mesh.vertices[e.hi][j];
                length2 += d*d;
            }
            if (!std::isfinite(length2) || length2 <= 0) return {};
            contacts.push_back({e.face, edges[i+1].face, std::sqrt(length2)});
        }
    }
    auto labels = original;
    for (int round = 0; round < 2; ++round) {
        if (!pass(contacts, units.area, samples, palette, protect, labels, canceled)) return {};
        if (labels == original) return {};
    }
    Corrections result {centers, {}};
    for (uint32_t f = 0; f < count; ++f)
        if (original[f] != labels[f]) result.changes.push_back({f, labels[f]});
    if ((canceled && canceled()) || result.changes.size() > count / 20) return {};
    return result;
}
} // namespace Slic3r::GUI::PreviewPalette::ColorRegions
