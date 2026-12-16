// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
// Input tables from the original managed EasingFunctionBaseTests suite.

run(L"easing-BackEase", [&]
{
    animation::BackEase easing;
    verify_modes(easing);
    verify("BackEase", easing, {
        { -1.0, 0.0, -6.9999995231628418, 0.0 },
        { 0.0, 0.0, -1.1920928955078125E-07, 0.0 },
        { 0.5, -0.375, 1.375, 0.49999994039535522 },
        { 1.0, 1.0000001192092896, 1.0, 1.0 },
        { Limits::max(), nan, 1.0, 1.0 },
        { Limits::lowest(), 0.0, nan, 0.0 },
        { nan, nan, nan, nan },
    });

    easing.Amplitude(0);
    verify("BackEase", easing, {
        { -1.0, 0.0, -7.0, 0.0 },
        { 0.0, 0.0, 0.0, 0.0 },
        { 0.5, 0.125, 0.875, 0.5 },
        { 1.0, 1.0, 1.0, 1.0 },
        { Limits::max(), nan, 1.0, 1.0 },
        { Limits::lowest(), 0.0, nan, 0.0 },
        { nan, nan, nan, nan },
    });

    easing.Amplitude(-1);
    verify("BackEase", easing, {
        { -1.0, 0.0, -7.0, 0.0 },
        { 0.0, 0.0, 5.9604644775390625E-08, 0.0 },
        { 0.5, 0.625, 0.375, 0.5 },
        { 1.0, 0.99999994039535522, 1.0, 1.0 },
        { Limits::max(), nan, 1.0, 1.0 },
        { Limits::lowest(), 0.0, nan, 0.0 },
        { nan, nan, nan, nan },
    });
});

run(L"easing-BounceEase", [&]
{
    animation::BounceEase easing;
    verify_modes(easing);
    verify("BounceEase", easing, {
        { 0.00, 0.0, 0.0, 0.0 },
        { 0.25, 0.10937502980232239, 0.47265625, 0.23437498509883881 },
        { 0.50, 0.46874997019767761, 0.53125, 0.5 },
        { 0.75, 0.52734375, 0.890625, 0.765625 },
        { 1.00, 1.0, 1.0, 1.0 },
        { Limits::max(), nan, nan, nan },
        { Limits::lowest(), nan, nan, nan },
        { nan, nan, nan, nan },
    });

    easing.Bounces(0);
    verify("BounceEase", easing, {
        { 0.00, 0.0, 0.0, 0.0 },
        { 0.25, 0.4375, 0.0625, 0.375 },
        { 0.50, 0.75, 0.25, 0.5 },
        { 0.75, 0.9375, 0.5625, 0.625 },
        { 1.00, 1.0, 1.0, 1.0 },
        { Limits::max(), nan, nan, nan },
        { Limits::lowest(), nan, nan, nan },
        { nan, nan, nan, nan },
    });

    easing.Bounces(-5);
    verify("BounceEase", easing, {
        { 0.00, 0.0, 0.0, 0.0 },
        { 0.25, 0.4375, 0.0625, 0.375 },
        { 0.50, 0.75, 0.25, 0.5 },
        { 0.75, 0.9375, 0.5625, 0.625 },
        { 1.00, 1.0, 1.0, 1.0 },
        { Limits::max(), nan, nan, nan },
        { Limits::lowest(), nan, nan, nan },
        { nan, nan, nan, nan },
    });

    easing.Bounces(2);

    easing.Bounciness(0);
    verify("BounceEase", easing, {
        { 0.00, 0.0, 0.0, 0.0 },
        { 0.25, 0.91401487588882446, 0.58547568321228027, 0.37855434417724609 },
        { 0.50, 0.75710868835449219, 0.24289131164550781, 0.5 },
        { 0.75, 0.41452434659004211, 0.085985124111175537, 0.62144565582275391 },
        { 1.00, 1.0, 1.0, 1.0 },
        { Limits::max(), nan, nan, nan },
        { Limits::lowest(), nan, nan, nan },
        { nan, nan, nan, nan },
    });

    easing.Bounciness(-5);
    verify("BounceEase", easing, {
        { 0.00, 0.0, 0.0, 0.0 },
        { 0.25, 0.91401487588882446, 0.58547568321228027, 0.37855434417724609 },
        { 0.50, 0.75710868835449219, 0.24289131164550781, 0.5 },
        { 0.75, 0.41452434659004211, 0.085985124111175537, 0.62144565582275391 },
        { 1.00, 1.0, 1.0, 1.0 },
        { Limits::max(), nan, nan, nan },
        { Limits::lowest(), nan, nan, nan },
        { nan, nan, nan, nan },
    });
});

