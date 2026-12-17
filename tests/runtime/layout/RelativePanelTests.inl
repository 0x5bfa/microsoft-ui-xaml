// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
// Archived RelativePanelUnitTests inputs and graph rectangles.

run(L"relative-panel-horizontal-dependency-resolution", [&]
{
    const Size availableSize{ 2000, 2000 };

    Scenario graph;
    Size panelSize{};

    auto node0 = graph.add({ 100, 100 });
    auto node1 = graph.add({ 300, 100 });

    Panel::SetAlignHorizontalCenterWith(node0, node1);
    Panel::SetAlignTopWithPanel(node1, true);

    {
        const Rect finalRect{ 0, 0, 300, 100 };
        const Rect mr0{ 0, 0, 300, 100 };
        const Rect mr1{ 0, 0, 300, 100 };
        const Rect ar0{ 100, 0, 100, 100 };
        const Rect ar1{ 0, 0, 300, 100 };

        panelSize = graph.measure(availableSize);
        graph.arrange(finalRect);

        CHECK(panelSize.Width == finalRect.Width);
        CHECK(panelSize.Height == finalRect.Height);
        check_rect(graph.slots[0].measure, mr0);
        check_rect(graph.slots[0].arrange, ar0);
        check_rect(graph.slots[1].measure, mr1);
        check_rect(graph.slots[1].arrange, ar1);
    }
});

run(L"relative-panel-vertical-dependency-resolution", [&]
{
    const Size availableSize{ 2000, 2000 };

    Scenario graph;
    Size panelSize{};

    auto node0 = graph.add({ 100, 100 });
    auto node1 = graph.add({ 100, 300 });

    Panel::SetAlignVerticalCenterWith(node0, node1);
    Panel::SetAlignTopWithPanel(node1, true);

    {
        const Rect finalRect{ 0, 0, 100, 300 };
        const Rect mr0{ 0, 0, 100, 300 };
        const Rect mr1{ 0, 0, 100, 300 };
        const Rect ar0{ 0, 100, 100, 100 };
        const Rect ar1{ 0, 0, 100, 300 };

        panelSize = graph.measure(availableSize);
        graph.arrange(finalRect);

        CHECK(panelSize.Width == finalRect.Width);
        CHECK(panelSize.Height == finalRect.Height);
        check_rect(graph.slots[0].measure, mr0);
        check_rect(graph.slots[0].arrange, ar0);
        check_rect(graph.slots[1].measure, mr1);
        check_rect(graph.slots[1].arrange, ar1);
    }
});

run(L"relative-panel-downward-precedence", [&]
{
    const Size availableSize{ 2000, 2000 };

    Scenario graph;
    Size panelSize{};

    auto node0 = graph.add({ 100, 100 });
    auto node1 = graph.add({ 100, 100 });
    auto node2 = graph.add({ 100, 50 });

    Panel::SetAlignTopWithPanel(node0, true);
    Panel::SetBelow(node1, node0);
    Panel::SetAlignVerticalCenterWithPanel(node2, true);
    Panel::SetBelow(node2, node1);
    Panel::SetAlignVerticalCenterWith(node2, node1);
    Panel::SetAlignTopWith(node2, node1);
    Panel::SetAlignTopWithPanel(node2, true);

    {
        const Rect finalRect{ 0, 0, 100, 200 };
        const Rect mr0{ 0, 0, 100, 200 };
        const Rect mr1{ 0, 100, 100, 100 };
        const Rect mr2{ 0, 0, 100, 200 };
        const Rect ar0{ 0, 0, 100, 100 };
        const Rect ar1{ 0, 100, 100, 100 };
        const Rect ar2{ 0, 0, 100, 50 };

        panelSize = graph.measure(availableSize);
        graph.arrange(finalRect);

        CHECK(panelSize.Width == finalRect.Width);
        CHECK(panelSize.Height == finalRect.Height);
        check_rect(graph.slots[0].measure, mr0);
        check_rect(graph.slots[0].arrange, ar0);
        check_rect(graph.slots[1].measure, mr1);
        check_rect(graph.slots[1].arrange, ar1);
        check_rect(graph.slots[2].measure, mr2);
        check_rect(graph.slots[2].arrange, ar2);
    }

    {
        const Rect finalRect{ 0, 0, 100, 200 };
        const Rect mr0{ 0, 0, 100, 200 };
        const Rect mr1{ 0, 100, 100, 100 };
        const Rect mr2{ 0, 100, 100, 100 };
        const Rect ar0{ 0, 0, 100, 100 };
        const Rect ar1{ 0, 100, 100, 100 };
        const Rect ar2{ 0, 100, 100, 50 };

        Panel::SetAlignTopWithPanel(node2, false);

        panelSize = graph.measure(availableSize);
        graph.arrange(finalRect);

        CHECK(panelSize.Width == finalRect.Width);
        CHECK(panelSize.Height == finalRect.Height);
        check_rect(graph.slots[0].measure, mr0);
        check_rect(graph.slots[0].arrange, ar0);
        check_rect(graph.slots[1].measure, mr1);
        check_rect(graph.slots[1].arrange, ar1);
        check_rect(graph.slots[2].measure, mr2);
        check_rect(graph.slots[2].arrange, ar2);
    }

    {
        const Rect finalRect{ 0, 0, 100, 200 };
        const Rect mr0{ 0, 0, 100, 200 };
        const Rect mr1{ 0, 100, 100, 100 };
        const Rect mr2{ 0, 100, 100, 100 };
        const Rect ar0{ 0, 0, 100, 100 };
        const Rect ar1{ 0, 100, 100, 100 };
        const Rect ar2{ 0, 125, 100, 50 };

        Panel::SetAlignTopWith(node2, nullptr);

        panelSize = graph.measure(availableSize);
        graph.arrange(finalRect);

        CHECK(panelSize.Width == finalRect.Width);
        CHECK(panelSize.Height == finalRect.Height);
        check_rect(graph.slots[0].measure, mr0);
        check_rect(graph.slots[0].arrange, ar0);
        check_rect(graph.slots[1].measure, mr1);
        check_rect(graph.slots[1].arrange, ar1);
        check_rect(graph.slots[2].measure, mr2);
        check_rect(graph.slots[2].arrange, ar2);
    }

    {
        const Rect finalRect{ 0, 0, 100, 250 };
        const Rect mr0{ 0, 0, 100, 250 };
        const Rect mr1{ 0, 100, 100, 150 };
        const Rect mr2{ 0, 200, 100, 50 };
        const Rect ar0{ 0, 0, 100, 100 };
        const Rect ar1{ 0, 100, 100, 100 };
        const Rect ar2{ 0, 200, 100, 50 };

        Panel::SetAlignVerticalCenterWith(node2, nullptr);

        panelSize = graph.measure(availableSize);
        graph.arrange(finalRect);

        CHECK(panelSize.Width == finalRect.Width);
        CHECK(panelSize.Height == finalRect.Height);
        check_rect(graph.slots[0].measure, mr0);
        check_rect(graph.slots[0].arrange, ar0);
        check_rect(graph.slots[1].measure, mr1);
        check_rect(graph.slots[1].arrange, ar1);
        check_rect(graph.slots[2].measure, mr2);
        check_rect(graph.slots[2].arrange, ar2);
    }

    {
        const Rect finalRect{ 0, 0, 100, 200 };
        const Rect mr0{ 0, 0, 100, 200 };
        const Rect mr1{ 0, 100, 100, 100 };
        const Rect mr2{ 0, 0, 100, 200 };
        const Rect ar0{ 0, 0, 100, 100 };
        const Rect ar1{ 0, 100, 100, 100 };
        const Rect ar2{ 0, 75, 100, 50 };

        Panel::SetBelow(node2, nullptr);

        panelSize = graph.measure(availableSize);
        graph.arrange(finalRect);

        CHECK(panelSize.Width == finalRect.Width);
        CHECK(panelSize.Height == finalRect.Height);
        check_rect(graph.slots[0].measure, mr0);
        check_rect(graph.slots[0].arrange, ar0);
        check_rect(graph.slots[1].measure, mr1);
        check_rect(graph.slots[1].arrange, ar1);
        check_rect(graph.slots[2].measure, mr2);
        check_rect(graph.slots[2].arrange, ar2);
    }
});

