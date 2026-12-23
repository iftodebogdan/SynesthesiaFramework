#include "stdafx.h"

#include <SynesthesiaCore/app/Framework.h>
#include <SynesthesiaCore/app/App.h>
#include <SynesthesiaCore/app/Time.h>

namespace SynesthesiaCore
{
    Framework* Framework::m_pInstance = nullptr;

    void Framework::UpdateApp()
    {
        Time::NewFrame(IsUpdatePaused());
        AppMain->Update(Time::GetDeltaTime());
    }
}
