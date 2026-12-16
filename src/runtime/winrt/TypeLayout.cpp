// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml/DependencyObject/DependencyObject.h"
#include "runtime/Microsoft.UI.Xaml/VisualState/VisualState.h"
#include "runtime/Microsoft.UI.Xaml/UIElement/UIElement.h"
#include "runtime/Microsoft.UI.Xaml/TargetPropertyPath/TargetPropertyPath.h"
#include "runtime/Microsoft.UI.Xaml.Input/Pointer/Pointer.h"
#include "runtime/Microsoft.UI.Xaml.Media.Animation/KeySpline/KeySpline.h"
#include "runtime/Microsoft.UI.Xaml.Media/RectangleGeometry/RectangleGeometry.h"
#include "runtime/Microsoft.UI.Xaml/FrameworkElement/FrameworkElement.h"
#include "runtime/Microsoft.UI.Xaml.Controls/TextBlock/TextBlock.h"
#include "runtime/Microsoft.UI.Xaml/ResourceDictionary/ResourceDictionary.h"
#include "runtime/Microsoft.UI.Xaml.Controls/RichTextBlock/RichTextBlock.h"
#include "runtime/Microsoft.UI.Xaml.Media.Animation/ObjectAnimationUsingKeyFrames/ObjectAnimationUsingKeyFrames.h"
#include "runtime/Microsoft.UI.Xaml.Data/Binding/Binding.h"
#include "runtime/Microsoft.UI.Xaml.Controls/Border/Border.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ContentPresenter/ContentPresenter.h"
#include "runtime/Microsoft.UI.Xaml.Media.Animation/DoubleAnimation/DoubleAnimation.h"
#include "runtime/Microsoft.UI.Xaml.Media.Animation/TimelineCollection/TimelineCollection.h"
#include "runtime/Microsoft.UI.Xaml.Media/Brush/Brush.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ContentControl/ContentControl.h"
#include "runtime/Microsoft.UI.Xaml.Media.Animation/Storyboard/Storyboard.h"
#include "runtime/Microsoft.UI.Xaml.Media.Animation/DoubleAnimationUsingKeyFrames/DoubleAnimationUsingKeyFrames.h"
#include "runtime/Microsoft.UI.Xaml.Controls/Grid/Grid.h"
#include "runtime/Microsoft.UI.Xaml.Shapes/Rectangle/Rectangle.h"
#include "runtime/Microsoft.UI.Xaml.Controls/StackPanel/StackPanel.h"
#include "runtime/Microsoft.UI.Xaml/Setter/Setter.h"
#include "runtime/Microsoft.UI.Xaml.Media.Animation/DoubleKeyFrameCollection/DoubleKeyFrameCollection.h"
#include "runtime/Microsoft.UI.Xaml.Media.Animation/ObjectKeyFrameCollection/ObjectKeyFrameCollection.h"
#include "runtime/Microsoft.UI.Xaml.Media/SolidColorBrush/SolidColorBrush.h"
#include "runtime/Microsoft.UI.Xaml.Media/MatrixTransform/MatrixTransform.h"

namespace
{
    namespace Xaml = winrt::Microsoft::UI::Xaml;

    template<class T, size_t X86Size, size_t Native64Size, size_t X86Alignment = 8>
    consteval bool check_layout()
    {
        constexpr size_t expectedSize = sizeof(void*) == 4 ? X86Size : Native64Size;
        constexpr size_t expectedAlignment = sizeof(void*) == 4 ? X86Alignment : 8;
        static_assert(sizeof(T) == expectedSize, "WinUI object size changed. Verify its allocation cost before updating the baseline.");
        static_assert(alignof(T) == expectedAlignment, "WinUI object alignment changed. Verify its allocation cost before updating the baseline.");
        return true;
    }

    // Keep base implementations first so an inherited change is easy to locate.
    // The baselines measure the concrete WinRT implementations used by this runtime.
    static_assert(check_layout<Xaml::implementation::DependencyObject, 216, 376>());
    static_assert(check_layout<Xaml::implementation::VisualState, 352, 592>());
    static_assert(check_layout<Xaml::implementation::UIElement, 536, 832>());
    static_assert(check_layout<Xaml::implementation::TargetPropertyPath, 152, 248>());
    static_assert(check_layout<Xaml::Input::implementation::Pointer, 24, 40, 4>());
    static_assert(check_layout<Xaml::Media::Animation::implementation::KeySpline, 240, 400>());
    static_assert(check_layout<Xaml::Media::implementation::RectangleGeometry, 232, 392>());
    static_assert(check_layout<Xaml::implementation::FrameworkElement, 680, 1096>());
    static_assert(check_layout<Xaml::Controls::implementation::TextBlock, 840, 1336>());
    static_assert(check_layout<Xaml::implementation::ResourceDictionary, 288, 512>());
    static_assert(check_layout<Xaml::Controls::implementation::RichTextBlock, 712, 1144>());
    static_assert(check_layout<Xaml::Media::Animation::implementation::ObjectAnimationUsingKeyFrames, 248, 416>());
    static_assert(check_layout<Xaml::Data::implementation::Binding, 224, 384>());
    static_assert(check_layout<Xaml::Controls::implementation::Border, 704, 1128>());
    static_assert(check_layout<Xaml::Controls::implementation::ContentPresenter, 704, 1136>());
    static_assert(check_layout<Xaml::Media::Animation::implementation::DoubleAnimation, 240, 400>());
    static_assert(check_layout<Xaml::Media::Animation::implementation::TimelineCollection, 232, 368>());
    static_assert(check_layout<Xaml::Media::implementation::Brush, 256, 448>());
    static_assert(check_layout<Xaml::Controls::implementation::ContentControl, 736, 1192>());
    static_assert(check_layout<Xaml::Media::Animation::implementation::Storyboard, 256, 432>());
    static_assert(check_layout<Xaml::Media::Animation::implementation::DoubleAnimationUsingKeyFrames, 248, 416>());
    static_assert(check_layout<Xaml::Controls::implementation::Grid, 800, 1256>());
    static_assert(check_layout<Xaml::Shapes::implementation::Rectangle, 728, 1168>());
    static_assert(check_layout<Xaml::Controls::implementation::StackPanel, 824, 1288>());
    static_assert(check_layout<Xaml::implementation::Setter, 264, 448>());
    static_assert(check_layout<Xaml::Media::Animation::implementation::DoubleKeyFrameCollection, 232, 368>());
    static_assert(check_layout<Xaml::Media::Animation::implementation::ObjectKeyFrameCollection, 232, 368>());
    static_assert(check_layout<Xaml::Media::implementation::SolidColorBrush, 272, 472>());
    static_assert(check_layout<Xaml::Media::implementation::MatrixTransform, 240, 408>());
}
