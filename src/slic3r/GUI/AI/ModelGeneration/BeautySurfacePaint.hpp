#pragma once

#include "BeautyWorkbenchColorGate.hpp"
#include "libslic3r/MeshResourceBudget.hpp"
#include "libslic3r/TriangleSelector.hpp"
#include "slic3r/GUI/AI/Model/SurfaceSelection.hpp"

#include <set>
#include <stdexcept>

namespace Slic3r::GUI {

struct BeautyPaintGeometry {
    indexed_triangle_set mesh;
    std::vector<int> original_face;
    std::vector<size_t> slots;
};

// Model-space paint depends only on the geometry and the entry slot snapshot.
// NONE in the native selector means the entry appearance of that root.
class BeautySurfacePaint {
public:
    using Snapshot = TriangleSelector::TriangleSplittingData;
    using State = EnforcerBlockerType;
    using Footprint = AI::SurfaceSelection::PaintFootprint;
    using Bounds = AI::SurfaceSelection::detail::Bounds;
    using ScreenTriangle = AI::SurfaceSelection::detail::Triangle;
    using Project = std::function<Vec3d(const Vec3f&)>;
    using Pick = std::function<std::optional<size_t>(const Vec2d&)>;

    struct View {
        View(const indexed_triangle_set& mesh, Project project, double width, double height)
            : project(std::move(project)), viewport(Vec2d::Zero()),
              columns(std::max(1, int(std::ceil(width / tile_size)))),
              rows(std::max(1, int(std::ceil(height / tile_size)))),
              tiles(size_t(columns) * rows), faces(mesh.indices.size())
        {
            viewport.add(Vec2d(width, height));
            std::vector<Vec3d> vertices;
            vertices.reserve(mesh.vertices.size());
            for (const auto& vertex : mesh.vertices) vertices.push_back(this->project(vertex));
            for (size_t id = 0; id < mesh.indices.size(); ++id) {
                const auto& indices = mesh.indices[id];
                auto& face = faces[id];
                face = ProjectedFace({vertices[indices[0]], vertices[indices[1]], vertices[indices[2]]});
                if (face.valid() && viewport.overlaps(face.bounds))
                    each_tile(face.bounds, [&](size_t key) { tiles[key].push_back(id); });
            }
        }

    private:
        friend class BeautySurfacePaint;
        struct ProjectedFace {
            ScreenTriangle corners {Vec2d::Zero(), Vec2d::Zero(), Vec2d::Zero()};
            Bounds bounds {Vec2d::Zero()};
            Vec2d depth_gradient {Vec2d::Zero()};
            double depth_at_first {0}, nearest {0}, farthest {0}, area {0};

            ProjectedFace() = default;
            explicit ProjectedFace(const std::array<Vec3d, 3>& points)
            {
                for (size_t i = 0; i < corners.size(); ++i) corners[i] = points[i].head<2>();
                bounds = Bounds(corners[0]);
                bounds.add(corners[1]);
                bounds.add(corners[2]);
                depth_at_first = points[0].z();
                nearest = std::max({points[0].z(), points[1].z(), points[2].z()});
                farthest = std::min({points[0].z(), points[1].z(), points[2].z()});
                const Vec2d a = corners[1] - corners[0], b = corners[2] - corners[0];
                area = AI::SurfaceSelection::detail::cross(a, b);
                if (valid()) {
                    const double u = points[1].z() - depth_at_first, v = points[2].z() - depth_at_first;
                    depth_gradient = Vec2d(u * b.y() - v * a.y(), v * a.x() - u * b.x()) / area;
                }
            }

            bool valid() const { return std::abs(area) > AI::SurfaceSelection::detail::epsilon && nearest < 0.; }

            double depth(const Vec2d& p) const
            {
                return depth_at_first + depth_gradient.dot(p - corners[0]);
            }

