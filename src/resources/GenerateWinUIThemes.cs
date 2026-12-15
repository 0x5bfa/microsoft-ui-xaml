// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Text;
using System.Text.RegularExpressions;
using System.Xml.Linq;
using Microsoft.Build.Framework;
using Microsoft.Build.Utilities;

public sealed class GenerateWinUIThemes : Task
{
    [Required] public string ResourceRoot { get; set; }
    [Required] public string RuntimeRoot { get; set; }
    [Required] public string OutputRoot { get; set; }
    [Required] public string Channel { get; set; }
    [Required] public ITaskItem[] Sources { get; set; }

    private readonly Dictionary<string, Dictionary<string, string>> sections =
        new Dictionary<string, Dictionary<string, string>>(StringComparer.OrdinalIgnoreCase);

    public override bool Execute()
    {
        try
        {
            var standard = Expand("generic.xaml");
            Split(standard, "");
            Split(Expand("generic_perf2026.xaml"), "_perf2026");

            foreach (var group in Sources.GroupBy(item => item.GetMetadata("Group")))
            {
                var inputs = group.ToLookup(item => item.GetMetadata("Kind"), ReadSource);
                WriteControlTheme(group.Key, "generic", inputs["DefaultStyle"]);
                WriteControlTheme(group.Key, "generic_perf2026", inputs["StylePerf2026"]);
                WriteControlTheme(group.Key, "themeresources", inputs["ThemeResources"]);
                WriteControlTheme(group.Key, "themeresources_perf2026", inputs["ThemeResourcesPerf2026"]);
                if (Channel == "Preview")
                {
                    IEnumerable<string> compact = inputs["ThemeResources"];
                    if (group.Key == "Controls")
                    {
                        compact = compact.Concat(new[] { File.ReadAllText(Path.Combine(ResourceRoot, "DensityStyles", "Compact.xaml")) });
                    }
                    WriteControlTheme(group.Key, "compact_themeresources", compact);
                }
            }

            // The designer needs a single dictionary with both the framework and control resources.
            var design = Merge(new[] { standard, File.ReadAllText(Output("Controls", "generic")),
                File.ReadAllText(Output("Controls", "themeresources")) });
            File.WriteAllText(Output("Design", "generic"), design, Encoding.UTF8);
            return true;
        }
        catch (Exception ex)
        {
            Log.LogErrorFromException(ex, true);
            return false;
        }
    }

    private string Output(string group, string name)
    {
        var directory = Directory.CreateDirectory(Path.Combine(OutputRoot, group));
        return Path.Combine(directory.FullName, name + ".xaml");
    }

    private string ReadSource(ITaskItem item)
    {
        string path = item.GetMetadata("FullPath");
        string exclusions = item.GetMetadata("FinalExclude");
        if (Channel != "Final" || exclusions.Length == 0)
            return File.ReadAllText(path);

        var pattern = new Regex(exclusions, RegexOptions.IgnoreCase | RegexOptions.CultureInvariant);
        return string.Join(Environment.NewLine, File.ReadLines(path).Where(line => !pattern.IsMatch(line)));
    }

    private static string Merge(IEnumerable<string> pages)
    {
        var dictionary = new MergedDictionary();
        foreach (string page in pages) dictionary.MergeContent(page);
        return dictionary.Serialize();
    }

    private void WriteControlTheme(string group, string name, IEnumerable<string> pages)
    {
        string merged = Merge(pages);
        if (group == "Tabular")
        {
            merged = merged.Replace("using:Microsoft.UI.Xaml.Controls.Primitives\"", "using:Microsoft.UI.Xaml.Controls.Tabular.Primitives\"")
                           .Replace("using:Microsoft.UI.Xaml.Controls\"", "using:Microsoft.UI.Xaml.Controls.Tabular\"");
        }
        File.WriteAllText(Output(group, name), merged, Encoding.UTF8);
    }

