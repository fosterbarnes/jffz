using System;
using System.Text.Json;
using System.Text.Json.Serialization.Metadata;

using jffz.Editor.Utils;

namespace jffz.Editor.Data
{
    public class EditorData<T>
    {
        protected static JsonTypeInfo<T> TypeInfo => (JsonTypeInfo<T>)LayoutJsonContext.Default.GetTypeInfo(typeof(T));

        public T Read(string file)
        {
            return JsonSerializer.Deserialize(LayoutFiles.Read(file), TypeInfo);
        }

        public string Serialize(T data)
        {
            return JsonSerializer.Serialize(data, TypeInfo);
        }
    }
}
