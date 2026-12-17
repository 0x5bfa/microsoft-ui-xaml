// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "framework/DependencyObject/DependencyObject.h"
#include "framework/VisualStateManager/VisualState/VisualState.h"
#include "framework/UIElement/UIElement.h"
#include "framework/DependencyProperty/TargetPropertyPath/TargetPropertyPath.h"
#include "input/Pointer/Pointer.h"
#include "media/animation/KeySpline/KeySpline.h"
#include "media/RectangleGeometry/RectangleGeometry.h"
#include "framework/FrameworkElement/FrameworkElement.h"
#include "controls/TextBlock/TextBlock.h"
#include "framework/ResourceDictionary/ResourceDictionary.h"
#include "controls/RichTextBlock/RichTextBlock.h"
#include "media/animation/ObjectAnimationUsingKeyFrames/ObjectAnimationUsingKeyFrames.h"
#include "data/Binding/Binding.h"
#include "controls/Border/Border.h"
#include "controls/ContentPresenter/ContentPresenter.h"
#include "media/animation/DoubleAnimation/DoubleAnimation.h"
#include "media/animation/TimelineCollection/TimelineCollection.h"
#include "media/Brush/Brush.h"
#include "controls/ContentControl/ContentControl.h"
#include "media/animation/Storyboard/Storyboard.h"
#include "media/animation/DoubleAnimationUsingKeyFrames/DoubleAnimationUsingKeyFrames.h"
#include "controls/Grid/Grid.h"
#include "shapes/Rectangle/Rectangle.h"
#include "controls/StackPanel/StackPanel.h"
#include "framework/Style/Setter/Setter.h"
#include "media/animation/DoubleKeyFrameCollection/DoubleKeyFrameCollection.h"
#include "media/animation/ObjectKeyFrameCollection/ObjectKeyFrameCollection.h"
#include "media/SolidColorBrush/SolidColorBrush.h"
#include "media/MatrixTransform/MatrixTransform.h"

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