            // The projection is orthographic, so depth is affine. On an
            // intersection polygon its extreme is attained at a corner.
            Footprint::Coverage covers(const ProjectedFace& other, double depth_tolerance) const
            {
                using namespace AI::SurfaceSelection::detail;
                if (!bounds.overlaps(other.bounds) || nearest <= other.farthest + depth_tolerance)
                    return Footprint::Coverage::Outside;
                const auto in_front = [&](const Vec2d& p) { return depth(p) > other.depth(p) + depth_tolerance; };
                int covered = 0;
                for (const auto& p : other.corners)
                    if (in_triangle(p, corners) && in_front(p)) ++covered;
                if (covered == 3) return Footprint::Coverage::Inside;
                if (covered || std::any_of(corners.begin(), corners.end(), [&](const Vec2d& p) {
                        return in_triangle(p, other.corners) && in_front(p);
                    })) return Footprint::Coverage::Partial;
                for (size_t a = 0; a < 3; ++a)
                    for (size_t b = 0; b < 3; ++b)
                        if (const auto p = intersection(corners[a], corners[(a + 1) % 3],
                                                        other.corners[b], other.corners[(b + 1) % 3]);
                            p && in_front(*p))
                            return Footprint::Coverage::Partial;
                return Footprint::Coverage::Outside;
            }
        };

        static constexpr double tile_size = 48.0;
        template<class Visit>
        void each_tile(const Bounds& bounds, Visit visit) const
        {
            const auto tile = [](double p, int limit) {
                return int(std::clamp(std::floor(p / tile_size), 0.0, double(limit - 1)));
            };
            const int left = tile(bounds.minimum.x(), columns), right = tile(bounds.maximum.x(), columns);
            const int top = tile(bounds.minimum.y(), rows), bottom = tile(bounds.maximum.y(), rows);
            for (int y = top; y <= bottom; ++y)
                for (int x = left; x <= right; ++x)
                    visit(size_t(y) * columns + x);
        }

        std::vector<size_t> candidates(const Bounds& bounds) const
        {
            std::vector<size_t> result;
            if (!viewport.overlaps(bounds)) return result;
            each_tile(bounds, [&](size_t key) {
                result.insert(result.end(), tiles[key].begin(), tiles[key].end());
            });
            std::sort(result.begin(), result.end());
            result.erase(std::unique(result.begin(), result.end()), result.end());
            return result;
        }

        Project project;
        Bounds viewport;
        int columns, rows;
        std::vector<std::vector<size_t>> tiles;
        std::vector<ProjectedFace> faces;
    };

    static std::vector<PrinterFilamentPreview::NativeColorSlot> paintable_slots(const AI::ModelMatchedColors& entry)
    {
        std::vector<PrinterFilamentPreview::NativeColorSlot> slots;
        const auto append = [&](size_t slot, const std::string& color, bool mixed) {
            if (slot >= size_t(State::ExtruderMax)) return;
            if (const auto rgb = PrinterFilamentPreview::rgb8(color))
                slots.push_back({slot, PrinterFilamentPreview::rgb8_color(*rgb), mixed});
        };
        for (const auto& channel : entry.palette)
            if (channel.compatible) append(channel.slot, channel.display_color, false);
        for (const auto& recipe : entry.mixed_recipes)
            if (recipe.existing_virtual_slot) append(*recipe.existing_virtual_slot, recipe.target_color, true);
        return slots;
    }

