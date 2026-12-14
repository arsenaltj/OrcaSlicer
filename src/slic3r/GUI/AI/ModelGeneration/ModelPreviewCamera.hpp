#pragma once

#include "libslic3r/Geometry.hpp"
#include <algorithm>
#include <cmath>
#include <optional>
#include <utility>

namespace Slic3r::GUI {

// A complete orientation can come from the navigator or a bounded drag. Keep
// it together with the pitch axis used to leave either pole.
struct ModelPreviewCameraRotation {
    static constexpr std::pair<double, double> front_angles {-0.5 * PI, -0.5 * PI};

    enum class OrbitPolicy { Legacy, TopToBottom };

    explicit ModelPreviewCameraRotation(OrbitPolicy policy = OrbitPolicy::Legacy) : m_policy(policy) {}

    double yaw {-0.65};
    double pitch {-1.05};
    std::optional<Eigen::Quaterniond> navigator;

    Transform3d transform() const {
        Transform3d result = Transform3d::Identity();
        result.linear() = navigator ? navigator->toRotationMatrix() :
            (Geometry::rotation_transform(pitch * Vec3d::UnitX()) *
             Geometry::rotation_transform(yaw * Vec3d::UnitZ())).linear().eval();
        return result;
    }

    void reset(double new_yaw, double new_pitch) {
        yaw = new_yaw;
        pitch = new_pitch;
        navigator.reset();
        m_pitch_axis = Vec3d::UnitX();
    }

    void set(const Transform3d& rotation) {
        navigator = Eigen::Quaterniond(rotation.linear()).normalized();
        m_pitch_axis = Vec3d::UnitX();
    }

    void orbit(double horizontal, double vertical) {
        if (m_policy == OrbitPolicy::TopToBottom) {
            orbit_top_to_bottom(horizontal, vertical);
            return;
        }
        if (navigator) {
            const auto rotation = Geometry::rotation_transform(vertical * Vec3d::UnitX()) *
                transform() * Geometry::rotation_transform(horizontal * Vec3d::UnitZ());
            set(rotation);
        } else {
            yaw += horizontal;
            pitch = std::clamp(pitch + vertical, -1.5707963267948966, -0.15);
        }
    }

    void turn(double angle) {
        if (navigator) {
            *navigator = (*navigator * Eigen::AngleAxisd(angle, Vec3d::UnitZ())).normalized();
        } else {
            yaw = std::remainder(yaw + angle, 6.283185307179586);
        }
    }

private:
    void orbit_top_to_bottom(double horizontal, double vertical) {
        // R * Z is the model's up axis in view coordinates. Rotating about the
        // normal of its meridian moves toward or away from the top view.
        const Transform3d current = transform();
        const Vec3d up = current.linear().col(2);
        const double projected_up = std::hypot(up.x(), up.y());
        constexpr double pole_tolerance = 1e-7;
        double polar_angle = up.z() >= 0.0 ? 0.0 : PI;
        if (projected_up > pole_tolerance) {
            polar_angle = std::atan2(projected_up, up.z());
            m_pitch_axis = Vec3d(up.y(), -up.x(), 0.0) / projected_up;
        }

        const double pitch_step = polar_angle - std::clamp(polar_angle - vertical, 0.0, PI);
        if (pitch_step == 0.0 && horizontal == 0.0)
            return;

        const Eigen::AngleAxisd pitch_delta(pitch_step, m_pitch_axis);
        const Eigen::AngleAxisd yaw_delta(horizontal, Vec3d::UnitZ());
        navigator = (pitch_delta * Eigen::Quaterniond(current.linear()) * yaw_delta).normalized();
    }

    OrbitPolicy m_policy;
    Vec3d m_pitch_axis = Vec3d::UnitX();
};

inline Transform3d workbench_model_display_basis()
{
    return Geometry::rotation_transform(ModelPreviewCameraRotation::front_angles.first * Vec3d::UnitZ());
}

} // namespace Slic3r::GUI
