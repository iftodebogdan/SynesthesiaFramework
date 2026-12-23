#ifndef RENDER_PASS_H_
#define RENDER_PASS_H_

#include <string>
#include <vector>

#define IMPLEMENT_RENDER_PASS(Class) \
    public: \
    Class (const char* const passName, RenderPass* const parentPass); \
    ~ Class (); \
    protected: \
    void Update(const float fDeltaTime); \
    void Draw(); \
    void AllocateResources(); \
    void ReleaseResources();

namespace SynesthesiaCore
{
    class RenderPass
    {
    public:
        RenderPass(const char* const passName, RenderPass* const parentPass);
        virtual ~RenderPass();

        void AddSubpass(RenderPass* const subpass);

        const char* const GetPassName() const { return m_szPassName.c_str(); }
        const unsigned int GetPassNameHash() const { return m_nPassNameHash; }

        const std::vector<RenderPass*>&     GetSubpasses() const { return m_arrSubpassList; }

        const float GetLastCPUTimeMs() const { return (float)m_nCPUTicks / 1000.f; }

        // Public, so that the owner of the root pass can drive the whole pass hierarchy.
        // The overrides declared by IMPLEMENT_RENDER_PASS are protected again.
        virtual void Draw();
        virtual void AllocateResources();
        virtual void ReleaseResources();

    protected:
        virtual void Update(const float fDeltaTime) {}

        void DrawSubpasses();

    private:
        // Disallow some member functions
        RenderPass();
        RenderPass(const RenderPass&);
        void operator=(const RenderPass&) {}

        void AllocateSubpassResources();
        void ReleaseSubpassResources();

        std::string                 m_szPassName;
        unsigned int                m_nPassNameHash;
        std::vector<RenderPass*>    m_arrSubpassList;

        struct ScopedCPUTimer
        {
            ScopedCPUTimer(unsigned long long& ticks);
            ~ScopedCPUTimer();

            unsigned long long m_nStartTicks;
            unsigned long long& m_nTicks;
        };

        unsigned long long  m_nCPUTicks;

    };
}

#endif //RENDER_PASS_H_