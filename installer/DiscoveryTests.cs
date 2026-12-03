// SPDX-License-Identifier: GPL-3.0-or-later
using System;
using System.IO;
using System.Linq;
using BunkerVR.Installation;
static class DiscoveryTests {
    static string Q(string text){return "\""+text.Replace("\\","\\\\").Replace("\"","\\\"")+"\"";}
    static void Put(string file,string text){Directory.CreateDirectory(Path.GetDirectoryName(file));File.WriteAllText(file,text);}
    static void Check(bool good,string message){if(!good)throw new Exception(message);Console.WriteLine("PASS "+message);}
    static int Main(string[] args) {
        Transaction.Initialize();
        try {
            string root=Path.GetFullPath(args[0]);Directory.CreateDirectory(root);
            string steam=Path.Combine(root,"Steam"),other=Path.Combine(root,"Bibliothèque"),legacy=Path.Combine(root,"Old Library");
            string game=Path.Combine(other,"steamapps","common","Henri renommé"),oldGame=Path.Combine(legacy,"steamapps","common","Amnesia The Bunker");
            Put(Path.Combine(game,"AmnesiaTheBunker.exe"),"candidate only");Put(Path.Combine(oldGame,"AmnesiaTheBunker.exe"),"candidate only");
            string libs=Path.Combine(steam,"steamapps","libraryfolders.vdf");
            Put(libs,"// fixture\n\"libraryfolders\" { \"0\" { \"path\" "+Q(steam)+" } \"1\" { \"path\" "+Q(other)+" \"apps\" {\"1944430\" \"1\"} } \"2\" "+Q(legacy)+" }");
            string manifest=Path.Combine(other,"steamapps","appmanifest_1944430.acf");
            Action<string> set=body=>Put(manifest,"\"AppState\" {"+body+"}");
            set("\"appid\" \"1944430\" \"installdir\" \"Henri renommé\"");
            var found=Discovery.Find(new[]{steam,steam.ToUpperInvariant()},new[]{game});
            Check(found.Count==2&&found.Contains(game)&&found.Contains(oldGame),"modern, legacy, Unicode, renamed and deduplicated libraries");
            set("\"appid\" \"282140\" \"installdir\" \"Henri renommé\"");
            Check(Discovery.Find(new[]{steam},new string[0]).SequenceEqual(new[]{oldGame}),"wrong app identity excluded");
            set("\"appid\" \"1944430\" \"nested\" { \"installdir\" \"Henri renommé\" }");
            Check(Discovery.Find(new[]{steam},new string[0]).Count==1,"nested spoof is not a game directory");
            foreach(string invalid in new[]{"..","../outside",@"..\outside",@"C:\outside","name:stream","missing"}) {
                set("\"appid\" \"1944430\" \"installdir\" "+Q(invalid));
                Check(Discovery.Find(new[]{steam},new string[0]).Count==1,"invalid or missing directory: "+invalid);
            }
            set("\"appid\" \"1944430\" \"installdir\" \"Henri renommé\" \"installdir\" \"missing\"");
            Check(Discovery.Find(new[]{steam},new string[0]).Count==1,"duplicate directory key excluded");
            Put(libs,"\"libraryfolders\" { \"1\" { \"path\" \"unterminated");
            Check(Discovery.Find(new[]{steam,legacy},new[]{game}).Count==2,"malformed library does not suppress other roots or manual candidates");
            Check(Discovery.Find(new[]{"relative",Path.Combine(root,"absent")},new string[0]).Count==0,"no relative roots or nonexistent games");
            string epic=Path.Combine(root,"Manifests"), epicGame=Path.Combine(root,"Custom Épic","Renamed");
            Put(Path.Combine(epicGame,"AmnesiaTheBunker.exe"),"candidate");
            var writer=new System.Web.Script.Serialization.JavaScriptSerializer();
            Action<string,string,string> epicManifest=(file,id,path)=>Put(Path.Combine(epic,file+".item"),
                writer.Serialize(new {AppName=id,LaunchExecutable="AmnesiaTheBunker.exe",InstallLocation=path}));
            epicManifest("valid","44950011e7b544fc82c0a2e464b1afcd",epicGame);
            epicManifest("duplicate","44950011e7b544fc82c0a2e464b1afcd",epicGame);
            epicManifest("other","unrelated",oldGame);
            Put(Path.Combine(epic,"malformed.item"),"{");
            var both=Discovery.Find(new string[0],new[]{game},epic);
            Check(both.SequenceEqual(new[]{game,epicGame}),"Epic custom drive paths coexist with Steam and ignore malformed, unrelated and duplicate entries");
            return 0;
        }catch(Exception e){Console.Error.WriteLine(e);return 1;}
    }
}
