// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

using System;
using System.ComponentModel;
using System.Runtime.CompilerServices;
using System.Runtime.InteropServices;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;
using Microsoft.UI.Xaml.Data;
#if CSWINRT2
using WinRT;
#else
using WindowsRuntime.InteropServices;
#endif

[assembly: System.Runtime.Versioning.SupportedOSPlatform("windows")]

internal static unsafe partial class LifetimeTests
{
    private const string Host = "WinUI.TestHost";
    [DllImport(Host)] private static extern int Factory(char* name, Guid* iid, void** value);
    [DllImport(Host)] private static extern void* NativeButton();
    [DllImport(Host)] private static extern int Hold(void* value);
    [DllImport(Host)] private static extern void Drain();
    [DllImport(Host)] private static extern void Close();

    private sealed partial class Derived : Button {}
    private sealed class Handler { public object Owner; }
    private static Button root;

    private sealed partial class Number : ICustomPropertyProvider, INotifyPropertyChanged
    {
        private sealed partial class Accessor : ICustomProperty
        {
            public string Name => nameof(Value);
            public Type Type => typeof(double);
            public bool CanRead => true;
            public bool CanWrite => true;
            public object GetValue(object target) => ((Number)target).Value;
            public void SetValue(object target, object value) => ((Number)target).Value = (double)value;
            public object GetIndexedValue(object target, object index) => throw new NotSupportedException();
            public void SetIndexedValue(object target, object value, object index) => throw new NotSupportedException();
        }

        private double value;
        public double Value
        {
            get => value;
            set
            {
                if (this.value == value) return;
                this.value = value;
                PropertyChanged?.Invoke(this, new PropertyChangedEventArgs(nameof(Value)));
            }
        }

        public event PropertyChangedEventHandler PropertyChanged;
        public int Subscribers => PropertyChanged?.GetInvocationList().Length ?? 0;
        public Type Type => typeof(Number);
        public string GetStringRepresentation() => nameof(Number);
        public ICustomProperty GetCustomProperty(string name) => name == nameof(Value) ? new Accessor() : null;
        public ICustomProperty GetIndexedProperty(string name, Type type) => null;
    }

    [MethodImpl(MethodImplOptions.NoInlining)]
    private static void Bind()
    {
        var first = new Number { Value = 20 };
        var second = new Number { Value = 34 };
        var target = new Border { DataContext = first };
        target.SetBinding(FrameworkElement.WidthProperty, new Binding
        {
            Mode = BindingMode.TwoWay,
            Path = new PropertyPath(nameof(Number.Value)),
            FallbackValue = 17d
        });
        if (target.Width != 20 || first.Subscribers != 1) throw new InvalidOperationException("Read CLR property");
        first.Value = 28;
        if (target.Width != 28 || first.Subscribers != 1) throw new InvalidOperationException("Observe CLR property");
        target.Width = 31;
        if (first.Value != 31) throw new InvalidOperationException("Write CLR property");
        target.DataContext = null;
        if (target.Width != 17 || first.Subscribers != 0) throw new InvalidOperationException("Detach CLR property");
        target.DataContext = second;
        first.Value = 45;
        if (target.Width != 34 || second.Subscribers != 1) throw new InvalidOperationException("Rebind CLR property");
        target.ClearValue(FrameworkElement.WidthProperty);
        if (second.Subscribers != 0) throw new InvalidOperationException("Clear CLR binding");
        target.DataContext = null;
    }

    private static Button FromNative()
    {
        var ptr = NativeButton();
#if CSWINRT2
        try { return (Button)MarshalInspectable<object>.FromAbi((IntPtr)ptr); }
        finally { Marshal.Release((IntPtr)ptr); }
#else
        try { return (Button)WindowsRuntimeMarshal.ConvertToManaged(ptr); }
        finally { WindowsRuntimeMarshal.Free(ptr); }
#endif
    }

    [MethodImpl(MethodImplOptions.NoInlining)]
    private static WeakReference[] Create(string mode)
    {
        Button button = mode switch
        {
            "native" => FromNative(),
            "derived" => new Derived(),
            "managed" => new Button(),
            _ => throw new ArgumentOutOfRangeException(nameof(mode))
        };
        root = button;
        var handler = new Handler { Owner = button };
        button.Content = handler;
        if (!ReferenceEquals(button.Content, handler)) throw new Exception("Content identity changed.");
#if CSWINRT2
        var ptr = MarshalInspectable<object>.FromManaged(button);
        try { Marshal.ThrowExceptionForHR(Hold((void*)ptr)); }
        finally { MarshalInspectable<object>.DisposeAbi(ptr); }
#else
        var ptr = WindowsRuntimeMarshal.ConvertToUnmanaged(button);
        try { Marshal.ThrowExceptionForHR(Hold(ptr)); }
        finally { WindowsRuntimeMarshal.Free(ptr); }
#endif
        return new[] { new WeakReference(button), new WeakReference(handler) };
    }

    [MethodImpl(MethodImplOptions.NoInlining)]
    private static void Check(WeakReference[] references, bool expected)
    {
        for (int i = 0; i < 8; i++)
        {
            GC.Collect(2, GCCollectionMode.Forced, true, true);
            GC.WaitForPendingFinalizers();
            Drain();
        }
        Console.WriteLine($"button={references[0].IsAlive}, handler={references[1].IsAlive}");
        foreach (var reference in references)
            if (reference.IsAlive != expected) throw new Exception("Unexpected reachability");
    }

    [STAThread]
    public static int Main(string[] args)
    {
#if CSWINRT2
        ActivationFactory.ActivationHandler = (name, iid) =>
        {
            void* result = null;
            fixed (char* text = name) Marshal.ThrowExceptionForHR(Factory(text, &iid, &result));
            return (IntPtr)result;
        };
#else
        WindowsRuntimeActivationFactory.SetWindowsRuntimeActivationHandler((string name, in Guid iid, out void* p) =>
        {
            var local = iid;
            void* result = null;
            int hr;
            fixed (char* text = name) hr = Factory(text, &local, &result);
            p = result;
            return hr;
        });
#endif

        Bind();
        var objects = Create(args[0]);
        Check(objects, true);
        if (args[1] == "managed") Marshal.ThrowExceptionForHR(Hold(null));
        else root = null;
        Check(objects, true);
        root = null;
        Marshal.ThrowExceptionForHR(Hold(null));
        Check(objects, false);
        Close();
        return 0;
    }
}