    private string Expand(string template)
    {
        const string include = @"(?m)^    <!-- Include src/(?<root>runtime|resources)/(?<file>[\w.-]+(?:/[\w.-]+)+\.xaml)#(?<style>[\w.-]+) -->";
        const string section = @"(?ms)^    <!-- Style: (?<style>[\w.-]+) -->\r?\n(?<body>.*?)(?=\r?\n(?:    <!-- Style: |</ResourceDictionary>))";
        var source = File.ReadAllText(Path.Combine(ResourceRoot, "System", template));
        return Regex.Replace(source, include, match =>
        {
            string root = match.Groups["root"].Value == "runtime" ? RuntimeRoot : ResourceRoot;
            string file = Path.Combine(root, match.Groups["file"].Value);
            string style = match.Groups["style"].Value;
            Dictionary<string, string> styles;
            if (!sections.TryGetValue(file, out styles))
            {
                string contents = File.ReadAllText(file);
                styles = Regex.Matches(contents, section).Cast<Match>().ToDictionary(
                    entry => entry.Groups["style"].Value, entry => entry.Groups["body"].Value.TrimEnd('\r', '\n'));
                sections.Add(file, styles);
            }
            if (!styles.ContainsKey(style))
                throw new InvalidDataException("Missing style " + style + " in " + file + " for " + template);
            return styles[style];
        });
    }

    private void Split(string expanded, string suffix)
    {
        var root = XElement.Parse(expanded);
        var ns = root.Name.Namespace;
        var key = root.GetNamespaceOfPrefix("x") + "Key";
        var styles = root.Elements(ns + "Style").ToList();
        var implicitStyles = styles.Where(s => s.Attribute("TargetType") != null && s.Attribute(key) == null);
        new XElement(root.Name, root.Attributes(), implicitStyles).Save(Output("System", "Styles" + suffix));

        var themes = new XElement(ns + "ResourceDictionary.ThemeDictionaries");
        foreach (var theme in root.Element(themes.Name).Elements(ns + "ResourceDictionary"))
        {
            themes.Add(new XElement(theme.Name, theme.Attribute(key), theme.Elements().Where(e => e.Attribute(key) != null)));
        }
        var resources = new XElement(root.Name, root.Attributes(), themes, root.Elements().Where(e =>
            e.Name != ns + "Style" && e.Name != ns + "ResourceDictionary" && e.Name != themes.Name));

        // Emit dependencies before their first use, then the remaining named styles in source order.
        var named = styles.Where(s => s.Attribute(key) != null).ToList();
        var byKey = named.ToDictionary(s => (string)s.Attribute(key));
        var emitted = new HashSet<XElement>();
        var visiting = new HashSet<XElement>();
        Action<XElement> addDependencies = null;
        addDependencies = style =>
        {
            if (!visiting.Add(style))
                throw new InvalidDataException("Circular StaticResource reference in " + style.Attribute(key));
            foreach (var attribute in style.DescendantsAndSelf().Attributes())
            {
                var match = Regex.Match(attribute.Value, @"{StaticResource\s+(\w+)}");
                XElement dependency;
                if (match.Success && byKey.TryGetValue(match.Groups[1].Value, out dependency) && !emitted.Contains(dependency))
                {
                    addDependencies(dependency);
                    resources.Add(dependency);
                    emitted.Add(dependency);
                }
            }
            visiting.Remove(style);
        };
        foreach (var style in named) addDependencies(style);
        resources.Add(named.Where(style => !emitted.Contains(style)));
        resources.Save(Output("System", "ThemeResources" + suffix));
    }

    // As in the control dictionary merger, keep the first position of a key when overriding it.
    // This is significant for StaticResource lookups and for the compact density overrides.
    private sealed class MergedDictionary
    {
        private static readonly XNamespace Presentation = "http://schemas.microsoft.com/winfx/2006/xaml/presentation";
        private static readonly XNamespace Xaml = "http://schemas.microsoft.com/winfx/2006/xaml";
        private readonly XElement root = new XElement(Presentation + "ResourceDictionary");
        private readonly List<XElement> entries = new List<XElement>();
        private readonly Dictionary<string, int> positions = new Dictionary<string, int>();
        private readonly Dictionary<string, MergedDictionary> themes = new Dictionary<string, MergedDictionary>();
        private readonly MergedDictionary parent;

        public MergedDictionary(MergedDictionary parent = null)
        {
            this.parent = parent;
            if (parent == null) root.SetAttributeValue(XNamespace.Xmlns + "x", Xaml.NamespaceName);
        }