    BeautySurfacePaint(const indexed_triangle_set& source, const AI::ModelMatchedColors& entry)
        : m_slots(paintable_slots(entry))
    {
        if (source.indices.size() != entry.face_slots.size() || !entry.valid())
            throw std::invalid_argument("Surface paint requires a complete entry slot binding.");

        auto mesh = source;
        // OBJ/GLB can split positions along color or texture seams. The native
        // selector needs shared position indices to return a watertight mesh.
        its_merge_vertices(mesh);
        std::vector<bool> degenerate(mesh.indices.size(), false);
        for (size_t face = 0; face < mesh.indices.size(); ++face) {
            auto& indices = mesh.indices[face];
            const auto a = mesh.vertices[indices[0]].cast<double>();
            const Vec3d u = mesh.vertices[indices[1]].cast<double>() - a;
            const Vec3d v = mesh.vertices[indices[2]].cast<double>() - a;
            if (u.cross(v).squaredNorm() != 0.0) continue;
            // Keep zero-area faces at their original corners and slot.
            // Separate their indices so a neighbour cannot split them at a seam.
            if (!MeshResourceBudget::editable(mesh.vertices.size() + 3, mesh.indices.size()))
                throw std::length_error("Surface paint mesh exceeds the vertex budget.");
            degenerate[face] = true;
            for (int corner = 0; corner < 3; ++corner) {
                const Vec3f position = mesh.vertices[indices[corner]];
                indices[corner] = int(mesh.vertices.size());
                mesh.vertices.push_back(position);
            }
        }
        m_mesh = TriangleMesh(std::move(mesh));
        m_entry_slots = entry.face_slots;
        if (!entry.subface_slots.empty()) {
            // Decode legacy subdivision using temporary labels for the slots
            // already on the model, including slots outside today's paint range.
            std::vector<size_t> entry_slots;
            std::map<size_t, State> entry_states;
            const auto entry_state = [&](size_t slot) {
                const auto [found, inserted] = entry_states.try_emplace(slot, State(entry_slots.size() + 1));
                if (inserted) {
                    if (entry_slots.size() == size_t(State::ExtruderMax))
                        throw std::invalid_argument("Too many entry slots for legacy subface paint.");
                    entry_slots.push_back(slot);
                }
                return found->second;
            };
            TriangleSelector legacy(m_mesh);
            std::map<size_t, std::vector<TriangleSelector::MidpointSubfaceState>> leaves;
            for (const auto& child : entry.subface_slots)
                leaves[child.face_id].push_back({child.depth, child.path, entry_state(child.slot)});
            for (size_t face = 0; face < entry.face_slots.size(); ++face) {
                const State state = entry_state(entry.face_slots[face]);
                const auto children = leaves.find(face);
                if (children == leaves.end() || degenerate[face]) legacy.set_facet(int(face), state);
                else if (!legacy.set_facet_midpoint_subfaces(int(face), state, children->second))
                    throw std::invalid_argument("Invalid entry subface binding.");
            }
            std::vector<State> states;
            mesh = legacy.get_facets_strict(std::nullopt, &m_original_face, &states);
            m_entry_slots.clear();
            for (State state : states) m_entry_slots.push_back(entry_slots.at(size_t(state) - 1));
            m_mesh = TriangleMesh(std::move(mesh));
        }
        m_selector = std::make_unique<TriangleSelector>(m_mesh);
    }

    BeautySurfacePaint(const BeautySurfacePaint&) = delete;
    BeautySurfacePaint& operator=(const BeautySurfacePaint&) = delete;

    bool paint(const View& view, const Footprint& footprint, float edge_limit, const Pick& pick,
               std::optional<size_t> slot, bool base_visible = false)
    {
        using Coverage = TriangleSelector::Coverage;
        const double depth_tolerance = double(edge_limit) * 1e-4;
        const auto project = [&](const TriangleSelector::FacetVertices& triangle) {
            return View::ProjectedFace({view.project(triangle[0]), view.project(triangle[1]), view.project(triangle[2])});
        };
        bool changed = false;
        const State target = slot ? state_for_slot(*slot) : State::NONE;
        for (size_t source : view.candidates(footprint.bounds())) {
            const auto& surface = view.faces[source];
            if (!surface.valid() || !surface.bounds.overlaps(footprint.bounds())) continue;
            std::vector<size_t> occluders;
            for (size_t occluder : view.candidates(surface.bounds)) {
                if (occluder == source) continue;
                const auto& front = view.faces[occluder];
                if (front.valid() && front.covers(surface, depth_tolerance) != Footprint::Coverage::Outside)
                    occluders.push_back(occluder);
            }
            const auto coverage = [&](const TriangleSelector::FacetVertices& vertices) -> Coverage {
                const auto leaf = project(vertices);
                if (!leaf.valid() || !view.viewport.overlaps(leaf.bounds)) return Coverage::Outside;
                const auto shape = footprint.classify(leaf.corners, leaf.bounds);
                if (shape == Footprint::Coverage::Outside) return Coverage::Outside;
                bool boundary = shape == Footprint::Coverage::Partial ||
                    std::any_of(leaf.corners.begin(), leaf.corners.end(), [&](const Vec2d& p) {
                        return !view.viewport.overlaps(Bounds(p));
                    });
                for (size_t occluder : occluders) {
                    const auto cover = view.faces[occluder].covers(leaf, depth_tolerance);
                    if (cover == Footprint::Coverage::Inside) return Coverage::Outside;
                    boundary |= cover == Footprint::Coverage::Partial;
                }
                const Vec2d center = (leaf.corners[0] + leaf.corners[1] + leaf.corners[2]) / 3.0;
                const auto visible = [&](const Vec2d& p) {
                    return view.viewport.overlaps(Bounds(p)) && pick(p) == source;
                };
                const bool center_visible = visible(center);
                if (base_visible || !center_visible) {
                    const auto visible_corners = std::count_if(leaf.corners.begin(), leaf.corners.end(),
                        [&](const Vec2d& p) { return visible(p * 0.999 + center * 0.001); });
                    if (!center_visible && !visible_corners && occluders.empty()) return Coverage::Outside;
                    boundary |= visible_corners != 3 || !center_visible;
                }
                if (!boundary && center_visible) return Coverage::Inside;
                return center_visible && footprint.contains(center) ? Coverage::BoundaryInside : Coverage::BoundaryOutside;
            };
            const auto roots = source_roots(source);
            for (int root = roots.first; root < roots.second; ++root) {
                const State state = slot && *slot != m_entry_slots[root] ? target : State::NONE;
                if (!m_selector->paint_facet(root, state, edge_limit, coverage)) continue;
                State uniform;
                if (m_selector->facet_state(root, uniform) && uniform == State::NONE) m_painted.erase(root);
                else m_painted.insert(root);
                changed = true;
            }
        }
        return changed;
    }

