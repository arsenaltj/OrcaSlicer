#pragma once

#include "libslic3r/Arrange.hpp"
#include "libslic3r/ClipperUtils.hpp"
#include "libslic3r/Model.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <string>
#include <utility>
#include <vector>

namespace Slic3r::GUI::ModelImportPlacement {

inline constexpr double max_edge_mm = 100.;
inline constexpr double clearance_mm = 2.;

inline Vec3d size_limit(const Vec2d& available_xy, double height)
{
    return Vec3d(available_xy.x(), available_xy.y(), height).cwiseMin(Vec3d::Constant(max_edge_mm));
}

inline double shrink_factor(const Vec3d& size, const Vec3d& limit)
{
    double factor = 1.;
    for (int axis = 0; axis < 3; ++axis)
        if (size[axis] > limit[axis])
            factor = std::min(factor, limit[axis] / size[axis]);
    return factor;
}

inline void scale_instance(ModelInstance& instance, double factor)
{
    if (factor < 1.) {
        Transform3d transform = instance.get_matrix();
        transform.linear() *= factor;
        instance.set_transformation(Geometry::Transformation(transform));
    }
}

inline BoundingBoxf xy_bounds(const BoundingBoxf3& box)
{
    return {box.min.head<2>(), box.max.head<2>()};
}

inline Vec2d outside_plate_displacement(const BoundingBoxf& plate, const BoundingBoxf& object,
    const std::vector<BoundingBoxf>& occupied)
{
    // Sweep outward along the four plate centerlines. Only obstacles on
    // that line constrain the candidate, including previously parked models.
    const Vec2d plate_center = plate.center();
    const Vec2d half_size = object.size() / 2.;
    Vec2d best_center = plate_center;
    double best_distance = std::numeric_limits<double>::infinity();
    for (int axis = 0; axis < 2; ++axis) {
        const int transverse = 1 - axis;
        const double transverse_padding = half_size[transverse] + clearance_mm;
        const double padding = half_size[axis] + clearance_mm;
        for (const int direction : {1, -1}) {
            std::vector<std::pair<double, double>> blocked;
            for (const BoundingBoxf& obstacle : occupied) {
                if (plate_center[transverse] <= obstacle.min[transverse] - transverse_padding ||
                    plate_center[transverse] >= obstacle.max[transverse] + transverse_padding)
                    continue;
                const double first = direction * obstacle.min[axis];
                const double last = direction * obstacle.max[axis];
                blocked.emplace_back(std::min(first, last) - padding, std::max(first, last) + padding);
            }
            std::sort(blocked.begin(), blocked.end());
            const double plate_edge = direction > 0 ? plate.max[axis] : -plate.min[axis];
            double position = plate_edge + padding;
            for (const auto& interval : blocked) {
                if (position <= interval.first)
                    break;
                position = std::max(position, interval.second);
            }
            const double distance = position - direction * plate_center[axis];
            if (distance < best_distance) {
                best_center = plate_center;
                best_center[axis] = direction * position;
                best_distance = distance;
            }
        }
    }
    return best_center - object.center();
}

struct Target {
    Polygon bed;
    arrangement::ArrangePolygons obstacles;
    DynamicPrintConfig config;
    double height {max_edge_mm};
    Vec2d preferred_position {Vec2d::Zero()};
    BoundingBoxf plate_bounds;
    std::vector<BoundingBoxf> occupied;

    Vec2d available_xy() const
    {
        return bed.bounding_box().size().cast<double>() * SCALING_FACTOR - Vec2d::Constant(clearance_mm);
    }

    void include(const ModelInstance& instance)
    {
        const auto bounds = xy_bounds(instance.get_object()->instance_convex_hull_bounding_box(&instance));
        if (!bounds.defined || !bounds.min.allFinite() || !bounds.max.allFinite())
            return;
        occupied.push_back(bounds);
        if (plate_bounds.overlap(bounds)) {
            arrangement::ArrangePolygon polygon;
            instance.get_arrange_polygon(&polygon, config);
            if (polygon.poly.contour.points.size() >= 3) {
                polygon.bed_idx = 0;
                obstacles.push_back(std::move(polygon));
            }
        }
    }

