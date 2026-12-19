using System;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Windows.Forms;
using System.Runtime.InteropServices;

[ComImport, Guid("A95664D2-9614-4F35-A746-DE8DB63617E6"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)]
interface IEnumeratorAudio {
    void EnumAudioEndpoints(int flow, uint mask, out IntPtr list);
    void GetDefaultAudioEndpoint(int flow, int role, out IDevice device);
    void GetDevice([MarshalAs(UnmanagedType.LPWStr)] string id, out IDevice device);
}
[ComImport, Guid("D666063F-1587-4E43-81F1-B948E807363F"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)]
interface IDevice {
    void Activate();
    void OpenPropertyStore();
    void GetId([MarshalAs(UnmanagedType.LPWStr)] out string id);
    void GetState(out uint state);
}
// Unused methods preserve the native IPolicyConfig vtable order.
[ComImport, Guid("F8679F50-850A-41CF-9C72-430F290290C8"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)]
interface IPolicyConfig {
    void GetMixFormat();
    void GetDeviceFormat();
    void ResetDeviceFormat();
    void SetDeviceFormat();
    void GetProcessingPeriod();
    void SetProcessingPeriod();
    void GetShareMode();
    void SetShareMode();
    void GetPropertyValue();
    void SetPropertyValue();
    void SetDefaultEndpoint([MarshalAs(UnmanagedType.LPWStr)] string id, int role);
}

public static class Audio {
    public const string Monitor = "{0.0.0.00000000}.{e2dd93e3-3c9a-48d7-b531-79cb8b79cca9}";
    public const string Phones = "{0.0.0.00000000}.{4a9fbd93-c897-43b0-8fcb-2da185d6042d}";
    static object Create(string clsid) {
        return Activator.CreateInstance(Type.GetTypeFromCLSID(new Guid(clsid)));
    }
    static readonly IEnumeratorAudio devices = (IEnumeratorAudio)Create("BCDE0395-E52F-467C-8E3D-C4579291692E");
    public static string Current(int role) {
        IDevice device;
        devices.GetDefaultAudioEndpoint(0, role, out device);
        try {
            string id;
            device.GetId(out id);
            return id.ToLowerInvariant();
        } finally { Marshal.ReleaseComObject(device); }
    }
    public static void SelectOutput(string id) {
        IDevice device;
        devices.GetDevice(id, out device);
        try {
            uint state;
            device.GetState(out state);
            if (state != 1) throw new InvalidOperationException("Urządzenie jest odłączone lub wyłączone.");
        } finally { Marshal.ReleaseComObject(device); }
        var policy = (IPolicyConfig)Create("870AF99C-171D-4F9E-AF0D-E63DF40C2BC9");
        try {
            policy.SetDefaultEndpoint(id, 0);
            policy.SetDefaultEndpoint(id, 1);
        } finally { Marshal.ReleaseComObject(policy); }
    }
}

class OutputIcon : IDisposable {
    [DllImport("user32.dll")] static extern bool DestroyIcon(IntPtr handle);
    readonly NotifyIcon tray = new NotifyIcon();
    readonly Icon active, idle;
    readonly string id, label;
    static Icon Draw(bool phones, bool selected) {
        using (var bitmap = new Bitmap(32,32))
        using (var g = Graphics.FromImage(bitmap))
        using (var fill = new SolidBrush(selected ? Color.FromArgb(48,232,174) : Color.FromArgb(182,191,205)))
        using (var stroke = new Pen(fill, 3)) {
            g.SmoothingMode = SmoothingMode.AntiAlias;
            stroke.StartCap = stroke.EndCap = LineCap.Round;
            if (phones) {
                stroke.Width = 4;
                g.DrawArc(stroke, 4,4,24,24,180,180);
                g.FillRectangle(fill,2,15,8,13);
                g.FillRectangle(fill,22,15,8,13);
            } else {
                g.FillPolygon(fill,new Point[]{new Point(1,11),new Point(7,11),new Point(16,3),
                    new Point(16,29),new Point(7,21),new Point(1,21)});
                g.DrawArc(stroke,7,8,16,16,-44,88);
                g.DrawArc(stroke,1,2,28,28,-44,88);
            }
            var handle = bitmap.GetHicon();
            try { return (Icon)Icon.FromHandle(handle).Clone(); }
            finally { DestroyIcon(handle); }
        }
    }
    public OutputIcon(bool phones, ContextMenuStrip menu) {
        id = phones ? Audio.Phones : Audio.Monitor;
        label = phones ? "Słuchawki (2 — High Definition Audio Device)" : "4 - EV2333W (3 — AMD High Definition Audio Device)";
        active = Draw(phones,true);
        idle = Draw(phones,false);
        tray.ContextMenuStrip = menu;
        tray.MouseClick += delegate(object sender, MouseEventArgs e) {
            if (e.Button != MouseButtons.Left) return;
            try {
                Audio.SelectOutput(id);
                if (Audio.Current(1) != id) throw new InvalidOperationException("Windows nie zmienił wyjścia audio.");
            } catch (Exception ex) {
                tray.ShowBalloonTip(4000,"Nie można wybrać urządzenia",label + Environment.NewLine + ex.Message,ToolTipIcon.Warning);
            }
        };
        Update(null);
        tray.Visible = true;
    }
    public void Update(string current) {
        bool on = current == id;
        Icon next = on ? active : idle;
        if (tray.Icon == next) return;
        tray.Text = (on ? "Aktywne • " : "") + label;
        tray.Icon = next;
    }
    public void Dispose() {
        tray.Dispose();
        active.Dispose();
        idle.Dispose();
    }
}

class Program {
    [STAThread] static void Main() {
        bool first;
        using (var mutex = new System.Threading.Mutex(true, @"Local\TrayAudio_EV2333W", out first)) {
            if (!first) return;
            Application.EnableVisualStyles();
            using (var menu = new ContextMenuStrip())
            using (var monitor = new OutputIcon(false,menu))
            using (var phones = new OutputIcon(true,menu))
            using (var timer = new Timer { Interval = 1000 }) {
                menu.Items.Add("Zamknij TrayAudio", null, delegate { Application.Exit(); });
                EventHandler refresh = delegate {
                    string current = null;
                    try { current = Audio.Current(1); }
                    catch (COMException) { } // No default device during disconnection.
                    monitor.Update(current);
                    phones.Update(current);
                };
                refresh(null, EventArgs.Empty);
                timer.Tick += refresh;
                timer.Start();
                Application.Run();
            }
        }
    }
}
