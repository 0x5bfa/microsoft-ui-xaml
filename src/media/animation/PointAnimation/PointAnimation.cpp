// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_INTERPOLATION)
    Timeline::Object PointAnimation::sample(double, double progress, Object const& base)
    {
        return evaluate<Point>(*this, progress, base);
    }
#else
#include "Media.Animation.PointAnimation.factory.g.inl"
#endif
