// SPDX-License-Identifier: GPL-3.0-or-later
using System;
using System.IO;
using System.Drawing;
using System.Windows.Forms;
using System.Diagnostics;
using System.Runtime.InteropServices;
using System.Web.Script.Serialization;
using BunkerVR.Installation;
static class SetupTests {
    [DllImport("user32.dll",CharSet=CharSet.Unicode,SetLastError=true)]static extern IntPtr CreateDesktop(string name,IntPtr device,IntPtr mode,uint flags,uint access,IntPtr security);
    [DllImport("user32.dll",SetLastError=true)]static extern bool SetThreadDesktop(IntPtr desktop);
    static void Check(bool value,string description){if(!value)throw new Exception(description);Console.WriteLine("PASS "+description);}
    static void Capture(SetupWindow form,string path,Size size,float points) {
        form.Font=new Font("Segoe UI",points);form.ClientSize=size;form.PerformLayout();
        using(var bitmap=new Bitmap(form.Width,form.Height)){form.DrawToBitmap(bitmap,new Rectangle(0,0,form.Width,form.Height));bitmap.Save(path);}
    }
    static int Main(string[] args) {
        int result=1;
        // A fresh MTA thread has no COM/WinForms windows when selecting its
        // desktop. STA initialization can already create a hidden OLE window.
        var thread=new System.Threading.Thread(()=>result=Run(args));thread.Start();thread.Join();return result;
    }
    static int Run(string[] args) {
        Transaction.Initialize();
        // Actual controls on a private desktop. Never switch the visible desktop.
        IntPtr desktop=CreateDesktop("BunkerSetupTest_"+Guid.NewGuid().ToString("N"),IntPtr.Zero,IntPtr.Zero,0,0x10000000,IntPtr.Zero);
        if(desktop==IntPtr.Zero||!SetThreadDesktop(desktop)){Console.Error.WriteLine("Cannot create private test desktop: "+Marshal.GetLastWin32Error());return 1;}
        Application.EnableVisualStyles();Application.SetCompatibleTextRenderingDefault(false);
        try {
            string game=Path.GetFullPath(args[0]),payload=Path.GetFullPath(args[1]),artifacts=Path.GetFullPath(args[2]);
            Check(File.Exists(Path.Combine(game,"bunker-vr-isolated-test.json")),"only isolated installation used");
            Directory.CreateDirectory(artifacts);
            string receiptPath=Path.Combine(game,".bunker-vr-installer","receipt.json");
            string before=Transaction.Hash(File.ReadAllBytes(receiptPath));
            using(var form=new SetupWindow(payload,artifacts)) {
                form.Show();
                Application.DoEvents(); // Deliver Shown before waiting for discovery.
                var discoveryWait=Stopwatch.StartNew();
                while(form.IsBusy&&discoveryWait.ElapsedMilliseconds<10000){Application.DoEvents();System.Threading.Thread.Sleep(10);}
                Check(!form.IsBusy,"discovery completed on private desktop");form.SelectGame(game);
                Capture(form,Path.Combine(artifacts,"setup-desktop.png"),new Size(1030,685),10);
                Capture(form,Path.Combine(artifacts,"setup-standard.png"),new Size(760,500),10);
                Capture(form,Path.Combine(artifacts,"setup-small.png"),new Size(600,450),10);
                Capture(form,Path.Combine(artifacts,"setup-large-font.png"),new Size(900,640),15);
                bool complete=false;Exception failure=null;
                form.OperationCompleted+=e=>{failure=e;complete=true;};
                form.StartOperation("install");
                var timer=Stopwatch.StartNew();
                while(!complete&&timer.ElapsedMilliseconds<60000){Application.DoEvents();System.Threading.Thread.Sleep(10);}
                Check(complete,"background install operation completed");if(failure!=null)throw failure;
                Capture(form,Path.Combine(artifacts,"setup-complete.png"),new Size(760,500),10);
                string unsupported=Path.Combine(artifacts,"unsupported");Directory.CreateDirectory(unsupported);
                form.SelectGame(unsupported);complete=false;failure=null;
                form.StartOperation("install");
                Check(form.IsBusy,"operation owns window while running");
                form.StartOperation("remove"); // Must not start a competing operation.
                form.Close();Check(!form.IsDisposed,"close deferred during operation");
                timer.Restart();while(!complete&&timer.ElapsedMilliseconds<10000){Application.DoEvents();System.Threading.Thread.Sleep(10);}
                Check(complete&&failure!=null&&!form.IsBusy,"unsupported target error returns usable window");
                Check(Directory.GetFileSystemEntries(unsupported).Length==0,"rejected target unchanged");
                Capture(form,Path.Combine(artifacts,"setup-error.png"),new Size(760,500),10);
            }
            Check(Transaction.Hash(File.ReadAllBytes(receiptPath))==before,"same-candidate repair preserved receipt identity");
            var receipt=new JavaScriptSerializer().Deserialize<Receipt>(File.ReadAllText(receiptPath));
            foreach(var file in receipt.Files)Check(Transaction.Hash(File.ReadAllBytes(Transaction.Safe(game,file.Path)))==file.Hash,"installed "+file.Path);
            return 0;
        }catch(Exception e){Console.Error.WriteLine(e);return 1;}
    }
}
