#pragma once

#include <string>

// The entry that starts the app with Windows, in HKCU's Run key.
namespace Startup
{
    bool IsOn();
    void Set(bool on);

    // Points the entry at this exe when the one it names is gone, such as after the app moved.
    void Repair();
}
