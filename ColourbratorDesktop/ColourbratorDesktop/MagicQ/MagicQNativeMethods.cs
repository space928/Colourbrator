//using Reloaded.Hooks.Definitions.X86;
//using CallingConventions = Process.NET.Native.Types.CallingConventions;
namespace ColourbratorDesktop.MagicQ;

public static class MagicQNativeMethods
{
    /// <summary>
    /// Delegate for the remote method which handles key presses in MagicQ
    /// </summary>
    /// <param name="keyID">the id code of the key to press</param>
    /// <returns>always true</returns>
    public delegate bool PressMQKey(int keyID);
    // public static readonly string PressMQKeySignature = "55 89 e5 53 83 ec 14 8b 5d 08 c7 44 24 04 00 00 00 00 89 d8 0d 00 00 80 00 89 04 24";
    public static readonly string PressMQKeySignature = "55 53 48 83 ec 28 48 8d 6c 24 20 31 d2 89 cb 81 c9 00 00 80 00";

    /// <summary>
    /// Delegate for the remote method which handles encoder turns in MagicQ
    /// </summary>
    /// <param name="encoderID"></param>
    /// <param name="delta"></param>
    public delegate void HandleMQEncoder(ushort encoderID, int delta);
    // public static readonly string MQEncoderSignature = "55 89 e5 81 ec a8 00 00 00 8d 45 f8 8b 4d 08";
    public static readonly string MQEncoderSignature = "55 57 56 53 48 81 ec 88 00 00 00 48 8d ac 24 80 00 00 00 89 cb 89 d7 89 ce";

    public delegate void OpenLayout(ushort layout);
    // public static readonly string OpenLayoutSignature = "55 89 e5 8b 45 08 66 3d 90 00 77 09";
    public static readonly string OpenLayoutSignature = "55 56 53 48 83 ec 20 48 8d 6c 24 20 bb 90 01 00 00 89 ce 66 81 f9 90 00 77 51";

    public delegate int SetExecItemState(ushort execPage, uint execItem, ExecuteItemCommand state);
    public static readonly string SetExecItemStateSignature = "55 89 e5 56 53 83 ec 10 8b 5d 10";

    public delegate int GetExecuteItemState(int param_1, ushort execPage, uint execItem, nint out_execItemState, nint out_Extra);
    //public static readonly string GetExecuteItemStateSignature = "55 89 e5 53 83 ec 14 8b 45 08 8b 55 0c 8d 1c c5";
    public static readonly string GetExecuteItemStateSignature = "55 48 89 e5 4c 8b 55 30 48 63 c9 48 c1 e1 04";

    public delegate void LampOnOffAll(bool state);
    public static readonly string LampOnOffAllSignature = "55 89 e5 66 83 7d 08 00 75 16";

    public delegate void ResetAllHeads();
    public static readonly string ResetAllHeadsSignature = "55 89 e5 83 ec 18 c7 04 24 d4 9c 30 01";

    //[Function(Reloaded.Hooks.Definitions.X86.CallingConventions.Cdecl)]
    public delegate int SetKeyLightState(uint keyLightID, byte state);
    public static readonly string SetKeyLightStateSignature = "55 b9 00 00 00 00 89 e5 56 53 83 ec 20";

    public delegate void GetKeyLightStates(int dst, uint length);
    public static readonly string GetKeyLightStatesSignature = "55 b8 e3 00 00 00 89 e5 53 8b 4d 0c 8b 5d 08 66 81 f9 e3 00 0f 47 c8 0f b7 c9 85 c9";
}
