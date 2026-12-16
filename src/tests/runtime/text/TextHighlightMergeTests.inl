// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
// Inclusive ranges and brush identities from the archived TextHighlightMergeUnitTests.

run(L"text-highlight-non-overlapped", [&]
{
    verify({
        { 0, 1, 0 },
        { 5, 6, 1 },
    }, {
        { 0, 1, 0 },
        { 5, 6, 1 },
    });
});

run(L"text-highlight-overlap-next-partial", [&]
{
    verify({
        { 5, 10, 0 },
        { 3, 8, 1 },
    }, {
        { 3, 8, 1 },
        { 9, 10, 0 },
    });
});

run(L"text-highlight-overlap-prev-partial", [&]
{
    verify({
        { 5, 10, 0 },
        { 8, 12, 1 },
    }, {
        { 5, 7, 0 },
        { 8, 12, 1 },
    });
});

run(L"text-highlight-overlap-next-full", [&]
{
    verify({
        { 5, 10, 0 },
        { 3, 12, 1 },
    }, {
        { 3, 12, 1 },
    });
});

run(L"text-highlight-overlap-equal-full", [&]
{
    verify({
        { 5, 10, 0 },
        { 5, 12, 1 },
    }, {
        { 5, 12, 1 },
    });
});

run(L"text-highlight-overlap-equal-partial", [&]
{
    verify({
        { 5, 10, 0 },
        { 5, 8, 1 },
    }, {
        { 5, 8, 1 },
        { 9, 10, 0 },
    });
});

run(L"text-highlight-overlap-equal-multiple", [&]
{
    verify({
        { 5, 10, 0 },
        { 11, 20, 1 },
        { 21, 30, 2 },
        { 5, 25, 3 },
    }, {
        { 5, 25, 3 },
        { 26, 30, 2 },
    });
});

run(L"text-highlight-overlap-inner", [&]
{
    verify({
        { 0, 10, 0 },
        { 4, 8, 1 },
    }, {
        { 0, 3, 0 },
        { 4, 8, 1 },
        { 9, 10, 0 },
    });
});

run(L"text-highlight-overlap1", [&]
{
    verify({
        { 0, 2, 0 },
        { 4, 6, 1 },
        { 2, 4, 2 },
    }, {
        { 0, 1, 0 },
        { 2, 4, 2 },
        { 5, 6, 1 },
    });
});

run(L"text-highlight-overlap-multiple", [&]
{
    verify({
        { 0, 5, 0 },
        { 8, 12, 1 },
        { 14, 20, 2 },
        { 20, 30, 3 },
        { 2, 25, 4 },
    }, {
        { 0, 1, 0 },
        { 2, 25, 4 },
        { 26, 30, 3 },
    });
});