run(L"relative-panel-upward-precedence", [&]
{
    const Size availableSize{ 2000, 2000 };

    Scenario graph;
    Size panelSize{};

    auto node0 = graph.add({ 100, 100 });
    auto node1 = graph.add({ 100, 100 });
    auto node2 = graph.add({ 100, 50 });

    Panel::SetAlignBottomWithPanel(node0, true);
    Panel::SetAbove(node1, node0);
    Panel::SetAlignVerticalCenterWithPanel(node2, true);
    Panel::SetAbove(node2, node1);
    Panel::SetAlignVerticalCenterWith(node2, node1);
    Panel::SetAlignBottomWith(node2, node1);
    Panel::SetAlignBottomWithPanel(node2, true);

    {
        const Rect finalRect{ 0, 0, 100, 200 };
        const Rect mr0{ 0, 0, 100, 200 };
        const Rect mr1{ 0, 0, 100, 100 };
        const Rect mr2{ 0, 0, 100, 200 };
        const Rect ar0{ 0, 100, 100, 100 };
        const Rect ar1{ 0, 0, 100, 100 };
        const Rect ar2{ 0, 150, 100, 50 };

        panelSize = graph.measure(availableSize);
        graph.arrange(finalRect);

        CHECK(panelSize.Width == finalRect.Width);
        CHECK(panelSize.Height == finalRect.Height);
        check_rect(graph.slots[0].measure, mr0);
        check_rect(graph.slots[0].arrange, ar0);
        check_rect(graph.slots[1].measure, mr1);
        check_rect(graph.slots[1].arrange, ar1);
        check_rect(graph.slots[2].measure, mr2);
        check_rect(graph.slots[2].arrange, ar2);
    }

    {
        const Rect finalRect{ 0, 0, 100, 200 };
        const Rect mr0{ 0, 0, 100, 200 };
        const Rect mr1{ 0, 0, 100, 100 };
        const Rect mr2{ 0, 0, 100, 100 };
        const Rect ar0{ 0, 100, 100, 100 };
        const Rect ar1{ 0, 0, 100, 100 };
        const Rect ar2{ 0, 50, 100, 50 };

        Panel::SetAlignBottomWithPanel(node2, false);

        panelSize = graph.measure(availableSize);
        graph.arrange(finalRect);

        CHECK(panelSize.Width == finalRect.Width);
        CHECK(panelSize.Height == finalRect.Height);
        check_rect(graph.slots[0].measure, mr0);
        check_rect(graph.slots[0].arrange, ar0);
        check_rect(graph.slots[1].measure, mr1);
        check_rect(graph.slots[1].arrange, ar1);
        check_rect(graph.slots[2].measure, mr2);
        check_rect(graph.slots[2].arrange, ar2);
    }

    {
        const Rect finalRect{ 0, 0, 100, 200 };
        const Rect mr0{ 0, 0, 100, 200 };
        const Rect mr1{ 0, 0, 100, 100 };
        const Rect mr2{ 0, 0, 100, 100 };
        const Rect ar0{ 0, 100, 100, 100 };
        const Rect ar1{ 0, 0, 100, 100 };
        const Rect ar2{ 0, 25, 100, 50 };

        Panel::SetAlignBottomWith(node2, nullptr);

        panelSize = graph.measure(availableSize);
        graph.arrange(finalRect);

        CHECK(panelSize.Width == finalRect.Width);
        CHECK(panelSize.Height == finalRect.Height);
        check_rect(graph.slots[0].measure, mr0);
        check_rect(graph.slots[0].arrange, ar0);
        check_rect(graph.slots[1].measure, mr1);
        check_rect(graph.slots[1].arrange, ar1);
        check_rect(graph.slots[2].measure, mr2);
        check_rect(graph.slots[2].arrange, ar2);
    }

    {
        const Rect finalRect{ 0, 0, 100, 250 };
        const Rect mr0{ 0, 0, 100, 250 };
        const Rect mr1{ 0, 0, 100, 150 };
        const Rect mr2{ 0, 0, 100, 50 };
        const Rect ar0{ 0, 150, 100, 100 };
        const Rect ar1{ 0, 50, 100, 100 };
        const Rect ar2{ 0, 0, 100, 50 };

        Panel::SetAlignVerticalCenterWith(node2, nullptr);

        panelSize = graph.measure(availableSize);
        graph.arrange(finalRect);

        CHECK(panelSize.Width == finalRect.Width);
        CHECK(panelSize.Height == finalRect.Height);
        check_rect(graph.slots[0].measure, mr0);
        check_rect(graph.slots[0].arrange, ar0);
        check_rect(graph.slots[1].measure, mr1);
        check_rect(graph.slots[1].arrange, ar1);
        check_rect(graph.slots[2].measure, mr2);
        check_rect(graph.slots[2].arrange, ar2);
    }

    {
        const Rect finalRect{ 0, 0, 100, 200 };
        const Rect mr0{ 0, 0, 100, 200 };
        const Rect mr1{ 0, 0, 100, 100 };
        const Rect mr2{ 0, 0, 100, 200 };
        const Rect ar0{ 0, 100, 100, 100 };
        const Rect ar1{ 0, 0, 100, 100 };
        const Rect ar2{ 0, 75, 100, 50 };

        Panel::SetAbove(node2, nullptr);

        panelSize = graph.measure(availableSize);
        graph.arrange(finalRect);

        CHECK(panelSize.Width == finalRect.Width);
        CHECK(panelSize.Height == finalRect.Height);
        check_rect(graph.slots[0].measure, mr0);
        check_rect(graph.slots[0].arrange, ar0);
        check_rect(graph.slots[1].measure, mr1);
        check_rect(graph.slots[1].arrange, ar1);
        check_rect(graph.slots[2].measure, mr2);
        check_rect(graph.slots[2].arrange, ar2);
    }
});

run(L"relative-panel-rightward-precedence", [&]
{
    const Size availableSize{ 2000, 2000 };

    Scenario graph;
    Size panelSize{};

    auto node0 = graph.add({ 100, 100 });
    auto node1 = graph.add({ 100, 100 });
    auto node2 = graph.add({ 50, 100 });

    Panel::SetAlignLeftWithPanel(node0, true);
    Panel::SetRightOf(node1, node0);
    Panel::SetAlignHorizontalCenterWithPanel(node2, true);
    Panel::SetRightOf(node2, node1);
    Panel::SetAlignHorizontalCenterWith(node2, node1);
    Panel::SetAlignLeftWith(node2, node1);
    Panel::SetAlignLeftWithPanel(node2, true);

    {
        const Rect finalRect{ 0, 0, 200, 100 };
        const Rect mr0{ 0, 0, 200, 100 };
        const Rect mr1{ 100, 0, 100, 100 };
        const Rect mr2{ 0, 0, 200, 100 };
        const Rect ar0{ 0, 0, 100, 100 };
        const Rect ar1{ 100, 0, 100, 100 };
        const Rect ar2{ 0, 0, 50, 100 };

        panelSize = graph.measure(availableSize);
        graph.arrange(finalRect);

        CHECK(panelSize.Width == finalRect.Width);
        CHECK(panelSize.Height == finalRect.Height);
        check_rect(graph.slots[0].measure, mr0);
        check_rect(graph.slots[0].arrange, ar0);
        check_rect(graph.slots[1].measure, mr1);
        check_rect(graph.slots[1].arrange, ar1);
        check_rect(graph.slots[2].measure, mr2);
        check_rect(graph.slots[2].arrange, ar2);
    }

    {
        const Rect finalRect{ 0, 0, 200, 100 };
        const Rect mr0{ 0, 0, 200, 100 };
        const Rect mr1{ 100, 0, 100, 100 };
        const Rect mr2{ 100, 0, 100, 100 };
        const Rect ar0{ 0, 0, 100, 100 };
        const Rect ar1{ 100, 0, 100, 100 };
        const Rect ar2{ 100, 0, 50, 100 };

        Panel::SetAlignLeftWithPanel(node2, false);

        panelSize = graph.measure(availableSize);
        graph.arrange(finalRect);

        CHECK(panelSize.Width == finalRect.Width);
        CHECK(panelSize.Height == finalRect.Height);
        check_rect(graph.slots[0].measure, mr0);
        check_rect(graph.slots[0].arrange, ar0);
        check_rect(graph.slots[1].measure, mr1);
        check_rect(graph.slots[1].arrange, ar1);
        check_rect(graph.slots[2].measure, mr2);
        check_rect(graph.slots[2].arrange, ar2);
    }

    {
        const Rect finalRect{ 0, 0, 200, 100 };
        const Rect mr0{ 0, 0, 200, 100 };
        const Rect mr1{ 100, 0, 100, 100 };
        const Rect mr2{ 100, 0, 100, 100 };
        const Rect ar0{ 0, 0, 100, 100 };
        const Rect ar1{ 100, 0, 100, 100 };
        const Rect ar2{ 125, 0, 50, 100 };

        Panel::SetAlignLeftWith(node2, nullptr);

        panelSize = graph.measure(availableSize);
        graph.arrange(finalRect);

        CHECK(panelSize.Width == finalRect.Width);
        CHECK(panelSize.Height == finalRect.Height);
        check_rect(graph.slots[0].measure, mr0);
        check_rect(graph.slots[0].arrange, ar0);
        check_rect(graph.slots[1].measure, mr1);
        check_rect(graph.slots[1].arrange, ar1);
        check_rect(graph.slots[2].measure, mr2);
        check_rect(graph.slots[2].arrange, ar2);
    }

    {
        const Rect finalRect{ 0, 0, 250, 100 };
        const Rect mr0{ 0, 0, 250, 100 };
        const Rect mr1{ 100, 0, 150, 100 };
        const Rect mr2{ 200, 0, 50, 100 };
        const Rect ar0{ 0, 0, 100, 100 };
        const Rect ar1{ 100, 0, 100, 100 };
        const Rect ar2{ 200, 0, 50, 100 };

        Panel::SetAlignHorizontalCenterWith(node2, nullptr);

        panelSize = graph.measure(availableSize);
        graph.arrange(finalRect);

        CHECK(panelSize.Width == finalRect.Width);
        CHECK(panelSize.Height == finalRect.Height);
        check_rect(graph.slots[0].measure, mr0);
        check_rect(graph.slots[0].arrange, ar0);
        check_rect(graph.slots[1].measure, mr1);
        check_rect(graph.slots[1].arrange, ar1);
        check_rect(graph.slots[2].measure, mr2);
        check_rect(graph.slots[2].arrange, ar2);
    }

    {
        const Rect finalRect{ 0, 0, 200, 100 };
        const Rect mr0{ 0, 0, 200, 100 };
        const Rect mr1{ 100, 0, 100, 100 };
        const Rect mr2{ 0, 0, 200, 100 };
        const Rect ar0{ 0, 0, 100, 100 };
        const Rect ar1{ 100, 0, 100, 100 };
        const Rect ar2{ 75, 0, 50, 100 };

        Panel::SetRightOf(node2, nullptr);

        panelSize = graph.measure(availableSize);
        graph.arrange(finalRect);

        CHECK(panelSize.Width == finalRect.Width);
        CHECK(panelSize.Height == finalRect.Height);
        check_rect(graph.slots[0].measure, mr0);
        check_rect(graph.slots[0].arrange, ar0);
        check_rect(graph.slots[1].measure, mr1);
        check_rect(graph.slots[1].arrange, ar1);
        check_rect(graph.slots[2].measure, mr2);
        check_rect(graph.slots[2].arrange, ar2);
    }
});

