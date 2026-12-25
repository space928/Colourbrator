using CommunityToolkit.Mvvm.ComponentModel;
using CommunityToolkit.Mvvm.Input;
using System;
using System.Collections.Generic;
using System.Net.Http;
using System.Net.Http.Json;
using System.Text;
using System.Text.Json;
using System.Text.Json.Serialization;
using System.Windows.Threading;

namespace ColourbratorDesktop.Models;

public partial class ColourbratorDriver : ObservableObject
{
    public bool IsConnected => isConnected;

    private readonly Dispatcher dispatcher;
    private readonly HttpClient http = new();
    private readonly HttpRequestMessage pingMsg = new(HttpMethod.Get, MakeURL("ping"));
    private readonly HttpRequestMessage getDataMsg = new(HttpMethod.Get, MakeURL("getData"));
    private readonly HttpRequestMessage startRecordingMsg = new(HttpMethod.Get, MakeURL("startRecording"));
    private readonly HttpRequestMessage stopRecordingMsg = new(HttpMethod.Get, MakeURL("stopRecording"));
    private readonly HttpRequestMessage getRecordingMsg = new(HttpMethod.Get, MakeURL("getRecording"));
    private bool isConnected;
    private bool isWaitingForPing;
    private bool isWaitingForData;
    private CIEData data;

    public ColourbratorDriver()
    {
        dispatcher = Dispatcher.CurrentDispatcher;
    }

    internal static string MakeURL(string method) => $"http://colourbrator.local/{method}";

    internal void OnSlowUpdate()
    {
        if (isWaitingForPing)
            return;
        isWaitingForPing = true;
        http.SendAsync(pingMsg).ContinueWith(response =>
        {
            isWaitingForPing = false;
            isConnected = response.Result.StatusCode == System.Net.HttpStatusCode.OK;
            dispatcher.Invoke(() => OnPropertyChanged(nameof(IsConnected)));
        });
    }

    internal void OnFastUpdate()
    {
        if (!isConnected)
            return;

        if (isWaitingForData)
            return;

        http.SendAsync(getDataMsg).ContinueWith(async response =>
        {
            isWaitingForData = false;
            if (!response.IsCompletedSuccessfully)
                return;

            data = await response.Result.Content.ReadFromJsonAsync<CIEData>();
        });
    }

    [RelayCommand]
    public async Task<bool> StartRecording()
    {
        var res = await http.SendAsync(startRecordingMsg);
        return res.IsSuccessStatusCode;
    }

    [RelayCommand]
    public async Task<bool> StopRecording()
    {
        var res = await http.SendAsync(stopRecordingMsg);
        return res.IsSuccessStatusCode;
    }

    [RelayCommand]
    public async Task<CIEData[]?> GetRecording()
    {
        var res = await http.SendAsync(getRecordingMsg);
        return await res.Content.ReadFromJsonAsync<CIEData[]>();
    }
}

public struct AS7343_14CH_Data
{
    public float xl;
    public float y;
    public float z;
     
    public float f1;
    public float f2;
    public float f3;
    public float f4;
    public float f5;
    public float f6;
    public float f7;
    public float f8;
     
    public float nir;
    public float vis;
    public float fd;
}

/// @brief A struct representing the normalised data measured from the colour sensor.
public struct CIEData
{
    public float x;
    public float y;
    public float Y;
    public bool too_dark;
    public bool too_bright;
    public bool has_full_spectrum;
    public AS7343_14CH_Data spectral_data;
}
