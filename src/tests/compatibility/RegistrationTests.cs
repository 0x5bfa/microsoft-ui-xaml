// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
using System.Runtime.InteropServices;
using System.Text.Json;
using System.Xml.Linq;
using Microsoft.VisualStudio.TestTools.UnitTesting;
using static WinUI.Compatibility.Comparison;

namespace WinUI.Compatibility;

[TestClass, TestCategory("Registration")]
public sealed class RegistrationTests
{
    private const string Core = "Microsoft.UI.Xaml.dll";
    private const string Controls = "Microsoft.UI.Xaml.Controls.dll";
    private const string Tabular = "Microsoft.UI.Xaml.Controls.Tabular.dll";
    private const string Phone = "Microsoft.UI.Xaml.Phone.dll";
    private const string Charts = "Microsoft.UI.Xaml.Controls.Charts.dll";

    [DllImport("combase.dll", CharSet = CharSet.Unicode, ExactSpelling = true)]
    private static extern int WindowsCreateString(string source, int length, out nint result);

    [DllImport("combase.dll", ExactSpelling = true)]
    private static extern int WindowsDeleteString(nint value);

    [UnmanagedFunctionPointer(CallingConvention.StdCall)]
    private delegate int GetFactory(nint name, out nint factory);

    private static bool Probe(GetFactory get, string name)
    {
        Marshal.ThrowExceptionForHR(WindowsCreateString(name, name.Length, out var value));
        nint factory = 0;
        try
        {
            int status = get(value, out factory);
            if (status == unchecked((int)0x80040111)) // CLASS_E_CLASSNOTAVAILABLE
            {
                Assert.AreEqual(nint.Zero, factory, name);
                return false;
            }
            Assert.AreEqual(0, status, $"{name} returned 0x{status:X8}");
            Assert.AreNotEqual(nint.Zero, factory, name);
            return true;
        }
        finally
        {
            if (factory != 0) Marshal.Release(factory);
            WindowsDeleteString(value);
        }
    }

    [TestMethod]
    public void RegisteredFactories()
    {
        var xml = Path.Combine(Reference, "test-registrations.xml");
        using var product = JsonDocument.Parse(File.ReadAllBytes(Path.Combine(Reference, "product.json")));
        var input = product.RootElement.GetProperty("Inputs").EnumerateArray()
            .Single(item => item.GetProperty("Path").GetString() == "test-registrations.xml");
        Assert.AreEqual(input.GetProperty("Sha256").GetString(), Hash(xml));
        XNamespace ns = "http://schemas.microsoft.com/appx/manifest/foundation/windows10";
        var entries = XDocument.Load(xml).Descendants(ns + "InProcessServer")
            .SelectMany(server => server.Elements(ns + "ActivatableClass").Select(type => new
            {
                Dll = server.Element(ns + "Path")!.Value,
                Name = type.Attribute("ActivatableClassId")!.Value,
                Model = type.Attribute("ThreadingModel")!.Value
            })).Where(x => x.Dll is Core or Controls or Phone or Tabular or Charts).ToArray();
        CollectionAssert.AllItemsAreUnique(entries.Select(x => x.Name).ToArray());
        Assert.AreEqual(Channel == "Preview" ? 19 : 0, entries.Count(x => x.Dll == Tabular));
        Assert.AreEqual(31, entries.Count(x => x.Dll == Phone));
        Assert.AreEqual(16, entries.Count(x => x.Dll == Charts));
        Assert.AreEqual(509, entries.Count(x => x.Dll == Core));
        Assert.AreEqual(222, entries.Count(x => x.Dll == Controls));

        string mux = Path.Combine(Path.GetDirectoryName(Candidate)!, "mux");
        var manifest = XDocument.Load(Path.Combine(mux, "WinUI.manifest"));
        var server = manifest.Root!.Elements(XName.Get("file", "urn:schemas-microsoft-com:asm.v1")).Single();
        Assert.AreEqual(Path.GetFileName(Candidate), server.Attribute("name")!.Value);
        var generated = server.Elements(XName.Get("activatableClass", "urn:schemas-microsoft-com:winrt.v1"))
            .ToDictionary(x => x.Attribute("name")!.Value, x => x.Attribute("threadingModel")!.Value, StringComparer.Ordinal);
        Assert.IsTrue(generated.Count > 0);
        var available = new List<string>();
        var remaining = new List<string>();
        var report = new List<string> { "Class,PreviousServer,ThreadingModel,Status" };
        var module = NativeLibrary.Load(Candidate);
        try
        {
            var get = Marshal.GetDelegateForFunctionPointer<GetFactory>(
                NativeLibrary.GetExport(module, "DllGetActivationFactory"));
            foreach (var entry in entries.OrderBy(e => e.Name, StringComparer.Ordinal))
            {
                bool found = Probe(get, entry.Name);
                if (entry.Dll == Charts) Assert.IsFalse(found, entry.Name);
                else if (found)
                {
                    Assert.AreEqual(entry.Model, generated[entry.Name], entry.Name);
                    available.Add(entry.Name);
                }
                else remaining.Add(entry.Name);
                var state = entry.Dll == Charts ? "external" : found ? "available" : "missing";
                report.Add($"{entry.Name},{entry.Dll},{entry.Model},{state}");
            }
            foreach (string extra in generated.Keys.Except(entries.Select(x => x.Name), StringComparer.Ordinal))
                Assert.Fail($"Factory outside the reference registrations: {extra}");
        }
        finally { NativeLibrary.Free(module); }

        string path = Path.Combine(Output, "registrations.csv");
        Directory.CreateDirectory(Output);
        File.WriteAllLines(path, report);
        Console.WriteLine($"{Channel}: {available.Count} available, {remaining.Count} missing, 16 external. {path}");
        CollectionAssert.AreEquivalent(generated.Keys.ToArray(), available.ToArray(), "Generated factory list differs from the DLL");
        if (Environment.GetEnvironmentVariable("WINUI_REQUIRE_COMPLETE") == "true")
        {
            Assert.AreEqual(0, remaining.Count, path);
            Assert.IsFalse(File.ReadLines(Path.Combine(mux, "unported.txt")).Any(x => !string.IsNullOrWhiteSpace(x)));
        }
    }
}
