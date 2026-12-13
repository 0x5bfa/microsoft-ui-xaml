// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
using System;
using System.IO;
using System.Linq;
using System.Runtime.Serialization.Json;
using System.Text;
using System.Xml;
using System.Xml.Linq;
using Microsoft.Build.Framework;
using Microsoft.Build.Utilities;

public sealed class PrepareWinUIResourceCompiler : Task
{
    [Required] public string DirectoryPath { get; set; }

    public override bool Execute()
    {
        try
        {
            foreach (var pass in new[] { "1", "2" })
            {
                var bytes = File.ReadAllBytes(Path.Combine(DirectoryPath, "in" + pass + ".json"));
                XElement input;
                using (var reader = JsonReaderWriterFactory.CreateJsonReader(bytes, XmlDictionaryReaderQuotas.Max))
                    input = XElement.Load(reader);
                // LINQ to XML can retain empty text nodes for JSON nulls and empty arrays.
                foreach (var value in input.Elements().Where(e => !e.HasElements &&
                    ((string)e.Attribute("type") == "null" || (string)e.Attribute("type") == "array")))
                    value.RemoveNodes();

                // Native dictionaries use Color, FontWeight and IReference<T> from the SDK contracts.
                // Keep these contracts in the compiler's initial schema lookup set.
                var references = input.Element("ReferenceAssemblies").Elements("item");
                foreach (var reference in references)
                    reference.SetElementValue("IsSystemReference", "false");

                // The merged framework contains the types used by the system, control and Tabular
                // templates. The compiler expects their owning assembly as a local input in pass 2.
                if (pass == "2")
                {
                    var local = references.Single(item => string.Equals(
                        Path.GetFileName((string)item.Element("FullPath")), "Microsoft.UI.Xaml.winmd",
                        StringComparison.OrdinalIgnoreCase));
                    local.Remove();
                    input.Element("LocalAssembly").ReplaceWith(new XElement("LocalAssembly", new XAttribute("type", "array"), local));
                }

                input.SetElementValue("CodeGenerationControlFlags", "NoPageCodeGen;NoTypeInfoCodeGen");
                input.Add(new XElement("DisableXbfLineInfo", new XAttribute("type", "boolean"), "true"));
                using (var file = File.Create(Path.Combine(DirectoryPath, "resources" + pass + ".json")))
                using (var writer = JsonReaderWriterFactory.CreateJsonWriter(file, Encoding.UTF8))
                    input.WriteTo(writer);
            }
            return true;
        }
        catch (Exception ex)
        {
            Log.LogErrorFromException(ex, true);
            return false;
        }
    }
}
