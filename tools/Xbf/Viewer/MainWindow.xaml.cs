// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
using System;
using System.Collections.Generic;
using System.Linq;
using System.Windows;
using System.Windows.Controls;
using Microsoft.Win32;
using Microsoft.Xaml.WidgetSpinner;
using Microsoft.Xaml.WidgetSpinner.Model;
using Microsoft.Xaml.WidgetSpinner.XBF;

namespace XbfViewer;

public sealed partial class MainWindow : Window
{
    private XbfFile? file;

    public MainWindow()
    {
        InitializeComponent();
    }

    private void OpenFile(object sender, RoutedEventArgs args)
    {
        var dialog = new OpenFileDialog { Filter = "XBF files (*.xbf)|*.xbf", CheckFileExists = true };
        if (dialog.ShowDialog(this) == true) LoadFile(dialog.FileName);
    }

    internal void LoadFile(string path)
    {
        Document.Text = path;
        Status.Text = "";
        Streams.ItemsSource = null;
        Nodes.ItemsSource = null;
        Objects.ItemsSource = null;
        Metadata.ItemsSource = null;
        Tabs.IsEnabled = false;

        var details = new List<string>();
        EventHandler<EventArgsWithMessage> report = (_, message) => details.Add(message.Message);
        ErrorService.Instance.Error += report;
        ErrorService.Instance.Warning += report;
        try
        {
            var inspection = new WidgetSpinner();
            file = inspection.DeserializeXbfFile(path);
            if (file is not { } current) return;
            Streams.ItemsSource = current.NodeStreams.Select((stream, index) => $"{index} ({stream.Count} nodes)").ToArray();
            Streams.SelectedIndex = 0;
            var metadata = current.Metadata;
            Metadata.ItemsSource = new[] { $"XBF {metadata.XbfVersion}", $"Metadata: {current.MetadataSize} bytes",
                    $"Node streams: {current.NodeStreamsSize} bytes" }
                .Concat(metadata.TypeTable.Select(type => $"Type: {type}"))
                .Concat(metadata.PropertyTable.Select(property => $"Property: {property}"))
                .Concat(metadata.StringTable.Select(text => $"String: {text}")).ToArray();
            if (inspection.CreateObjectGraph(current) is { } root)
                Objects.ItemsSource = new[] { InspectionEntry.FromObject(root) };
            Tabs.IsEnabled = true;
        }
        finally
        {
            ErrorService.Instance.Error -= report;
            ErrorService.Instance.Warning -= report;
            Status.Text = string.Join(Environment.NewLine, details.Distinct(StringComparer.Ordinal));
        }
    }

    private void SelectStream(object sender, SelectionChangedEventArgs args)
    {
        if (file is { } current && Streams.SelectedIndex >= 0)
            Nodes.ItemsSource = current.NodeStreams[Streams.SelectedIndex];
    }
}
