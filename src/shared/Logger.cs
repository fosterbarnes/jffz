#nullable enable

using System;
using System.IO;
using System.Runtime.CompilerServices;
using System.Threading;

namespace jffz.Common;

/// <summary>
/// Writes one file per process and day to %LOCALAPPDATA%\JustFuckingFancyZones\logs, like the C++ Logger,
/// which also deletes the old ones. Nothing is written before <see cref="Init"/>.
/// </summary>
public static class Logger
{
    private static readonly Lock WriteLock = new();
    private static string _processName = string.Empty;

    public static void Init(string processName)
    {
        _processName = processName;
        AppDomain.CurrentDomain.UnhandledException += (_, e) => Write("critical", $"Crashed: {e.ExceptionObject}");
        Info($"{processName} started");
    }

    public static void Trace([CallerMemberName] string member = "") => Write("trace", member);

    public static void Info(string message) => Write("info", message);

    public static void Warn(string message) => Write("warn", message);

    public static void Error(string message, Exception? exception = null) =>
        Write("error", exception == null ? message : $"{message}: {exception}");

    private static void Write(string level, string message)
    {
        if (_processName.Length == 0)
        {
            return;
        }

        var now = DateTime.Now;
        var line = $"[{now:yyyy-MM-dd HH:mm:ss.fff}] [p-{Environment.ProcessId}] [t-{Environment.CurrentManagedThreadId}] [{level}] {message}\n";
        try
        {
            lock (WriteLock)
            {
                File.AppendAllText(Path.Combine(SettingsFolder.Logs, $"{_processName}_{now:yyyy-MM-dd}.log"), line);
            }
        }
        catch (Exception ex) when (ex is IOException or UnauthorizedAccessException)
        {
            // A missing log line must never stop the app.
        }
    }
}
