#pragma once

#include <string>

// Starts the app with Windows: a sign-in task, because Windows can take half a minute to work through
// HKCU's Run key. The Run key is still used when the task can't be made. Needs COM.
namespace Startup
{
    bool IsOn();
    void Set(bool on);

    // Points the task or entry at this exe when the one it names is gone, such as after the app moved,
    // and replaces this exe's Run entry with the task.
    void Repair();
}
