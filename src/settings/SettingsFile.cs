using System;
using System.IO;
using System.Text.Json;
using System.Text.Json.Nodes;
using jffz.Common;

namespace jffz.Settings;

/// <summary>
/// A settings.json. Every change is saved at once, and the app or the engine picks it up from there.
/// Anything in the file that isn't a setting in this window stays as it is.
/// </summary>
internal sealed class SettingsFile
{
    private readonly string _path;
    private JsonObject _root = [];

    public SettingsFile(string path)
    {
        _path = path;
        Load();
    }

    public T Get<T>(Func<JsonObject, JsonNode?> find, T defaultValue)
    {
        try
        {
            return find(_root) is { } node && node.Deserialize<T>() is { } value ? value : defaultValue;
        }
        catch (Exception ex) when (ex is JsonException or InvalidOperationException)
        {
            return defaultValue;
        }
    }

    public void Change(Action<JsonObject> change)
    {
        Load();
        change(_root);
        try
        {
            // The app and the engine never see a half written file this way.
            var newFile = _path + ".new";
            File.WriteAllText(newFile, _root.ToJsonString());
            File.Move(newFile, _path, overwrite: true);
        }
        catch (Exception ex) when (ex is IOException or UnauthorizedAccessException)
        {
            Logger.Error($"Can't save {_path}", ex);
        }
    }

    private void Load()
    {
        try
        {
            _root = JsonNode.Parse(File.ReadAllText(_path)) as JsonObject ?? _root;
        }
        catch (Exception ex) when (ex is IOException or UnauthorizedAccessException or JsonException)
        {
            Logger.Warn($"Can't read {_path}: {ex.Message}");
        }
    }
}
