$ErrorActionPreference='Stop'
Add-Type @'
using System;
using System.Runtime.InteropServices;
public class Probe {
public static int TrayId(string endpoint){
    uint hash=2166136261;
    foreach(char c in endpoint) hash=unchecked((hash ^ c)*16777619);
    return 1+(int)(hash%60000);
}
[DllImport("user32.dll",CharSet=CharSet.Unicode)] public static extern IntPtr FindWindow(string c,string n);
[DllImport("user32.dll")] public static extern bool PostMessage(IntPtr w,int msg,int wp,int lp);
[DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr w,out uint pid);
[DllImport("user32.dll")] public static extern bool GetGUIThreadInfo(uint t, ref Info i);
[StructLayout(LayoutKind.Sequential)] public struct Info{public int size,flags; public IntPtr a,b,c,menu,d,e;public int x,y,z,v;}
public static bool Menu(IntPtr w){ uint pid; uint t=GetWindowThreadProcessId(w,out pid); Info i=new Info();i.size=Marshal.SizeOf(i);return t!=0 && GetGUIThreadInfo(t,ref i) && i.menu==w;}
}
'@
[void][Reflection.Assembly]::LoadFrom("$PWD\TrayAudioLegacy.exe")
$old=[Audio]::Current(1)

$w=[Probe]::FindWindow('TrayAudioNative','TrayAudio')
if(!$w.ToInt64()){ throw 'Start TrayAudio first' }
if($old -ne [Audio]::Current(0)){throw 'Separate audio roles'}
$comm=[Audio]::Current(2)
try {
    foreach($i in 1,2){
        $target=if($i -eq 1){[Audio]::Monitor}else{[Audio]::Phones}
        $trayId=[Probe]::TrayId($target)
        [void][Probe]::PostMessage($w,32769,$trayId,514)
        Start-Sleep -Milliseconds 600
        if([Audio]::Current(1) -ne $target -or [Audio]::Current(0) -ne $target -or [Audio]::Current(2) -ne $comm){throw "Audio $i failed"}
        "Audio $i OK"
        [void][Probe]::PostMessage($w,32769,$trayId,517)
        Start-Sleep -Milliseconds 400
        $open=[Probe]::Menu($w)
        [void][Probe]::PostMessage($w,31,0,0)
        Start-Sleep -Milliseconds 200
        if(!$open -or [Probe]::Menu($w) -or [Probe]::FindWindow('TrayAudioNative','TrayAudio') -ne $w){throw "Menu $i failed"}
        "Menu $i OK"
    }
} finally { if([Audio]::Current(1) -ne $old -or [Audio]::Current(0) -ne $old){[Audio]::SelectOutput($old)} }
