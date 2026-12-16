// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Text;
using System.Xml.Linq;
using Microsoft.Build.Framework;
using Microsoft.Build.Utilities;

public sealed class GenerateWinUIPriConfig : Task
{
    [Required] public string OutputRoot { get; set; }
    [Required] public string NativeRoot { get; set; }
    [Required] public string SourceRoot { get; set; }
    [Required] public ITaskItem[] Indexes { get; set; }
    [Required] public ITaskItem[] Strings { get; set; }
    [Required] public ITaskItem[] Pages { get; set; }
    [Required] public ITaskItem[] Assets { get; set; }

    public override bool Execute()
    {
        try
        {
            foreach (var index in Indexes)
            {
                string group = index.GetMetadata("Group");
                string map = index.GetMetadata("Map");
                string directory = Directory.CreateDirectory(Path.Combine(OutputRoot, group)).FullName;
                string root = Path.GetFullPath(NativeRoot).TrimEnd(Path.DirectorySeparatorChar);
                var resources = new XElement("resources", new XAttribute("targetOsVersion", "10.0.0"),
                    new XAttribute("majorVersion", "1"));

                // Use explicit RESFILES lists. Old files in an incremental layout must never enter a PRI.
                if (group == "Controls")
                {
                    var files = Assets.Select(a => a.GetMetadata("RelativePath"))
                        .Where(p => p.StartsWith(map + "\\", StringComparison.OrdinalIgnoreCase));
                    resources.Add(Index(root, directory, "layout", files));
                }

                // MakePRI strips a directory named "resources" when deriving file qualifiers.
                // Give generated RESWs a local root and list only the language and file name.
                var translations = Strings.Where(s => s.GetMetadata("Group") == group).Select(s => s.GetMetadata("FullPath"));
                string languageRoot = Path.GetFullPath(Path.Combine(OutputRoot, "languages"));
                var resw = new XElement("indexer-config", new XAttribute("type", "RESW"),
                    new XAttribute("convertDotsToSlashes", "true"), new XAttribute("initialPath", map));
                var generated = translations.Where(p => p.StartsWith(languageRoot + "\\", StringComparison.OrdinalIgnoreCase));
                // Keep checkout path components out of MakePRI's RESFILES qualifier parsing.
                string sourceRoot = Path.GetFullPath(SourceRoot).TrimEnd(Path.DirectorySeparatorChar);
                string sourcePrefix = sourceRoot + Path.DirectorySeparatorChar;
                var sourceStrings = translations.Except(generated).Select(path =>
                {
                    if (!path.StartsWith(sourcePrefix, StringComparison.OrdinalIgnoreCase))
                        throw new InvalidDataException("PRI source string is outside " + sourceRoot + ": " + path);
                    return path.Substring(sourcePrefix.Length);
                });
                resources.Add(Index(sourceRoot, directory, "strings", sourceStrings, resw));
                if (generated.Any())
                    resources.Add(Index(languageRoot, directory, "framework", generated.Select(p => p.Substring(languageRoot.Length + 1)), resw));

                var binaries = Pages.Where(p => p.GetMetadata("Group") == group).Select(p => p.GetMetadata("RelativePath"));
                resources.Add(Index(root, directory, "embed", binaries,
                    new XElement("indexer-config", new XAttribute("type", "EMBEDFILES"))));
                resources.Save(Path.Combine(directory, "priconfig.xml"));
            }
            return true;
        }
        catch (Exception ex)
        {
            Log.LogErrorFromException(ex, true);
            return false;
        }
    }

    private static XElement Index(string root, string directory, string name, IEnumerable<string> files, XElement config = null)
    {
        string list = Path.Combine(directory, name + ".resfiles");
        var paths = files.Distinct(StringComparer.OrdinalIgnoreCase).OrderBy(p => p, StringComparer.OrdinalIgnoreCase).ToArray();
        if (paths.Length == 0) throw new InvalidDataException("Empty PRI input list: " + list);
        File.WriteAllLines(list, paths, Encoding.UTF8);
        return new XElement("index", new XAttribute("root", root), new XAttribute("startIndexAt", list),
            new XElement("default",
                Qualifier("Language", "en-US"), Qualifier("Contrast", "standard"), Qualifier("Scale", "200"),
                Qualifier("HomeRegion", "001"), Qualifier("TargetSize", "256"), Qualifier("LayoutDirection", "LTR"),
                Qualifier("DXFeatureLevel", "DX9"), Qualifier("Configuration", ""), Qualifier("AlternateForm", ""),
                Qualifier("Platform", "UAP")),
            new XElement("indexer-config", new XAttribute("type", "RESFILES"), new XAttribute("qualifierDelimiter", ".")),
            config);
    }

    private static XElement Qualifier(string name, string value)
    {
        return new XElement("qualifier", new XAttribute("name", name), new XAttribute("value", value));
    }
}
