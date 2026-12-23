#ifndef MODULE_H_
#define MODULE_H_

namespace SynesthesiaCore
{
    class App;

    // An optional feature of an application. An application adds a module by declaring it as a
    // member, after the modules it depends on. The functions below are called before their
    // counterparts in the application and in the order in which the modules were declared,
    // except for Release(), which is called after its counterpart and in reverse order.
    class Module
    {
    public:
        App& GetApp() const { return m_rApp; }

    protected:
        // Only registers the module: the application is constructed before anything is initialized
        Module(App& app);
        virtual ~Module() {}

        // Call this in the constructor for every module that this one needs. It checks that
        // the application declared them in the right order.
        void DependsOn(const Module& module) const;

        // The renderer exists, but no resources are loaded yet
        virtual bool Init() { return true; }
        // Called on a loading thread, after the render resources
        virtual void OnResourcesLoaded() {}
        virtual void Update(const float fDeltaTime) {}

        // The renderer and the render resources still exist
        virtual void Release() {}

    private:
        Module(const Module&) = delete;
        Module& operator= (const Module&) = delete;

        App& m_rApp;

        friend class App;
    };
}

#endif // MODULE_H_
