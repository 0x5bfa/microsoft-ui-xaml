// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
using System;
using System.Collections.Generic;
using System.ComponentModel;
using System.IO;
using System.Linq;
using System.Runtime.InteropServices;
using System.Xml.Linq;
using Microsoft.Build.Framework;
using Microsoft.Build.Utilities;

// Read the localization package as data files. The candidate ships the strings in its PRI,
// so loading a localized string never requires a Phone module or an MUI sidecar at run time.
public sealed class GenerateWinUILanguages : Task
{
    [Required] public string Source { get; set; }
    [Required] public string OutputRoot { get; set; }
    [Required] public ITaskItem[] Languages { get; set; }
    [Required] public ITaskItem[] Modules { get; set; }

    public override bool Execute()
    {
        try
        {
            XElement strings = XElement.Load(Source);
            var files = Modules.ToLookup(item => Culture(item), StringComparer.OrdinalIgnoreCase);
            var locales = new HashSet<string>(Languages.Select(Culture), StringComparer.OrdinalIgnoreCase);
            foreach (string locale in locales)
            {
                var root = new XElement("root",
                    Header("resmimetype", "text/microsoft-resx"), Header("version", "2.0"),
                    Header("reader", "System.Resources.ResXResourceReader, System.Windows.Forms, Version=4.0.0.0, Culture=neutral, PublicKeyToken=b77a5c561934e089"),
                    Header("writer", "System.Resources.ResXResourceWriter, System.Windows.Forms, Version=4.0.0.0, Culture=neutral, PublicKeyToken=b77a5c561934e089"));
                foreach (XElement table in strings.Elements())
                {
                    if (locale.Equals("en-US", StringComparison.OrdinalIgnoreCase))
                    {
                        foreach (XElement entry in table.Elements("String")) Add(root, entry, entry.Value);
                        continue;
                    }

                    string name = table.Name.LocalName;
                    var file = files[locale].SingleOrDefault(item => item.GetMetadata("Table") == name);
                    if (file == null) throw new InvalidDataException("Missing " + name + " language resources for " + locale);
                    AddTranslations(root, table, file.GetMetadata("FullPath"));
                }
                var directory = Directory.CreateDirectory(Path.Combine(OutputRoot, locale));
                root.Save(Path.Combine(directory.FullName, "Resources.resw"));
            }
            return true;
        }
        catch (Exception ex)
        {
            Log.LogErrorFromException(ex, true);
            return false;
        }
    }

    private static string Culture(ITaskItem item)
    {
        return new FileInfo(item.GetMetadata("FullPath")).Directory.Name;
    }

    private static XElement Header(string name, string value)
    {
        return new XElement("resheader", new XAttribute("name", name), new XElement("value", value));
    }

    private static void Add(XElement root, XElement entry, string value)
    {
        root.Add(new XElement("data", new XAttribute("name", (string)entry.Attribute("Name")),
            new XAttribute(XNamespace.Xml + "space", "preserve"), new XElement("value", value)));
    }

    private void AddTranslations(XElement root, XElement table, string path)
    {
        const uint LoadAsDataFile = 0x02;
        const uint LoadAsImageResource = 0x20;
        IntPtr module = LoadLibraryExW(path, IntPtr.Zero, LoadAsDataFile | LoadAsImageResource);
        if (module == IntPtr.Zero) throw new Win32Exception(Marshal.GetLastWin32Error(), "Cannot read " + path);
        try
        {
            int translated = 0;
            foreach (XElement entry in table.Elements("String"))
            {
                IntPtr text;
                int length = LoadStringW(module, (uint)entry.Attribute("Id"), out text, 0);
                // Let MRT resolve newly introduced strings through the default en-US qualifier.
                if (length == 0) continue;
                Add(root, entry, Marshal.PtrToStringUni(text, length));
                ++translated;
            }
            if (translated == 0) throw new InvalidDataException("No matching localized strings in " + path);
            if (translated != table.Elements("String").Count())
                Log.LogMessage(MessageImportance.Low, "Using {0} translated strings from {1}. Remaining keys use en-US.", translated, path);
        }
        finally
        {
            FreeLibrary(module);
        }
    }

    [DllImport("kernel32.dll", ExactSpelling = true, CharSet = CharSet.Unicode, SetLastError = true)]
    private static extern IntPtr LoadLibraryExW(string path, IntPtr file, uint flags);

    [DllImport("kernel32.dll", ExactSpelling = true)]
    private static extern bool FreeLibrary(IntPtr module);

    [DllImport("user32.dll", ExactSpelling = true)]
    private static extern int LoadStringW(IntPtr module, uint id, out IntPtr text, int capacity);
}