run(L"relative-panel-leftward-precedence", [&]
{
    const Size availableSize{ 2000, 2000 };

    Scenario graph;
    Size panelSize{};

    auto node0 = graph.add({ 100, 100 });
    auto node1 = graph.add({ 100, 100 });
    auto node2 = graph.add({ 50, 100 });

    Panel::SetAlignRightWithPanel(node0, true);
    Panel::SetLeftOf(node1, node0);
    Panel::SetAlignHorizontalCenterWithPanel(node2, true);
    Panel::SetLeftOf(node2, node1);
    Panel::SetAlignHorizontalCenterWith(node2, node1);
    Panel::SetAlignRightWith(node2, node1);
    Panel::SetAlignRightWithPanel(node2, true);

    {
        const Rect finalRect{ 0, 0, 200, 100 };
        const Rect mr0{ 0, 0, 200, 100 };
        const Rect mr1{ 0, 0, 100, 100 };
        const Rect mr2{ 0, 0, 200, 100 };
        const Rect ar0{ 100, 0, 100, 100 };
        const Rect ar1{ 0, 0, 100, 100 };
        const Rect ar2{ 150, 0, 50, 100 };

        panelSize = graph.measure(availableSize);
        graph.arrange(finalRect);

        CHECK(panelSize.Width == finalRect.Width);
        CHECK(panelSize.Height == finalRect.Height);
        check_rect(graph.slots[0].measure, mr0);
        check_rect(graph.slots[0].arrange, ar0);
        check_rect(graph.slots[1].measure, mr1);
        check_rect(graph.slots[1].arrange, ar1);
        check_rect(graph.slots[2].measure, mr2);
        check_rect(graph.slots[2].arrange, ar2);
    }

    {
        const Rect finalRect{ 0, 0, 200, 100 };
        const Rect mr0{ 0, 0, 200, 100 };
        const Rect mr1{ 0, 0, 100, 100 };
        const Rect mr2{ 0, 0, 100, 100 };
        const Rect ar0{ 100, 0, 100, 100 };
        const Rect ar1{ 0, 0, 100, 100 };
        const Rect ar2{ 50, 0, 50, 100 };

        Panel::SetAlignRightWithPanel(node2, false);

        panelSize = graph.measure(availableSize);
        graph.arrange(finalRect);

        CHECK(panelSize.Width == finalRect.Width);
        CHECK(panelSize.Height == finalRect.Height);
        check_rect(graph.slots[0].measure, mr0);
        check_rect(graph.slots[0].arrange, ar0);
        check_rect(graph.slots[1].measure, mr1);
        check_rect(graph.slots[1].arrange, ar1);
        check_rect(graph.slots[2].measure, mr2);
        check_rect(graph.slots[2].arrange, ar2);
    }

    {
        const Rect finalRect{ 0, 0, 200, 100 };
        const Rect mr0{ 0, 0, 200, 100 };
        const Rect mr1{ 0, 0, 100, 100 };
        const Rect mr2{ 0, 0, 100, 100 };
        const Rect ar0{ 100, 0, 100, 100 };
        const Rect ar1{ 0, 0, 100, 100 };
        const Rect ar2{ 25, 0, 50, 100 };

        Panel::SetAlignRightWith(node2, nullptr);

        panelSize = graph.measure(availableSize);
        graph.arrange(finalRect);

        CHECK(panelSize.Width == finalRect.Width);
        CHECK(panelSize.Height == finalRect.Height);
        check_rect(graph.slots[0].measure, mr0);
        check_rect(graph.slots[0].arrange, ar0);
        check_rect(graph.slots[1].measure, mr1);
        check_rect(graph.slots[1].arrange, ar1);
        check_rect(graph.slots[2].measure, mr2);
        check_rect(graph.slots[2].arrange, ar2);
    }

    {
        const Rect finalRect{ 0, 0, 250, 100 };
        const Rect mr0{ 0, 0, 250, 100 };
        const Rect mr1{ 0, 0, 150, 100 };
        const Rect mr2{ 0, 0, 50, 100 };
        const Rect ar0{ 150, 0, 100, 100 };
        const Rect ar1{ 50, 0, 100, 100 };
        const Rect ar2{ 0, 0, 50, 100 };

        Panel::SetAlignHorizontalCenterWith(node2, nullptr);

        panelSize = graph.measure(availableSize);
        graph.arrange(finalRect);

        CHECK(panelSize.Width == finalRect.Width);
        CHECK(panelSize.Height == finalRect.Height);
        check_rect(graph.slots[0].measure, mr0);
        check_rect(graph.slots[0].arrange, ar0);
        check_rect(graph.slots[1].measure, mr1);
        check_rect(graph.slots[1].arrange, ar1);
        check_rect(graph.slots[2].measure, mr2);
        check_rect(graph.slots[2].arrange, ar2);
    }

    {
        const Rect finalRect{ 0, 0, 200, 100 };
        const Rect mr0{ 0, 0, 200, 100 };
        const Rect mr1{ 0, 0, 100, 100 };
        const Rect mr2{ 0, 0, 200, 100 };
        const Rect ar0{ 100, 0, 100, 100 };
        const Rect ar1{ 0, 0, 100, 100 };
        const Rect ar2{ 75, 0, 50, 100 };

        Panel::SetLeftOf(node2, nullptr);

        panelSize = graph.measure(availableSize);
        graph.arrange(finalRect);

        CHECK(panelSize.Width == finalRect.Width);
        CHECK(panelSize.Height == finalRect.Height);
        check_rect(graph.slots[0].measure, mr0);
        check_rect(graph.slots[0].arrange, ar0);
        check_rect(graph.slots[1].measure, mr1);
        check_rect(graph.slots[1].arrange, ar1);
        check_rect(graph.slots[2].measure, mr2);
        check_rect(graph.slots[2].arrange, ar2);
    }
});

run(L"relative-panel-vertically-floating-and-overlapping", [&]
{
    const Size availableSize{ 2000.0f, 2000.0f };
    const Rect finalRect{ 0, 0, 100, 200 };
    const Rect mr0{ 0, 0, 100, 200 };
    const Rect mr1{ 0, 0, 100, 200 };
    const Rect mr2{ 0, 0, 100, 200 };
    const Rect mr3{ 0, 0, 100, 200 };
    const Rect ar0{ 0, 0, 100, 200 };
    const Rect ar1{ 0, 0, 100, 100 };
    const Rect ar2{ 0, 100, 100, 100 };
    const Rect ar3{ 0, 50, 100, 100 };

    Scenario graph;
    Size panelSize{};

    auto node0 = graph.add({ 100.0f, 200.0f });
    auto node1 = graph.add({ 100.0f, 100.0f });
    auto node2 = graph.add({ 100.0f, 100.0f });
    auto node3 = graph.add({ 100.0f, 100.0f });

    Panel::SetAlignTopWithPanel(node1, true);
    Panel::SetAlignBottomWithPanel(node2, true);
    Panel::SetAlignVerticalCenterWithPanel(node3, true);

    panelSize = graph.measure(availableSize);
    graph.arrange(finalRect);

    CHECK(panelSize.Width == finalRect.Width);
    CHECK(panelSize.Height == finalRect.Height);
    check_rect(graph.slots[0].measure, mr0);
    check_rect(graph.slots[0].arrange, ar0);
    check_rect(graph.slots[1].measure, mr1);
    check_rect(graph.slots[1].arrange, ar1);
    check_rect(graph.slots[2].measure, mr2);
    check_rect(graph.slots[2].arrange, ar2);
    check_rect(graph.slots[3].measure, mr3);
    check_rect(graph.slots[3].arrange, ar3);
});

run(L"relative-panel-horizontally-floating-and-overlapping", [&]
{
    const Size availableSize{ 2000.0f, 2000.0f };
    const Rect finalRect{ 0, 0, 200, 100 };
    const Rect mr0{ 0, 0, 200, 100 };
    const Rect mr1{ 0, 0, 200, 100 };
    const Rect mr2{ 0, 0, 200, 100 };
    const Rect mr3{ 0, 0, 200, 100 };
    const Rect ar0{ 0, 0, 200, 100 };
    const Rect ar1{ 0, 0, 100, 100 };
    const Rect ar2{ 100, 0, 100, 100 };
    const Rect ar3{ 50, 0, 100, 100 };

    Scenario graph;
    Size panelSize{};

    auto node0 = graph.add({ 200.0f, 100.0f });
    auto node1 = graph.add({ 100.0f, 100.0f });
    auto node2 = graph.add({ 100.0f, 100.0f });
    auto node3 = graph.add({ 100.0f, 100.0f });

    Panel::SetAlignLeftWithPanel(node1, true);
    Panel::SetAlignRightWithPanel(node2, true);
    Panel::SetAlignHorizontalCenterWithPanel(node3, true);

    panelSize = graph.measure(availableSize);
    graph.arrange(finalRect);

    CHECK(panelSize.Width == finalRect.Width);
    CHECK(panelSize.Height == finalRect.Height);
    check_rect(graph.slots[0].measure, mr0);
    check_rect(graph.slots[0].arrange, ar0);
    check_rect(graph.slots[1].measure, mr1);
    check_rect(graph.slots[1].arrange, ar1);
    check_rect(graph.slots[2].measure, mr2);
    check_rect(graph.slots[2].arrange, ar2);
    check_rect(graph.slots[3].measure, mr3);
    check_rect(graph.slots[3].arrange, ar3);
});

run(L"relative-panel-above-and-out-of-panel", [&]
{
    const Size availableSize{ infinity, infinity };
    const Rect finalRect{ 0, 0, 100, 100 };
    const Rect mr0{ 0, 0, 100, 100 };
    const Rect mr1{ 0, 0, 100, 0 };
    const Rect ar0{ 0, 0, 100, 100 };
    const Rect ar1{ 0, 0, 100, 0 };

    Scenario graph;
    Size panelSize{};

    auto node0 = graph.add({ 100, 100 });
    auto node1 = graph.add({ 100, 100 });

    Panel::SetAlignTopWithPanel(node0, true);
    Panel::SetAbove(node1, node0);

    panelSize = graph.measure(availableSize);
    graph.arrange(finalRect);

    CHECK(panelSize.Width == finalRect.Width);
    CHECK(panelSize.Height == finalRect.Height);
    check_rect(graph.slots[0].measure, mr0);
    check_rect(graph.slots[0].arrange, ar0);
    check_rect(graph.slots[1].measure, mr1);
    check_rect(graph.slots[1].arrange, ar1);
});

run(L"relative-panel-below-and-out-of-panel", [&]
{
    const Size availableSize{ infinity, infinity };
    const Rect finalRect{ 0, 0, 100, 100 };
    const Rect mr0{ 0, 0, 100, 100 };
    const Rect mr1{ 0, 100, 100, 0 };
    const Rect ar0{ 0, 0, 100, 100 };
    const Rect ar1{ 0, 100, 100, 0 };

    Scenario graph;
    Size panelSize{};

    auto node0 = graph.add({ 100, 100 });
    auto node1 = graph.add({ 100, 100 });

    Panel::SetAlignBottomWithPanel(node0, true);
    Panel::SetBelow(node1, node0);

    panelSize = graph.measure(availableSize);
    graph.arrange(finalRect);

    CHECK(panelSize.Width == finalRect.Width);
    CHECK(panelSize.Height == finalRect.Height);
    check_rect(graph.slots[0].measure, mr0);
    check_rect(graph.slots[0].arrange, ar0);
    check_rect(graph.slots[1].measure, mr1);
    check_rect(graph.slots[1].arrange, ar1);
});

run(L"relative-panel-left-and-out-of-panel", [&]
{
    const Size availableSize{ infinity, infinity };
    const Rect finalRect{ 0, 0, 100, 100 };
    const Rect mr0{ 0, 0, 100, 100 };
    const Rect mr1{ 0, 0, 0, 100 };
    const Rect ar0{ 0, 0, 100, 100 };
    const Rect ar1{ 0, 0, 0, 100 };

    Scenario graph;
    Size panelSize{};

    auto node0 = graph.add({ 100, 100 });
    auto node1 = graph.add({ 100, 100 });

    Panel::SetAlignLeftWithPanel(node0, true);
    Panel::SetLeftOf(node1, node0);

    panelSize = graph.measure(availableSize);
    graph.arrange(finalRect);

    CHECK(panelSize.Width == finalRect.Width);
    CHECK(panelSize.Height == finalRect.Height);
    check_rect(graph.slots[0].measure, mr0);
    check_rect(graph.slots[0].arrange, ar0);
    check_rect(graph.slots[1].measure, mr1);
    check_rect(graph.slots[1].arrange, ar1);
});

