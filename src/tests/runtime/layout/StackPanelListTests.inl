// Copyright (c) Microsoft Corporation. Licensed under the MIT License.

    namespace stack_collections = winrt::Windows::Foundation::Collections;

    struct StackIncrementalSource :
        winrt::observable_vector_base<StackIncrementalSource, Object>,
        winrt::implements<StackIncrementalSource, stack_collections::IObservableVector<Object>,
            stack_collections::IVector<Object>, stack_collections::IVectorView<Object>,
            stack_collections::IIterable<Object>, ui::Data::ISupportIncrementalLoading>
    {
        explicit StackIncrementalSource(unsigned count)
        {
            items.reserve(count);
            for (unsigned index = 0; index < count; ++index) items.push_back(box_value(index));
        }

        auto const& get_container() const noexcept { return items; }
        void SetAt(uint32_t, Object const&) { throw hresult_not_implemented(); }
        void InsertAt(uint32_t, Object const&) { throw hresult_not_implemented(); }
        void RemoveAt(uint32_t) { throw hresult_not_implemented(); }
        void Append(Object const&) { throw hresult_not_implemented(); }
        void RemoveAtEnd() { throw hresult_not_implemented(); }
        void Clear() { throw hresult_not_implemented(); }
        void ReplaceAll(array_view<Object const>) { throw hresult_not_implemented(); }

        bool HasMoreItems() const noexcept { return requests.empty(); }

        Windows::Foundation::IAsyncOperation<ui::Data::LoadMoreItemsResult> LoadMoreItemsAsync(uint32_t count)
        {
            auto lifetime = get_strong();
            requests.push_back(count);
            struct NextDispatch
            {
                bool await_ready() const noexcept { return false; }
                void await_suspend(std::coroutine_handle<> continuation) const
                {
                    auto queue = winrt::Microsoft::UI::Dispatching::DispatcherQueue::GetForCurrentThread();
                    CHECK(queue && queue.TryEnqueue([continuation] { continuation.resume(); }));
                }
                void await_resume() const noexcept {}
            };
            co_await NextDispatch{};
            completed = true;
            co_return ui::Data::LoadMoreItemsResult{};
        }

        std::vector<uint32_t> requests;
        bool completed{};

    private:
        std::vector<Object> items;
    };

    void pump_stack_events_until(auto ready)
    {
        auto deadline = GetTickCount64() + 5000;
        while (!ready() && GetTickCount64() < deadline)
        {
            MsgWaitForMultipleObjectsEx(0, nullptr, 10, QS_ALLINPUT, MWMO_INPUTAVAILABLE);
            MSG message{};
            while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE))
            {
                TranslateMessage(&message);
                DispatchMessageW(&message);
            }
        }
        CHECK(ready());
    }

    controls::ListView stack_list_fixture(bool vertical, bool edgeTrigger, double itemExtent)
    {
        std::wstring markup = LR"(<ListView xmlns="http://schemas.microsoft.com/winfx/2006/xaml/presentation"
            DataFetchSize="2" IncrementalLoadingThreshold="1")";
        markup += vertical ? L" Width='400' Height='200'" : L" Width='200' Height='400'";
        markup += edgeTrigger ? L" IncrementalLoadingTrigger='Edge'" : L" IncrementalLoadingTrigger='None'";
        if (!vertical)
            markup += LR"( ScrollViewer.HorizontalScrollMode="Enabled" ScrollViewer.HorizontalScrollBarVisibility="Auto"
                ScrollViewer.VerticalScrollMode="Disabled" ScrollViewer.VerticalScrollBarVisibility="Disabled")";
        markup += LR"(>
            <ListView.ItemContainerTransitions><TransitionCollection /></ListView.ItemContainerTransitions>
            <ListView.ItemsPanel><ItemsPanelTemplate><StackPanel Orientation=")";
        markup += vertical ? L"Vertical" : L"Horizontal";
        markup += LR"(" /></ItemsPanelTemplate></ListView.ItemsPanel>
            <ListView.ItemContainerStyle><Style TargetType="ListViewItem">
                <Setter Property="MinWidth" Value="0" />
                <Setter Property="MinHeight" Value="0" />
                <Setter Property="Padding" Value="0" />
                <Setter Property="Margin" Value="0" />
                <Setter Property="UseLayoutRounding" Value="False" />
                <Setter Property=")";
        markup += vertical ? L"Height" : L"Width";
        markup += L"\" Value='" + std::to_wstring(itemExtent) + L"' /></Style></ListView.ItemContainerStyle></ListView>";
        return ui::Markup::XamlReader::Load(hstring(markup)).as<controls::ListView>();
    }

    controls::ScrollViewer verify_stack_list_items(controls::ListView const& list, bool vertical,
        unsigned count, double itemExtent)
    {
        CHECK(list.ItemsPanelRoot().try_as<controls::StackPanel>());
        for (unsigned index = 0; index < count; ++index)
        {
            auto container = list.ContainerFromIndex(index).as<ui::UIElement>();
            auto size = container.DesiredSize();
            CHECK((vertical ? size.Height : size.Width) == itemExtent);
        }

        auto viewer = find_control_visual_child<controls::ScrollViewer>(list);
        CHECK(viewer && viewer.Name() == L"ScrollViewer");
        CHECK((vertical ? viewer.ViewportHeight() : viewer.ViewportWidth()) == 200);
        CHECK((vertical ? viewer.ViewportWidth() : viewer.ViewportHeight()) > 200);
        return viewer;
    }

    void verify_stack_list_explicit_load(bool vertical, double itemExtent, uint32_t expected)
    {
        auto list = stack_list_fixture(vertical, false, itemExtent);
        auto source = make_self<StackIncrementalSource>(40);
        Host host({ 400, 400 });
        list.ItemsSource(source.as<Object>());
        host.content(list);
        host.render();

        verify_stack_list_items(list, vertical, 40, itemExtent);
        CHECK(source->requests.empty());
        auto operation = list.LoadMoreItemsAsync();
        CHECK(operation && source->requests == std::vector<uint32_t>{ expected });
        pump_stack_events_until([&] { return operation.Status() != Windows::Foundation::AsyncStatus::Started; });
        CHECK(operation.GetResults().Count == 0 && source->completed);
    }

    void verify_stack_list_edge_load(bool vertical, unsigned itemCount)
    {
        constexpr double itemExtent = 50;
        auto list = stack_list_fixture(vertical, true, itemExtent);
        auto source = make_self<StackIncrementalSource>(itemCount);
        Host host({ 400, 400 });
        list.ItemsSource(source.as<Object>());
        host.content(list);
        host.render();
        auto viewer = verify_stack_list_items(list, vertical, itemCount, itemExtent);

        auto scrollable = vertical ? viewer.ScrollableHeight() : viewer.ScrollableWidth();
        auto viewport = vertical ? viewer.ViewportHeight() : viewer.ViewportWidth();
        auto itemsPerPage = unsigned(viewport / itemExtent);
        auto thresholdIndex = itemCount - 2 * itemsPerPage;
        auto threshold = thresholdIndex * itemExtent - viewport;
        CHECK(scrollable > 4 * viewport && threshold > 2 * itemExtent && threshold < scrollable);
        CHECK(source->requests.empty());

        auto scroll = [&](double offset)
        {
            bool settled = false;
            auto token = viewer.ViewChanged(auto_revoke, [&](auto const&, auto const& args)
            {
                if (!args.IsIntermediate()) settled = true;
            });
            bool accepted = vertical ? viewer.ChangeView(nullptr, offset, nullptr, true)
                                     : viewer.ChangeView(offset, nullptr, nullptr, true);
            CHECK(accepted);
            pump_stack_events_until([&] { return settled; });
            host.render();
            CHECK((vertical ? viewer.VerticalOffset() : viewer.HorizontalOffset()) == offset);
        };
        scroll(itemExtent);
        CHECK(source->requests.empty());
        scroll(threshold - itemExtent / 2);
        CHECK(source->requests.empty());
        scroll(threshold);
        CHECK(source->requests == std::vector<uint32_t>{ 8 });
        pump_stack_events_until([&] { return source->completed; });
        scroll(scrollable);
        CHECK(source->requests == std::vector<uint32_t>{ 8 });
    }

    void verify_stack_list_reorder()
    {
        auto root = ui::Markup::XamlReader::Load(LR"(
            <Grid xmlns="http://schemas.microsoft.com/winfx/2006/xaml/presentation"
                  xmlns:x="http://schemas.microsoft.com/winfx/2006/xaml">
                <ListView x:Name="listView" Width="300" Height="200" CanReorderItems="True" AllowDrop="True">
                    <ListView.ItemsPanel><ItemsPanelTemplate><StackPanel /></ItemsPanelTemplate></ListView.ItemsPanel>
                </ListView>
            </Grid>)").as<controls::Grid>();
        auto list = root.FindName(L"listView").as<controls::ListView>();
        for (int index = 0; index < 10; ++index) list.Items().Append(box_value(index));
        Host host({ 400, 400 });
        host.content(root);
        host.render();
        CHECK(list.ItemsPanelRoot().try_as<controls::StackPanel>());
        list.SelectedIndex(0);
        auto first = list.ContainerFromIndex(0).as<ui::FrameworkElement>();
        host.render();

        auto center = first.TransformToVisual(root).TransformPoint({
            float(first.ActualWidth() / 2), float(first.ActualHeight() / 2) });
        using Action = PointerAction;
        using Device = input::PointerDeviceType;
        auto contact = [&](Action action, float distance)
        {
            auto point = pointer_point(1, Device::Touch, { center.X, center.Y + distance },
                action == Action::Down || action == Action::Move, action);
            host.pointer(action, { point });
        };
        contact(Action::Down, 0);
        auto heldUntil = GetTickCount64() + 1000;
        pump_stack_events_until([&] { return GetTickCount64() >= heldUntil; });
        for (float distance = 10; distance <= 100; distance += 10)
            contact(Action::Move, distance);
        contact(Action::Up, 100);
        host.render();
        CHECK(list.SelectedIndex() > 0);
        CHECK(unbox_value<int>(list.Items().GetAt(list.SelectedIndex())) == 0);
    }

    void stack_panel_list_tests(auto const& run)
    {
        run(L"stack-panel-load-more-vertical", []
        {
            verify_stack_list_explicit_load(true, 50, 8);
            verify_stack_list_explicit_load(true, 1, 1);
        });
        run(L"stack-panel-load-more-horizontal", []
        {
            verify_stack_list_explicit_load(false, 50, 8);
            verify_stack_list_explicit_load(false, 1, 1);
        });
        run(L"stack-panel-edge-load-vertical", []
        {
            verify_stack_list_edge_load(true, 32);
            verify_stack_list_edge_load(true, 30);
        });
        run(L"stack-panel-edge-load-horizontal", []
        {
            verify_stack_list_edge_load(false, 32);
            verify_stack_list_edge_load(false, 30);
        });
        run(L"stack-panel-list-reorder", verify_stack_list_reorder);
    }
