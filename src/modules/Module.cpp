#include "stdafx.h"

#include <algorithm>
#include <cassert>

#include <SynesthesiaFramework/modules/Module.h>
#include <SynesthesiaFramework/app/App.h>
using namespace SynesthesiaFramework;

Module::Module(App& app)
    : m_rApp(app)
{
    app.m_arrModules.push_back(this);
}

void Module::DependsOn(const Module& module) const
{
    // A module must be declared after the modules it depends on
    assert(std::find(m_rApp.m_arrModules.begin(), m_rApp.m_arrModules.end(), &module) != m_rApp.m_arrModules.end());
}
