// SPDX-License-Identifier: GPL-3.0-or-later
using System;
using System.IO;
using System.Text;
using System.Diagnostics;
using System.Web.Script.Serialization;
using BunkerVR.Installation;
static class PayloadCompositionTests {
    static void Check(bool ok,string message){if(!ok)throw new Exception(message);}
    static void Copy(string game,string fixture,string relative,string expected=null) {
        string target=Transaction.Safe(fixture,relative);Directory.CreateDirectory(Path.GetDirectoryName(target));
        if(File.Exists(target))return;
        string source=Transaction.Safe(game,relative);
        if(expected!=null && Hash(game,relative)!=expected){
            source=Transaction.Safe(game,".bunker-vr-installer/original/"+expected);
            Check(File.Exists(source)&&Transaction.Hash(File.ReadAllBytes(source))==expected,"Could not verify original "+relative);
        }
        File.Copy(source,target);
    }
    static string Hash(string root,string path){string full=Transaction.Safe(root,path);return File.Exists(full)?Transaction.Hash(File.ReadAllBytes(full)):null;}
    static int Main(string[] args) {
        Transaction.Initialize();
        try {
            string game=Transaction.Root(args[0]),source=Transaction.Root(args[1]),fixture=Transaction.Root(args[2]);
            string allowed=Transaction.Safe(game,"bunker_vr/build/installer")+Path.DirectorySeparatorChar;
            Check(fixture.StartsWith(allowed,StringComparison.OrdinalIgnoreCase)&&!Directory.Exists(fixture),"Use a fresh installer test subdirectory");
            var json=new JavaScriptSerializer{MaxJsonLength=16*1024*1024};
            var manifest=json.Deserialize<Payload>(File.ReadAllText(Transaction.Safe(source,"installer-manifest.json")));
            Directory.CreateDirectory(fixture);
            Copy(game,fixture,"AmnesiaTheBunker.exe");Copy(game,fixture,"config/default_user_settings.cfg");
            foreach(var f in manifest.Files)if(f.OriginalHash!=null)Copy(game,fixture,f.Path,f.OriginalHash);
            foreach(var dependency in manifest.Dependencies)Copy(game,fixture,dependency.Path,dependency.Hash);
            Directory.CreateDirectory(Transaction.Safe(fixture,"BunkerVR"));
            File.WriteAllText(Transaction.Safe(fixture,"BunkerVR/personal.ini"),"preserve personal settings");
            var first=manifest.Dependencies[0];string dep=Transaction.Safe(fixture,first.Path);byte[] original=File.ReadAllBytes(dep);
            File.WriteAllText(dep,"changed dependency");bool refused=false;
            try{Package.Install(fixture,source);}catch(IOException){refused=true;}
            Check(refused&&!File.Exists(Transaction.Safe(fixture,"BunkerVR/bunker_vr.dll")),"Dependency mismatch did not block entire installation");
            File.WriteAllBytes(dep,original);Console.WriteLine("PASS actual dependency rejection before writes");
            Package.Install(fixture,source);
            foreach(var f in manifest.Files)Check(Hash(fixture,f.Path)==f.Hash,"Installed identity differs: "+f.Path);
            Console.WriteLine("PASS actual payload installed files="+manifest.Files.Count);
            string ps=Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.System),"WindowsPowerShell/v1.0/powershell.exe");
            var start=new ProcessStartInfo {
                FileName=ps,Arguments="-NoProfile -ExecutionPolicy Bypass -File \""+Transaction.Safe(fixture,"BunkerVR/Launch-Bunker-VR.ps1")+"\" -GameDirectory \""+fixture+"\" -Check",
                UseShellExecute=false,CreateNoWindow=true,RedirectStandardOutput=true,RedirectStandardError=true};
            using(var child=Process.Start(start)) {
                Check(child.WaitForExit(30000),"Installed launcher check timed out");
                string stdout=child.StandardOutput.ReadToEnd(),stderr=child.StandardError.ReadToEnd();
                Check(child.ExitCode==0&&stdout.Contains("Executable verified."),"Installed launch check failed: "+stdout+stderr);
                Console.WriteLine("PASS installed Windows PowerShell launcher -Check; no game launched");
            }
            Package.Remove(fixture);
            foreach(var f in manifest.Files)Check(Hash(fixture,f.Path)==f.OriginalHash,"Removal differs: "+f.Path);
            foreach(var dependency in manifest.Dependencies)Check(Hash(fixture,dependency.Path)==dependency.Hash,"Native dependency changed");
            Check(File.ReadAllText(Transaction.Safe(fixture,"BunkerVR/personal.ini"))=="preserve personal settings","Personal settings changed");
            Console.WriteLine("PASS exact actual originals restored; mod-created files removed; settings and native dependencies unchanged");
            Console.WriteLine("RESULT passed=4 files="+manifest.Files.Count+" fixture="+fixture);return 0;
        }catch(Exception e){Console.Error.WriteLine(e);return 1;}
    }
}