run(L"relative-panel-right-and-out-of-panel", [&]
{
    const Size availableSize{ infinity, infinity };
    const Rect finalRect{ 0, 0, 100, 100 };
    const Rect mr0{ 0, 0, 100, 100 };
    const Rect mr1{ 100, 0, 0, 100 };
    const Rect ar0{ 0, 0, 100, 100 };
    const Rect ar1{ 100, 0, 0, 100 };

    Scenario graph;
    Size panelSize{};

    auto node0 = graph.add({ 100, 100 });
    auto node1 = graph.add({ 100, 100 });

    Panel::SetAlignRightWithPanel(node0, true);
    Panel::SetRightOf(node1, node0);

    panelSize = graph.measure(availableSize);
    graph.arrange(finalRect);

    CHECK(panelSize.Width == finalRect.Width);
    CHECK(panelSize.Height == finalRect.Height);
    check_rect(graph.slots[0].measure, mr0);
    check_rect(graph.slots[0].arrange, ar0);
    check_rect(graph.slots[1].measure, mr1);
    check_rect(graph.slots[1].arrange, ar1);
});

run(L"relative-panel-vertical-multi-directional-leaf", [&]
{
    const Size availableSize{ 2000, 2000 };

    {
        const Rect finalRect{ 0, 0, 100, 550 };
        const Rect mr0{ 0, 0, 100, 550 };
        const Rect mr1{ 0, 0, 100, 550 };
        const Rect mr2{ 0, 100, 100, 250 };
        const Rect ar0{ 0, 0, 100, 100 };
        const Rect ar1{ 0, 350, 100, 200 };
        const Rect ar2{ 0, 100, 100, 250 };

        Scenario graph;
        Size panelSize{};

        auto node0 = graph.add({ 100, 100 });
        auto node1 = graph.add({ 100, 200 });
        auto node2 = graph.add({ 100, 250 });

        Panel::SetAlignTopWithPanel(node0, true);
        Panel::SetAlignBottomWithPanel(node1, true);
        Panel::SetBelow(node2, node0);
        Panel::SetAbove(node2, node1);

        panelSize = graph.measure(availableSize);
        graph.arrange(finalRect);

        CHECK(panelSize.Width == finalRect.Width);
        CHECK(panelSize.Height == finalRect.Height);
        check_rect(graph.slots[0].measure, mr0);
        check_rect(graph.slots[0].arrange, ar0);
        check_rect(graph.slots[1].measure, mr1);
        check_rect(graph.slots[1].arrange, ar1);
        check_rect(graph.slots[2].measure, mr2);
        check_rect(graph.slots[2].arrange, ar2);
    }

    {
        const Rect finalRect{ 0, 0, 100, 450 };
        const Rect mr0{ 0, 0, 100, 450 };
        const Rect mr1{ 0, 0, 100, 450 };
        const Rect mr2{ 0, 100, 100, 150 };
        const Rect ar0{ 0, 0, 100, 100 };
        const Rect ar1{ 0, 250, 100, 200 };
        const Rect ar2{ 0, 100, 100, 150 };

        Scenario graph;
        Size panelSize{};

        auto node0 = graph.add({ 100, 100 });
        auto node1 = graph.add({ 100, 200 });
        auto node2 = graph.add({ 100, 150 });

        Panel::SetAlignTopWithPanel(node0, true);
        Panel::SetAlignBottomWithPanel(node1, true);
        Panel::SetBelow(node2, node0);
        Panel::SetAbove(node2, node1);

        panelSize = graph.measure(availableSize);
        graph.arrange(finalRect);

        CHECK(panelSize.Width == finalRect.Width);
        CHECK(panelSize.Height == finalRect.Height);
        check_rect(graph.slots[0].measure, mr0);
        check_rect(graph.slots[0].arrange, ar0);
        check_rect(graph.slots[1].measure, mr1);
        check_rect(graph.slots[1].arrange, ar1);
        check_rect(graph.slots[2].measure, mr2);
        check_rect(graph.slots[2].arrange, ar2);
    }

    {
        const Rect finalRect{ 0, 0, 100, 350 };
        const Rect mr0{ 0, 0, 100, 350 };
        const Rect mr1{ 0, 0, 100, 350 };
        const Rect mr2{ 0, 100, 100, 50 };
        const Rect ar0{ 0, 0, 100, 100 };
        const Rect ar1{ 0, 150, 100, 200 };
        const Rect ar2{ 0, 100, 100, 50 };

        Scenario graph;
        Size panelSize{};

        auto node0 = graph.add({ 100, 100 });
        auto node1 = graph.add({ 100, 200 });
        auto node2 = graph.add({ 100, 50 });

        Panel::SetAlignTopWithPanel(node0, true);
        Panel::SetAlignBottomWithPanel(node1, true);
        Panel::SetBelow(node2, node0);
        Panel::SetAbove(node2, node1);

        panelSize = graph.measure(availableSize);
        graph.arrange(finalRect);

        CHECK(panelSize.Width == finalRect.Width);
        CHECK(panelSize.Height == finalRect.Height);
        check_rect(graph.slots[0].measure, mr0);
        check_rect(graph.slots[0].arrange, ar0);
        check_rect(graph.slots[1].measure, mr1);
        check_rect(graph.slots[1].arrange, ar1);
        check_rect(graph.slots[2].measure, mr2);
        check_rect(graph.slots[2].arrange, ar2);
    }
});

run(L"relative-panel-horizontal-multi-directional-leaf", [&]
{
    const Size availableSize{ 2000, 2000 };

    {
        const Rect finalRect{ 0, 0, 550, 100 };
        const Rect mr0{ 0, 0, 550, 100 };
        const Rect mr1{ 0, 0, 550, 100 };
        const Rect mr2{ 100, 0, 250, 100 };
        const Rect ar0{ 0, 0, 100, 100 };
        const Rect ar1{ 350, 0, 200, 100 };
        const Rect ar2{ 100, 0, 250, 100 };

        Scenario graph;
        Size panelSize{};

        auto node0 = graph.add({ 100, 100 });
        auto node1 = graph.add({ 200, 100 });
        auto node2 = graph.add({ 250, 100 });

        Panel::SetAlignLeftWithPanel(node0, true);
        Panel::SetAlignRightWithPanel(node1, true);
        Panel::SetRightOf(node2, node0);
        Panel::SetLeftOf(node2, node1);

        panelSize = graph.measure(availableSize);
        graph.arrange(finalRect);

        CHECK(panelSize.Width == finalRect.Width);
        CHECK(panelSize.Height == finalRect.Height);
        check_rect(graph.slots[0].measure, mr0);
        check_rect(graph.slots[0].arrange, ar0);
        check_rect(graph.slots[1].measure, mr1);
        check_rect(graph.slots[1].arrange, ar1);
        check_rect(graph.slots[2].measure, mr2);
        check_rect(graph.slots[2].arrange, ar2);
    }

    {
        const Rect finalRect{ 0, 0, 450, 100 };
        const Rect mr0{ 0, 0, 450, 100 };
        const Rect mr1{ 0, 0, 450, 100 };
        const Rect mr2{ 100, 0, 150, 100 };
        const Rect ar0{ 0, 0, 100, 100 };
        const Rect ar1{ 250, 0, 200, 100 };
        const Rect ar2{ 100, 0, 150, 100 };

        Scenario graph;
        Size panelSize{};

        auto node0 = graph.add({ 100, 100 });
        auto node1 = graph.add({ 200, 100 });
        auto node2 = graph.add({ 150, 100 });

        Panel::SetAlignLeftWithPanel(node0, true);
        Panel::SetAlignRightWithPanel(node1, true);
        Panel::SetRightOf(node2, node0);
        Panel::SetLeftOf(node2, node1);

        panelSize = graph.measure(availableSize);
        graph.arrange(finalRect);

        CHECK(panelSize.Width == finalRect.Width);
        CHECK(panelSize.Height == finalRect.Height);
        check_rect(graph.slots[0].measure, mr0);
        check_rect(graph.slots[0].arrange, ar0);
        check_rect(graph.slots[1].measure, mr1);
        check_rect(graph.slots[1].arrange, ar1);
        check_rect(graph.slots[2].measure, mr2);
        check_rect(graph.slots[2].arrange, ar2);
    }

    {
        const Rect finalRect{ 0, 0, 350, 100 };
        const Rect mr0{ 0, 0, 350, 100 };
        const Rect mr1{ 0, 0, 350, 100 };
        const Rect mr2{ 100, 0, 50, 100 };
        const Rect ar0{ 0, 0, 100, 100 };
        const Rect ar1{ 150, 0, 200, 100 };
        const Rect ar2{ 100, 0, 50, 100 };

        Scenario graph;
        Size panelSize{};

        auto node0 = graph.add({ 100, 100 });
        auto node1 = graph.add({ 200, 100 });
        auto node2 = graph.add({ 50, 100 });

        Panel::SetAlignLeftWithPanel(node0, true);
        Panel::SetAlignRightWithPanel(node1, true);
        Panel::SetRightOf(node2, node0);
        Panel::SetLeftOf(node2, node1);

        panelSize = graph.measure(availableSize);
        graph.arrange(finalRect);

        CHECK(panelSize.Width == finalRect.Width);
        CHECK(panelSize.Height == finalRect.Height);
        check_rect(graph.slots[0].measure, mr0);
        check_rect(graph.slots[0].arrange, ar0);
        check_rect(graph.slots[1].measure, mr1);
        check_rect(graph.slots[1].arrange, ar1);
        check_rect(graph.slots[2].measure, mr2);
        check_rect(graph.slots[2].arrange, ar2);
    }
});

