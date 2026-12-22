using System.Collections.Generic;
using System.Text.Json.Serialization;

namespace jffz.Settings;

/// <summary>A shortcut as it is saved. Without any keys, the shortcut is off.</summary>
public sealed record Hotkey(
    [property: JsonPropertyName("win")] bool Win,
    [property: JsonPropertyName("ctrl")] bool Ctrl,
    [property: JsonPropertyName("alt")] bool Alt,
    [property: JsonPropertyName("shift")] bool Shift,
    [property: JsonPropertyName("code")] int Code)
{
    private const int TabKey = 0x09;

    public static Hotkey None { get; } = new(false, false, false, false, 0);

    [JsonIgnore]
    public bool HasModifier => Win || Ctrl || Alt || Shift;

    /// <summary>Gets a value indicating whether this is Tab or Shift+Tab, which move the keyboard focus.</summary>
    [JsonIgnore]
    public bool MovesFocus => Code == TabKey && !Win && !Ctrl && !Alt;

    [JsonIgnore]
    public bool IsValid => HasModifier && Code != 0 && !MovesFocus;

    /// <summary>Gets a value indicating whether some keyboards type this with Alt Gr, which is the same as Ctrl+Alt.</summary>
    [JsonIgnore]
    public bool IsAltGr => Ctrl && Alt && !Win && Code != 0;

    [JsonIgnore]
    public IReadOnlyList<string> Keys
    {
        get
        {
            List<string> keys = [];
            if (Win)
            {
                keys.Add("Win");
            }

            if (Ctrl)
            {
                keys.Add("Ctrl");
            }

            if (Alt)
            {
                keys.Add("Alt");
            }

            if (Shift)
            {
                keys.Add("Shift");
            }

            if (Code != 0)
            {
                keys.Add(KeyNames.Get(Code));
            }

            return keys;
        }
    }

    public override string ToString() => string.Join(" + ", Keys);
}
