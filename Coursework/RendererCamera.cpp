#include "Renderer.h"
#include "RendererShared.h"

void Renderer::CreateCameraTour() {
    cameraTourPoints = {

        { Vector3(105, 28, 90), Vector3(15, 3, 15) },

        { Vector3(30, 24, 65), Vector3(25, 3, 25) },

        { Vector3(-45, 22, 55), Vector3(-28, 5, 27) },

        { Vector3(-65, 20, -15), Vector3(-28, 4, -25) },

        { Vector3(-10, 20, -60), Vector3(15, 4, -28) },

        { Vector3(24, 11, -42), Vector3(30, 4.8f, -30) },

        { Vector3(40, 11, -38), Vector3(30, 4.8f, -30) },

        { Vector3(60, 26, -65), Vector3(15, 4, -15) },

        { Vector3(105, 60, -30), Vector3(0, 3, 0) },

        { Vector3(125, 45, 35), Vector3(0, 3, 5) }
    };

    cameraTourTime = 0.0f;
}

Vector3 Renderer::InterpolateCameraPath(
    const Vector3& p0,
    const Vector3& p1,
    const Vector3& p2,
    const Vector3& p3,
    float t) {

    const float t2 = t * t;
    const float t3 = t2 * t;

    return (
        p1 * 2.0f +
        (p2 - p0) * t +
        (p0 * 2.0f - p1 * 5.0f + p2 * 4.0f - p3) * t2 +
        (-p0 + p1 * 3.0f - p2 * 3.0f + p3) * t3
        ) * 0.5f;
}

void Renderer::UpdateSceneCamera(float dt) {
    bool modeChanged = false;
    bool restarted = false;

    if (Window::GetKeyboard()->KeyTriggered(KEYBOARD_T)) {
        cameraTourEnabled = !cameraTourEnabled;
        modeChanged = true;

        if (cameraTourEnabled) {
            cameraTourTime = 0.0f;
        }

        std::cout
            << (cameraTourEnabled
                ? "Camera tour ON - T: free camera, R: restart\n"
                : "Free camera ON - T: start camera tour\n");
    }

    if (cameraTourEnabled &&
        Window::GetKeyboard()->KeyTriggered(KEYBOARD_R)) {

        cameraTourTime = 0.0f;
        restarted = true;
    }

    if (cameraTourPoints.size() < 4 ||
        cameraTourDuration <= 0.0f) {

        cameraTourEnabled = false;
    }

    if (!cameraTourEnabled) {

        if (!modeChanged) {
            camera->UpdateCamera(dt);
        }

        viewMatrix = camera->BuildViewMatrix();
        return;
    }

    if (!modeChanged && !restarted && dt > 0.0f) {
        cameraTourTime = std::fmod(
            cameraTourTime + dt,
            cameraTourDuration);
    }

    const size_t count = cameraTourPoints.size();

    const float routePosition =
        (cameraTourTime / cameraTourDuration) *
        static_cast<float>(count);

    const size_t segment =
        static_cast<size_t>(routePosition);

    const float t =
        routePosition - static_cast<float>(segment);

    const size_t i0 = (segment + count - 1) % count;
    const size_t i1 = segment % count;
    const size_t i2 = (segment + 1) % count;
    const size_t i3 = (segment + 2) % count;

    const Vector3 position = InterpolateCameraPath(
        cameraTourPoints[i0].position,
        cameraTourPoints[i1].position,
        cameraTourPoints[i2].position,
        cameraTourPoints[i3].position,
        t);

    const Vector3 target = InterpolateCameraPath(
        cameraTourPoints[i0].target,
        cameraTourPoints[i1].target,
        cameraTourPoints[i2].target,
        cameraTourPoints[i3].target,
        t);

    const Vector3 direction = target - position;

    camera->SetPosition(position);

    if (direction.Length() > 0.001f) {
        const float horizontalDistance = std::sqrt(
            direction.x * direction.x +
            direction.z * direction.z);

        const float radiansToDegrees = 180.0f / Pi;

        float yaw = std::atan2(
            -direction.x,
            -direction.z) * radiansToDegrees;

        const float pitch = std::atan2(
            direction.y,
            horizontalDistance) * radiansToDegrees;

        yaw = std::fmod(yaw + 360.0f, 360.0f);

        camera->SetYaw(yaw);
        camera->SetPitch(pitch);
    }

    viewMatrix = camera->BuildViewMatrix();
}
