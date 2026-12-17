// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.SemanticZoomViewChangedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    bool SemanticZoomViewChangedEventArgs::IsSourceZoomedInView() { return zoomedIn; }

    void SemanticZoomViewChangedEventArgs::IsSourceZoomedInView(bool value) { zoomedIn = value; }

    SemanticZoomViewChangedEventArgs::Location SemanticZoomViewChangedEventArgs::SourceItem() { return source.get(); }

    void SemanticZoomViewChangedEventArgs::SourceItem(Location const& value) { source.set(value); }

    SemanticZoomViewChangedEventArgs::Location SemanticZoomViewChangedEventArgs::DestinationItem() { return destination.get(); }

    void SemanticZoomViewChangedEventArgs::DestinationItem(Location const& value) { destination.set(value); }
}
