// SPDX-License-Identifier: GPL-3.0-or-later
// Adapts SOMA VR 1.1.1-S26JL Installer.cs write-ahead transaction design.
// This layer owns file transactions only. The installer must validate the
// supported game/payload and running-game state before invoking it.
using System;
using System.IO;
using System.Linq;
using System.Text;
using System.Collections.Generic;
using System.Security.Cryptography;
using System.Web.Script.Serialization;

namespace BunkerVR.Installation {
public sealed class Change {
    public string Path;
    public string Before; // null means absent, not "accept anything"
    public byte[] Data;   // null means deletion
}
public sealed class Entry {
    public string Path, Before, After, Backup;
}
public sealed class Journal {
    public int Schema=1;
    public string Root;
    public List<Entry> Files=new List<Entry>();
}
public static class Transaction {
    static Transaction() {
        // SOMA installer compatibility fix: modern .NET Framework file APIs
        // support long paths when both legacy switches are disabled. These
        // switches affect this installer process, never game/runtime state.
        AppContext.SetSwitch("Switch.System.IO.UseLegacyPathHandling",false);
        AppContext.SetSwitch("Switch.System.IO.BlockLongPaths",false);
    }
    // Call at process entry, before any System.IO path operation: Framework
    // caches these switches on first use (SOMA Engine.Initialize contract).
    public static void Initialize() {}
    public const string Meta=".bunker-vr-installer";
    static readonly JavaScriptSerializer Json=new JavaScriptSerializer {MaxJsonLength=16*1024*1024};
    static readonly UTF8Encoding Utf8=new UTF8Encoding(false,true);
    public static string Hash(byte[] data) {
        if(data==null)return null;
        using(var sha=SHA256.Create())return BitConverter.ToString(sha.ComputeHash(data)).Replace("-","").ToLowerInvariant();
    }
    static bool Digest(string value) {return value==null || (value.Length==64 && value.All(c=>(c>='0'&&c<='9')||(c>='a'&&c<='f')));}
    public static string Root(string path) {
        string root=System.IO.Path.GetFullPath(path);
        if(root.Length>System.IO.Path.GetPathRoot(root).Length)root=root.TrimEnd('\\','/');
        CheckLinks(root);return root;
    }
    static void CheckLinks(string full) {
        // File.GetAttributes also detects dangling reparse entries; Exists
        // alone would silently treat a dangling link as an ordinary new file.
        for(string p=full;!String.IsNullOrEmpty(p);p=System.IO.Path.GetDirectoryName(p)) {
            try {if((File.GetAttributes(p)&FileAttributes.ReparsePoint)!=0)throw new IOException("Linked path refused: "+p);}
            catch(FileNotFoundException){} catch(DirectoryNotFoundException){}
        }
    }
    public static string Safe(string root,string relative) {
        if(String.IsNullOrEmpty(relative)||relative.IndexOf('\\')>=0||relative.StartsWith("/")||relative.IndexOf(':')>=0)
            throw new IOException("Invalid relative path: "+relative);
        foreach(string part in relative.Split('/')) {
            string stem=part.Split('.')[0].ToUpperInvariant();
            if(part==""||part=="."||part==".."||part.EndsWith(".")||part.EndsWith(" ")||
               part.Any(c=>c<32||"<>\"|?*".IndexOf(c)>=0)||
               new[]{"CON","PRN","AUX","NUL","CONIN$","CONOUT$"}.Contains(stem)||
               (stem.Length==4&&(stem.StartsWith("COM")||stem.StartsWith("LPT"))&&"123456789¹²³".IndexOf(stem[3])>=0))
                throw new IOException("Unsafe path component: "+part);
        }
        string basis=Root(root),full=System.IO.Path.GetFullPath(System.IO.Path.Combine(basis,relative.Replace('/',System.IO.Path.DirectorySeparatorChar)));
        if(!full.StartsWith(basis.TrimEnd('\\','/')+System.IO.Path.DirectorySeparatorChar,StringComparison.OrdinalIgnoreCase))
            throw new IOException("Path escapes installation");
        CheckLinks(full);return full;
    }
    static string Current(string path) {
        CheckLinks(path);
        if(Directory.Exists(path))throw new IOException("File target is a directory: "+path);
        return File.Exists(path)?Hash(File.ReadAllBytes(path)):null;
    }
    static void Atomic(string destination,byte[] data) {
        CheckLinks(destination);
        if(data==null){if(File.Exists(destination))File.Delete(destination);return;}
        Directory.CreateDirectory(System.IO.Path.GetDirectoryName(destination));
        string temp=destination+".bvr-"+Guid.NewGuid().ToString("N")+".tmp";
        try {
            using(var stream=new FileStream(temp,FileMode.CreateNew,FileAccess.Write,FileShare.None,65536,FileOptions.WriteThrough)) {
                stream.Write(data,0,data.Length);stream.Flush(true);
            }
            CheckLinks(destination);
            if(File.Exists(destination))File.Replace(temp,destination,null);else File.Move(temp,destination);
        } finally {if(File.Exists(temp))File.Delete(temp);}
    }
    static FileStream Lock(string root) {
        string meta=Safe(root,Meta);Directory.CreateDirectory(meta);
        return new FileStream(Safe(root,Meta+"/lock"),FileMode.OpenOrCreate,FileAccess.ReadWrite,FileShare.None);
    }
    static void Target(string root,string relative,HashSet<string> paths) {
        Safe(root,relative);
        if(relative.Equals(Meta,StringComparison.OrdinalIgnoreCase)||
           relative.StartsWith(Meta+"/pending",StringComparison.OrdinalIgnoreCase)||
           relative.StartsWith(Meta+"/history",StringComparison.OrdinalIgnoreCase)||
           relative.Equals(Meta+"/lock",StringComparison.OrdinalIgnoreCase))throw new IOException("Reserved transaction target");
        if(!paths.Add(relative))throw new IOException("Duplicate target: "+relative);
        foreach(string other in paths)if(other!=relative &&
            (other.StartsWith(relative+"/",StringComparison.OrdinalIgnoreCase)||relative.StartsWith(other+"/",StringComparison.OrdinalIgnoreCase)))
                throw new IOException("Overlapping file targets");
    }
    static void Archive(string root,string pending) {
        string history=Safe(root,Meta+"/history");Directory.CreateDirectory(history);
        Directory.Move(pending,Safe(root,Meta+"/history/"+Guid.NewGuid().ToString("N")));
    }
    // R88i (audit: every install, update, repair and uninstall archived a full copy of the mod and nothing
    // was ever deleted; 65 folders, 5.05 GB in one game folder): completed transactions keep only the
    // newest `keep` history records. A history record is evidence only; recovery reads `pending`.
    public const int HistoryKept=2;
    static bool HistoryName(string name){return name.Length==32&&name.All(c=>(c>='0'&&c<='9')||(c>='a'&&c<='f'));}
    // Deletes a folder the installer created under its own metadata: every entry is checked for links first
    // (nothing is deleted through a reparse point), files are removed, then the emptied folders.
    static void DeleteOwnedTree(string folder) {
        CheckLinks(folder);
        if(!Directory.Exists(folder))return;
        var files=new List<string>();var folders=new List<string>();
        foreach(string entry in Directory.EnumerateFileSystemEntries(folder,"*",SearchOption.AllDirectories)) {
            if((File.GetAttributes(entry)&FileAttributes.ReparsePoint)!=0)throw new IOException("Linked path refused: "+entry);
            if(Directory.Exists(entry))folders.Add(entry);else files.Add(entry);
        }
        foreach(string file in files){File.SetAttributes(file,FileAttributes.Normal);File.Delete(file);}
        foreach(string sub in folders.OrderByDescending(p=>p.Length))Directory.Delete(sub,false);
        Directory.Delete(folder,false);
    }
    static void PruneHistoryLocked(string root,int keep) {
        string history=Safe(root,Meta+"/history");
        if(!Directory.Exists(history))return;
        var records=new DirectoryInfo(history).GetDirectories().Where(d=>HistoryName(d.Name))
            .OrderByDescending(d=>d.CreationTimeUtc).ThenByDescending(d=>d.Name,StringComparer.Ordinal).ToList();
        foreach(var old in records.Skip(Math.Max(0,keep)))DeleteOwnedTree(Safe(root,Meta+"/history/"+old.Name));
    }
    public static void PruneHistory(string directory,int keep) {string root=Root(directory);using(Lock(root))PruneHistoryLocked(root,keep);}
    // R88i (audit: uninstall left the original backups, the history and the lock in the game folder): after a
    // complete removal (no receipt, no pending transaction) the installer's own metadata folder is deleted.
    public static void ClearMetadata(string directory,string receiptPath) {
        string root=Root(directory);string meta=Safe(root,Meta);
        if(!Directory.Exists(meta))return;
        using(Lock(root)) {
            if(Directory.Exists(Safe(root,Meta+"/pending"))||File.Exists(Safe(root,receiptPath)))
                throw new IOException("Installation metadata is still in use");
            foreach(string sub in new[]{"history","original"})DeleteOwnedTree(Safe(root,Meta+"/"+sub));
        }
        string lockPath=Safe(root,Meta+"/lock");
        if(File.Exists(lockPath))File.Delete(lockPath);
        if(!Directory.EnumerateFileSystemEntries(meta).Any())Directory.Delete(meta,false);
    }
    public static void Commit(string directory,IEnumerable<Change> changes) {CommitChecked(directory,changes,null);}
    // Internal checkpoint is solely for deterministic interruption tests.
    internal static void CommitChecked(string directory,IEnumerable<Change> changes,Action<int> checkpoint) {
        string root=Root(directory);
        using(Lock(root)) {
            string pending=Safe(root,Meta+"/pending");
            if(Directory.Exists(pending))throw new IOException("Recover the interrupted transaction first");
            var paths=new HashSet<string>(StringComparer.OrdinalIgnoreCase);
            var journal=new Journal {Root=root};var bytes=new List<byte[]>();var originals=new List<byte[]>();
            foreach(var change in changes) {
                if(change==null||!Digest(change.Before))throw new IOException("Invalid change");
                Target(root,change.Path,paths);
                string target=Safe(root,change.Path);byte[] before=File.Exists(target)?File.ReadAllBytes(target):null;
                if(Current(target)!=change.Before||Hash(before)!=change.Before)throw new IOException("Target changed: "+change.Path);
                byte[] after=change.Data==null?null:(byte[])change.Data.Clone();
                journal.Files.Add(new Entry {Path=change.Path,Before=change.Before,After=Hash(after),Backup="original/"+bytes.Count.ToString("D6")});
                bytes.Add(after);originals.Add(before);
            }
            if(bytes.Count==0)throw new IOException("Empty transaction");
            Directory.CreateDirectory(pending);
            // No destination writes until all originals and journal are durable.
            for(int i=0;i<originals.Count;++i)if(originals[i]!=null)Atomic(Safe(pending,journal.Files[i].Backup),originals[i]);
            byte[] encoded=Utf8.GetBytes(Json.Serialize(journal));
            Atomic(Safe(pending,"journal.json"),encoded);
            try {
                if(checkpoint!=null)checkpoint(0);
                for(int i=0;i<bytes.Count;++i) {
                    Entry entry=journal.Files[i];string target=Safe(root,entry.Path);
                    if(Current(target)!=entry.Before)throw new IOException("Target changed during transaction: "+entry.Path);
                    Atomic(target,bytes[i]);
                    if(Current(target)!=entry.After)throw new IOException("Installed hash differs: "+entry.Path);
                    if(checkpoint!=null)checkpoint(i+1);
                }
                Atomic(Safe(pending,"committed"),Utf8.GetBytes(Hash(encoded)));
                if(checkpoint!=null)checkpoint(bytes.Count+1);
            } catch(Exception failure) {
                try {RecoverLocked(root);}catch(Exception recovery){throw new IOException("Transaction failed; recovery blocked. Preserve "+pending+". "+recovery.Message,failure);}
                throw new IOException("Transaction failed; recovery completed",failure);
            }
            // A cleanup failure leaves the commit marker for the next recovery;
            // it must never roll a completed installation back.
            Archive(root,pending);
            // Pruning old evidence never fails a completed installation.
            try {PruneHistoryLocked(root,HistoryKept);}
            catch(Exception prune){Console.WriteLine("Installer history was not pruned: "+prune.Message);}
        }
    }
    public static void Recover(string directory) {string root=Root(directory);using(Lock(root))RecoverLocked(root);}
    static void RecoverLocked(string root) {
        string pending=Safe(root,Meta+"/pending");if(!Directory.Exists(pending))return;
        string path=Safe(pending,"journal.json");
        if(!File.Exists(path)){Archive(root,pending);return;} // backup staging, before any target writes
        byte[] encoded=File.ReadAllBytes(path);
        Journal journal=Json.Deserialize<Journal>(Utf8.GetString(encoded));
        // R88l (audit: a game folder moved with Steam "Move install folder" during an interrupted transaction could
        // never be recovered): the journal is read from this folder's own pending folder, its paths are relative and
        // every target is verified by hash below, so a journal that recorded the former folder still applies here.
        if(journal==null||journal.Schema!=1||journal.Files==null||journal.Files.Count==0||String.IsNullOrWhiteSpace(journal.Root))
            throw new IOException("Invalid transaction journal");
        var paths=new HashSet<string>(StringComparer.OrdinalIgnoreCase);
        for(int i=0;i<journal.Files.Count;++i) {
            Entry e=journal.Files[i];
            if(e==null||!Digest(e.Before)||!Digest(e.After)||e.Backup!="original/"+i.ToString("D6"))throw new IOException("Invalid journal entry");
            Target(root,e.Path,paths);
        }
        string committed=Safe(pending,"committed");
        if(File.Exists(committed)) {
            if(File.ReadAllText(committed,Utf8)!=Hash(encoded))throw new IOException("Commit marker differs from journal");
            Archive(root,pending);return;
        }
        // Validate EVERYTHING before restoring anything. An unknown current
        // hash might be a user edit after the crash: never overwrite it.
        var restore=new List<byte[]>();var observed=new List<string>();
        foreach(Entry e in journal.Files) {
            byte[] before=e.Before==null?null:File.ReadAllBytes(Safe(pending,e.Backup));
            if(Hash(before)!=e.Before)throw new IOException("Recovery backup damaged: "+e.Path);
            string current=Current(Safe(root,e.Path));
            if(current!=e.Before&&current!=e.After)throw new IOException("Changed after interruption: "+e.Path);
            restore.Add(before);observed.Add(current);
        }
        for(int i=0;i<journal.Files.Count;++i) {
            Entry e=journal.Files[i];string target=Safe(root,e.Path);
            if(Current(target)!=observed[i])throw new IOException("Changed during recovery: "+e.Path);
            if(observed[i]!=e.Before)Atomic(target,restore[i]);
            if(Current(target)!=e.Before)throw new IOException("Recovery hash differs: "+e.Path);
        }
        Archive(root,pending);
    }
}
}