run(L"relative-panel-above-vertically-centered-root", [&]
{
    const Size availableSize{ 2000, 2000 };

    Scenario graph;
    Size panelSize{};

    auto node0 = graph.add({ 100, 100 });
    auto node1 = graph.add({ 100, 200 });

    Panel::SetAlignVerticalCenterWithPanel(node0, true);
    Panel::SetAlignBottomWith(node1, node0);

    panelSize = graph.measure(availableSize);

    {
        const Rect finalRect{ 0, 0, 100, 300 };
        const Rect mr0{ 0, 0, 100, 300 };
        const Rect mr1{ 0, 0, 100, 200 };
        const Rect ar0{ 0, 100, 100, 100 };
        const Rect ar1{ 0, 0, 100, 200 };

        graph.arrange(finalRect);

        CHECK(panelSize.Width == finalRect.Width);
        CHECK(panelSize.Height == finalRect.Height);
        check_rect(graph.slots[0].measure, mr0);
        check_rect(graph.slots[0].arrange, ar0);
        check_rect(graph.slots[1].measure, mr1);
        check_rect(graph.slots[1].arrange, ar1);
    }

    {
        const Rect finalRect{ 0, 0, 100, 500 };
        const Rect mr0{ 0, 0, 100, 500 };
        const Rect mr1{ 0, 0, 100, 200 };
        const Rect ar0{ 0, 200, 100, 100 };
        const Rect ar1{ 0, 0, 100, 200 };

        Panel::SetAlignBottomWith(node1, nullptr);
        Panel::SetAbove(node1, node0);

        graph.arrange(finalRect);

        CHECK(panelSize.Width == finalRect.Width);
        CHECK(panelSize.Height == finalRect.Height);
        check_rect(graph.slots[0].measure, mr0);
        check_rect(graph.slots[0].arrange, ar0);
        check_rect(graph.slots[1].measure, mr1);
        check_rect(graph.slots[1].arrange, ar1);
    }
});

run(L"relative-panel-below-vertically-centered-root", [&]
{
    const Size availableSize{ 2000, 2000 };

    Scenario graph;
    Size panelSize{};

    auto node0 = graph.add({ 100, 100 });
    auto node1 = graph.add({ 100, 200 });

    Panel::SetAlignVerticalCenterWithPanel(node0, true);
    Panel::SetAlignTopWith(node1, node0);

    panelSize = graph.measure(availableSize);

    {
        const Rect finalRect{ 0, 0, 100, 300 };
        const Rect mr0{ 0, 0, 100, 300 };
        const Rect mr1{ 0, 100, 100, 200 };
        const Rect ar0{ 0, 100, 100, 100 };
        const Rect ar1{ 0, 100, 100, 200 };

        graph.arrange(finalRect);

        CHECK(panelSize.Width == finalRect.Width);
        CHECK(panelSize.Height == finalRect.Height);
        check_rect(graph.slots[0].measure, mr0);
        check_rect(graph.slots[0].arrange, ar0);
        check_rect(graph.slots[1].measure, mr1);
        check_rect(graph.slots[1].arrange, ar1);
    }

    {
        const Rect finalRect{ 0, 0, 100, 500 };
        const Rect mr0{ 0, 0, 100, 500 };
        const Rect mr1{ 0, 300, 100, 200 };
        const Rect ar0{ 0, 200, 100, 100 };
        const Rect ar1{ 0, 300, 100, 200 };

        Panel::SetAlignTopWith(node1, nullptr);
        Panel::SetBelow(node1, node0);

        graph.arrange(finalRect);

        CHECK(panelSize.Width == finalRect.Width);
        CHECK(panelSize.Height == finalRect.Height);
        check_rect(graph.slots[0].measure, mr0);
        check_rect(graph.slots[0].arrange, ar0);
        check_rect(graph.slots[1].measure, mr1);
        check_rect(graph.slots[1].arrange, ar1);
    }
});

run(L"relative-panel-left-of-horizontally-centered-root", [&]
{
    const Size availableSize{ 2000, 2000 };

    Scenario graph;
    Size panelSize{};

    auto node0 = graph.add({ 100, 100 });
    auto node1 = graph.add({ 200, 100 });

    Panel::SetAlignHorizontalCenterWithPanel(node0, true);
    Panel::SetAlignRightWith(node1, node0);

    panelSize = graph.measure(availableSize);

    {
        const Rect finalRect{ 0, 0, 300, 100 };
        const Rect mr0{ 0, 0, 300, 100 };
        const Rect mr1{ 0, 0, 200, 100 };
        const Rect ar0{ 100, 0, 100, 100 };
        const Rect ar1{ 0, 0, 200, 100 };

        graph.arrange(finalRect);

        CHECK(panelSize.Width == finalRect.Width);
        CHECK(panelSize.Height == finalRect.Height);
        check_rect(graph.slots[0].measure, mr0);
        check_rect(graph.slots[0].arrange, ar0);
        check_rect(graph.slots[1].measure, mr1);
        check_rect(graph.slots[1].arrange, ar1);
    }

    {
        const Rect finalRect{ 0, 0, 500, 100 };
        const Rect mr0{ 0, 0, 500, 100 };
        const Rect mr1{ 0, 0, 200, 100 };
        const Rect ar0{ 200, 0, 100, 100 };
        const Rect ar1{ 0, 0, 200, 100 };

        Panel::SetAlignRightWith(node1, nullptr);
        Panel::SetLeftOf(node1, node0);

        graph.arrange(finalRect);

        CHECK(panelSize.Width == finalRect.Width);
        CHECK(panelSize.Height == finalRect.Height);
        check_rect(graph.slots[0].measure, mr0);
        check_rect(graph.slots[0].arrange, ar0);
        check_rect(graph.slots[1].measure, mr1);
        check_rect(graph.slots[1].arrange, ar1);
    }
});

run(L"relative-panel-right-of-horizontally-centered-root", [&]
{
    const Size availableSize{ 2000, 2000 };

    Scenario graph;
    Size panelSize{};

    auto node0 = graph.add({ 100, 100 });
    auto node1 = graph.add({ 200, 100 });

    Panel::SetAlignHorizontalCenterWithPanel(node0, true);
    Panel::SetAlignLeftWith(node1, node0);

    panelSize = graph.measure(availableSize);

    {
        const Rect finalRect{ 0, 0, 300, 100 };
        const Rect mr0{ 0, 0, 300, 100 };
        const Rect mr1{ 100, 0, 200, 100 };
        const Rect ar0{ 100, 0, 100, 100 };
        const Rect ar1{ 100, 0, 200, 100 };

        graph.arrange(finalRect);

        CHECK(panelSize.Width == finalRect.Width);
        CHECK(panelSize.Height == finalRect.Height);
        check_rect(graph.slots[0].measure, mr0);
        check_rect(graph.slots[0].arrange, ar0);
        check_rect(graph.slots[1].measure, mr1);
        check_rect(graph.slots[1].arrange, ar1);
    }

    {
        const Rect finalRect{ 0, 0, 500, 100 };
        const Rect mr0{ 0, 0, 500, 100 };
        const Rect mr1{ 300, 0, 200, 100 };
        const Rect ar0{ 200, 0, 100, 100 };
        const Rect ar1{ 300, 0, 200, 100 };

        Panel::SetAlignLeftWith(node1, nullptr);
        Panel::SetRightOf(node1, node0);

        graph.arrange(finalRect);

        CHECK(panelSize.Width == finalRect.Width);
        CHECK(panelSize.Height == finalRect.Height);
        check_rect(graph.slots[0].measure, mr0);
        check_rect(graph.slots[0].arrange, ar0);
        check_rect(graph.slots[1].measure, mr1);
        check_rect(graph.slots[1].arrange, ar1);
    }
});

run(L"relative-panel-vertically-centered-chains", [&]
{
    const Size availableSize{ 2000, 2000 };
    {
        const Rect finalRect{ 0, 0, 200, 300 };
        const Rect mr0{ 0, 0, 200, 300 };
        const Rect mr1{ 0, 0, 200, 100 };
        const Rect mr2{ 100, 0, 100, 300 };
        const Rect ar0{ 0, 100, 100, 100 };
        const Rect ar1{ 0, 0, 100, 100 };
        const Rect ar2{ 100, 0, 100, 300 };

        Scenario graph;
        Size panelSize{};

        auto node0 = graph.add({ 100, 100 });
        auto node1 = graph.add({ 100, 100 });
        auto node2 = graph.add({ 100, 300 });

        Panel::SetAlignVerticalCenterWithPanel(node0, true);
        Panel::SetAbove(node1, node0);
        Panel::SetAlignTopWith(node2, node1);
        Panel::SetRightOf(node2, node1);

        panelSize = graph.measure(availableSize);
        graph.arrange(finalRect);

        CHECK(panelSize.Width == finalRect.Width);
        CHECK(panelSize.Height == finalRect.Height);
        check_rect(graph.slots[0].measure, mr0);
        check_rect(graph.slots[0].arrange, ar0);
        check_rect(graph.slots[1].measure, mr1);
        check_rect(graph.slots[1].arrange, ar1);
        check_rect(graph.slots[2].measure, mr2);
        check_rect(graph.slots[2].arrange, ar2);
    }

    {
        const Rect finalRect{ 0, 0, 200, 300 };
        const Rect mr0{ 0, 0, 200, 300 };
        const Rect mr1{ 0, 200, 200, 100 };
        const Rect mr2{ 100, 0, 100, 300 };
        const Rect ar0{ 0, 100, 100, 100 };
        const Rect ar1{ 0, 200, 100, 100 };
        const Rect ar2{ 100, 0, 100, 300 };

        Scenario graph;
        Size panelSize{};

        auto node0 = graph.add({ 100, 100 });
        auto node1 = graph.add({ 100, 100 });
        auto node2 = graph.add({ 100, 300 });

        Panel::SetAlignVerticalCenterWithPanel(node0, true);
        Panel::SetBelow(node1, node0);
        Panel::SetAlignBottomWith(node2, node1);
        Panel::SetRightOf(node2, node1);

        panelSize = graph.measure(availableSize);
        graph.arrange(finalRect);

        CHECK(panelSize.Width == finalRect.Width);
        CHECK(panelSize.Height == finalRect.Height);
        check_rect(graph.slots[0].measure, mr0);
        check_rect(graph.slots[0].arrange, ar0);
        check_rect(graph.slots[1].measure, mr1);
        check_rect(graph.slots[1].arrange, ar1);
        check_rect(graph.slots[2].measure, mr2);
        check_rect(graph.slots[2].arrange, ar2);
    }
});

