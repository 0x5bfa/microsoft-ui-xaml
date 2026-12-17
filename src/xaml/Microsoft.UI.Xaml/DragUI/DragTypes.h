// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <winrt/Microsoft.UI.Input.DragDrop.h>
#include <winrt/Windows.ApplicationModel.DataTransfer.h>
#include <winrt/Windows.ApplicationModel.DataTransfer.DragDrop.h>
#include <winrt/Windows.Graphics.Imaging.h>

namespace mux::runtime::drag
{
    namespace platform = winrt::Microsoft::UI::Input::DragDrop;
    namespace transfer = winrt::Windows::ApplicationModel::DataTransfer;
    using Package = transfer::DataPackage;
    using View = transfer::DataPackageView;
    using Result = transfer::DataPackageOperation;
    using Modifiers = transfer::DragDrop::DragDropModifiers;
    using Operation = winrt::Windows::Foundation::IAsyncOperation<Result>;
    using Point = winrt::Windows::Foundation::Point;
    using Bitmap = winrt::Windows::Graphics::Imaging::SoftwareBitmap;
    using Image = xaml::Media::Imaging::BitmapImage;

    Bitmap decode(Image const&);
    Point relative(Point, xaml::UIElement const&);

    struct Pending
    {
        winrt::handle ready{ CreateEventW(nullptr, TRUE, FALSE, nullptr) };
        std::atomic_uint count{ 1 };
        bool dispatching{ true };

        Pending() { if (!ready) winrt::throw_last_error(); }
        void complete() { if (--count == 0) SetEvent(ready.get()); }
        xaml::DragOperationDeferral defer(std::shared_ptr<Pending> const&);
        winrt::Windows::Foundation::IAsyncAction finish();
    };

    template<class Base>
    struct Args : Base
    {
        Point position{};
        std::shared_ptr<Pending> pending{ std::make_shared<Pending>() };
        xaml::DragOperationDeferral GetDeferral() { return pending->defer(pending); }
        Point GetPosition(xaml::UIElement const& relativeTo) { return relative(position, relativeTo); }
    };

    template<class Base, class T>
    struct VisualContent : Base
    {
        T content{ nullptr };

        void SetContentFromBitmapImage(Image const& image) { SetContentFromSoftwareBitmap(decode(image)); }
        void SetContentFromBitmapImage(Image const& image, Point const& anchor)
        {
            SetContentFromSoftwareBitmap(decode(image), anchor);
        }
        void SetContentFromSoftwareBitmap(Bitmap const& bitmap)
        {
            if (!bitmap) throw winrt::hresult_invalid_argument();
            if constexpr (std::is_same_v<T, platform::DragOperation>) content.SetDragUIContentFromSoftwareBitmap(bitmap);
            else content.SetContentFromSoftwareBitmap(bitmap);
        }
        void SetContentFromSoftwareBitmap(Bitmap const& bitmap, Point const& anchor)
        {
            if (!bitmap) throw winrt::hresult_invalid_argument();
            if constexpr (std::is_same_v<T, platform::DragOperation>) content.SetDragUIContentFromSoftwareBitmap(bitmap, anchor);
            else content.SetContentFromSoftwareBitmap(bitmap, anchor);
        }
    };
}
