using System;
using System.ComponentModel;
using System.Diagnostics;
using System.Threading.Tasks;

namespace jffz.Common;

/// <summary>The editor and Settings close together with the process that started them.</summary>
public static class ParentProcess
{
    public static void OnExit(int processId, Action action) => Task.Run(() =>
    {
        try
        {
            using var parent = Process.GetProcessById(processId);
            parent.WaitForExit();
        }
        catch (Exception ex) when (ex is ArgumentException or Win32Exception)
        {
            Logger.Warn($"Can't watch process {processId}: {ex.Message}");
            return;
        }

        Logger.Info("The process that started this one has ended");
        action();
    });
}
