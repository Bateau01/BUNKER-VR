// SPDX-License-Identifier: GPL-3.0-or-later
using System;
using System.IO;
using System.Collections.Generic;
using Microsoft.Win32;

namespace BunkerVR.Installation {
// Read-only suggestions. Package.ValidateGame remains the installation gate.
public static class Discovery {
    sealed class Entry {public string Key,Value; public List<Entry> Children;}
    sealed class Vdf {
        readonly string text; int offset, count; bool quoted;
        public Vdf(string value){text=value;}
        string Token() {
            quoted=false;
            while(offset<text.Length) {
                if(Char.IsWhiteSpace(text[offset])){++offset;continue;}
                if(text[offset]=='/'&&offset+1<text.Length&&text[offset+1]=='/') {
                    while(offset<text.Length&&text[offset]!='\n')++offset;continue;
                }
                break;
            }
            if(offset==text.Length)return null;
            char c=text[offset++];
            if(c=='{'||c=='}')return c.ToString();
            if(c=='"') {
                quoted=true;
                var result=new System.Text.StringBuilder();
                while(offset<text.Length) {
                    c=text[offset++];if(c=='"')return result.ToString();
                    if(c=='\\'&&offset<text.Length&&(text[offset]=='\\'||text[offset]=='"'))c=text[offset++];
                    result.Append(c);
                }
                throw new IOException("Unclosed Steam metadata string");
            }
            int start=offset-1;
            while(offset<text.Length&&!Char.IsWhiteSpace(text[offset])&&text[offset]!='{'&&text[offset]!='}')++offset;
            return text.Substring(start,offset-start);
        }
        public List<Entry> Parse(int depth=0) {
            if(depth>16)throw new IOException("Steam metadata nesting limit");
            var result=new List<Entry>();string key;
            while((key=Token())!=null) {
                if(key=="}"&&!quoted){if(depth==0)throw new IOException("Unexpected closing brace");return result;}
                if((key=="{"&&!quoted)||++count>50000)throw new IOException("Invalid Steam metadata");
                string value=Token();if(value==null||(value=="}"&&!quoted))throw new IOException("Missing Steam metadata value");
                result.Add(value=="{"&&!quoted?new Entry{Key=key,Children=Parse(depth+1)}:new Entry{Key=key,Value=value});
            }
            if(depth!=0)throw new IOException("Unclosed Steam metadata object");
            return result;
        }
    }
    static Entry One(List<Entry> entries,string key) {
        Entry found=null;
        foreach(var entry in entries)if(String.Equals(entry.Key,key,StringComparison.OrdinalIgnoreCase)) {
            if(found!=null)throw new IOException("Ambiguous Steam metadata key");found=entry;
        }
        return found;
    }
    static List<Entry> Object(string path,string key) {
        var info=new FileInfo(path);if(!info.Exists||info.Length>1024*1024)return null;
        var entry=One(new Vdf(File.ReadAllText(path)).Parse(),key);
        return entry==null?null:entry.Children;
    }
    static void TryRead(Action read) {
        try{read();}catch(IOException){}catch(UnauthorizedAccessException){}catch(ArgumentException){}catch(System.Security.SecurityException){}
    }
    static void AddRoot(List<string> roots,HashSet<string> seen,string value) {
        if(String.IsNullOrWhiteSpace(value)||!Path.IsPathRooted(value))return;
        string path=Path.GetFullPath(value);
        if(seen.Add(path.TrimEnd('\\','/')))roots.Add(path);
    }
    // The Epic launcher records the absolute installation path even for custom libraries.
    const string EpicBunkerApp="44950011e7b544fc82c0a2e464b1afcd";
    sealed class EpicItem {public string AppName {get;set;} public string InstallLocation {get;set;} public string LaunchExecutable {get;set;}}
    static void FindEpic(string directory,Action<string> add) {
        if(String.IsNullOrEmpty(directory)||!Directory.Exists(directory))return;
        foreach(string file in Directory.EnumerateFiles(directory,"*.item"))TryRead(()=> {
            if(new FileInfo(file).Length>1024*1024)return;
            EpicItem item;
            try {
                var reader=new System.Web.Script.Serialization.JavaScriptSerializer{MaxJsonLength=1024*1024,RecursionLimit=32};
                item=reader.Deserialize<EpicItem>(File.ReadAllText(file));
            } catch(InvalidOperationException){return;}
            if(item==null || item.AppName!=EpicBunkerApp ||
               !String.Equals(item.LaunchExecutable,"AmnesiaTheBunker.exe",StringComparison.OrdinalIgnoreCase))return;
            add(item.InstallLocation);
        });
    }
    public static List<string> Find(IEnumerable<string> steamRoots,IEnumerable<string> directCandidates,string epicManifests=null) {
        var libraries=new List<string>();var seenLibraries=new HashSet<string>(StringComparer.OrdinalIgnoreCase);
        var result=new List<string>();var seen=new HashSet<string>(StringComparer.OrdinalIgnoreCase);
        Action<string> add=path=>TryRead(()=> {
            if(!String.IsNullOrEmpty(path)&&Path.IsPathRooted(path)&&File.Exists(Path.Combine(path,"AmnesiaTheBunker.exe")))AddRoot(result,seen,path);
        });
        foreach(string path in directCandidates)add(path);
        foreach(string root in steamRoots)TryRead(()=>AddRoot(libraries,seenLibraries,root));
        foreach(string root in libraries.ToArray())TryRead(()=> {
            var entries=Object(Path.Combine(root,"steamapps","libraryfolders.vdf"),"libraryfolders");
            if(entries==null)return;
            foreach(var entry in entries) {
                uint index;if(!UInt32.TryParse(entry.Key,out index))continue;
                var path=entry.Children==null?entry:One(entry.Children,"path");
                if(path!=null)TryRead(()=>AddRoot(libraries,seenLibraries,path.Value));
            }
        });
        foreach(string root in libraries) {
            // The standard folder is also useful if Steam's manifest is absent.
            add(Path.Combine(root,"steamapps","common","Amnesia The Bunker"));
            TryRead(()=> {
                var state=Object(Path.Combine(root,"steamapps","appmanifest_1944430.acf"),"AppState");
                if(state==null)return;
                var id=One(state,"appid");var folder=One(state,"installdir");
                if(id==null||id.Value!="1944430"||folder==null||String.IsNullOrWhiteSpace(folder.Value))return;
                // Steam installdir is one directory name, never an arbitrary path.
                string name=folder.Value;
                if(name=="."||name==".."||name.IndexOfAny(Path.GetInvalidFileNameChars())>=0||name.EndsWith(".")||name.EndsWith(" "))return;
                add(Path.Combine(root,"steamapps","common",name));
            });
        }
        TryRead(()=>FindEpic(epicManifests,add));
        return result;
    }
    public static List<string> Local() {
        var roots=new List<string>();
        TryRead(()=>{using(var key=Registry.CurrentUser.OpenSubKey(@"Software\Valve\Steam"))if(key!=null)roots.Add(Convert.ToString(key.GetValue("SteamPath")));});
        foreach(var view in new[]{RegistryView.Registry32,RegistryView.Registry64})TryRead(()=> {
            using(var hive=RegistryKey.OpenBaseKey(RegistryHive.LocalMachine,view))
            using(var key=hive.OpenSubKey(@"Software\Valve\Steam"))if(key!=null)roots.Add(Convert.ToString(key.GetValue("InstallPath")));
        });
        string here=AppDomain.CurrentDomain.BaseDirectory;
        var candidates=new List<string>{here,Path.GetDirectoryName(here.TrimEnd('\\','/'))};
        foreach(var view in new[]{RegistryView.Registry32,RegistryView.Registry64})TryRead(()=> {
            using(var hive=RegistryKey.OpenBaseKey(RegistryHive.LocalMachine,view))
            using(var key=hive.OpenSubKey(@"Software\GOG.com\Games\1186009992"))
                if(key!=null)candidates.Add(key.GetValue("path") as string);
        });
        string epic=Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.CommonApplicationData),"Epic","EpicGamesLauncher","Data","Manifests");
        return Find(roots,candidates,epic);
    }
}
}
