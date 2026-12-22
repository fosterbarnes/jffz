namespace jffz.Editor.Utils
{
    public struct ParsingResult
    {
        public bool Result { get; }

        public string Message { get; }

        public string MalformedData { get; }

        public ParsingResult(bool result, string message = "", string data = "")
        {
            Result = result;
            Message = message;
            MalformedData = data;
        }
    }
}