        private static string StandardPrefix(string prefix, string uri)
        {
            switch (uri)
            {
                case "using:Microsoft.UI.Xaml.Controls": return "controls";
                case "using:Microsoft.UI.Xaml.Controls.Primitives": return "primitives";
                case "using:Microsoft.UI.Xaml.Media": return "media";
                case "http://schemas.microsoft.com/winfx/2006/xaml": return "x";
            }
            var contract = Regex.Match(uri, @"\?IsApiContract(Not|)Present\(Windows.Foundation.UniversalApiContract,([0-9]+)\)");
            return contract.Success ? "contract" + contract.Groups[2].Value + contract.Groups[1].Value + "Present" : prefix;
        }

        public void MergeContent(string content)
        {
            // Preserve XAML character references, including whitespace in string resources.
            var page = XElement.Parse(content.Replace("&", "&amp;"));
            var aliases = new Dictionary<string, string>();
            foreach (var declaration in page.Attributes().Where(a => a.Name.Namespace == XNamespace.Xmlns))
            {
                var original = declaration.Name.LocalName;
                var uri = declaration.Value;
                string prefix = root.GetPrefixOfNamespace(uri) ?? StandardPrefix(original, uri);
                if (root.GetNamespaceOfPrefix(prefix) != null && root.GetNamespaceOfPrefix(prefix) != uri)
                    throw new InvalidDataException("Conflicting XAML namespace " + prefix + " for " + uri);
                root.SetAttributeValue(XNamespace.Xmlns + prefix, uri);
                if (original != prefix) aliases.Add(original, prefix);
            }
            // LINQ to XML binds element and attribute names by URI. Only values need rewriting.
            foreach (var attribute in page.Descendants().Attributes().Where(a => !a.IsNamespaceDeclaration))
            {
                foreach (var alias in aliases)
                    attribute.Value = attribute.Value.Replace(alias.Key + ":", alias.Value + ":");
            }
            foreach (var child in page.Elements()) Add(child);
        }

        private void Add(XElement node)
        {
            if (node.Name == Presentation + "ResourceDictionary.ThemeDictionaries")
            {
                foreach (var dictionary in node.Elements())
                {
                    var theme = (string)dictionary.Attribute(Xaml + "Key");
                    if (string.IsNullOrEmpty(theme)) continue;
                    if (theme == "Dark") theme = "Default";
                    MergedDictionary destination;
                    if (!themes.TryGetValue(theme, out destination))
                    {
                        destination = new MergedDictionary(this);
                        themes.Add(theme, destination);
                    }
                    foreach (var resource in dictionary.Elements()) destination.Add(resource);
                }
                return;
            }
            string key = (string)node.Attribute(Xaml + "Key") ?? (string)node.Attribute(Xaml + "Name");
            if (key == null && node.Name == Presentation + "Style") key = (string)node.Attribute("TargetType");
            if (string.IsNullOrEmpty(key))
            {
                entries.Add(node);
                return;
            }
            int contract = node.Name.NamespaceName.IndexOf("IsApiContract", StringComparison.Ordinal);
            if (contract >= 0) key = node.Name.NamespaceName.Substring(contract) + ":" + key;

            int index;
            if (positions.TryGetValue(key, out index)) entries[index] = node;
            else
            {
                positions.Add(key, entries.Count);
                entries.Add(node);
            }
            for (var ancestor = parent; ancestor != null; ancestor = ancestor.parent)
            {
                if (ancestor.positions.TryGetValue(key, out index)) ancestor.entries[index] = null;
            }
        }

        private XElement Finish()
        {
            if (themes.Count != 0)
            {
                var dictionaries = new XElement(Presentation + "ResourceDictionary.ThemeDictionaries");
                foreach (var theme in themes)
                {
                    var dictionary = theme.Value.Finish();
                    dictionary.SetAttributeValue(Xaml + "Key", theme.Key);
                    dictionaries.Add(dictionary);
                }
                root.Add(dictionaries);
            }
            root.Add(entries);
            return root;
        }

        public string Serialize()
        {
            return Finish().ToString().Replace("&amp;", "&");
        }
    }
}
