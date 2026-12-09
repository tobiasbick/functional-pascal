// [Documentation](../coverage.md#test-harness)
namespace Fpas.Tests.Support;

internal sealed class TemporaryDirectory : IDisposable
{
    internal string Path { get; }

    private static readonly Lazy<string> SharedParent = new(CreateSharedParent);

    internal TemporaryDirectory(string? parent = null, string prefix = "fpas tests ")
    {
        Path = System.IO.Path.Combine(parent ?? SharedParent.Value, prefix + Guid.NewGuid().ToString("N"));
        Directory.CreateDirectory(Path);
    }
    internal string File(string name) => System.IO.Path.GetFullPath(System.IO.Path.Combine(Path, name));
    public void Dispose() => Remove(Path);

    /// <summary>
    /// Returns a folder in the system temp directory that holds a copy of the repository's global.json.
    /// The system temp directory is outside the repository, so without the copy dotnet selects the newest installed SDK.
    /// </summary>
    private static string CreateSharedParent()
    {
        var parent = System.IO.Path.Combine(System.IO.Path.GetTempPath(), "fpas tests");
        Directory.CreateDirectory(parent);
        var target = System.IO.Path.Combine(parent, "global.json");
        var content = System.IO.File.ReadAllText(TestEnvironment.Metadata("FpasGlobalJson"));
        if (!System.IO.File.Exists(target) || System.IO.File.ReadAllText(target) != content)
        {
            // Concurrent test processes write the same content; a rename replaces the file in one step.
            var pending = target + "." + Guid.NewGuid().ToString("N");
            System.IO.File.WriteAllText(pending, content);
            System.IO.File.Move(pending, target, overwrite: true);
        }
        return parent;
    }

    internal static void Remove(string path)
    {
        var deadline = Environment.TickCount64 + 5000;
        while (true)
        {
            try { Directory.Delete(path, recursive: true); return; }
            catch (Exception exception) when (OperatingSystem.IsWindows()
                && (exception is IOException or UnauthorizedAccessException) && Environment.TickCount64 < deadline)
            {
                // Windows can briefly retain image-file locks after a terminated process has exited.
                Thread.Sleep(20);
            }
        }
    }
}