run(L"relative-panel-horizontally-centered-chains", [&]
{
    const Size availableSize{ 2000, 2000 };
    {
        const Rect finalRect{ 0, 0, 300, 200 };
        const Rect mr0{ 0, 0, 300, 200 };
        const Rect mr1{ 0, 0, 100, 200 };
        const Rect mr2{ 0, 100, 300, 100 };
        const Rect ar0{ 100, 0, 100, 100 };
        const Rect ar1{ 0, 0, 100, 100 };
        const Rect ar2{ 0, 100, 300, 100 };

        Scenario graph;
        Size panelSize{};

        auto node0 = graph.add({ 100, 100 });
        auto node1 = graph.add({ 100, 100 });
        auto node2 = graph.add({ 300, 100 });

        Panel::SetAlignHorizontalCenterWithPanel(node0, true);
        Panel::SetLeftOf(node1, node0);
        Panel::SetAlignLeftWith(node2, node1);
        Panel::SetBelow(node2, node1);

        panelSize = graph.measure(availableSize);
        graph.arrange(finalRect);

        CHECK(panelSize.Width == finalRect.Width);
        CHECK(panelSize.Height == finalRect.Height);
        check_rect(graph.slots[0].measure, mr0);
        check_rect(graph.slots[0].arrange, ar0);
        check_rect(graph.slots[1].measure, mr1);
        check_rect(graph.slots[1].arrange, ar1);
        check_rect(graph.slots[2].measure, mr2);
        check_rect(graph.slots[2].arrange, ar2);
    }

    {
        const Rect finalRect{ 0, 0, 300, 200 };
        const Rect mr0{ 0, 0, 300, 200 };
        const Rect mr1{ 200, 0, 100, 200 };
        const Rect mr2{ 0, 100, 300, 100 };
        const Rect ar0{ 100, 0, 100, 100 };
        const Rect ar1{ 200, 0, 100, 100 };
        const Rect ar2{ 0, 100, 300, 100 };

        Scenario graph;
        Size panelSize{};

        auto node0 = graph.add({ 100, 100 });
        auto node1 = graph.add({ 100, 100 });
        auto node2 = graph.add({ 300, 100 });

        Panel::SetAlignHorizontalCenterWithPanel(node0, true);
        Panel::SetRightOf(node1, node0);
        Panel::SetAlignRightWith(node2, node1);
        Panel::SetBelow(node2, node1);

        panelSize = graph.measure(availableSize);
        graph.arrange(finalRect);

        CHECK(panelSize.Width == finalRect.Width);
        CHECK(panelSize.Height == finalRect.Height);
        check_rect(graph.slots[0].measure, mr0);
        check_rect(graph.slots[0].arrange, ar0);
        check_rect(graph.slots[1].measure, mr1);
        check_rect(graph.slots[1].arrange, ar1);
        check_rect(graph.slots[2].measure, mr2);
        check_rect(graph.slots[2].arrange, ar2);
    }
});

run(L"relative-panel-simultaneous-top-and-bottom-alignment", [&]
{
    const Size availableSize{ 2000, 2000 };

    {
        const Rect finalRect{ 0, 0, 200, 400 };
        const Rect mr0{ 0, 0, 200, 400 };
        const Rect mr1{ 0, 100, 200, 300 };
        const Rect mr2{ 100, 100, 100, 200 };
        const Rect mr3{ 100, 300, 100, 100 };
        const Rect ar0{ 0, 0, 100, 100 };
        const Rect ar1{ 0, 100, 100, 200 };
        const Rect ar2{ 100, 100, 100, 200 };
        const Rect ar3{ 100, 300, 100, 100 };

        Scenario graph;
        Size panelSize{};

        auto node0 = graph.add({ 100, 100 });
        auto node1 = graph.add({ 100, 200 });
        auto node2 = graph.add({ 100, 100 });
        auto node3 = graph.add({ 100, 100 });

        Panel::SetAlignTopWithPanel(node0, true);
        Panel::SetBelow(node1, node0);
        Panel::SetRightOf(node2, node1);
        Panel::SetAlignTopWith(node2, node1);
        Panel::SetAlignBottomWith(node2, node1);
        Panel::SetBelow(node3, node2);
        Panel::SetAlignLeftWith(node3, node2);

        panelSize = graph.measure(availableSize);
        graph.arrange(finalRect);

        CHECK(panelSize.Width == finalRect.Width);
        CHECK(panelSize.Height == finalRect.Height);
        check_rect(graph.slots[0].measure, mr0);
        check_rect(graph.slots[0].arrange, ar0);
        check_rect(graph.slots[1].measure, mr1);
        check_rect(graph.slots[1].arrange, ar1);
        check_rect(graph.slots[2].measure, mr2);
        check_rect(graph.slots[2].arrange, ar2);
        check_rect(graph.slots[3].measure, mr3);
        check_rect(graph.slots[3].arrange, ar3);
    }

    {
        const Rect finalRect{ 0, 0, 200, 400 };
        const Rect mr0{ 0, 0, 200, 400 };
        const Rect mr1{ 0, 0, 200, 300 };
        const Rect mr2{ 100, 100, 100, 200 };
        const Rect mr3{ 100, 0, 100, 100 };
        const Rect ar0{ 0, 300, 100, 100 };
        const Rect ar1{ 0, 100, 100, 200 };
        const Rect ar2{ 100, 100, 100, 200 };
        const Rect ar3{ 100, 0, 100, 100 };

        Scenario graph;
        Size panelSize{};

        auto node0 = graph.add({ 100, 100 });
        auto node1 = graph.add({ 100, 200 });
        auto node2 = graph.add({ 100, 100 });
        auto node3 = graph.add({ 100, 100 });

        Panel::SetAlignBottomWithPanel(node0, true);
        Panel::SetAbove(node1, node0);
        Panel::SetRightOf(node2, node1);
        Panel::SetAlignTopWith(node2, node1);
        Panel::SetAlignBottomWith(node2, node1);
        Panel::SetAbove(node3, node2);
        Panel::SetAlignLeftWith(node3, node2);

        panelSize = graph.measure(availableSize);
        graph.arrange(finalRect);

        CHECK(panelSize.Width == finalRect.Width);
        CHECK(panelSize.Height == finalRect.Height);
        check_rect(graph.slots[0].measure, mr0);
        check_rect(graph.slots[0].arrange, ar0);
        check_rect(graph.slots[1].measure, mr1);
        check_rect(graph.slots[1].arrange, ar1);
        check_rect(graph.slots[2].measure, mr2);
        check_rect(graph.slots[2].arrange, ar2);
        check_rect(graph.slots[3].measure, mr3);
        check_rect(graph.slots[3].arrange, ar3);
    }

    {
        const Rect finalRect{ 0, 0, 200, 400 };
        const Rect mr0{ 0, 0, 200, 400 };
        const Rect mr1{ 0, 100, 200, 300 };
        const Rect mr2{ 0, 200, 200, 200 };
        const Rect mr3{ 100, 100, 100, 200 };
        const Rect mr4{ 100, 300, 100, 100 };
        const Rect ar0{ 0, 0, 100, 100 };
        const Rect ar1{ 0, 100, 100, 100 };
        const Rect ar2{ 0, 200, 100, 100 };
        const Rect ar3{ 100, 100, 100, 200 };
        const Rect ar4{ 100, 300, 100, 100 };

        Scenario graph;
        Size panelSize{};

        auto node0 = graph.add({ 100, 100 });
        auto node1 = graph.add({ 100, 100 });
        auto node2 = graph.add({ 100, 100 });
        auto node3 = graph.add({ 100, 100 });
        auto node4 = graph.add({ 100, 100 });

        Panel::SetAlignTopWithPanel(node0, true);
        Panel::SetBelow(node1, node0);
        Panel::SetBelow(node2, node1);
        Panel::SetRightOf(node3, node1);
        Panel::SetAlignTopWith(node3, node1);
        Panel::SetAlignBottomWith(node3, node2);
        Panel::SetBelow(node4, node3);
        Panel::SetAlignLeftWith(node4, node3);

        panelSize = graph.measure(availableSize);
        graph.arrange(finalRect);

        CHECK(panelSize.Width == finalRect.Width);
        CHECK(panelSize.Height == finalRect.Height);
        check_rect(graph.slots[0].measure, mr0);
        check_rect(graph.slots[0].arrange, ar0);
        check_rect(graph.slots[1].measure, mr1);
        check_rect(graph.slots[1].arrange, ar1);
        check_rect(graph.slots[2].measure, mr2);
        check_rect(graph.slots[2].arrange, ar2);
        check_rect(graph.slots[3].measure, mr3);
        check_rect(graph.slots[3].arrange, ar3);
        check_rect(graph.slots[4].measure, mr4);
        check_rect(graph.slots[4].arrange, ar4);
    }
});

run(L"relative-panel-simultaneous-left-and-right-alignment", [&]
{
    const Size availableSize{ 2000, 2000 };
    {
        const Rect finalRect{ 0, 0, 400, 200 };
        const Rect mr0{ 0, 0, 400, 200 };
        const Rect mr1{ 100, 0, 300, 200 };
        const Rect mr2{ 100, 100, 200, 100 };
        const Rect mr3{ 300, 100, 100, 100 };
        const Rect ar0{ 0, 0, 100, 100 };
        const Rect ar1{ 100, 0, 200, 100 };
        const Rect ar2{ 100, 100, 200, 100 };
        const Rect ar3{ 300, 100, 100, 100 };

        Scenario graph;
        Size panelSize{};

        auto node0 = graph.add({ 100, 100 });
        auto node1 = graph.add({ 200, 100 });
        auto node2 = graph.add({ 100, 100 });
        auto node3 = graph.add({ 100, 100 });

        Panel::SetAlignLeftWithPanel(node0, true);
        Panel::SetRightOf(node1, node0);
        Panel::SetBelow(node2, node1);
        Panel::SetAlignLeftWith(node2, node1);
        Panel::SetAlignRightWith(node2, node1);
        Panel::SetRightOf(node3, node2);
        Panel::SetAlignTopWith(node3, node2);

        panelSize = graph.measure(availableSize);
        graph.arrange(finalRect);

        CHECK(panelSize.Width == finalRect.Width);
        CHECK(panelSize.Height == finalRect.Height);
        check_rect(graph.slots[0].measure, mr0);
        check_rect(graph.slots[0].arrange, ar0);
        check_rect(graph.slots[1].measure, mr1);
        check_rect(graph.slots[1].arrange, ar1);
        check_rect(graph.slots[2].measure, mr2);
        check_rect(graph.slots[2].arrange, ar2);
        check_rect(graph.slots[3].measure, mr3);
        check_rect(graph.slots[3].arrange, ar3);
    }

    {
        const Rect finalRect{ 0, 0, 400, 200 };
        const Rect mr0{ 0, 0, 400, 200 };
        const Rect mr1{ 0, 0, 300, 200 };
        const Rect mr2{ 100, 100, 200, 100 };
        const Rect mr3{ 0, 100, 100, 100 };
        const Rect ar0{ 300, 0, 100, 100 };
        const Rect ar1{ 100, 0, 200, 100 };
        const Rect ar2{ 100, 100, 200, 100 };
        const Rect ar3{ 0, 100, 100, 100 };

        Scenario graph;
        Size panelSize{};

        auto node0 = graph.add({ 100, 100 });
        auto node1 = graph.add({ 200, 100 });
        auto node2 = graph.add({ 100, 100 });
        auto node3 = graph.add({ 100, 100 });

        Panel::SetAlignRightWithPanel(node0, true);
        Panel::SetLeftOf(node1, node0);
        Panel::SetBelow(node2, node1);
        Panel::SetAlignLeftWith(node2, node1);
        Panel::SetAlignRightWith(node2, node1);
        Panel::SetLeftOf(node3, node2);
        Panel::SetAlignTopWith(node3, node2);

        panelSize = graph.measure(availableSize);
        graph.arrange(finalRect);

        CHECK(panelSize.Width == finalRect.Width);
        CHECK(panelSize.Height == finalRect.Height);
        check_rect(graph.slots[0].measure, mr0);
        check_rect(graph.slots[0].arrange, ar0);
        check_rect(graph.slots[1].measure, mr1);
        check_rect(graph.slots[1].arrange, ar1);
        check_rect(graph.slots[2].measure, mr2);
        check_rect(graph.slots[2].arrange, ar2);
        check_rect(graph.slots[3].measure, mr3);
        check_rect(graph.slots[3].arrange, ar3);
    }

    {
        const Rect finalRect{ 0, 0, 400, 200 };
        const Rect mr0{ 0, 0, 400, 200 };
        const Rect mr1{ 100, 0, 300, 200 };
        const Rect mr2{ 200, 0, 200, 200 };
        const Rect mr3{ 100, 100, 200, 100 };
        const Rect mr4{ 300, 100, 100, 100 };
        const Rect ar0{ 0, 0, 100, 100 };
        const Rect ar1{ 100, 0, 100, 100 };
        const Rect ar2{ 200, 0, 100, 100 };
        const Rect ar3{ 100, 100, 200, 100 };
        const Rect ar4{ 300, 100, 100, 100 };

        Scenario graph;
        Size panelSize{};

        auto node0 = graph.add({ 100, 100 });
        auto node1 = graph.add({ 100, 100 });
        auto node2 = graph.add({ 100, 100 });
        auto node3 = graph.add({ 100, 100 });
        auto node4 = graph.add({ 100, 100 });

        Panel::SetAlignLeftWithPanel(node0, true);
        Panel::SetRightOf(node1, node0);
        Panel::SetRightOf(node2, node1);
        Panel::SetBelow(node3, node1);
        Panel::SetAlignLeftWith(node3, node1);
        Panel::SetAlignRightWith(node3, node2);
        Panel::SetRightOf(node4, node3);
        Panel::SetAlignTopWith(node4, node3);

        panelSize = graph.measure(availableSize);
        graph.arrange(finalRect);

        CHECK(panelSize.Width == finalRect.Width);
        CHECK(panelSize.Height == finalRect.Height);
        check_rect(graph.slots[0].measure, mr0);
        check_rect(graph.slots[0].arrange, ar0);
        check_rect(graph.slots[1].measure, mr1);
        check_rect(graph.slots[1].arrange, ar1);
        check_rect(graph.slots[2].measure, mr2);
        check_rect(graph.slots[2].arrange, ar2);
        check_rect(graph.slots[3].measure, mr3);
        check_rect(graph.slots[3].arrange, ar3);
        check_rect(graph.slots[4].measure, mr4);
        check_rect(graph.slots[4].arrange, ar4);
    }
});