    bool dirty() const { return !m_painted.empty(); }
    Snapshot snapshot() const { return m_selector->serialize(); }
    void restore(const Snapshot& state)
    {
        m_selector->deserialize(state);
        m_painted.clear();
        for (const auto& root : state.triangles_to_split) m_painted.insert(root.triangle_idx);
    }

    std::optional<size_t> slot_at(size_t face, const Vec3f& position) const
    {
        const auto roots = source_roots(face);
        for (int root = roots.first; root < roots.second; ++root) {
            State uniform;
            const auto state = roots.second == roots.first + 1 && m_selector->facet_state(root, uniform)
                ? std::optional{uniform} : m_selector->facet_state_at(root, position);
            if (state) return resolve_slot(root, *state);
        }
        return {};
    }

    void visit_paint(const std::function<void(const TriangleSelector::FacetVertices&, const RGBA&)>& visit) const
    {
        for (int root : m_painted)
            m_selector->visit_facet(root, [&](const TriangleSelector::FacetVertices& vertices, State state) {
                if (state != State::NONE) {
                    const auto& color = m_slots[size_t(state) - 1].color;
                    visit(vertices, {color[0], color[1], color[2], 1.f});
                }
            });
    }

    BeautyPaintGeometry geometry() const
    {
        BeautyPaintGeometry out;
        std::vector<int> roots;
        std::vector<State> states;
        out.mesh = m_selector->get_facets_strict(std::nullopt, &roots, &states);
        out.slots.reserve(roots.size());
        out.original_face.reserve(roots.size());
        for (size_t face = 0; face < roots.size(); ++face) {
            const int root = roots[face];
            out.slots.push_back(resolve_slot(root, states[face]));
            out.original_face.push_back(m_original_face.empty() ? root : m_original_face[root]);
        }
        return out;
    }

private:
    State state_for_slot(size_t slot) const
    {
        const auto entry = std::find_if(m_slots.begin(), m_slots.end(), [slot](const auto& item) { return item.slot == slot; });
        if (entry == m_slots.end()) throw std::invalid_argument("No native paint state for filament slot.");
        return State(1 + std::distance(m_slots.begin(), entry));
    }

    size_t resolve_slot(int root, State state) const
    {
        return state == State::NONE ? m_entry_slots[root] : m_slots.at(size_t(state) - 1).slot;
    }

    std::pair<int, int> source_roots(size_t face) const
    {
        if (m_original_face.empty()) return {int(face), int(face + 1)};
        const auto range = std::equal_range(m_original_face.begin(), m_original_face.end(), int(face));
        return {int(range.first - m_original_face.begin()), int(range.second - m_original_face.begin())};
    }

    TriangleMesh m_mesh;
    std::unique_ptr<TriangleSelector> m_selector;
    std::vector<PrinterFilamentPreview::NativeColorSlot> m_slots;
    std::vector<size_t> m_entry_slots;
    std::vector<int> m_original_face;
    std::set<int> m_painted;
};
} // namespace Slic3r::GUI
