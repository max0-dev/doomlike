#pragma once
#include <glm/ext/matrix_float4x4.hpp>
#include <glm/ext/matrix_transform.hpp>

namespace DoomlikeCore {
    class FreeLook3D {
    private:
        glm::vec3 mPosition = glm::vec3(0.0f, 0.0f, -3.0f);
        glm::vec3 mFront = glm::vec3(0.0f, 0.0f, 1.0f);
        glm::vec3 mUp = glm::vec3(0.0f, 1.0f, 0.0f);

        float mMoveSpeed = 15.0f;
        float mLookSpeed = 0.25f;
        double mYaw = 0;
        double mPitch = 0;

        bool mFirst = true;
        double mLastx;
        double mLasty;
        
        glm::mat4 mViewMatrix = glm::identity<glm::mat4>();
        glm::mat4 mProjectionMatrix = glm::identity<glm::mat4>();
    public:
        FreeLook3D();
        const glm::vec3& GetPosition() const { return mPosition; }
        const glm::mat4& GetViewMatrix() const { return mViewMatrix; }
        const glm::mat4& GetProjectionMatrix() const { return mProjectionMatrix; }
        void UpdateProjectionMatrix(float width, float height);
        void UpdateViewMatrix();
        void OnUpdate(double dt);
    };
}