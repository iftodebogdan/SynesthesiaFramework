#include "stdafx.h"
#include "TestApp.h"

#include <SynesthesiaFramework/app/AppWindow.h>
#include <SynesthesiaFramework/modules/FlyCameraModule.h>
using namespace SynesthesiaFramework;

namespace
{
    // The view matrix after a few frames in which nobody touches the camera
    glm::mat4 GetViewMatrix(const std::vector<const char*>& options, const std::function<void(FlyCameraModule&)>& place = [](FlyCameraModule&) {})
    {
        class AppWithCamera : public App
        {
        public:
            AppWithCamera(glm::mat4& viewMatrix, const std::function<void(FlyCameraModule&)>& place) : m_mView(viewMatrix), m_tCamera(*this) { place(m_tCamera); }

        private:
            void OnUpdate(const float) override
            {
                m_mView = m_tCamera.GetViewMatrix();
                if (++m_nFrames == 3)
                    AppWindow::GetInstance()->Quit();
            }

            void OnDraw() override {}

            glm::mat4& m_mView;
            FlyCameraModule m_tCamera;
            unsigned int m_nFrames = 0;
        };

        glm::mat4 viewMatrix;
        EXPECT_EQ(RunApp([&]() { return new AppWithCamera(viewMatrix, place); }, options), 0);
        return viewMatrix;
    }

    // In view space, x is to the right, y is up and z is forward
    void ExpectInView(const glm::mat4& viewMatrix, const glm::vec3& world, const glm::vec3& view)
    {
        const glm::vec4 position = viewMatrix * glm::vec4(world[0], world[1], world[2], 1.f);
        for (unsigned int i = 0; i < 3; i++)
            EXPECT_NEAR(position[i], view[i], 1e-5f) << "component " << i;
    }
}

TEST(CameraTest, StaysWhereTheClientPlacesIt)
{
    const glm::mat4 viewMatrix = GetViewMatrix({}, [](FlyCameraModule& camera) { camera.SetPosition(glm::vec3(-1.f, -2.f, -3.f)); });
    ExpectInView(viewMatrix, glm::vec3(1.f, 2.f, 3.f), glm::vec3(0.f, 0.f, 0.f));
    ExpectInView(viewMatrix, glm::vec3(5.f, 7.f, 9.f), glm::vec3(4.f, 5.f, 6.f));
}

TEST(CameraTest, LooksAtAPoint)
{
    const glm::mat4 viewMatrix = GetViewMatrix({ "-camera-position", "1", "2", "3", "-camera-look-at", "1", "5", "7" });
    ExpectInView(viewMatrix, glm::vec3(1.f, 2.f, 3.f), glm::vec3(0.f, 0.f, 0.f));
    ExpectInView(viewMatrix, glm::vec3(1.f, 5.f, 7.f), glm::vec3(0.f, 0.f, 5.f));
    ExpectInView(viewMatrix, glm::vec3(2.f, 2.f, 3.f), glm::vec3(1.f, 0.f, 0.f));
    ExpectInView(viewMatrix, glm::vec3(1.f, 6.f, 0.f), glm::vec3(0.f, 5.f, 0.f));
}

TEST(CameraTest, LooksStraightUp)
{
    const glm::mat4 viewMatrix = GetViewMatrix({ "-camera-look-at", "0", "10", "0" });
    ExpectInView(viewMatrix, glm::vec3(0.f, 10.f, 0.f), glm::vec3(0.f, 0.f, 10.f));
}

TEST(CameraTest, TurnsByAngles)
{
    const glm::vec3 right(1.f, 0.f, 0.f), up(0.f, 1.f, 0.f), forward(0.f, 0.f, 1.f);
    ExpectInView(GetViewMatrix({ "-camera-rotation", "90", "0", "0" }), right, forward);
    ExpectInView(GetViewMatrix({ "-camera-rotation", "0", "90", "0" }), up, forward);
    ExpectInView(GetViewMatrix({ "-camera-rotation", "0", "0", "90" }), right, up);

    // To the right, then up, then around the new forward axis
    const glm::mat4 viewMatrix = GetViewMatrix({ "-camera-rotation", "90", "30", "90" });
    ExpectInView(viewMatrix, glm::vec3(std::sqrt(0.75f), 0.5f, 0.f), forward);
    ExpectInView(viewMatrix, glm::vec3(0.f, 0.f, -1.f), up);
}
