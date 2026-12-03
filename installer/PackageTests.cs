// SPDX-License-Identifier: GPL-3.0-or-later
using System;
using System.IO;
using System.Text;
using System.Linq;
using System.Collections.Generic;
using System.Web.Script.Serialization;
using BunkerVR.Installation;
static class PackageTests {
    static readonly JavaScriptSerializer Json=new JavaScriptSerializer();
    static byte[] B(string value){return new UTF8Encoding(false).GetBytes(value);}
    static void Put(string root,string path,byte[] bytes){string full=Transaction.Safe(root,path);Directory.CreateDirectory(Path.GetDirectoryName(full));File.WriteAllBytes(full,bytes);}
    static byte[] Read(string root,string path){string p=Transaction.Safe(root,path);return File.Exists(p)?File.ReadAllBytes(p):null;}
    static string Text(string root,string path){byte[] b=Read(root,path);return b==null?null:Encoding.UTF8.GetString(b);}
    static void Check(bool ok,string message){if(!ok)throw new Exception(message);}
    static void Refused(Action action){bool refused=false;try{action();}catch(IOException){refused=true;}Check(refused,"Expected refusal");}
    static Payload Manifest(string source,long build,string script,string binary,bool obsolete) {
        Put(source,"runtime.bin",B(binary));
        var payload=new Payload{Schema=1,Product="BunkerVR",Version="test"+build,Build=build,ExecutableHash=Package.SupportedExecutable,Files=new List<PayloadFile>{
            new PayloadFile{Path="BunkerVR/runtime.dll",Source="runtime.bin",Hash=Transaction.Hash(B(binary))},
            new PayloadFile{Path="script/test.hps",OriginalHash=Transaction.Hash(B("native\r\nANCHOR\r\n")),Hash=Transaction.Hash(B("native\r\n"+script+"\r\n")),Edits=new List<Edit>{new Edit{before="ANCHOR",after=script}}}}};
        if(obsolete)payload.Files.Add(new PayloadFile{Path="BunkerVR/old.dll",Source="runtime.bin",Hash=Transaction.Hash(B(binary))});
        Save(source,payload);return payload;
    }
    static void Save(string root,Payload payload){Put(root,"installer-manifest.json",B(Json.Serialize(payload)));}
    static void Seed(string root,string executable) {
        Directory.CreateDirectory(root);File.Copy(executable,Path.Combine(root,"AmnesiaTheBunker.exe"));
        Put(root,"config/default_user_settings.cfg",B("native-defaults"));
        Put(root,"script/test.hps",B("native\r\nANCHOR\r\n"));
        Put(root,"BunkerVR/personal.ini",B("personal"));
    }
    // The launcher's settings script: args[2], else runtime/Bunker-VR-Settings.ps1 above the test binary.
    static string SettingsScript(string[] args) {
        if(args.Length>2)return Path.GetFullPath(args[2]);
        for(var folder=new DirectoryInfo(AppDomain.CurrentDomain.BaseDirectory);folder!=null;folder=folder.Parent) {
            string candidate=Path.Combine(folder.FullName,"runtime","Bunker-VR-Settings.ps1");
            if(File.Exists(candidate))return candidate;
        }
        throw new Exception("runtime/Bunker-VR-Settings.ps1 not found; pass it as the third argument");
    }
    // Stands in for bunker_vr_injector.exe --display-mode (Get-BunkerVrMonitorSize).
    static byte[] StubInjector(string suite) {
        string output=Path.Combine(suite,"stub_injector.exe");
        using(var provider=new Microsoft.CSharp.CSharpCodeProvider()) {
            var options=new System.CodeDom.Compiler.CompilerParameters{GenerateExecutable=true,OutputAssembly=output};
            var result=provider.CompileAssemblyFromSource(options,@"static class S{static int Main(string[] a){if(a.Length==2&&a[0]==""--display-mode""){System.Console.WriteLine(@""2560 1440 144 \\.\DISPLAY1"");return 0;}return 1;}}");
            if(result.Errors.HasErrors)throw new Exception("Stub injector did not compile");
        }
        return File.ReadAllBytes(output);
    }
    static void Native(string root){Check(Text(root,"script/test.hps")=="native\r\nANCHOR\r\n"&&Text(root,"BunkerVR/runtime.dll")==null&&Text(root,"BunkerVR/personal.ini")=="personal","Native state changed");}
    static int Main(string[] args) {
        Transaction.Initialize();
        try {
            string suite=Path.GetFullPath(args[0]),game=Path.Combine(suite,"game-É漢字"),source=Path.Combine(suite,"payload");
            Seed(game,args[1]);Package.ValidateGame(game);Manifest(source,1,"patch1","runtime1",true);
            Package.Install(game,source);
            Check(Text(game,"script/test.hps")=="native\r\npatch1\r\n"&&Text(game,"BunkerVR/runtime.dll")=="runtime1","Fresh install differs");
            Package.Install(game,source);Check(Text(game,"BunkerVR/personal.ini")=="personal","Personal settings changed");
            Console.WriteLine("PASS fresh combined install and exact reinstall");
            Manifest(source,2,"patch2","runtime2",false);Package.Install(game,source);
            Check(Text(game,"script/test.hps")=="native\r\npatch2\r\n"&&Text(game,"BunkerVR/runtime.dll")=="runtime2"&&Text(game,"BunkerVR/old.dll")==null,"Update or obsolete cleanup differs");
            File.Delete(Transaction.Safe(game,"BunkerVR/runtime.dll"));File.Delete(Transaction.Safe(game,"script/test.hps"));
            Package.Install(game,source);Check(Text(game,"BunkerVR/runtime.dll")=="runtime2"&&Text(game,"script/test.hps")=="native\r\npatch2\r\n","Repair differs");
            Console.WriteLine("PASS update from immutable native original, obsolete removal and missing-file repair");
            byte[] receipt=Read(game,Transaction.Meta+"/receipt.json");
            Manifest(source,1,"patch1","runtime1",false);Refused(()=>Package.Install(game,source));
            Manifest(source,2,"changed","different",false);Refused(()=>Package.Install(game,source));
            Check(Transaction.Hash(Read(game,Transaction.Meta+"/receipt.json"))==Transaction.Hash(receipt),"Rejected update changed receipt");
            Console.WriteLine("PASS downgrade and same-build identity rejection");
            Manifest(source,3,"patch3","runtime3",false);Put(game,"script/test.hps",B("another mod"));
            Refused(()=>Package.Install(game,source));Refused(()=>Package.Remove(game));
            Check(Text(game,"script/test.hps")=="another mod"&&Text(game,"BunkerVR/runtime.dll")=="runtime2","Modified content overwritten");
            Put(game,"script/test.hps",B("native\r\npatch2\r\n"));
            string backup=Transaction.Meta+"/original/"+Transaction.Hash(B("native\r\nANCHOR\r\n"));
            Put(game,backup,B("corrupt"));Refused(()=>Package.Remove(game));
            Check(Text(game,"BunkerVR/runtime.dll")=="runtime2","Partial removal on backup failure");
            Put(game,backup,B("native\r\nANCHOR\r\n"));Package.Remove(game);Native(game);
            Check(Read(game,Transaction.Meta+"/receipt.json")==null,"Receipt survived full removal");
            Console.WriteLine("PASS edit preservation, all-backup preflight and exact native uninstall");
            // R88i: a complete removal deletes the installer's own metadata (originals, history, lock); a
            // reinstall then takes the restored native files as its originals again.
            Check(!Directory.Exists(Transaction.Safe(game,Transaction.Meta)),"Installer metadata left after removal");
            Package.Install(game,source);Package.Remove(game);Native(game);
            Check(!Directory.Exists(Transaction.Safe(game,Transaction.Meta)),"Installer metadata left after the second removal");
            Console.WriteLine("PASS reinstall after removal; removal leaves no installer metadata");
            var payload=Manifest(source,4,"patch4","runtime4",false);
            Put(source,"runtime.bin",B("corrupt"));Refused(()=>Package.Install(game,source));Native(game);
            payload=Manifest(source,4,"patch4","runtime4",false);payload.Files[1].OriginalHash=Transaction.Hash(B("wrong native"));Save(source,payload);
            Refused(()=>Package.Install(game,source));Native(game);
            payload=Manifest(source,4,"patch4","runtime4",false);payload.Files[1].Edits[0].before="missing";Save(source,payload);
            Refused(()=>Package.Install(game,source));Native(game);
            payload=Manifest(source,4,"patch4","runtime4",false);payload.Files[1].Hash=Transaction.Hash(B("wrong patch output"));Save(source,payload);
            Refused(()=>Package.Install(game,source));Native(game);
            Console.WriteLine("PASS corrupt payload, original, anchor and patched-result rejection before writes");
            foreach(string path in new[]{"../escape","AmnesiaTheBunker.exe","config/default_user_settings.cfg","BunkerVR/personal.ini","BunkerVR/logs/native.log",Transaction.Meta+"/receipt.json"}) {
                payload=Manifest(source,4,"patch4","runtime4",false);payload.Files[0].Path=path;Save(source,payload);Refused(()=>Package.Install(game,source));Native(game);
            }
            payload=Manifest(source,4,"patch4","runtime4",false);payload.Files.Add(new PayloadFile{Path="BUNKERVR/RUNTIME.DLL",Source="runtime.bin",Hash=payload.Files[0].Hash});Save(source,payload);
            Refused(()=>Package.Install(game,source));Native(game);
            Console.WriteLine("PASS protected personal/native targets, traversal and duplicate rejection");
            string unsupported=Path.Combine(suite,"unsupported");Put(unsupported,"AmnesiaTheBunker.exe",B("wrong"));
            Refused(()=>Package.Install(unsupported,source));Check(!Directory.Exists(Transaction.Safe(unsupported,Transaction.Meta)),"Unsupported executable caused writes");
            Console.WriteLine("PASS public entry rejects unsupported executable before metadata writes");
            // R88d (user 2026-11-27: uninstall put an old mod copy back and every installer then refused
            // "entities/bunker_vr/flare/cord.ent"): a stale copy in a mod-owned folder is replaced, never
            // adopted as an original; removal deletes it. Baseline: the previous installer refused this install.
            Put(game,"BunkerVR/runtime.dll",B("stale earlier copy"));
            Manifest(source,5,"patch5","runtime5",false);Package.Install(game,source);
            Check(Text(game,"BunkerVR/runtime.dll")=="runtime5"&&Text(game,"script/test.hps")=="native\r\npatch5\r\n","Stale mod-owned leftover blocked the install");
            Check(!Text(game,Transaction.Meta+"/receipt.json").Contains(Transaction.Hash(B("stale earlier copy"))),"Stale leftover adopted as an original");
            Package.Remove(game);Native(game);
            Console.WriteLine("PASS stale mod-owned leftover replaced and removed with the mod");
            // A receipt written by an older installer that adopted a pre-existing mod copy as the original:
            // removal deletes the mod-owned file instead of restoring that copy (native files still restore).
            Put(game,"BunkerVR/runtime.dll",B("runtime5"));
            Package.Install(game,source);
            string legacyHash=Transaction.Hash(B("legacy mod copy"));
            Put(game,Transaction.Meta+"/original/"+legacyHash,B("legacy mod copy"));
            string receiptText=Text(game,Transaction.Meta+"/receipt.json");
            var legacy=Json.Deserialize<Dictionary<string,object>>(receiptText);
            foreach(var entry in (System.Collections.ArrayList)legacy["Files"]){
                var row=(Dictionary<string,object>)entry;
                if((string)row["Path"]=="BunkerVR/runtime.dll")row["OriginalHash"]=legacyHash;
            }
            Put(game,Transaction.Meta+"/receipt.json",B(Json.Serialize(legacy)));
            Package.Remove(game);Native(game);
            Console.WriteLine("PASS legacy receipt: mod-owned file deleted on removal, native original restored");
            // R88l (audit: uninstall left BunkerVR\logs, support\ and empty mod folders): the mod's generated files and
            // its emptied folders go; a file the mod did not create keeps its folder.
            Package.Install(game,source);
            string logs="BunkerVR/logs/",run=Guid.NewGuid().ToString("N");
            foreach(string n in new[]{"session-"+run+".json","bunker-vr-12.log","bunker-vr-12.log.1","bunker-vr-12.log-123456789.2","bunker-vr-12-before-00ab-0.log",
                                      "bunker-vr-12-crash.log","bunker-vr-12.dmp","bunker-vr-12-cpu.txt","write-probe-"+run+".tmp"})Put(game,logs+n,B("x"));
            Put(game,logs+"native-"+run+"/Bunker-native.log",B("x"));Put(game,logs+"native-"+run+"/Bunker-native-status.json",B("x"));
            Put(game,"BunkerVR/support/Bunker-VR-support-20250101-000000-"+run+".zip",B("x"));
            Directory.CreateDirectory(Transaction.Safe(game,"entities/bunker_vr/empty/nested"));
            Package.Remove(game);Native(game);
            Check(!Directory.Exists(Transaction.Safe(game,"BunkerVR/logs"))&&!Directory.Exists(Transaction.Safe(game,"BunkerVR/support"))&&
                  !Directory.Exists(Transaction.Safe(game,"entities/bunker_vr"))&&Directory.Exists(Transaction.Safe(game,"BunkerVR")),"Mod-created folders left, or BunkerVR (with a player file) removed");
            Package.Install(game,source);Put(game,logs+"bunker-vr-3.log",B("x"));Put(game,logs+"my-notes.txt",B("mine"));
            Package.Remove(game);Native(game);
            Check(Text(game,logs+"my-notes.txt")=="mine"&&Text(game,logs+"bunker-vr-3.log")==null,"Player file in BunkerVR\\logs removed, or a run log kept");
            File.Delete(Transaction.Safe(game,logs+"my-notes.txt"));Directory.Delete(Transaction.Safe(game,"BunkerVR/logs"));
            string documents=Path.Combine(suite,"documents");
            Put(documents,"BunkerVR/ControllerHints/123_0/bvr_ctrl_123_0_0.msh",B("m"));Put(documents,"BunkerVR/ControllerHints/123_1/bvr_ctrl_123_1_2.msh.77.tmp",B("t"));
            Package.RemoveControllerHints(documents);
            Check(!Directory.Exists(Path.Combine(documents,"BunkerVR")),"Controller hint cache left");
            Put(documents,"BunkerVR/ControllerHints/123_0/bvr_ctrl_123_0_0.msh",B("m"));Put(documents,"BunkerVR/ControllerHints/notes.txt",B("mine"));
            Package.RemoveControllerHints(documents);
            Check(Text(documents,"BunkerVR/ControllerHints/notes.txt")=="mine"&&!Directory.Exists(Path.Combine(documents,"BunkerVR","ControllerHints","123_0")),"Controller hint cleanup removed a foreign file or kept a cache entry");
            Console.WriteLine("PASS removal deletes generated logs, support files, the controller hint cache and empty mod folders; foreign files kept");
            // R88l (audit: after a game patch the unknown executable blocked removal; Steam "verify files" then left the
            // mod behind): removal and recovery need only the receipt; install and repair still need a known executable.
            Package.Install(game,source);
            byte[] exe=File.ReadAllBytes(Path.Combine(game,"AmnesiaTheBunker.exe"));
            File.WriteAllBytes(Path.Combine(game,"AmnesiaTheBunker.exe"),B("patched game"));
            Refused(()=>Package.Install(game,source));
            Check(Text(game,"BunkerVR/runtime.dll")=="runtime5","Refused repair changed files");
            Package.Recover(game);Package.Remove(game);Native(game);
            Check(!Directory.Exists(Transaction.Safe(game,Transaction.Meta)),"Installer metadata left after removal with an unknown executable");
            Refused(()=>Package.Remove(game));
            File.WriteAllBytes(Path.Combine(game,"AmnesiaTheBunker.exe"),exe);
            Console.WriteLine("PASS removal and recovery with an unknown game executable; install still refused");
            // R88i (audit): a recorded settings folder that has since disappeared no longer blocks an update
            // (it falls back to the Documents profile); a folder chosen now must still exist.
            string profile=Path.Combine(suite,"profile-moved");Directory.CreateDirectory(profile);
            Manifest(source,6,"patch6","runtime6",false);Package.Install(game,source,profile);
            Check(Text(game,Transaction.Meta+"/receipt.json").Contains("profile-moved"),"Chosen settings folder not recorded");
            string recordedProfile;
            Check(Package.SettingsDirectory(game,out recordedProfile)==profile&&recordedProfile==null,"Recorded settings folder not reported");
            Directory.Delete(profile);
            // R88l (setup window): a recorded folder that is gone is reported as missing, not offered for Install.
            Check(Package.SettingsDirectory(game,out recordedProfile)==null&&recordedProfile==profile,"Missing recorded settings folder offered to the setup window");
            Manifest(source,7,"patch7","runtime6",false);Package.Install(game,source);
            Check(Text(game,"script/test.hps")=="native\r\npatch7\r\n","Update with a missing recorded settings folder refused");
            Check(!Text(game,Transaction.Meta+"/receipt.json").Contains("profile-moved"),"Missing settings folder kept in the receipt");
            Refused(()=>Package.Install(game,source,profile));
            Console.WriteLine("PASS missing recorded settings folder falls back (update; reported to the setup window); a missing chosen folder is refused");
            // R88i (audit: 65 history folders, 5.05 GB): only the newest records are kept, and a file already
            // holding its target content is not rewritten. Builds 7 and 8 keep runtime6.
            Manifest(source,8,"patch8","runtime6",false);Package.Install(game,source);
            var records=new DirectoryInfo(Transaction.Safe(game,Transaction.Meta+"/history")).GetDirectories();
            Check(records.Length==Transaction.HistoryKept,"History not pruned: "+records.Length);
            foreach(var record in records){
                string journal=File.ReadAllText(Path.Combine(record.FullName,"journal.json"));
                Check(!journal.Contains("BunkerVR/runtime.dll")&&journal.Contains("script/test.hps"),"Unchanged file rewritten: "+record.Name);
            }
            Check(Text(game,"BunkerVR/runtime.dll")=="runtime6","Unchanged file differs");
            // R88l: the setup window leaves the field blank for a missing recorded folder; a blank field installs with
            // the Documents profile (same build: an exact reinstall).
            Directory.CreateDirectory(profile);Package.Install(game,source,profile);Directory.Delete(profile);
            Package.Install(game,source,"");
            Check(!Text(game,Transaction.Meta+"/receipt.json").Contains("profile-moved"),"Blank settings field kept the missing folder");
            Package.Remove(game);Native(game);
            Check(!Directory.Exists(Transaction.Safe(game,Transaction.Meta)),"Installer metadata left after removal");
            Console.WriteLine("PASS history pruned to the newest records, unchanged files skipped, clean removal");
            // User decision 2026-11-28 ("Restore originals"): removal restores, from the pre-VR backup, each
            // flat setting the launcher forced and the player has not changed since; the record format is the
            // one Update-BunkerVrForcedRecord writes (runtime/Bunker-VR-Settings.ps1).
            var notes=new List<string>();Package.Notice=m=>{notes.Add(m);Console.WriteLine("  note: "+m);};
            string flat=Path.Combine(suite,"flat-profile");Directory.CreateDirectory(flat);
            Put(game,"config/main_init.cfg",B("<Main MainSaveFolder=\"Main\" />"));
            Manifest(source,9,"patch9","runtime9",false);Package.Install(game,source,flat);
            string acct="acct_user_settings.cfg",acctBackup=acct+".vr-backup-20250101T000000000-"+Guid.NewGuid().ToString("N");
            string later=acct+".vr-backup-20250102T000000000-"+Guid.NewGuid().ToString("N");
            byte[] bom={0xEF,0xBB,0xBF};
            string vrText="<Screen FullScreen=\"false\" Width=\"2560\" Height=\"1440\" Vsync=\"false\" RefreshRate=\"144\" />\r\n<Engine LimitFPS=\"false\" GameplayUpdateRate=\"60\" />\r\n"+
                          "<Input SmoothMouse=\"true\" />\r\n<Accessibility AimAssist=\"0\" />\r\n<Gameplay FOV=\"70.000000\" />\r\n<BunkerVR FirstRunFit=\"2\" />\r\n";
            Put(flat,acct,bom.Concat(B(vrText)).ToArray());
            // Pre-VR: no RefreshRate and no Accessibility section (both removed), a different FOV (never forced: kept).
            Put(flat,acctBackup,B("<Screen FullScreen=\"Borderless\" Width=\"1920\" Height=\"1080\" Vsync=\"adaptive\" />\r\n<Engine LimitFPS=\"true\" GameplayUpdateRate=\"60\" />\r\n<Input SmoothMouse=\"true\" />\r\n<Gameplay FOV=\"90.000000\" />\r\n"));
            Put(flat,later,B("<Screen FullScreen=\"false\" Width=\"1\" />"));
            Func<string,string,string,Dictionary<string,object>> forcedRow=(s,k,v)=>new Dictionary<string,object>{{"Section",s},{"Key",k},{"Value",v}};
            Func<string,string,string,Dictionary<string,object>> forcedRecord=(file,gameFolder,backupName)=>new Dictionary<string,object>{
                {"Schema",1},{"Settings",file},{"GameDirectory",gameFolder},{"PreVrBackup",backupName},{"PreVrAbsent",false},{"Since",null},{"Restored",null},
                {"Forced",new object[]{forcedRow("Screen","Width","2560"),forcedRow("Screen","Height","1440"),forcedRow("Screen","FullScreen","false"),forcedRow("Screen","Vsync","false"),forcedRow("Screen","RefreshRate","144"),
                    forcedRow("Engine","LimitFPS","false"),forcedRow("Engine","GameplayUpdateRate","60"),forcedRow("Input","SmoothMouse","false"),forcedRow("Accessibility","AimAssist","0")}}};
            Put(flat,acct+".vr-forced.json",B(Json.Serialize(forcedRecord(acct,game,acctBackup))));
            // Missing backup, another game folder's record, and a missing settings file: each left exactly as it is.
            string lost="lost_user_settings.cfg",other="other_user_settings.cfg";
            Put(flat,lost,B(vrText));Put(flat,lost+".vr-forced.json",B(Json.Serialize(forcedRecord(lost,game,lost+".vr-backup-20250101T000000000-"+Guid.NewGuid().ToString("N")))));
            string otherBackup=other+".vr-backup-20250101T000000000-"+Guid.NewGuid().ToString("N");
            Put(flat,other,B(vrText));Put(flat,otherBackup,B("<Screen FullScreen=\"true\" />"));
            Put(flat,other+".vr-forced.json",B(Json.Serialize(forcedRecord(other,Path.Combine(suite,"another-game"),otherBackup))));
            Put(flat,"gone_user_settings.cfg.vr-forced.json",B(Json.Serialize(forcedRecord("gone_user_settings.cfg",game,"gone_user_settings.cfg.vr-backup-20250101T000000000-"+Guid.NewGuid().ToString("N")))));
            Package.Remove(game);Native(game);
            byte[] after=Read(flat,acct);
            Check(after.Take(3).SequenceEqual(bom),"Byte order mark not preserved");
            string expected="<Screen FullScreen=\"Borderless\" Width=\"1920\" Height=\"1080\" Vsync=\"adaptive\" />\r\n<Engine LimitFPS=\"true\" GameplayUpdateRate=\"60\" />\r\n"+
                            "<Input SmoothMouse=\"true\" />\r\n<Accessibility />\r\n<Gameplay FOV=\"70.000000\" />\r\n<BunkerVR FirstRunFit=\"2\" />\r\n";
            Check(Encoding.UTF8.GetString(after.Skip(3).ToArray())==expected,"Restored settings differ: "+Encoding.UTF8.GetString(after.Skip(3).ToArray()));
            Check(notes.Any(n=>n.StartsWith(acct+": restored 7")&&n.Contains("kept 1")&&n.Contains("Input.SmoothMouse")),"Restore summary missing");
            Check(Text(flat,lost)==vrText&&notes.Any(n=>n.StartsWith(lost)&&n.Contains("missing or unreadable")),"Missing backup not skipped with a message");
            Check(Text(flat,other)==vrText&&notes.Any(n=>n.StartsWith(other)&&n.Contains("another game folder")),"Another game folder's settings changed");
            Check(notes.Any(n=>n.StartsWith("gone_user_settings.cfg")&&n.Contains("missing")),"Missing settings file not reported");
            Check(Text(flat,acctBackup)!=null&&Text(flat,later)!=null,"Settings backups removed");
            Check(Text(flat,acct+".vr-forced.json").Contains("\"Restored\":\"2")&&!Text(flat,lost+".vr-forced.json").Contains("\"Restored\":\"2"),"Restore state not recorded");
            // Already restored: a second pass changes nothing.
            Put(flat,acct,B(vrText));Package.RestoreFlatSettings(game,flat);
            Check(Text(flat,acct)==vrText,"Restored record applied twice");
            Console.WriteLine("PASS uninstall restores unchanged VR-forced flat settings from the pre-VR backup; changed, unforced and other-folder keys kept; missing backup reported");
            // R88l (audit: Steam "Move install folder" made the receipt invalid and the restore skipped "another game
            // folder"): the receipt follows the folder, and records naming the former folder are restored unless an
            // installation still remains there (a copy keeps its own records).
            string moved=Path.Combine(suite,"moved-game"),flatM=Path.Combine(suite,"flat-moved");Directory.CreateDirectory(flatM);
            string mv="mv_user_settings.cfg",mvBackup=mv+".vr-backup-20250101T000000000-"+Guid.NewGuid().ToString("N");
            Action seedMoved=()=>{Put(flatM,mv,B(vrText));Put(flatM,mvBackup,Read(flat,acctBackup));Put(flatM,mv+".vr-forced.json",B(Json.Serialize(forcedRecord(mv,game,mvBackup))));};
            Package.Install(game,source,flatM);Directory.Move(game,moved);
            string unused;
            Check(Package.SettingsDirectory(moved,out unused)==flatM,"Moved installation's settings folder not read");
            Package.Install(moved,source,flatM);
            Check(Json.Deserialize<Receipt>(Text(moved,Transaction.Meta+"/receipt.json")).Root==Transaction.Root(moved),"Receipt not rebased onto the moved folder");
            Directory.Move(moved,game);Package.Install(game,source,flatM);
            // 1. The former folder still holds an installation (a copy): its records are left alone.
            seedMoved();Directory.Move(game,moved);Put(game,Transaction.Meta+"/receipt.json",B("{}"));notes.Clear();
            Package.Remove(moved);Native(moved);
            Check(Text(flatM,mv)==vrText&&notes.Any(n=>n.StartsWith(mv)&&n.Contains("another game folder"))&&notes.Any(n=>n.Contains("still holds a Bunker VR installation")),"A record of an installation still in the former folder was restored");
            Directory.Delete(game,true);Directory.Move(moved,game);
            // 2. The folder moved: the record naming the former folder is this installation's.
            Package.Install(game,source,flatM);seedMoved();Directory.Move(game,moved);notes.Clear();
            Package.Remove(moved);Native(moved);
            Check(Text(flatM,mv)==expected&&notes.Any(n=>n.StartsWith(mv+": restored 7")),"Record written before the folder moved not restored: "+Text(flatM,mv));
            Check(!Directory.Exists(Transaction.Safe(moved,Transaction.Meta)),"Installer metadata left after removal from the moved folder");
            Directory.Move(moved,game);
            Console.WriteLine("PASS moved game folder: receipt rebased for install and removal; its settings records restored, a remaining installation's left alone");
            // Remaining restore gaps (2026-11-28). The payload carries the real launcher settings script and a stub
            // injector reporting a 2560x1440 144 Hz desktop, so the no-record fallback runs the launcher's own list.
            byte[] realScript=File.ReadAllBytes(SettingsScript(args)),stub=StubInjector(suite);
            Func<string,long,byte[],Payload> withRuntime=(folder,build,script)=>{
                var p=Manifest(folder,build,"patch"+build,"runtime"+build,false);
                Put(folder,"settings.bin",script);Put(folder,"injector.bin",stub);
                p.Files.Add(new PayloadFile{Path="BunkerVR/Bunker-VR-Settings.ps1",Source="settings.bin",Hash=Transaction.Hash(script)});
                p.Files.Add(new PayloadFile{Path="BunkerVR/bunker_vr_injector.exe",Source="injector.bin",Hash=Transaction.Hash(stub)});
                Save(folder,p);return p;};
            Put(game,"config/main_init.cfg",B("<ConfigFiles\r\n\tGame = \"config/game.cfg\"\r\n\tDefaultUserSettings = \"config/default_user_settings.cfg\"\r\n/>\r\n<Directories\r\n\tMainSaveFolder = \"Main\"\r\n/>\r\n"));
            string defaults="<Debug ShowFPS=\"false\" />\r\n<Input InvertMouse=\"false\" SmoothMouse=\"true\" />\r\n<Graphics SSAOActive=\"true\" BloomActive=\"true\" />\r\n<Screen FullScreen=\"Borderless\" />\r\n";
            Put(game,"config/default_user_settings.cfg",B(defaults));
            string flat2=Path.Combine(suite,"flat-É2");Directory.CreateDirectory(flat2);
            withRuntime(source,10,realScript);Package.Install(game,source,flat2);notes.Clear();
            // 1. A file the launcher created (Epic/GOG Default_user_settings.cfg): back to the game's defaults.
            string created="Default_user_settings.cfg";
            Put(flat2,created,B("<Debug ShowFPS=\"false\" />\r\n<Input InvertMouse=\"false\" SmoothMouse=\"false\" />\r\n<Graphics SSAOActive=\"true\" BloomActive=\"false\" FilmGrainActive=\"false\" />\r\n"+
                "<Screen FullScreen=\"false\" Width=\"2560\" Height=\"1440\" Vsync=\"false\" RefreshRate=\"144\" />\r\n<Engine LimitFPS=\"false\" SleepWhenOutOfFocus=\"false\" GameplayUpdateRate=\"60\" />\r\n<Accessibility AimAssist=\"0\" />\r\n<BunkerVR FirstRunFit=\"2\" />\r\n"));
            var createdRecord=forcedRecord(created,game,null);createdRecord["PreVrAbsent"]=true;
            createdRecord["Forced"]=new object[]{forcedRow("Input","SmoothMouse","false"),forcedRow("Graphics","SSAOActive","false"),forcedRow("Graphics","BloomActive","false"),forcedRow("Graphics","FilmGrainActive","false"),
                forcedRow("Screen","FullScreen","false"),forcedRow("Screen","Width","2560"),forcedRow("Screen","Height","1440"),forcedRow("Screen","Vsync","false"),forcedRow("Screen","RefreshRate","144"),
                forcedRow("Engine","LimitFPS","false"),forcedRow("Engine","SleepWhenOutOfFocus","false"),forcedRow("Engine","GameplayUpdateRate","60"),forcedRow("Accessibility","AimAssist","0")};
            Put(flat2,created+".vr-forced.json",B(Json.Serialize(createdRecord)));
            // 2. No record (launches before records existed): the oldest backup is the pre-VR file and the keys are
            // those the current launcher forces now; AimAssist was changed by the player since (kept).
            string fb="fb_user_settings.cfg";
            string fbVr="<Input SmoothMouse=\"false\" />\r\n<Graphics SSAOActive=\"false\" BloomActive=\"false\" FilmGrainActive=\"false\" />\r\n<Screen FullScreen=\"false\" Width=\"2560\" Height=\"1440\" Vsync=\"false\" RefreshRate=\"144\" />\r\n"+
                        "<Engine LimitFPS=\"false\" SleepWhenOutOfFocus=\"false\" GameplayUpdateRate=\"60\" />\r\n<Accessibility AimAssist=\"2\" />\r\n<BunkerVR FirstRunFit=\"2\" />\r\n";
            string fbPre="<Input SmoothMouse=\"true\" />\r\n<Graphics SSAOActive=\"true\" BloomActive=\"true\" FilmGrainActive=\"true\" />\r\n<Screen FullScreen=\"Borderless\" Width=\"1920\" Height=\"1080\" Vsync=\"adaptive\" RefreshRate=\"60\" />\r\n"+
                         "<Engine LimitFPS=\"true\" SleepWhenOutOfFocus=\"true\" GameplayUpdateRate=\"60\" />\r\n<Accessibility AimAssist=\"3\" />\r\n";
            string fbExpected=fbPre.Replace("AimAssist=\"3\"","AimAssist=\"2\"")+"<BunkerVR FirstRunFit=\"2\" />\r\n";
            Action<string,string> seedFallback=(folder,name)=>{
                Put(folder,name,B(fbVr));
                Put(folder,name+".vr-backup-20240101T000000000-"+Guid.NewGuid().ToString("N"),B(fbPre));
                Put(folder,name+".vr-backup-20240105T000000000-"+Guid.NewGuid().ToString("N"),B(fbVr));};
            seedFallback(flat2,fb);
            // An oldest backup that already holds the VR values is no pre-VR copy (account file: skipped), and a
            // file without any backup was never changed by VR.
            Put(flat2,"vr_user_settings.cfg",B(fbVr));Put(flat2,"vr_user_settings.cfg.vr-backup-20240101T000000000-"+Guid.NewGuid().ToString("N"),B(fbVr));
            Put(flat2,"nob_user_settings.cfg",B(fbVr));
            // 3. Files given with -SettingsPath, listed by the launcher in the game folder.
            string elsewhere=Path.Combine(suite,"elsewhere-漢");Directory.CreateDirectory(elsewhere);
            string customBackup="custom.cfg.vr-backup-20250101T000000000-"+Guid.NewGuid().ToString("N"),brokenBackup="broken.cfg.vr-backup-20250101T000000000-"+Guid.NewGuid().ToString("N");
            string preText=Text(flat,acctBackup);
            Put(elsewhere,"custom.cfg",B(vrText));Put(elsewhere,customBackup,B(preText));Put(elsewhere,"custom.cfg.vr-forced.json",B(Json.Serialize(forcedRecord("custom.cfg",game,customBackup))));
            Put(elsewhere,"broken.cfg",B(vrText));Put(elsewhere,"broken.cfg.vr-forced.json",B(Json.Serialize(forcedRecord("broken.cfg",game,brokenBackup))));
            Put(game,"BunkerVR/settings-paths.json",B(Json.Serialize(new Dictionary<string,object>{{"Schema",1},{"Files",new[]{Path.Combine(elsewhere,"custom.cfg"),Path.Combine(elsewhere,"broken.cfg")}}})));
            Package.Remove(game);Native(game);
            Check(Text(flat2,created)=="<Debug ShowFPS=\"false\" />\r\n<Input InvertMouse=\"false\" SmoothMouse=\"true\" />\r\n<Graphics SSAOActive=\"true\" BloomActive=\"true\" />\r\n<Screen FullScreen=\"Borderless\" />\r\n<Engine />\r\n<Accessibility />\r\n<BunkerVR FirstRunFit=\"2\" />\r\n",
                  "Launcher-created file not restored to the game defaults: "+Text(flat2,created));
            Check(notes.Any(n=>n.StartsWith(created+": restored 12")&&n.Contains("config/default_user_settings.cfg")&&n.Contains("Graphics.SSAOActive")),"Game-default restore summary missing");
            Check(Text(game,"config/default_user_settings.cfg")==defaults,"The game's default settings file changed");
            Console.WriteLine("PASS launcher-created settings file: unchanged forced keys back to the game's defaults or removed, player change kept, file kept");
            Check(Text(flat2,fb)==fbExpected,"No-record fallback restore differs: "+Text(flat2,fb));
            var fbRecord=Json.Deserialize<Dictionary<string,object>>(Text(flat2,fb+".vr-forced.json"));
            Check(fbRecord["Fallback"] is bool&&(bool)fbRecord["Fallback"]&&((string)fbRecord["PreVrBackup"]).Contains(".vr-backup-20240101T")&&!String.IsNullOrEmpty(fbRecord["Restored"] as string),"Fallback record wrong");
            // kept 2 since the SMAA default (user 2026-11-28): the current launcher would force AntiAliasing=SMAA on
            // this never-recorded profile, its value differs, so it counts as the player's and is kept (= pre-VR value).
            Check(notes.Any(n=>n.StartsWith(fb+": restored 11")&&n.Contains("kept 2")&&n.Contains("no VR launch record")),"Fallback restore summary missing");
            Check(Text(flat2,"vr_user_settings.cfg")==fbVr&&notes.Any(n=>n.StartsWith("vr_user_settings.cfg")&&n.Contains("already holds the VR settings"))&&Text(flat2,"vr_user_settings.cfg.vr-forced.json")==null,"VR-state oldest backup used as pre-VR");
            Check(Text(flat2,"nob_user_settings.cfg")==fbVr&&notes.Any(n=>n.StartsWith("nob_user_settings.cfg")&&n.Contains("no settings backup")),"File without a backup not skipped with a message");
            Check(Directory.GetFiles(flat2,fb+".vr-backup-*").Length==2,"Settings backups removed");
            Console.WriteLine("PASS no-record fallback: current launcher's forced keys from the oldest backup; VR-state backup and no-backup files skipped with messages");
            Check(Text(elsewhere,"custom.cfg")==expected&&Text(elsewhere,"broken.cfg")==vrText,"-SettingsPath restore differs");
            Check(Text(game,"BunkerVR/settings-paths.json")!=null&&notes.Any(n=>n.Contains("settings-paths.json kept")),"List removed although a listed file was not restored");
            Put(elsewhere,brokenBackup,B(preText));Package.RestoreFlatSettings(game,null);
            Check(Text(elsewhere,"broken.cfg")==expected&&Text(game,"BunkerVR/settings-paths.json")==null&&Text(elsewhere,customBackup)!=null,"Listed file not restored on retry, or list not removed");
            Console.WriteLine("PASS -SettingsPath files restored through the launcher's game-folder list; list kept until every listed file is restored, then removed");
            // 4. The fallback uses the setup's own (current) launcher script: an installed older script without the
            // fallback derives nothing; the same install removed by a setup carrying the current payload restores.
            string flat3=Path.Combine(suite,"flat-3");Directory.CreateDirectory(flat3);seedFallback(flat3,fb);
            byte[] oldScript=B(Encoding.UTF8.GetString(realScript).Replace("function Write-BunkerVrFallbackForcedRecords","function Write-BunkerVrOlderName"));
            withRuntime(source,11,oldScript);Package.Install(game,source,flat3);notes.Clear();
            Package.Remove(game);Native(game);
            Check(Text(flat3,fb)==fbVr&&Text(flat3,fb+".vr-forced.json")==null&&notes.Any(n=>n.StartsWith(fb)&&n.Contains("cannot derive")),"Older installed script not reported");
            string current=Path.Combine(suite,"payload-current");withRuntime(current,13,realScript);
            withRuntime(source,12,oldScript);Package.Install(game,source,flat3);notes.Clear();
            Package.Remove(game,current);Native(game);
            Check(Text(flat3,fb)==fbExpected&&notes.Any(n=>n.StartsWith(fb+": restored 11")),"Setup payload script not used for the fallback");
            Console.WriteLine("PASS fallback uses the running setup's launcher script over an older installed one");
            // R88l (audit: Steam's alternate AmnesiaTheBunker_NoSteam.exe was not seen as a running game): a stand-in
            // process with that name blocks install, removal and the settings restore. It exits by itself after 60 s.
            string stand=Path.Combine(suite,"running");Directory.CreateDirectory(stand);
            using(var provider=new Microsoft.CSharp.CSharpCodeProvider()) {
                var options=new System.CodeDom.Compiler.CompilerParameters{GenerateExecutable=true,OutputAssembly=Path.Combine(stand,"AmnesiaTheBunker_NoSteam.exe")};
                if(provider.CompileAssemblyFromSource(options,"static class S{static void Main(){System.Threading.Thread.Sleep(60000);}}").Errors.HasErrors)throw new Exception("Stand-in game did not compile");
            }
            withRuntime(source,14,realScript);Package.Install(game,source,flat3);
            var standIn=System.Diagnostics.Process.Start(new System.Diagnostics.ProcessStartInfo(Path.Combine(stand,"AmnesiaTheBunker_NoSteam.exe")){UseShellExecute=false,CreateNoWindow=true});
            try {
                var wait=System.Diagnostics.Stopwatch.StartNew();
                while(!Package.GameRunning()&&wait.ElapsedMilliseconds<10000)System.Threading.Thread.Sleep(50);
                Check(Package.GameRunning(),"AmnesiaTheBunker_NoSteam not seen as a running game");
                Refused(()=>Package.Install(game,source));Refused(()=>Package.Remove(game));
                notes.Clear();Package.RestoreFlatSettings(game,flat3);
                Check(notes.Any(n=>n.Contains("is running")),"Settings restore ran while AmnesiaTheBunker_NoSteam was running");
                Check(Text(game,"BunkerVR/runtime.dll")=="runtime14","A refused change altered the installation");
            } finally {try{if(!standIn.HasExited){standIn.Kill();standIn.WaitForExit(10000);}}catch(InvalidOperationException){}standIn.Dispose();}
            Package.Remove(game);Native(game);
            Console.WriteLine("PASS AmnesiaTheBunker_NoSteam counts as a running game (install, removal, settings restore)");
            Package.Notice=m=>Console.WriteLine(m);
            Console.WriteLine("RESULT passed=21 root="+suite);return 0;
        }catch(Exception e){Console.Error.WriteLine(e);return 1;}
    }
}
