// SPDX-License-Identifier: GPL-3.0-or-later
// SOMA VR installer receipt/original-preservation model, adapted for Bunker.
using System;
using System.IO;
using System.Linq;
using System.Text;
using System.Diagnostics;
using System.Collections.Generic;
using System.Text.RegularExpressions;
using System.Web.Script.Serialization;
using System.Xml;

namespace BunkerVR.Installation {
public sealed class Edit {public string before,after;}
public sealed class PayloadFile {
    public string Path, Source, Hash, OriginalHash;
    public List<Edit> Edits; // null: opaque payload; non-null: exact UTF8 native patch
}
public sealed class Payload {
    public int Schema;
    public string Product,Version,ExecutableHash;
    public long Build;
    public List<PayloadFile> Files;
    public List<Dependency> Dependencies;
    public List<string> ExecutableHashes;
    public Dictionary<string,List<PayloadFile>> NativeVariants;
}
public sealed class Dependency {public string Path,Hash;}
public sealed class ManagedFile {public string Path,Hash,OriginalHash;}
public sealed class Receipt {
    public int Schema=1;
    public string Root,Version,PayloadHash,SettingsDirectory;
    public long Build;
    public List<ManagedFile> Files=new List<ManagedFile>();
    // R88l: the folder the receipt recorded when it differs from the folder it was read from (the game folder
    // moved, e.g. Steam "Move install folder"); never serialized.
    [ScriptIgnore] public string FormerRoot;
}
// R88l (audit: Epic/GOG default folders under C:\Program Files are writable only by administrators, and the
// asInvoker setup failed there): the setup stays asInvoker and restarts itself elevated, with the same
// arguments, only when it cannot write the selected game folder.
public static class Elevation {
    public static bool IsElevated() {
        using(var identity=System.Security.Principal.WindowsIdentity.GetCurrent())
            return new System.Security.Principal.WindowsPrincipal(identity).IsInRole(System.Security.Principal.WindowsBuiltInRole.Administrator);
    }
    // True when this (non-elevated) process cannot create a file in the game folder or in an existing mod or
    // installer folder there. A folder that cannot be checked for another reason is left to the operation's errors.
    public static bool Needed(string directory) {
        if(String.IsNullOrWhiteSpace(directory)||IsElevated())return false;
        string root;
        try{root=Transaction.Root(directory);}catch(Exception){return false;}
        if(!Directory.Exists(root))return false;
        foreach(string folder in new[]{root,Path.Combine(root,Transaction.Meta),Path.Combine(root,"BunkerVR")})
            if(Directory.Exists(folder)&&!Writable(folder))return true;
        return false;
    }
    static bool Writable(string folder) {
        string probe=Path.Combine(folder,".bvr-write-probe-"+Guid.NewGuid().ToString("N")+".tmp");
        try{using(new FileStream(probe,FileMode.CreateNew,FileAccess.Write,FileShare.None,1,FileOptions.DeleteOnClose)){}return true;}
        catch(UnauthorizedAccessException){return false;}
        catch(IOException){return true;}
    }
    // Starts this executable again through UAC ("runas") with the given arguments. wait: returns the elevated
    // process's exit code. Throws IOException when the player declines the prompt.
    public static int Restart(IEnumerable<string> arguments,bool wait) {
        string self;
        using(var current=Process.GetCurrentProcess())self=current.MainModule.FileName;
        var start=new ProcessStartInfo(self,String.Join(" ",arguments.Select(a=>Quote(a)))){UseShellExecute=true,Verb="runas",WorkingDirectory=Path.GetDirectoryName(self)};
        Process process;
        try{process=Process.Start(start);}
        catch(System.ComponentModel.Win32Exception e){
            if(e.NativeErrorCode==1223)throw new IOException("Administrator rights are needed for this game folder and were declined. No game files changed.");
            throw;
        }
        if(process==null)throw new IOException("Setup could not restart with administrator rights. No game files changed.");
        using(process){
            if(!wait)return 0;
            process.WaitForExit();return process.ExitCode;
        }
    }
    // Windows command-line quoting (CommandLineToArgvW rules), so a trailing backslash survives.
    internal static string Quote(string argument) {
        if(argument.Length>0&&argument.IndexOfAny(new[]{' ','\t','"'})<0)return argument;
        var text=new StringBuilder("\"");int slashes=0;
        foreach(char c in argument) {
            if(c=='\\'){++slashes;continue;}
            text.Append('\\',c=='"'?slashes*2+1:slashes).Append(c);slashes=0;
        }
        return text.Append('\\',slashes*2).Append('"').ToString();
    }
}
public static class Package {
    public const string SupportedExecutable="0ff4a67d332fe8490f69d3a8219bacef120195729a7fcd62b1399455256ae519";
    public const string EpicExecutable="377664ba3e6fc84d4f9b04a75a1534868467106e7135fa951167e2c223c2dbd5";
    static readonly string[] NativePaths={"BunkerVR/bunker_vr.dll","BunkerVR/bunker_vr_injector.exe"};
    static readonly JavaScriptSerializer Json=new JavaScriptSerializer {MaxJsonLength=16*1024*1024};
    static readonly UTF8Encoding Utf8=new UTF8Encoding(false,true);
    const string ReceiptPath=Transaction.Meta+"/receipt.json";
    static bool Digest(string hash){return hash!=null&&hash.Length==64&&hash.All(c=>(c>='0'&&c<='9')||(c>='a'&&c<='f'));}
    static byte[] Read(string root,string path){string full=Transaction.Safe(root,path);return File.Exists(full)?File.ReadAllBytes(full):null;}
    static void Reject(string message){throw new IOException(message);}
    public static string ValidateGame(string directory){return CheckGame(directory,true);}
    // R88l (audit: Steam ships the Epic binary as AmnesiaTheBunker_NoSteam.exe and players start it directly; only
    // AmnesiaTheBunker was checked): either executable counts as a running game.
    static readonly string[] GameProcesses={"AmnesiaTheBunker","AmnesiaTheBunker_NoSteam"};
    public static bool GameRunning() {
        bool running=false;
        foreach(string name in GameProcesses)foreach(var process in Process.GetProcessesByName(name))using(process)running=true;
        return running;
    }
    // identity false (R88l, audit: after a game patch or Steam "verify files" the executable is unknown, removal was
    // refused, and BunkerVR/, the mod folders and the installer metadata stayed): removal and recovery need no
    // executable identity; the receipt (or the pending journal) identifies the installation. Install, repair and
    // update still require a supported executable.
    static string CheckGame(string directory,bool identity) {
        string root=Transaction.Root(directory);
        byte[] executable=Read(root,"AmnesiaTheBunker.exe");
        string hash=Transaction.Hash(executable);
        if(identity && hash!=SupportedExecutable && hash!=EpicExecutable)Reject("Unsupported Amnesia: The Bunker executable. No game files changed.");
        if(!Directory.Exists(Transaction.Safe(root,"script"))||!File.Exists(Transaction.Safe(root,"config/default_user_settings.cfg")))
            Reject("Select the game installation containing script and config folders.");
        if(GameRunning())Reject("Close Amnesia: The Bunker before changing the installation. The installer will not stop it.");
        return hash;
    }
    static void Destination(string root,string path,HashSet<string> seen) {
        Transaction.Safe(root,path);
        string lower=path.ToLowerInvariant();
        bool allowed=lower.StartsWith("bunkervr/")||lower.StartsWith("script/")||lower.StartsWith("maps/")||lower.StartsWith("entities/")||lower.StartsWith("particles/bunker_vr/")||lower.StartsWith("sounds/bunker_vr/");
        if(!allowed||lower.StartsWith("bunkervr/logs/")||lower.EndsWith(".cfg")||lower.EndsWith(".ini")||lower.EndsWith(".log"))
            Reject("Not a managed mod payload path: "+path);
        if(!seen.Add(path))Reject("Duplicate payload destination: "+path);
        foreach(string other in seen)if(other!=path&&(other.StartsWith(path+"/",StringComparison.OrdinalIgnoreCase)||path.StartsWith(other+"/",StringComparison.OrdinalIgnoreCase)))
            Reject("Overlapping payload destinations");
    }
    static Receipt Load(string root,byte[] encoded) {
        if(encoded==null)return null;
        Receipt receipt=Json.Deserialize<Receipt>(Utf8.GetString(encoded));
        if(receipt==null||receipt.Schema!=1||receipt.Build<=0||!Digest(receipt.PayloadHash)||receipt.Files==null||
           String.IsNullOrWhiteSpace(receipt.Root)||!Path.IsPathRooted(receipt.Root))Reject("Invalid installation receipt");
        // R88l (audit: after Steam "Move install folder" every installer action refused the receipt): the receipt is
        // only ever read from this folder's own .bunker-vr-installer, so it moved (or was copied) with the folder.
        // Its paths are relative and every managed file is still verified by hash before it changes, so it is
        // rebased onto this folder; the recorded folder is kept for the settings-record match (FormerRoot).
        string recorded=Folder(receipt.Root);
        if(recorded==null)Reject("Invalid installation receipt");
        if(!String.Equals(recorded,root,StringComparison.OrdinalIgnoreCase)){receipt.FormerRoot=recorded;receipt.Root=root;}
        var seen=new HashSet<string>(StringComparer.OrdinalIgnoreCase);
        foreach(var f in receipt.Files) {
            if(f==null||!Digest(f.Hash)||(f.OriginalHash!=null&&!Digest(f.OriginalHash)))Reject("Invalid managed file receipt");
            Destination(root,f.Path,seen);
        }
        return receipt;
    }
    // A full folder path without its trailing separator; no file-system access (the folder may be gone). Null if invalid.
    static string Folder(string path) {
        try {
            string full=Path.GetFullPath(path);
            return full.Length>Path.GetPathRoot(full).Length?full.TrimEnd('\\','/'):full;
        } catch(ArgumentException){return null;} catch(NotSupportedException){return null;} catch(PathTooLongException){return null;}
    }
    // Mod-owned folders (new files, no native original): the runtime, mod
    // entities/particles/sounds and the mod's VR test range map.
    static bool ModOwned(string path) {
        foreach(string prefix in new[]{"BunkerVR/","entities/bunker_vr/","particles/bunker_vr/","sounds/bunker_vr/","maps/bunker_vr_testrange/"})
            if(path.StartsWith(prefix,StringComparison.OrdinalIgnoreCase))return true;
        return false;
    }
    // R88d: what a managed file returns to when it leaves the installation. A mod-owned file is
    // deleted, even if an older receipt recorded a pre-existing copy as its original.
    static byte[] Restored(string root,ManagedFile file){return ModOwned(file.Path)?null:Original(root,file);}
    static byte[] Original(string root,ManagedFile file) {
        if(file.OriginalHash==null)return null;
        byte[] bytes=Read(root,Transaction.Meta+"/original/"+file.OriginalHash);
        if(Transaction.Hash(bytes)!=file.OriginalHash)Reject("Original backup missing or damaged: "+file.Path);
        return bytes;
    }
    static byte[] Patch(byte[] original,PayloadFile file) {
        if(original==null||Transaction.Hash(original)!=file.OriginalHash||file.Edits.Count==0)
            Reject("Native original differs: "+file.Path);
        string text=Utf8.GetString(original);
        foreach(Edit edit in file.Edits) {
            if(edit==null||String.IsNullOrEmpty(edit.before)||edit.after==null)Reject("Invalid script edit");
            int start=text.IndexOf(edit.before,StringComparison.Ordinal);
            if(start<0||text.IndexOf(edit.before,start+1,StringComparison.Ordinal)>=0)Reject("Script anchor is not unique: "+file.Path);
            text=text.Substring(0,start)+edit.after+text.Substring(start+edit.before.Length);
        }
        byte[] result=Utf8.GetBytes(text);
        if(Transaction.Hash(result)!=file.Hash)Reject("Patched result checksum differs: "+file.Path);
        return result;
    }
    // R88l (audit: the setup window filled in a recorded settings folder that no longer exists, then Install refused
    // "Choose an existing settings folder"): a recorded folder that is gone is returned in `missing` instead, and
    // the caller uses the Documents profile, as an update does since R88i.
    internal static string SettingsDirectory(string directory,out string missing) {
        string root=Transaction.Root(directory);missing=null;
        var receipt=Load(root,Read(root,ReceiptPath));
        string recorded=receipt==null ? null : receipt.SettingsDirectory;
        if(!String.IsNullOrWhiteSpace(recorded)&&(!Path.IsPathRooted(recorded)||!Directory.Exists(recorded))){missing=recorded;return null;}
        return recorded;
    }
    static void SelectNativeFiles(Payload payload,string identity) {
        if(payload.Schema==1){
            if(payload.ExecutableHash!=identity || payload.ExecutableHash!=SupportedExecutable)
                Reject("This installer was built for a different edition of Amnesia: The Bunker.");
            if(payload.ExecutableHashes!=null || payload.NativeVariants!=null)Reject("Unexpected edition records.");
            return;
        }
        if(payload.Schema!=2 || payload.ExecutableHash!=SupportedExecutable || payload.ExecutableHashes==null ||
           payload.ExecutableHashes.Count!=2 || !new HashSet<string>(payload.ExecutableHashes).SetEquals(new[]{SupportedExecutable,EpicExecutable}) ||
           payload.NativeVariants==null || payload.NativeVariants.Count!=1 || !payload.NativeVariants.ContainsKey(EpicExecutable))
            Reject("Incomplete storefront manifest.");
        var alternate=payload.NativeVariants[EpicExecutable];
        if(alternate==null || alternate.Count!=NativePaths.Length)Reject("Incomplete Epic native payload.");
        foreach(string path in NativePaths){
            var normal=payload.Files.Where(f=>f!=null && f.Path==path).ToList();
            var variant=alternate.Where(f=>f!=null && f.Path==path).ToList();
            if(normal.Count!=1 || variant.Count!=1)Reject("Missing or duplicate edition binary: "+path);
            foreach(var item in new[]{normal[0],variant[0]}){
                if(!Digest(item.Hash) || item.Source!="files/"+item.Hash+".bin" || item.Edits!=null || item.OriginalHash!=null)
                    Reject("Invalid edition binary: "+path);
            }
            if(path==NativePaths[0] && normal[0].Hash==variant[0].Hash)Reject("Epic runtime duplicates the Steam runtime.");
            if(identity==EpicExecutable)payload.Files[payload.Files.IndexOf(normal[0])]=variant[0];
        }
    }
    public static void Install(string directory,string source,string settingsDirectory=null, long? expectedBuild=null) {
        string root=Transaction.Root(directory);string identity=ValidateGame(root);
        if(Directory.Exists(Transaction.Safe(root,Transaction.Meta+"/pending")))Reject("Recover the interrupted installation before continuing.");
        byte[] manifest=Read(source,"installer-manifest.json");
        if(manifest==null)Reject("Missing payload manifest");
        Payload payload=Json.Deserialize<Payload>(Utf8.GetString(manifest));
        if(payload==null||payload.Product!="BunkerVR"||payload.Build<=0||String.IsNullOrWhiteSpace(payload.Version)||
           payload.Files==null||payload.Files.Count==0)Reject("Unsupported payload manifest");
        SelectNativeFiles(payload,identity);
        if(expectedBuild.HasValue && payload.Build!=expectedBuild.Value)Reject("Embedded payload build mismatch.");
        byte[] receiptBytes=Read(root,ReceiptPath);Receipt previous=Load(root,receiptBytes);
        if(previous!=null&&previous.FormerRoot!=null)Notice("The installation record names "+previous.FormerRoot+" (the game folder moved); it now records "+root+".");
        string payloadHash=Transaction.Hash(manifest);
        if(previous!=null&&(previous.Build>payload.Build||(previous.Build==payload.Build&&previous.PayloadHash!=payloadHash)))
            Reject("Downgrade or different payload using an installed build number refused.");
        var old=previous==null?new Dictionary<string,ManagedFile>(StringComparer.OrdinalIgnoreCase):previous.Files.ToDictionary(f=>f.Path,StringComparer.OrdinalIgnoreCase);
        var seen=new HashSet<string>(StringComparer.OrdinalIgnoreCase);
        var changes=new Dictionary<string,Change>(StringComparer.OrdinalIgnoreCase);
        string settings=settingsDirectory;
        if(settings==null && previous!=null) {
            settings=previous.SettingsDirectory;
            // R88i (audit: a recorded custom settings folder that no longer exists rejected every update, and the
            // updater then stopped the launch): an update (no folder given) falls back to the detected Documents
            // profile. A folder the player chooses now must still exist.
            if(!String.IsNullOrWhiteSpace(settings)&&(!Path.IsPathRooted(settings)||!Directory.Exists(settings))) {
                Notice("The recorded settings folder no longer exists; using the Documents profile: "+settings);
                settings=null;
            }
        }
        if(!String.IsNullOrWhiteSpace(settings)){
            if(!Path.IsPathRooted(settings)||!Directory.Exists(settings))Reject("Choose an existing settings folder.");
            settings=Path.GetFullPath(settings);
        }else settings=null;
        var next=new Receipt{Root=root,Build=payload.Build,Version=payload.Version,PayloadHash=payloadHash,SettingsDirectory=settings};
        var dependencies=new HashSet<string>(StringComparer.OrdinalIgnoreCase);
        foreach(var dependency in payload.Dependencies??new List<Dependency>()) {
            if(dependency==null||!Digest(dependency.Hash)||!dependencies.Add(dependency.Path))Reject("Invalid native dependency");
            if(Transaction.Hash(Read(root,dependency.Path))!=dependency.Hash)Reject("Native dependency differs: "+dependency.Path);
        }
        foreach(var file in payload.Files) {
            if(file==null||!Digest(file.Hash)||(file.OriginalHash!=null&&!Digest(file.OriginalHash)))Reject("Invalid payload file");
            Destination(root,file.Path,seen);
            bool native=!ModOwned(file.Path);
            if(native&&file.OriginalHash==null)Reject("Native game replacement needs original identity: "+file.Path);
            if(file.Edits!=null&&(file.Source!=null||file.OriginalHash==null||!file.Path.EndsWith(".hps",StringComparison.OrdinalIgnoreCase)))Reject("Invalid native script patch");
            byte[] current=Read(root,file.Path);string currentHash=Transaction.Hash(current);ManagedFile prior;
            bool managed=old.TryGetValue(file.Path,out prior);
            // R88d (user: "the VR installer's uninstall ... doesn't perform a clean uninstall, so I'm
            // unable to install another version"): a file already present in a mod-owned folder
            // before the first install (an earlier copy of this mod) was adopted as its "original",
            // so uninstall put that old copy back and every later install refused it as an
            // unmanaged file. Mod-owned paths have no native original: nothing is backed up or
            // restored for them, a leftover there is replaced, and removal deletes them.
            byte[] original=native?(managed?Original(root,prior):current):null;
            string originalHash=Transaction.Hash(original);
            if(managed) {
                if(currentHash!=null&&currentHash!=prior.Hash&&currentHash!=prior.OriginalHash)Reject("Managed file has other edits: "+file.Path);
                if(file.OriginalHash!=null&&file.OriginalHash!=prior.OriginalHash)Reject("Payload original differs from saved native file: "+file.Path);
            } else if(file.OriginalHash!=null&&originalHash!=file.OriginalHash)Reject("Native file differs: "+file.Path);
            byte[] data;
            if(file.Edits!=null)data=Patch(original,file);
            else {
                if(file.Source==null)Reject("Payload file has no source");
                data=Read(source,file.Source);
                if(Transaction.Hash(data)!=file.Hash)Reject("Payload checksum mismatch: "+file.Path);
            }
            if(native&&!managed&&file.OriginalHash==null&&currentHash!=null&&currentHash!=file.Hash)
                Reject("Unmanaged file already exists: "+file.Path);
            if(original!=null) {
                string backup=Transaction.Meta+"/original/"+originalHash;
                byte[] saved=Read(root,backup);
                if(saved!=null&&Transaction.Hash(saved)!=originalHash)Reject("Original backup is damaged: "+file.Path);
                if(saved==null&&!changes.ContainsKey(backup))changes.Add(backup,new Change{Path=backup,Before=null,Data=original});
            }
            // R88i (audit): a file already holding its target content is not rewritten (nor backed up again).
            if(currentHash!=file.Hash)changes.Add(file.Path,new Change{Path=file.Path,Before=currentHash,Data=data});
            next.Files.Add(new ManagedFile{Path=file.Path,Hash=file.Hash,OriginalHash=originalHash});
        }
        foreach(var file in old.Values.Where(f=>!seen.Contains(f.Path))) {
            byte[] current=Read(root,file.Path);string hash=Transaction.Hash(current);
            if(hash!=null&&hash!=file.Hash&&hash!=file.OriginalHash)Reject("Obsolete managed file has other edits: "+file.Path);
            changes.Add(file.Path,new Change{Path=file.Path,Before=hash,Data=Restored(root,file)});
        }
        changes.Add(ReceiptPath,new Change{Path=ReceiptPath,Before=Transaction.Hash(receiptBytes),Data=Utf8.GetBytes(Json.Serialize(next))});
        Transaction.Commit(root,changes.Values);
    }
    // source: the payload folder of the running setup (its Bunker-VR-Settings.ps1 is the current launcher's
    // forced-settings list for the no-record fallback); null uses the installed copy.
    public static void Remove(string directory,string source=null) {
        string root=Transaction.Root(directory);string identity=CheckGame(root,false);
        byte[] encoded=Read(root,ReceiptPath);Receipt receipt=Load(root,encoded);
        if(receipt==null)Reject("No installer-managed Bunker VR installation here.");
        if(identity!=SupportedExecutable&&identity!=EpicExecutable)
            Notice("The game executable is not a supported version (a game update or a file check may have replaced it); the mod is removed as recorded by its installation receipt.");
        // R88l: settings records written before the game folder moved name the former folder. They are this
        // installation's only while no installation remains there (a copied folder keeps its own records).
        string former=receipt.FormerRoot;
        if(former!=null) {
            bool other=false;
            try{other=File.Exists(Path.Combine(former,Transaction.Meta,"receipt.json"))||File.Exists(Path.Combine(former,"BunkerVR","bunker_vr_injector.exe"));}
            catch(Exception){other=true;}
            Notice(other?"The recorded game folder "+former+" still holds a Bunker VR installation; flat-game settings recorded for it are left to that installation."
                        :"The game folder moved from "+former+"; flat-game settings recorded there are restored as this installation's.");
            if(other)former=null;
        }
        var changes=new List<Change>();
        foreach(var file in receipt.Files) {
            string current=Transaction.Hash(Read(root,file.Path));
            if(current!=null&&current!=file.Hash&&current!=file.OriginalHash)Reject("Managed file has other edits; preserved: "+file.Path);
            changes.Add(new Change{Path=file.Path,Before=current,Data=Restored(root,file)});
        }
        changes.Add(new Change{Path=ReceiptPath,Before=Transaction.Hash(encoded),Data=null});
        // Before the runtime goes (the fallback needs the installed injector for the display mode): settings
        // files prepared by VR launches that predate the .vr-forced.json record get one derived now.
        string profile=null;
        try{profile=FlatProfile(root,receipt.SettingsDirectory);}
        catch(Exception missing){Notice("The settings folder could not be determined; its flat-game settings are left unchanged: "+missing.Message);}
        if(profile!=null) {
            try{WriteFallbackRecords(root,receipt,source,profile);}
            catch(Exception fallback){Notice("Settings without a VR launch record were left unchanged: "+fallback.Message);}
        }
        Transaction.Commit(root,changes);
        // User decision 2026-11-28 ("Restore originals"): once the mod files are gone, the flat settings the
        // VR launcher forced go back to their pre-VR values. A restore failure never fails the removal.
        try {RestoreFlatSettings(root,profile,former);}
        catch(Exception restore){Notice("Flat-game settings were not restored: "+restore.Message);}
        // R88i (audit: "not a clean uninstall"): every managed file is restored or deleted and verified, so
        // the original backups and history are no longer needed. A cleanup failure leaves a removed mod.
        try {Transaction.ClearMetadata(root,ReceiptPath);}
        catch(Exception cleanup){Notice("Installer metadata was not removed: "+cleanup.Message);}
        // R88l (audit: uninstall left BunkerVR\logs, BunkerVR\support and empty mod folders): what the mod itself
        // generated in the game folder goes too; anything else (player files) is kept with its folder.
        try {RemoveGenerated(root);}
        catch(Exception cleanup){Notice("Bunker VR logs or empty mod folders were not removed: "+cleanup.Message);}
    }
    // Strict names of files the mod's runtime, launcher and support collector write (Bunker-VR-Support.ps1
    // Remove-BunkerOldLogs; run logs incl. the old <pid>.log-<tick>.N and new <pid>.log.N rotations).
    static readonly Regex LogName=new Regex(@"^(session-[0-9a-f]{32}\.json|bunker-vr-[0-9]+(-before-[0-9a-f]+-[0-9]+)?\.log(-[0-9]+)?(\.[1-3])?|bunker-vr-[0-9]+-crash\.log|bunker-vr-[0-9]+\.dmp|bunker-vr-[0-9]+-cpu\.txt|write-probe-[0-9a-f]{32}\.tmp)$",RegexOptions.IgnoreCase);
    static readonly Regex SupportName=new Regex(@"^(Bunker-VR-support-[0-9]{8}-[0-9]{6}-[0-9a-f]{32}\.zip|write-probe-[0-9a-f]{32}\.tmp)$",RegexOptions.IgnoreCase);
    static bool Linked(string path){return (File.GetAttributes(path)&FileAttributes.ReparsePoint)!=0;}
    // Deletes the matching files directly in folder (never through a link), then the folder if it is empty.
    static void DeleteMatching(string folder,Regex name) {
        if(!Directory.Exists(folder)||Linked(folder))return;
        foreach(string file in Directory.GetFiles(folder))
            if(name.IsMatch(Path.GetFileName(file))&&!Linked(file)){File.SetAttributes(file,FileAttributes.Normal);File.Delete(file);}
        if(!Directory.EnumerateFileSystemEntries(folder).Any())Directory.Delete(folder,false);
    }
    // Deletes every empty folder below folder (bottom-up, never through a link), then folder itself if empty.
    static void DeleteEmptyFolders(string folder) {
        if(!Directory.Exists(folder)||Linked(folder))return;
        foreach(string sub in Directory.GetDirectories(folder))DeleteEmptyFolders(sub);
        if(!Directory.EnumerateFileSystemEntries(folder).Any())Directory.Delete(folder,false);
    }
    static void RemoveGenerated(string root) {
        string logs=Transaction.Safe(root,"BunkerVR/logs");
        if(Directory.Exists(logs)&&!Linked(logs)) {
            foreach(string native in Directory.GetDirectories(logs)) {
                if(!Regex.IsMatch(Path.GetFileName(native),"^native-[0-9a-f]{32}$")||Linked(native))continue;
                var entries=Directory.GetFileSystemEntries(native);
                if(entries.All(e=>File.Exists(e)&&!Linked(e)&&(Path.GetFileName(e)=="Bunker-native.log"||Path.GetFileName(e)=="Bunker-native-status.json"))) {
                    foreach(string file in entries)File.Delete(file);
                    Directory.Delete(native,false);
                }
            }
            DeleteMatching(logs,LogName);
            if(Directory.Exists(logs))Notice("BunkerVR\\logs kept: it holds files the mod did not create.");
        }
        DeleteMatching(Transaction.Safe(root,"BunkerVR/support"),SupportName);
        foreach(string folder in new[]{"entities/bunker_vr","particles/bunker_vr","sounds/bunker_vr","maps/bunker_vr_testrange","BunkerVR"})
            DeleteEmptyFolders(Transaction.Safe(root,folder));
    }
    // R88l (audit: uninstall left Documents\BunkerVR\ControllerHints): the per-user controller-model cache the
    // launcher's --watch-controller-models helper writes (<model>_<side>\bvr_ctrl_<model>_<side>_<n>.msh). It is
    // shared by every Bunker VR game folder of this user, so the setup removes it only when no other installation
    // remains (it is rebuilt on the next VR launch). Also this folder's support-collector fallback output
    // (Documents\Bunker VR Support\<key>, Bunker-VR-Support.ps1 Get-BunkerSupportFallbackDirectory).
    public static void RemoveUserCaches(string directory,IEnumerable<string> installations) {
        string root=Transaction.Root(directory);
        string documents=Environment.GetFolderPath(Environment.SpecialFolder.MyDocuments,Environment.SpecialFolderOption.DoNotVerify);
        if(String.IsNullOrEmpty(documents))return;
        try {
            string runtime=Path.Combine(root,"BunkerVR");
            byte[] key;
            using(var sha=System.Security.Cryptography.SHA256.Create())key=sha.ComputeHash(Encoding.UTF8.GetBytes(runtime.ToUpperInvariant()));
            string support=Path.Combine(documents,"Bunker VR Support",BitConverter.ToString(key).Replace("-","").ToLowerInvariant());
            DeleteMatching(support,SupportName);
            DeleteEmptyFolders(Path.Combine(documents,"Bunker VR Support"));
        } catch(Exception e){Notice("Collected support files in Documents were not removed: "+e.Message);}
        string other=null;
        foreach(string candidate in installations??new string[0]) {
            try {
                string full=Transaction.Root(candidate);
                if(!String.Equals(full,root,StringComparison.OrdinalIgnoreCase)&&File.Exists(Path.Combine(full,Transaction.Meta,"receipt.json"))){other=full;break;}
            } catch(Exception){}
        }
        if(other!=null){Notice("Documents\\BunkerVR\\ControllerHints kept: Bunker VR is still installed in "+other+".");return;}
        try{RemoveControllerHints(documents);}
        catch(Exception e){Notice("Documents\\BunkerVR\\ControllerHints was not removed: "+e.Message);}
    }
    internal static void RemoveControllerHints(string documents) {
        string mine=Path.Combine(documents,"BunkerVR"),hints=Path.Combine(mine,"ControllerHints");
        if(!Directory.Exists(hints)||Linked(hints))return;
        foreach(string model in Directory.GetDirectories(hints)) {
            string name=Path.GetFileName(model);
            var match=Regex.Match(name,"^([0-9]+)_([0-9]+)$");
            if(!match.Success)continue;
            DeleteMatching(model,new Regex("^bvr_ctrl_"+match.Groups[1].Value+"_"+match.Groups[2].Value+@"_[0-9]+\.msh(\.[0-9]+\.tmp)?$",RegexOptions.IgnoreCase));
        }
        if(!Directory.EnumerateFileSystemEntries(hints).Any())Directory.Delete(hints,false);
        else Notice("Documents\\BunkerVR\\ControllerHints kept: it holds files the mod did not create.");
        if(Directory.Exists(mine)&&!Linked(mine)&&!Directory.EnumerateFileSystemEntries(mine).Any())Directory.Delete(mine,false);
    }
    // Messages for the player (the setup window shows and logs them; the command prints them).
    public static Action<string> Notice=message=>Console.WriteLine(message);
    // The profile the launcher's settings repair uses for the main game (Bunker-VR-Settings.ps1,
    // Get-BunkerVrProfileDirectory): the installer-recorded folder while it exists, else
    // Documents\My Games\Amnesia The Bunker\<MainSaveFolder of config/main_init.cfg>.
    static string FlatProfile(string root,string recorded) {
        string init=Transaction.Safe(root,"config/main_init.cfg");
        if(!File.Exists(init)){Notice("config/main_init.cfg is missing; flat-game settings left unchanged.");return null;}
        var match=Regex.Match(File.ReadAllText(init),"MainSaveFolder\\s*=\\s*\"([^\"]+)\"");
        string folder=match.Success?match.Groups[1].Value:null;
        if(folder==null||Path.IsPathRooted(folder)||Regex.IsMatch(folder,@"(^|[\\/])\.\.([\\/]|$)")||folder.Contains(":")) {
            Notice("No valid MainSaveFolder in config/main_init.cfg; flat-game settings left unchanged.");return null;
        }
        if(String.Equals(folder,"Main",StringComparison.OrdinalIgnoreCase)&&!String.IsNullOrWhiteSpace(recorded)&&Path.IsPathRooted(recorded)&&Directory.Exists(recorded))
            return recorded;
        string documents=Environment.GetFolderPath(Environment.SpecialFolder.MyDocuments,Environment.SpecialFolderOption.DoNotVerify);
        if(String.IsNullOrEmpty(documents)){Notice("The Documents folder could not be located; flat-game settings left unchanged.");return null;}
        return Path.Combine(documents,"My Games","Amnesia The Bunker",folder);
    }
    sealed class Forced {public string Section,Key,Value;}
    const string SettingsScript="BunkerVR/Bunker-VR-Settings.ps1",SettingsList="BunkerVR/settings-paths.json";
    // Settings files a VR launch prepared before launches wrote records: no record, but a .vr-backup- (only the
    // launcher makes those). Runs Write-BunkerVrFallbackForcedRecords from the current launcher's
    // Bunker-VR-Settings.ps1 (the setup's payload copy, else the installed one, each hash-verified), so the
    // forced-key list stays the launcher's own (Get-BunkerVrSettingsChanges). It writes ordinary records,
    // marked Fallback, which RestoreFlatSettings then applies after the mod files are removed.
    static void WriteFallbackRecords(string root,Receipt receipt,string source,string profile) {
        if(!Directory.Exists(profile))return;
        var unrecorded=Directory.GetFiles(profile).Select(Path.GetFileName).Where(n=>Regex.IsMatch(n,@"^.+_user_settings\.cfg$",RegexOptions.IgnoreCase)&&!File.Exists(Path.Combine(profile,n+".vr-forced.json"))).OrderBy(n=>n,StringComparer.Ordinal).ToList();
        if(unrecorded.Count==0)return;
        var backedUp=unrecorded.Where(n=>Directory.GetFiles(profile,n+".vr-backup-*").Any(p=>Regex.IsMatch(Path.GetFileName(p),"^"+Regex.Escape(n)+@"\.vr-backup-[0-9]{8}T[0-9]{9}-[0-9a-f]{32}$",RegexOptions.IgnoreCase))).ToList();
        Action<string> skip=why=>{foreach(string name in unrecorded)Notice(name+": no record of VR-forced settings"+(backedUp.Contains(name)?"; "+why:" and no settings backup")+"; left unchanged.");};
        if(backedUp.Count==0){skip(null);return;}
        byte[] script=null;
        if(source!=null) {
            byte[] manifest=Read(source,"installer-manifest.json");
            Payload payload=manifest==null?null:Json.Deserialize<Payload>(Utf8.GetString(manifest));
            var entry=payload==null||payload.Files==null?null:payload.Files.FirstOrDefault(f=>f!=null&&f.Path==SettingsScript&&f.Source!=null);
            byte[] data=entry==null?null:Read(source,entry.Source);
            if(data!=null&&Transaction.Hash(data)==entry.Hash)script=data;
        }
        if(script==null) {
            var installed=receipt.Files.FirstOrDefault(f=>String.Equals(f.Path,SettingsScript,StringComparison.OrdinalIgnoreCase));
            byte[] data=installed==null?null:Read(root,installed.Path);
            if(data!=null&&Transaction.Hash(data)==installed.Hash)script=data;
        }
        if(script==null||!Utf8.GetString(Strip(script)).Contains("function Write-BunkerVrFallbackForcedRecords")){skip("this launcher version cannot derive one");return;}
        string launcher=Transaction.Safe(root,"BunkerVR/bunker_vr_injector.exe");
        string shell=Path.Combine(Environment.SystemDirectory,"WindowsPowerShell","v1.0","powershell.exe");
        if(!File.Exists(launcher)||!File.Exists(shell)){skip("the VR launcher or Windows PowerShell is missing");return;}
        string temp=Path.Combine(Path.GetTempPath(),"bvr-restore-"+Guid.NewGuid().ToString("N"));
        try {
            Directory.CreateDirectory(temp);
            string copy=Path.Combine(temp,"Bunker-VR-Settings.ps1");File.WriteAllBytes(copy,script);
            var start=new ProcessStartInfo(shell,"-NoProfile -NonInteractive -ExecutionPolicy Bypass -Command \"$ErrorActionPreference='Stop';"+
                "[Console]::OutputEncoding=New-Object Text.UTF8Encoding($false);. $env:BVR_RESTORE_SCRIPT;"+
                "Write-BunkerVrFallbackForcedRecords -GameDirectory $env:BVR_RESTORE_GAME -Launcher $env:BVR_RESTORE_LAUNCHER -Profile $env:BVR_RESTORE_PROFILE 3>&1\"")
                {UseShellExecute=false,CreateNoWindow=true,RedirectStandardOutput=true,RedirectStandardError=true,StandardOutputEncoding=new UTF8Encoding(false),StandardErrorEncoding=new UTF8Encoding(false),WorkingDirectory=temp};
            // Paths go through the environment, never the command line (quoting, Unicode).
            start.EnvironmentVariables["BVR_RESTORE_SCRIPT"]=copy;start.EnvironmentVariables["BVR_RESTORE_GAME"]=root;
            start.EnvironmentVariables["BVR_RESTORE_LAUNCHER"]=launcher;start.EnvironmentVariables["BVR_RESTORE_PROFILE"]=profile;
            using(var process=Process.Start(start)) {
                var error=process.StandardError.ReadToEndAsync();
                var output=process.StandardOutput.ReadToEndAsync();
                if(!process.WaitForExit(120000)){try{process.Kill();}catch(InvalidOperationException){}skip("deriving the record timed out");return;}
                process.WaitForExit();
                foreach(string line in output.Result.Split('\n').Select(l=>l.Trim().TrimStart('\uFEFF')).Where(l=>l.Length>0))Notice(line);
                if(process.ExitCode!=0)skip("deriving the record failed ("+error.Result.Trim()+")");
            }
        } finally {try{if(Directory.Exists(temp))Directory.Delete(temp,true);}catch(IOException){}catch(UnauthorizedAccessException){}}
    }
    // Applies the launcher's records (<file>.vr-forced.json, written by Update-BunkerVrForcedRecord) in one
    // profile folder, plus the -SettingsPath files the launcher listed in BunkerVR/settings-paths.json, for this
    // game folder. For each forced key whose current value is still the forced value, writes the value from the
    // pre-VR backup (from the game's default settings when the launcher created the file), or removes the key
    // when that baseline lacks it. Keys the player changed since, and every key the launcher did not force, are
    // left alone. Never replaces or deletes a settings file. The developer's private test-range/trailer
    // profiles are not covered (never installed by the setup; the launcher writes no record there).
    // After a restore (decided conservatively): every settings backup, the pre-VR one included, is kept (they
    // hold the player's own settings); the per-file record is kept, stamped Restored, because it starts the next
    // VR period at the restore (without it a reinstall would take the oldest backup, from the earlier period,
    // as pre-VR); only the game-folder list of -SettingsPath files is deleted once all its files are restored.
    public static void RestoreFlatSettings(string directory,string profile){RestoreFlatSettings(directory,profile,null);}
    // formerRoot (R88l): the folder this installation's receipt recorded before the game folder moved; records
    // naming it count as this folder's. Remove passes it only when no installation remains there.
    public static void RestoreFlatSettings(string directory,string profile,string formerRoot) {
        string root=Transaction.Root(directory);
        if(GameRunning()){
            Notice("Amnesia: The Bunker is running; flat-game settings left unchanged (it rewrites them at exit).");return;
        }
        var targets=new List<string>();var listed=new HashSet<string>(StringComparer.OrdinalIgnoreCase);
        if(profile!=null) {
            if(!Directory.Exists(profile))Notice("No settings folder at "+profile+"; flat-game settings left unchanged.");
            else {
                targets.AddRange(Directory.GetFiles(profile,"*.vr-forced.json").Where(p=>Regex.IsMatch(Path.GetFileName(p),@"^.+_user_settings\.cfg\.vr-forced\.json$",RegexOptions.IgnoreCase)).OrderBy(p=>p,StringComparer.Ordinal));
                if(targets.Count==0)Notice("No record of VR-forced settings in "+profile+"; flat-game settings left unchanged.");
            }
        }
        string listPath=Transaction.Safe(root,SettingsList);bool listValid=false;
        if(File.Exists(listPath)) {
            try {
                var list=Json.Deserialize<Dictionary<string,object>>(Utf8.GetString(Strip(File.ReadAllBytes(listPath))));
                if(list==null||!(list.ContainsKey("Schema")&&list["Schema"] is int&&(int)list["Schema"]==1)||!(list.ContainsKey("Files")&&list["Files"] is System.Collections.ArrayList))throw new IOException("unknown format");
                foreach(object item in (System.Collections.ArrayList)list["Files"]) {
                    string file=item as string;
                    if(String.IsNullOrEmpty(file)||!Path.IsPathRooted(file))throw new IOException("invalid entry");
                    string record=Path.GetFullPath(file)+".vr-forced.json";listed.Add(record);
                    if(!targets.Contains(record,StringComparer.OrdinalIgnoreCase))targets.Add(record);
                }
                listValid=true;
            } catch(Exception e){Notice(SettingsList+" (settings files given with -SettingsPath) is unreadable ("+e.Message+"); those files are left unchanged.");}
        }
        bool listDone=true;
        foreach(string record in targets) {
            string name=Path.GetFileName(record);name=name.Substring(0,name.Length-".vr-forced.json".Length);
            bool done=false;
            if(!File.Exists(record)){Notice(name+": no record of VR-forced settings beside "+Path.GetDirectoryName(record)+"; left unchanged.");done=true;}
            else try{done=RestoreRecord(root,formerRoot,Path.GetDirectoryName(record),record,name);}
            catch(Exception e){Notice(name+": flat-game settings not restored: "+e.Message);}
            if(listed.Contains(record)&&!done)listDone=false;
        }
        if(listValid) {
            if(!listDone)Notice(SettingsList+" kept: a listed -SettingsPath file was not restored.");
            else try{File.Delete(listPath);}catch(Exception e){Notice(SettingsList+" was not removed: "+e.Message);}
        }
    }
    // The game's own defaults: DefaultUserSettings of config/main_init.cfg, the seed the launcher (and the game)
    // create a new profile from.
    static XmlDocument GameDefaults(string root,out string label) {
        XmlElement files=Section(Fragment(Utf8.GetString(Strip(File.ReadAllBytes(Transaction.Safe(root,"config/main_init.cfg"))))),"ConfigFiles");
        string relative=files==null?null:files.GetAttribute("DefaultUserSettings").Replace('\\','/');
        if(String.IsNullOrEmpty(relative)||Path.IsPathRooted(relative)||Regex.IsMatch(relative,@"(^|/)\.\.(/|$)|:"))throw new IOException("config/main_init.cfg names no valid DefaultUserSettings file");
        label=relative;
        return Fragment(Utf8.GetString(Strip(File.ReadAllBytes(Transaction.Safe(root,relative)))));
    }
    static XmlDocument Fragment(string text) {
        var xml=new XmlDocument{PreserveWhitespace=true,XmlResolver=null};
        xml.LoadXml("<BunkerSettings>"+text+"</BunkerSettings>");return xml;
    }
    static XmlElement Section(XmlDocument xml,string name) {
        XmlElement found=null;
        foreach(XmlNode node in xml.DocumentElement.ChildNodes) {
            if(node.NodeType!=XmlNodeType.Element||node.Name!=name)continue;
            if(found!=null)throw new IOException("duplicate "+name+" section");
            found=(XmlElement)node;
        }
        return found;
    }
    // True when the record is (now or already) stamped Restored.
    static bool RestoreRecord(string root,string formerRoot,string profile,string recordPath,string name) {
        var record=Json.Deserialize<Dictionary<string,object>>(File.ReadAllText(recordPath));
        Func<string,object> field=key=>record!=null&&record.ContainsKey(key)?record[key]:null;
        if(record==null||!(field("Schema") is int)||(int)field("Schema")!=1||(field("Settings") as string)!=name)throw new IOException("invalid record "+Path.GetFileName(recordPath));
        string game=field("GameDirectory") as string;
        bool here=!String.IsNullOrEmpty(game)&&String.Equals(Transaction.Root(game),root,StringComparison.OrdinalIgnoreCase);
        // R88l: written by this installation's launcher before the game folder moved.
        if(!here&&!String.IsNullOrEmpty(game)&&formerRoot!=null&&String.Equals(Folder(game),Folder(formerRoot),StringComparison.OrdinalIgnoreCase))here=true;
        if(!here) {
            Notice(name+": forced by the VR launcher of another game folder ("+game+"); left unchanged.");return false;
        }
        if(!String.IsNullOrEmpty(field("Restored") as string))return true;
        string settingsPath=Path.Combine(profile,name);
        if(!File.Exists(settingsPath)){Notice(name+": settings file is missing; nothing restored.");return false;}
        XmlDocument before;string backupName;
        if(field("PreVrAbsent") is bool&&(bool)field("PreVrAbsent")) {
            // The launcher created the file (no settings existed before VR): the baseline is the game's defaults.
            try{before=GameDefaults(root,out backupName);backupName="the game defaults ("+backupName+")";}
            catch(Exception e){Notice(name+": created by the VR launcher, and the game's default settings are unreadable ("+e.Message+"); left unchanged.");return false;}
        } else {
            backupName=field("PreVrBackup") as string;
            if(backupName==null||!Regex.IsMatch(backupName,"^"+Regex.Escape(name)+@"\.vr-backup-[0-9]{8}T[0-9]{9}-[0-9a-f]{32}$")) {
                Notice(name+": no pre-VR settings backup is recorded; left unchanged.");return false;
            }
            string backupPath=Path.Combine(profile,backupName);
            try{before=Fragment(Utf8.GetString(Strip(File.ReadAllBytes(backupPath))));}
            catch(Exception e){Notice(name+": the pre-VR settings backup "+backupName+" is missing or unreadable ("+e.Message+"); left unchanged.");return false;}
        }
        byte[] bytes=File.ReadAllBytes(settingsPath);
        bool bom=bytes.Length>=3&&bytes[0]==0xEF&&bytes[1]==0xBB&&bytes[2]==0xBF;
        string text=Utf8.GetString(Strip(bytes));
        XmlDocument current=Fragment(text);
        var forced=new List<Forced>();
        foreach(object entry in (field("Forced") as System.Collections.ArrayList)??new System.Collections.ArrayList()) {
            var row=entry as Dictionary<string,object>;
            var item=row==null?null:new Forced{Section=row.ContainsKey("Section")?row["Section"] as string:null,Key=row.ContainsKey("Key")?row["Key"] as string:null,Value=row.ContainsKey("Value")?row["Value"] as string:null};
            if(item==null||item.Value==null)throw new IOException("invalid forced entry");
            XmlConvert.VerifyNCName(item.Section);XmlConvert.VerifyNCName(item.Key);
            forced.Add(item);
        }
        var restored=new List<string>();var kept=new List<string>();
        foreach(var item in forced) {
            XmlElement now=Section(current,item.Section);
            if(now==null||!now.HasAttribute(item.Key)||now.GetAttribute(item.Key)!=item.Value){kept.Add(item.Section+"."+item.Key);continue;}
            XmlElement old=Section(before,item.Section);
            if(old!=null&&old.HasAttribute(item.Key)){
                if(old.GetAttribute(item.Key)==item.Value)continue;
                now.SetAttribute(item.Key,old.GetAttribute(item.Key));
            } else now.RemoveAttribute(item.Key);
            restored.Add(item.Section+"."+item.Key);
        }
        if(restored.Count>0) {
            string updated=current.DocumentElement.InnerXml;
            if(updated.Count(c=>c=='\n')!=text.Count(c=>c=='\n')||updated.Count(c=>c=='\r')!=text.Count(c=>c=='\r'))
                throw new IOException("the line layout would change; left unchanged");
            byte[] data=Utf8.GetBytes(updated);
            if(bom)data=new byte[]{0xEF,0xBB,0xBF}.Concat(data).ToArray();
            WriteBeside(profile,settingsPath,data);
        }
        record["Restored"]=DateTime.UtcNow.ToString("yyyyMMddTHHmmssfff");
        WriteBeside(profile,recordPath,Utf8.GetBytes(Json.Serialize(record)));
        Notice(name+": restored "+restored.Count+" VR-forced flat setting(s) from "+backupName+
               (restored.Count>0?" ("+String.Join(", ",restored)+")":"")+
               (kept.Count>0?"; kept "+kept.Count+" changed since ("+String.Join(", ",kept)+")":"")+
               (field("Fallback") is bool&&(bool)field("Fallback")?"; no VR launch record, so this used the keys the current launcher forces (a monitor-dependent key matches only on the same display)":"")+".");
        return true;
    }
    static byte[] Strip(byte[] bytes){return bytes.Length>=3&&bytes[0]==0xEF&&bytes[1]==0xBB&&bytes[2]==0xBF?bytes.Skip(3).ToArray():bytes;}
    static void WriteBeside(string directory,string path,byte[] data) {
        string temp=Path.Combine(directory,"bvr-"+Guid.NewGuid().ToString("N")+".tmp");
        try {
            File.WriteAllBytes(temp,data);
            if(File.Exists(path))File.Replace(temp,path,null);else File.Move(temp,path);
        } finally {if(File.Exists(temp))try{File.Delete(temp);}catch(IOException){}catch(UnauthorizedAccessException){}}
    }
    // R88l: recovery needs no executable identity (a game patch must not strand an interrupted transaction).
    public static void Recover(string directory){CheckGame(directory,false);Transaction.Recover(directory);}
}
}
