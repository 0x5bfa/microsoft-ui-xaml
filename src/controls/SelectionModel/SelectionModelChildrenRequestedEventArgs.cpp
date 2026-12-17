// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.SelectionModelChildrenRequestedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    SelectionModelChildrenRequestedEventArgs::SelectionModelChildrenRequestedEventArgs(Object const& item, Controls::IndexPath const& index)
    {
            source.set(item);
            path.set(index);
        }

    SelectionModelChildrenRequestedEventArgs::Object SelectionModelChildrenRequestedEventArgs::Source()
    {
            if (!active) throw hresult_error(E_FAIL, L"Source is available only during ChildrenRequested.");
            return source.get();
        }

    Controls::IndexPath SelectionModelChildrenRequestedEventArgs::SourceIndex()
    {
            if (!active) throw hresult_error(E_FAIL, L"SourceIndex is available only during ChildrenRequested.");
            return path.get();
        }

    SelectionModelChildrenRequestedEventArgs::Object SelectionModelChildrenRequestedEventArgs::Children() { return children.get(); }

    void SelectionModelChildrenRequestedEventArgs::Children(Object const& value) { children.set(value); }

    void SelectionModelChildrenRequestedEventArgs::complete()
    {
            active = false;
            source.set(nullptr);
            path.set(nullptr);
            children.set(nullptr);
        }
}