    bool place(ModelInstance& instance, std::string& error) const
    {
        const auto bounds = instance.get_object()->instance_convex_hull_bounding_box(&instance);
        arrangement::ArrangePolygon footprint;
        instance.get_arrange_polygon(&footprint, config);
        Vec2d displacement = Vec2d::Zero();
        if (!place_footprint(bounds, footprint, displacement, error))
            return false;
        Vec3d offset = instance.get_offset();
        offset.head<2>() += displacement;
        instance.set_offset(offset);
        return true;
    }

    // Compute a common translation for a single instance or an entire source plate.
    bool place_footprint(const BoundingBoxf3& object_bounds, arrangement::ArrangePolygon polygon,
                         Vec2d& displacement, std::string& error) const
    {
        error.clear();
        displacement.setZero();
        if (bed.points.size() < 3 || !std::isfinite(height) || height <= 0.) {
            error = "The target plate is unavailable for placement.";
            return false;
        }
        if (!object_bounds.defined || !object_bounds.min.allFinite() || !object_bounds.max.allFinite()) {
            error = "The model has invalid bounds for placement.";
            return false;
        }
        if (object_bounds.max.z() > height + EPSILON) {
            error = "The new model exceeds the target plate's printable height.";
            return false;
        }
        if (polygon.poly.contour.points.size() < 3) {
            error = "The model has no usable footprint for placement.";
            return false;
        }
        // FirstFit skips negative bin IDs as unfit, even for a new moving item.
        polygon.bed_idx = 0;
        polygon.height = object_bounds.size().z();
        arrangement::ArrangeParams params(scale_(clearance_mm));
        params.allow_rotations = false;
        params.parallel = false;
        params.printable_height = float(height);
        params.progressind = [](unsigned, std::string) {};
        polygon.inflation = params.min_obj_distance / 2;

        auto fixed = obstacles;
        // Feed the rectangular packer the actual bed's non-printable corners.
        const auto bounds = bed.bounding_box();
        const auto non_printable_corners = diff_ex({ExPolygon(bounds.polygon())}, {ExPolygon(bed)});
        for (const auto& area : non_printable_corners) {
            arrangement::ArrangePolygon excluded;
            excluded.poly = area;
            excluded.bed_idx = 0;
            excluded.is_virt_object = true;
            fixed.push_back(std::move(excluded));
        }
        arrangement::update_unselected_items_inflation(fixed, &config, params);
        auto native_footprint = [](const arrangement::ArrangePolygon& item, double inflation) {
            // Match libnest2d's square joins and local-coordinate inflation.
            ExPolygon local(item.poly.contour);
            if (local.contour.is_counter_clockwise()) local.contour.reverse();
            auto footprint = offset_ex(local, float(inflation), jtSquare);
            for (auto& area : footprint) {
                area.rotate(item.rotation);
                area.translate(item.translation.x(), item.translation.y());
            }
            return footprint;
        };
        auto fits = [&](const arrangement::ArrangePolygon& candidate) {
            if (candidate.bed_idx != 0) return false;
            const auto footprint = native_footprint(candidate, candidate.inflation);
            if (footprint.empty() || !diff_ex(footprint, {ExPolygon(bed)}).empty()) return false;
            for (const auto& obstacle : fixed) {
                const auto inflation = double(obstacle.inflation) - scaled(2. * EPSILON);
                if (obstacle.bed_idx == 0 && !intersection_ex(footprint,
                    native_footprint(obstacle, inflation)).empty()) return false;
            }
            return true;
        };
        if (fits(polygon)) return true;

        arrangement::ArrangePolygons moving {polygon};
        auto arrange_on_plate = [&] {
            // Ask for the packer's existing contact-point tolerance and validate
            // the result against the original clearance.
            moving.front().inflation = polygon.inflation + scaled(2. * EPSILON);
            arrangement::arrange(moving, fixed, bounds, params);
            moving.front().inflation = polygon.inflation;
        };
        arrange_on_plate();
        bool placed = fits(moving.front());
        if (!placed) {
            params.do_final_align = false;
            moving = {polygon};
            arrange_on_plate();
            placed = fits(moving.front());
        }

        if (placed) {
            displacement = (moving.front().translation - polygon.translation).cast<double>() * SCALING_FACTOR;
        } else {
            const BoundingBoxf outer = plate_bounds.defined ? plate_bounds :
                BoundingBoxf(bounds.min.cast<double>() * SCALING_FACTOR, bounds.max.cast<double>() * SCALING_FACTOR);
            displacement = outside_plate_displacement(outer, xy_bounds(object_bounds), occupied);
        }
        return true;
    }
};

} // namespace Slic3r::GUI::ModelImportPlacement