run(L"easing-CircleEase", [&]
{
    animation::CircleEase easing;
    verify_modes(easing);
    verify("CircleEase", easing, {
        { -1.5, 1.0, 0.0, 0.5 },
        { -1.0, 1.0, 0.0, 0.5 },
        { 0.0, 0.0, 0.0, 0.0 },
        { 0.5, 0.13397461175918579, 0.86602538824081421, 0.5 },
        { 1.0, 1.0, 1.0, 1.0 },
        { 1.5, 1.0, 0.86602538824081421, 0.5 },
        { Limits::max(), 1.0, 0.0, 0.5 },
        { Limits::lowest(), 1.0, 0.0, 0.5 },
        { nan, nan, nan, nan },
    });
});

run(L"easing-CubicEase", [&]
{
    animation::CubicEase easing;
    verify_modes(easing);
    verify("CubicEase", easing, {
        { -1.0, -1.0, -7.0, -4.0 },
        { 0.0, 0.0, 0.0, 0.0 },
        { 1.0, 1.0, 1.0, 1.0 },
        { 5.0, 125.0, 65.0, 257.0 },
        { Limits::max(), infinity, infinity, infinity },
        { Limits::lowest(), -infinity, -infinity, -infinity },
        { nan, nan, nan, nan },
    });
});

run(L"easing-ElasticEase", [&]
{
    animation::ElasticEase easing;
    verify_modes(easing);
    verify("ElasticEase", easing, {
        { -1.00, 0.049787074327468872, 1.0000289678573608, -3.5930526109950733E-08 },
        { 0.00, 0.0, 0.0, 0.0 },
        { 0.50, -0.12899437546730042, 1.128994345664978, 0.5 },
        { 1.00, 1.0, 1.0, 1.0 },
        { Limits::max(), nan, nan, nan },
        { Limits::lowest(), nan, nan, nan },
        { nan, nan, nan, nan },
    });

    easing.Springiness(0);
    verify("ElasticEase", easing, {
        { -1.00, 1.0, 1.0000027418136597, -1.3749147456110222E-06 },
        { 0.00, 0.0, 0.0, 0.0 },
        { 0.50, -0.35355350375175476, 1.3535535335540772, 0.5 },
        { 1.00, 1.0, 1.0, 1.0 },
        { Limits::max(), nan, nan, nan },
        { Limits::lowest(), nan, nan, nan },
        { nan, nan, nan, nan },
    });

    easing.Springiness(-1);
    verify("ElasticEase", easing, {
        { -1.00, 2.7182817459106445, 1.0000019073486328, -6.9483639890677296E-06 },
        { 0.00, 0.0, 0.0, 0.0 },
        { 0.50, -0.44014537334442139, 1.4401453733444214, 0.5 },
        { 1.00, 1.0, 1.0, 1.0 },
        { Limits::max(), nan, nan, nan },
        { Limits::lowest(), nan, nan, nan },
        { nan, nan, nan, nan },
    });

    easing.Springiness(2);

    easing.Oscillations(0);
    verify("ElasticEase", easing, {
        { -1.00, 0.1353352963924408, 1.0000007152557373, -6.7162950756483042E-09 },
        { 0.00, 0.0, 0.0, 0.0 },
        { 0.50, 0.19017030298709869, 0.8098297119140625, 0.5 },
        { 1.00, 1.0, 1.0, 1.0 },
        { Limits::max(), nan, nan, nan },
        { Limits::lowest(), nan, nan, nan },
        { nan, nan, nan, nan },
    });

    easing.Oscillations(0);

    easing.Oscillations(-1);
    verify("ElasticEase", easing, {
        { -1.00, 0.1353352963924408, 1.0000007152557373, -6.716295075648304E-09 },
        { 0.00, 0.0, 0.0, 0.0 },
        { 0.50, 0.1901703029870987, 0.8098297119140625, 0.5 },
        { 1.00, 1.0, 1.0, 1.0 },
        { Limits::max(), nan, nan, nan },
        { Limits::lowest(), nan, nan, nan },
        { nan, nan, nan, nan },
    });
});

run(L"easing-ExponentialEase", [&]
{
    animation::ExponentialEase easing;
    verify_modes(easing);
    verify("ExponentialEase", easing, {
        { -1.0, -0.1353352963924408, -7.3890552520751953, -0.076825462281703949 },
        { 0.0, 0.0, 0.0, 0.0 },
        { 0.5, 0.26894143223762512, 0.73105859756469727, 0.5 },
        { 1.0, 1.0, 1.0, 1.0 },
        { Limits::max(), infinity, 1.1565176248550415, 1.0782588720321655 },
        { Limits::lowest(), -0.15651765465736389, -infinity, -0.078258827328681946 },
        { nan, nan, nan, nan },
    });

    easing.Exponent(0.0);
    verify("ExponentialEase", easing, {
        { -1.0, -1.0, -1.0, -1.0 },
        { 0.0, 0.0, 0.0, 0.0 },
        { 0.5, 0.5, 0.5, 0.5 },
        { 1.0, 1.0, 1.0, 1.0 },
        { Limits::max(), infinity, infinity, infinity },
        { Limits::lowest(), -infinity, -infinity, -infinity },
        { nan, nan, nan, nan },
    });

    easing.Exponent(-1.0);
    verify("ExponentialEase", easing, {
        { -1.0, -2.7182817459106445, -0.36787939071655273, -5.0536689758300781 },
        { 0.0, 0.0, 0.0, 0.0 },
        { 0.5, 0.622459352016449, 0.377540647983551, 0.5 },
        { 1.0, 1.0, 1.0, 1.0 },
        { Limits::max(), 1.5819767713546753, infinity, infinity },
        { Limits::lowest(), -infinity, -0.58197677135467529, -infinity },
        { nan, nan, nan, nan },
    });
});