run(L"relative-panel-simultaneous-top-and-bottom-alignment-to-chains", [&]
{
    const Size availableSize{ 2000, 2000 };

    {
        const Rect finalRect{ 0, 0, 300, 600 };
        const Rect mr0{ 0, 0, 300, 600 };
        const Rect mr1{ 0, 100, 300, 500 };
        const Rect mr2{ 0, 0, 300, 600 };
        const Rect mr3{ 0, 0, 300, 500 };
        const Rect mr4{ 100, 100, 200, 200 };
        const Rect mr5{ 100, 0, 200, 500 };
        const Rect mr6{ 200, 100, 100, 400 };
        const Rect ar0{ 0, 0, 100, 100 };
        const Rect ar1{ 0, 100, 100, 100 };
        const Rect ar2{ 0, 500, 100, 100 };
        const Rect ar3{ 0, 400, 100, 100 };
        const Rect ar4{ 100, 100, 100, 200 };
        const Rect ar5{ 100, 300, 100, 200 };
        const Rect ar6{ 200, 100, 100, 400 };

        Scenario graph;
        Size panelSize{};

        auto node0 = graph.add({ 100, 100 });
        auto node1 = graph.add({ 100, 100 });
        auto node2 = graph.add({ 100, 100 });
        auto node3 = graph.add({ 100, 100 });
        auto node4 = graph.add({ 100, 200 });
        auto node5 = graph.add({ 100, 200 });
        auto node6 = graph.add({ 100, 400 });

        Panel::SetAlignTopWithPanel(node0, true);
        Panel::SetBelow(node1, node0);
        Panel::SetAlignBottomWithPanel(node2, true);
        Panel::SetAbove(node3, node2);
        Panel::SetAlignTopWith(node4, node1);
        Panel::SetRightOf(node4, node1);
        Panel::SetAbove(node4, node5);
        Panel::SetRightOf(node5, node3);
        Panel::SetAlignBottomWith(node5, node3);
        Panel::SetAlignTopWith(node6, node4);
        Panel::SetAlignBottomWith(node6, node5);
        Panel::SetRightOf(node6, node4);

        panelSize = graph.measure(availableSize);
        graph.arrange(finalRect);

        CHECK(panelSize.Width == finalRect.Width);
        CHECK(panelSize.Height == finalRect.Height);
        check_rect(graph.slots[0].measure, mr0);
        check_rect(graph.slots[0].arrange, ar0);
        check_rect(graph.slots[1].measure, mr1);
        check_rect(graph.slots[1].arrange, ar1);
        check_rect(graph.slots[2].measure, mr2);
        check_rect(graph.slots[2].arrange, ar2);
        check_rect(graph.slots[3].measure, mr3);
        check_rect(graph.slots[3].arrange, ar3);
        check_rect(graph.slots[4].measure, mr4);
        check_rect(graph.slots[4].arrange, ar4);
        check_rect(graph.slots[5].measure, mr5);
        check_rect(graph.slots[5].arrange, ar5);
        check_rect(graph.slots[6].measure, mr6);
        check_rect(graph.slots[6].arrange, ar6);
    }

    {
        const Rect finalRect{ 0, 0, 300, 600 };
        const Rect mr0{ 0, 0, 300, 600 };
        const Rect mr1{ 0, 100, 300, 500 };
        const Rect mr2{ 0, 0, 300, 600 };
        const Rect mr3{ 0, 0, 300, 500 };
        const Rect mr4{ 100, 100, 200, 400 };
        const Rect mr5{ 200, 100, 100, 400 };
        const Rect ar0{ 0, 0, 100, 100 };
        const Rect ar1{ 0, 100, 100, 100 };
        const Rect ar2{ 0, 500, 100, 100 };
        const Rect ar3{ 0, 400, 100, 100 };
        const Rect ar4{ 100, 100, 100, 400 };
        const Rect ar5{ 200, 100, 100, 400 };

        Scenario graph;
        Size panelSize{};

        auto node0 = graph.add({ 100, 100 });
        auto node1 = graph.add({ 100, 100 });
        auto node2 = graph.add({ 100, 100 });
        auto node3 = graph.add({ 100, 100 });
        auto node4 = graph.add({ 100, 400 });
        auto node5 = graph.add({ 100, 400 });

        Panel::SetAlignTopWithPanel(node0, true);
        Panel::SetBelow(node1, node0);
        Panel::SetAlignBottomWithPanel(node2, true);
        Panel::SetAbove(node3, node2);
        Panel::SetAlignTopWith(node4, node1);
        Panel::SetAlignBottomWith(node4, node3);
        Panel::SetRightOf(node4, node1);
        Panel::SetAlignTopWith(node5, node4);
        Panel::SetAlignBottomWith(node5, node4);
        Panel::SetRightOf(node5, node4);

        panelSize = graph.measure(availableSize);
        graph.arrange(finalRect);

        CHECK(panelSize.Width == finalRect.Width);
        CHECK(panelSize.Height == finalRect.Height);
        check_rect(graph.slots[0].measure, mr0);
        check_rect(graph.slots[0].arrange, ar0);
        check_rect(graph.slots[1].measure, mr1);
        check_rect(graph.slots[1].arrange, ar1);
        check_rect(graph.slots[2].measure, mr2);
        check_rect(graph.slots[2].arrange, ar2);
        check_rect(graph.slots[3].measure, mr3);
        check_rect(graph.slots[3].arrange, ar3);
        check_rect(graph.slots[4].measure, mr4);
        check_rect(graph.slots[4].arrange, ar4);
        check_rect(graph.slots[5].measure, mr5);
        check_rect(graph.slots[5].arrange, ar5);
    }
});

