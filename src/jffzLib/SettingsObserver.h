#pragma once

#include <unordered_set>

#include <jffzLib/Settings.h>
#include <jffzLib/SettingsConstants.h>

class SettingsObserver
{
public:
    SettingsObserver(std::unordered_set<SettingId> observedSettings) :
        m_observedSettings(std::move(observedSettings))
    {
        jffzSettings::instance().AddObserver(*this);
    }

    virtual ~SettingsObserver()
    {
        jffzSettings::instance().RemoveObserver(*this);
    }

    virtual void SettingsUpdate(SettingId /*type*/) {}

    bool WantsToBeNotified(SettingId type) const noexcept
    {
        return m_observedSettings.contains(type);
    }

protected:
    std::unordered_set<SettingId> m_observedSettings;
};
