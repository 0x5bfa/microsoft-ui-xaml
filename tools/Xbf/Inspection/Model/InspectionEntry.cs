// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
using System;
using System.Collections.Generic;
using System.Linq;

namespace Microsoft.Xaml.WidgetSpinner.Model
{
    public sealed class InspectionEntry
    {
        public string Text { get; }
        public IEnumerable<InspectionEntry> Children { get; }

        private InspectionEntry(string text, IEnumerable<InspectionEntry> children)
        {
            Text = text;
            Children = children;
        }

        public static InspectionEntry FromObject(XamlObject root) => Entry(null, root, Enumerable.Empty<XamlObject>());

        private static InspectionEntry Entry(string label, object value, IEnumerable<XamlObject> ancestors)
        {
            var prefix = label == null ? "" : label + ": ";
            if (!(value is XamlObject item))
                return new InspectionEntry(prefix + (value ?? "(null)"), Enumerable.Empty<InspectionEntry>());
            if (ancestors.Contains(item))
                return new InspectionEntry(prefix + item.Type + " (reference)", Enumerable.Empty<InspectionEntry>());
            return new InspectionEntry(prefix + item, ReadChildren(item, new[] { item }.Concat(ancestors)));
        }

        private static IEnumerable<InspectionEntry> ReadChildren(XamlObject item, IEnumerable<XamlObject> ancestors)
        {
            foreach (var field in item.PropertyStore) yield return Entry(field.Key.ToString(), field.Value, ancestors);
            foreach (var entry in item.DictionaryItems) yield return Entry($"[{entry.Key}]", entry.Value, ancestors);
            for (int i = 0; i < item.CollectionItems.Count; ++i)
                yield return Entry($"[{i}]", item.CollectionItems[i], ancestors);
        }

        public IEnumerable<string> Describe()
        {
            var pending = new Stack<(InspectionEntry Entry, int Depth)>();
            pending.Push((this, 0));
            while (pending.Count > 0)
            {
                var current = pending.Pop();
                yield return new string(' ', current.Depth * 2) + current.Entry.Text;
                foreach (var child in current.Entry.Children.Reverse())
                    pending.Push((child, current.Depth + 1));
            }
        }
    }
}