run(L"relative-panel-simultaneous-left-and-right-alignment-to-chains", [&]
{
    const Size availableSize{ 2000, 2000 };

    {
        const Rect finalRect{ 0, 0, 600, 300 };
        const Rect mr0{ 0, 0, 600, 300 };
        const Rect mr1{ 100, 0, 500, 300 };
        const Rect mr2{ 0, 0, 600, 300 };
        const Rect mr3{ 0, 0, 500, 300 };
        const Rect mr4{ 100, 100, 200, 200 };
        const Rect mr5{ 0, 100, 500, 200 };
        const Rect mr6{ 100, 200, 400, 100 };
        const Rect ar0{ 0, 0, 100, 100 };
        const Rect ar1{ 100, 0, 100, 100 };
        const Rect ar2{ 500, 0, 100, 100 };
        const Rect ar3{ 400, 0, 100, 100 };
        const Rect ar4{ 100, 100, 200, 100 };
        const Rect ar5{ 300, 100, 200, 100 };
        const Rect ar6{ 100, 200, 400, 100 };

        Scenario graph;
        Size panelSize{};

        auto node0 = graph.add({ 100, 100 });
        auto node1 = graph.add({ 100, 100 });
        auto node2 = graph.add({ 100, 100 });
        auto node3 = graph.add({ 100, 100 });
        auto node4 = graph.add({ 200, 100 });
        auto node5 = graph.add({ 200, 100 });
        auto node6 = graph.add({ 400, 100 });

        Panel::SetAlignLeftWithPanel(node0, true);
        Panel::SetRightOf(node1, node0);
        Panel::SetAlignRightWithPanel(node2, true);
        Panel::SetLeftOf(node3, node2);
        Panel::SetAlignLeftWith(node4, node1);
        Panel::SetBelow(node4, node1);
        Panel::SetLeftOf(node4, node5);
        Panel::SetBelow(node5, node3);
        Panel::SetAlignRightWith(node5, node3);
        Panel::SetAlignLeftWith(node6, node4);
        Panel::SetAlignRightWith(node6, node5);
        Panel::SetBelow(node6, node4);

        panelSize = graph.measure(availableSize);
        graph.arrange(finalRect);

        CHECK(panelSize.Width == finalRect.Width);
        CHECK(panelSize.Height == finalRect.Height);
        check_rect(graph.slots[0].measure, mr0);
        check_rect(graph.slots[0].arrange, ar0);
        check_rect(graph.slots[1].measure, mr1);
        check_rect(graph.slots[1].arrange, ar1);
        check_rect(graph.slots[2].measure, mr2);
        check_rect(graph.slots[2].arrange, ar2);
        check_rect(graph.slots[3].measure, mr3);
        check_rect(graph.slots[3].arrange, ar3);
        check_rect(graph.slots[4].measure, mr4);
        check_rect(graph.slots[4].arrange, ar4);
        check_rect(graph.slots[5].measure, mr5);
        check_rect(graph.slots[5].arrange, ar5);
        check_rect(graph.slots[6].measure, mr6);
        check_rect(graph.slots[6].arrange, ar6);
    }

    {
        const Rect finalRect{ 0, 0, 600, 300 };
        const Rect mr0{ 0, 0, 600, 300 };
        const Rect mr1{ 100, 0, 500, 300 };
        const Rect mr2{ 0, 0, 600, 300 };
        const Rect mr3{ 0, 0, 500, 300 };
        const Rect mr4{ 100, 100, 400, 200 };
        const Rect mr5{ 100, 200, 400, 100 };
        const Rect ar0{ 0, 0, 100, 100 };
        const Rect ar1{ 100, 0, 100, 100 };
        const Rect ar2{ 500, 0, 100, 100 };
        const Rect ar3{ 400, 0, 100, 100 };
        const Rect ar4{ 100, 100, 400, 100 };
        const Rect ar5{ 100, 200, 400, 100 };

        Scenario graph;
        Size panelSize{};

        auto node0 = graph.add({ 100, 100 });
        auto node1 = graph.add({ 100, 100 });
        auto node2 = graph.add({ 100, 100 });
        auto node3 = graph.add({ 100, 100 });
        auto node4 = graph.add({ 400, 100 });
        auto node5 = graph.add({ 400, 100 });

        Panel::SetAlignLeftWithPanel(node0, true);
        Panel::SetRightOf(node1, node0);
        Panel::SetAlignRightWithPanel(node2, true);
        Panel::SetLeftOf(node3, node2);
        Panel::SetAlignLeftWith(node4, node1);
        Panel::SetAlignRightWith(node4, node3);
        Panel::SetBelow(node4, node1);
        Panel::SetAlignLeftWith(node5, node4);
        Panel::SetAlignRightWith(node5, node4);
        Panel::SetBelow(node5, node4);

        panelSize = graph.measure(availableSize);
        graph.arrange(finalRect);

        CHECK(panelSize.Width == finalRect.Width);
        CHECK(panelSize.Height == finalRect.Height);
        check_rect(graph.slots[0].measure, mr0);
        check_rect(graph.slots[0].arrange, ar0);
        check_rect(graph.slots[1].measure, mr1);
        check_rect(graph.slots[1].arrange, ar1);
        check_rect(graph.slots[2].measure, mr2);
        check_rect(graph.slots[2].arrange, ar2);
        check_rect(graph.slots[3].measure, mr3);
        check_rect(graph.slots[3].arrange, ar3);
        check_rect(graph.slots[4].measure, mr4);
        check_rect(graph.slots[4].arrange, ar4);
        check_rect(graph.slots[5].measure, mr5);
        check_rect(graph.slots[5].arrange, ar5);
    }
});

run(L"relative-panel-chain-with-horizontally-centered-siblings", [&]
{
    const Size availableSize{ 2000, 2000 };

    Scenario graph;
    Size panelSize{};

    auto node0 = graph.add({ 200, 100 });
    auto node1 = graph.add({ 200, 100 });
    auto node2 = graph.add({ 300, 100 });
    auto node3 = graph.add({ 100, 100 });

    Panel::SetAlignTopWithPanel(node0, true);
    Panel::SetAlignLeftWithPanel(node0, true);
    Panel::SetRightOf(node1, node0);
    Panel::SetBelow(node2, node1);
    Panel::SetAlignHorizontalCenterWith(node2, node1);
    Panel::SetLeftOf(node3, node2);
    Panel::SetAlignTopWith(node3, node2);

    {
        const Rect finalRect{ 0, 0, 450, 200 };
        const Rect mr0{ 0, 0, 450, 200 };
        const Rect mr1{ 200, 0, 250, 200 };
        const Rect mr2{ 150, 100, 300, 100 };
        const Rect mr3{ 0, 100, 150, 100 };
        const Rect ar0{ 0, 0, 200, 100 };
        const Rect ar1{ 200, 0, 200, 100 };
        const Rect ar2{ 150, 100, 300, 100 };
        const Rect ar3{ 50, 100, 100, 100 };

        panelSize = graph.measure(availableSize);
        graph.arrange(finalRect);

        CHECK(panelSize.Width == finalRect.Width);
        CHECK(panelSize.Height == finalRect.Height);
        check_rect(graph.slots[0].measure, mr0);
        check_rect(graph.slots[0].arrange, ar0);
        check_rect(graph.slots[1].measure, mr1);
        check_rect(graph.slots[1].arrange, ar1);
        check_rect(graph.slots[2].measure, mr2);
        check_rect(graph.slots[2].arrange, ar2);
        check_rect(graph.slots[3].measure, mr3);
        check_rect(graph.slots[3].arrange, ar3);
    }

    {
        const Rect finalRect{ 0, 0, 550, 200 };
        const Rect mr0{ 0, 0, 550, 200 };
        const Rect mr1{ 200, 0, 350, 200 };
        const Rect mr2{ 50, 100, 500, 100 };
        const Rect mr3{ 450, 100, 100, 100 };
        const Rect ar0{ 0, 0, 200, 100 };
        const Rect ar1{ 200, 0, 200, 100 };
        const Rect ar2{ 150, 100, 300, 100 };
        const Rect ar3{ 450, 100, 100, 100 };

        Panel::SetLeftOf(node3, nullptr);
        Panel::SetRightOf(node3, node2);

        panelSize = graph.measure(availableSize);
        graph.arrange(finalRect);

        CHECK(panelSize.Width == finalRect.Width);
        CHECK(panelSize.Height == finalRect.Height);
        check_rect(graph.slots[0].measure, mr0);
        check_rect(graph.slots[0].arrange, ar0);
        check_rect(graph.slots[1].measure, mr1);
        check_rect(graph.slots[1].arrange, ar1);
        check_rect(graph.slots[2].measure, mr2);
        check_rect(graph.slots[2].arrange, ar2);
        check_rect(graph.slots[3].measure, mr3);
        check_rect(graph.slots[3].arrange, ar3);
    }
});

run(L"relative-panel-chain-with-vertically-centered-siblings", [&]
{
    const Size availableSize{ 2000, 2000 };

    Scenario graph;
    Size panelSize{};

    auto node0 = graph.add({ 100, 200 });
    auto node1 = graph.add({ 100, 200 });
    auto node2 = graph.add({ 100, 300 });
    auto node3 = graph.add({ 100, 100 });

    Panel::SetAlignTopWithPanel(node0, true);
    Panel::SetAlignLeftWithPanel(node0, true);
    Panel::SetBelow(node1, node0);
    Panel::SetRightOf(node2, node1);
    Panel::SetAlignVerticalCenterWith(node2, node1);
    Panel::SetAbove(node3, node2);
    Panel::SetAlignLeftWith(node3, node2);

    {
        const Rect finalRect{ 0, 0, 200, 450 };
        const Rect mr0{ 0, 0, 200, 450 };
        const Rect mr1{ 0, 200, 200, 250 };
        const Rect mr2{ 100, 150, 100, 300 };
        const Rect mr3{ 100, 0, 100, 150 };
        const Rect ar0{ 0, 0, 100, 200 };
        const Rect ar1{ 0, 200, 100, 200 };
        const Rect ar2{ 100, 150, 100, 300 };
        const Rect ar3{ 100, 50, 100, 100 };

        panelSize = graph.measure(availableSize);
        graph.arrange(finalRect);

        CHECK(panelSize.Width == finalRect.Width);
        CHECK(panelSize.Height == finalRect.Height);
        check_rect(graph.slots[0].measure, mr0);
        check_rect(graph.slots[0].arrange, ar0);
        check_rect(graph.slots[1].measure, mr1);
        check_rect(graph.slots[1].arrange, ar1);
        check_rect(graph.slots[2].measure, mr2);
        check_rect(graph.slots[2].arrange, ar2);
        check_rect(graph.slots[3].measure, mr3);
        check_rect(graph.slots[3].arrange, ar3);
    }

    {
        const Rect finalRect{ 0, 0, 200, 550 };
        const Rect mr0{ 0, 0, 200, 550 };
        const Rect mr1{ 0, 200, 200, 350 };
        const Rect mr2{ 100, 50, 100, 500 };
        const Rect mr3{ 100, 450, 100, 100 };
        const Rect ar0{ 0, 0, 100, 200 };
        const Rect ar1{ 0, 200, 100, 200 };
        const Rect ar2{ 100, 150, 100, 300 };
        const Rect ar3{ 100, 450, 100, 100 };

        Panel::SetAbove(node3, nullptr);
        Panel::SetBelow(node3, node2);

        panelSize = graph.measure(availableSize);
        graph.arrange(finalRect);

        CHECK(panelSize.Width == finalRect.Width);
        CHECK(panelSize.Height == finalRect.Height);
        check_rect(graph.slots[0].measure, mr0);
        check_rect(graph.slots[0].arrange, ar0);
        check_rect(graph.slots[1].measure, mr1);
        check_rect(graph.slots[1].arrange, ar1);
        check_rect(graph.slots[2].measure, mr2);
        check_rect(graph.slots[2].arrange, ar2);
        check_rect(graph.slots[3].measure, mr3);
        check_rect(graph.slots[3].arrange, ar3);
    }
});

run(L"relative-panel-physically-impossible-definitions", [&]
{
    const Size availableSize{ 2000, 2000 };
    const Rect finalRect{ 0, 0, 200, 100 };

    Scenario graph;

    auto node0 = graph.add({ 100, 100 });
    auto node1 = graph.add({ 100, 100 });

    Panel::SetAlignTopWithPanel(node0, true);
    Panel::SetRightOf(node1, node0);
    Panel::SetLeftOf(node1, node0);
    Panel::SetAbove(node1, node0);
    Panel::SetBelow(node1, node0);

    graph.measure(availableSize);
    graph.arrange(finalRect);

    CHECK(graph.slots[1].measure.Width < 0);
    CHECK(graph.slots[1].arrange.Width < 0);
    CHECK(graph.slots[1].measure.Height < 0);
    CHECK(graph.slots[1].arrange.Height < 0);
});
