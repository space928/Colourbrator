using ColourbratorDesktop.MagicQ;
using ColourbratorDesktop.Models;
using CommunityToolkit.Mvvm.ComponentModel;
using CommunityToolkit.Mvvm.Input;
using System;
using System.Collections.Generic;
using System.Collections.ObjectModel;
using System.Diagnostics;
using System.Reflection;
using System.Runtime.CompilerServices;
using System.Text;
using System.Text.Json;
using System.Windows.Data;
using System.Windows.Media;
using System.Windows.Threading;

namespace ColourbratorDesktop.ViewModels;

public partial class MainViewModel : ObservableObject
{
    [ObservableProperty] private string statusText = "Ready";
    [ObservableProperty] private SolidColorBrush statusTextColour = StatusInfoBrush;
    [ObservableProperty] public partial string ConnectionColourbrator { get; set; } = "Disconnected";
    [ObservableProperty] public partial string ConnectionMagicQ { get; set; } = "Disconnected";

    public string VersionString
    {
        get
        {
            var assembly = Assembly.GetAssembly(typeof(MainViewModel));
            if (assembly == null)
                return string.Empty;
            if (string.IsNullOrEmpty(assembly.Location))
                return $"Version {assembly.GetName().Version}";
            var versionInfo = FileVersionInfo.GetVersionInfo(assembly.Location);
            return $"Version {versionInfo.ProductVersion}";
        }
    }
    public string CopyrightString
    {
        get
        {
            var assembly = Assembly.GetAssembly(typeof(MainViewModel));
            if (assembly == null)
                return string.Empty;
            if (string.IsNullOrEmpty(assembly.Location))
                return $"Copyright Thomas Mathieson";
            var versionInfo = FileVersionInfo.GetVersionInfo(assembly.Location);
            return $"Copyright {versionInfo.LegalCopyright}";
        }
    }
    public string Clock => $"{DateTime.Now:HH:mm:ss}";

    private readonly DispatcherTimer fastUpdateTimer;
    private readonly DispatcherTimer slowUpdateTimer;
    private readonly Dispatcher dispatcher;
    private readonly MagicQDriver magicQ;
    private readonly ColourbratorDriver colourbrator;

    public static ObservableCollection<string> LogList => logList;
    private static readonly object logListLock = new();
    private static readonly ObservableCollection<string> logList = [];
    private static readonly SolidColorBrush StatusInfoBrush = new(Color.FromArgb(255, 220, 220, 220));
    private static readonly SolidColorBrush StatusWarningBrush = new(Color.FromArgb(255, 200, 220, 50));
    private static readonly SolidColorBrush StatusErrorBrush = new(Color.FromArgb(255, 220, 60, 40));
    private static string lastLogStatusMessage = "";
    private static DateTime lastLogStatusMessageTime = DateTime.MinValue;
    private static LogLevel lastLogStatusLevel = LogLevel.Info;

    static MainViewModel()
    {
        BindingOperations.EnableCollectionSynchronization(logList, logListLock);
    }

    public MainViewModel()
    {
        Log("Starting Colourbrator Desktop...");
        Log("  Copyright Thomas Mathieson 2026");

        magicQ = new();
        colourbrator = new();

        dispatcher = Dispatcher.CurrentDispatcher;

        fastUpdateTimer = new(TimeSpan.FromMilliseconds(40), DispatcherPriority.Background, FastUpdate, Dispatcher.CurrentDispatcher);
        fastUpdateTimer.Start();

        slowUpdateTimer = new(TimeSpan.FromMilliseconds(250), DispatcherPriority.Background, SlowUpdate, Dispatcher.CurrentDispatcher);
        slowUpdateTimer.Start();

        ConnectMagicQ();
        ConnectColourbrator();
    }

    private void FastUpdate(object? sender, EventArgs args)
    {
        colourbrator.OnFastUpdate();
    }

    private void SlowUpdate(object? sender, EventArgs args)
    {
        OnPropertyChanged(nameof(Clock));
        //OnPropertyChanged(nameof(IsAudioActive));
        //OnPropertyChanged(nameof(WindowTitle));

        colourbrator.OnSlowUpdate();
        ConnectionColourbrator = colourbrator.IsConnected ? "Connected" : "Disconnected";
        ConnectionMagicQ = magicQ.ConnectionStatus.ToString();

        if (DateTime.Now - lastLogStatusMessageTime > TimeSpan.FromSeconds(5))
        {
            StatusText = $"Ready";
            StatusTextColour = StatusInfoBrush;
        }
        else
        {
            StatusText = lastLogStatusMessage;
            StatusTextColour = lastLogStatusLevel switch
            {
                LogLevel.Info => StatusInfoBrush,
                LogLevel.Debug => StatusInfoBrush,
                LogLevel.Warning => StatusWarningBrush,
                LogLevel.Error => StatusErrorBrush,
                _ => StatusInfoBrush
            };
        }
    }

    [RelayCommand]
    public void ConnectMagicQ()
    {
        magicQ.MagicQConnect();
    }

    [RelayCommand]
    public void ConnectColourbrator()
    {

    }

    public static void Log(object message, LogLevel level = LogLevel.Info, [CallerMemberName] string? caller = null)
    {
#if !DEBUG
        if (level <= LogLevel.Debug)
            return;
#endif

        lock (logListLock)
        {
            var time = DateTime.Now;
            string messageString = message?.ToString() ?? "null";
            string msg = $"[{level}] [{time}] [{caller}] {messageString}";
            LogList.Add(msg);
            Console.WriteLine(msg);
            Debug.WriteLine(msg);

            if (level != LogLevel.Debug)
            {
                lastLogStatusLevel = level;
                lastLogStatusMessage = messageString;
                lastLogStatusMessageTime = time;
            }
        }
    }
}

public enum LogLevel
{
    Info,
    Warning,
    Error,
    Fatal,
    Debug
}