run(L"easing-PowerEase", [&]
{
    animation::PowerEase easing;
    verify_modes(easing);
    verify("PowerEase", easing, {
        { -1.0, 1.0, -3.0, 2.0 },
        { 0.0, 0.0, 0.0, 0.0 },
        { 0.5, 0.25, 0.75, 0.5 },
        { 1.0, 1.0, 1.0, 1.0 },
        { Limits::max(), infinity, -infinity, -infinity },
        { Limits::lowest(), infinity, -infinity, infinity },
        { nan, nan, nan, nan },
    });

    easing.Power(0.0);
    verify("PowerEase", easing, {
        { -1.0, 1.0, 0.0, 0.5 },
        { 0.0, 1.0, 0.0, 0.5 },
        { 0.5, 1.0, 0.0, 0.5 },
        { 1.0, 1.0, 0.0, 0.5 },
        { Limits::max(), 1.0, 0.0, 0.5 },
        { Limits::lowest(), 1.0, 0.0, 0.5 },
        { nan, 1.0, 0.0, 0.5 },
    });

    easing.Power(-1.0);
    verify("PowerEase", easing, {
        { -1.0, 1.0, 0.0, 0.5 },
        { 0.0, 1.0, 0.0, 0.5 },
        { 0.5, 1.0, 0.0, 0.5 },
        { 1.0, 1.0, 0.0, 0.5 },
        { Limits::max(), 1.0, 0.0, 0.5 },
        { Limits::lowest(), 1.0, 0.0, 0.5 },
        { nan, 1.0, 0.0, 0.5 },
    });
});

run(L"easing-QuadraticEase", [&]
{
    animation::QuadraticEase easing;
    verify_modes(easing);
    verify("QuadraticEase", easing, {
        { -1.0, 1.0, -3.0, 2.0 },
        { 0.0, 0.0, 0.0, 0.0 },
        { 1.0, 1.0, 1.0, 1.0 },
        { 5.0, 25.0, -15.0, -31.0 },
        { Limits::max(), infinity, -infinity, -infinity },
        { Limits::lowest(), infinity, -infinity, infinity },
        { nan, nan, nan, nan },
    });
});

run(L"easing-QuarticEase", [&]
{
    animation::QuarticEase easing;
    verify_modes(easing);
    verify("QuarticEase", easing, {
        { -1.0, 1.0, -15.0, 8.0 },
        { 0.0, 0.0, 0.0, 0.0 },
        { 1.0, 1.0, 1.0, 1.0 },
        { 5.0, 625.0, -255.0, -2047.0 },
        { Limits::max(), infinity, -infinity, -infinity },
        { Limits::lowest(), infinity, -infinity, infinity },
        { nan, nan, nan, nan },
    });
});

run(L"easing-QuinticEase", [&]
{
    animation::QuinticEase easing;
    verify_modes(easing);
    verify("QuinticEase", easing, {
        { -1.0, -1.0, -31.0, -16.0 },
        { 0.0, 0.0, 0.0, 0.0 },
        { 1.0, 1.0, 1.0, 1.0 },
        { 5.0, 3125.0, 1025.0, 16385.0 },
        { Limits::max(), infinity, infinity, infinity },
        { Limits::lowest(), -infinity, -infinity, -infinity },
        { nan, nan, nan, nan },
    });
});

run(L"easing-SineEase", [&]
{
    animation::SineEase easing;
    verify_modes(easing);
    verify("SineEase", easing, {
        { -1.0, 1.0000001192092896, -1.0, 1.0 },
        { 0.0, 0.0, 0.0, 0.0 },
        { 0.5, 0.29289323091506958, 0.70710676908493042, 0.5 },
        { 1.0, 1.0, 1.0, 1.0 },
        { 10, 2.0, -7.152557373046875E-07, 0.0 },
        { Limits::max(), nan, nan, nan },
        { Limits::lowest(), nan, nan, nan },
        { nan, nan, nan, nan },
    });
});
