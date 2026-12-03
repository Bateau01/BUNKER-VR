// SPDX-License-Identifier: GPL-3.0-or-later
using System;
using System.IO;
using System.Collections.Generic;
using System.Web.Script.Serialization;
using BunkerVR.Installation;

static class StorefrontPayloadTests {
    static void Require(bool ok,string reason){if(!ok)throw new Exception(reason);}
    static PayloadFile Blob(string stage,string path,string text){
        byte[] data=System.Text.Encoding.UTF8.GetBytes(text);
        string hash=Transaction.Hash(data);
        string source="files/"+hash+".bin";
        File.WriteAllBytes(Path.Combine(stage,source),data);
        return new PayloadFile{Path=path,Source=source,Hash=hash};
    }
    static void Rejected(Action action){
        try{action();}catch(IOException){return;}
        throw new Exception("Expected setup rejection");
    }
    static int Main(string[] args){
        try{
            // Real executable identities, inert text assets. Never launch either binary.
            var stage=Path.Combine(args[0],"source");
            Directory.CreateDirectory(Path.Combine(stage,"files"));
            var json=new JavaScriptSerializer();
            var common=new List<PayloadFile>{
                Blob(stage,"BunkerVR/bunker_vr.dll","Steam fixture runtime"),
                Blob(stage,"BunkerVR/bunker_vr_injector.exe","Steam fixture launcher"),
                Blob(stage,"BunkerVR/shared.txt","shared asset")};
            var epic=new List<PayloadFile>{
                Blob(stage,"BunkerVR/bunker_vr.dll","Epic fixture runtime"),
                Blob(stage,"BunkerVR/bunker_vr_injector.exe","Epic fixture launcher")};
            var payload=new Payload{Schema=2,Build=1,Version="test",Product="BunkerVR",
                ExecutableHash=Package.SupportedExecutable,
                ExecutableHashes=new List<string>{Package.SupportedExecutable,Package.EpicExecutable},
                Files=common,Dependencies=new List<Dependency>(),
                NativeVariants=new Dictionary<string,List<PayloadFile>>{{Package.EpicExecutable,epic}}};
            Action save=()=>File.WriteAllText(Path.Combine(stage,"installer-manifest.json"),json.Serialize(payload));
            for(int i=0;i<2;i++){
                string home=Path.Combine(args[0],i==0?"steam":"epic");
                Directory.CreateDirectory(Path.Combine(home,"script"));
                Directory.CreateDirectory(Path.Combine(home,"config"));
                File.Copy(args[i+1],Path.Combine(home,"AmnesiaTheBunker.exe"));
                File.WriteAllText(Path.Combine(home,"config","default_user_settings.cfg"),"fixture");
                save();
                Package.Install(home,stage);
                var selected=i==0?common:epic;
                foreach(var f in selected)Require(Transaction.Hash(File.ReadAllBytes(Path.Combine(home,f.Path)))==f.Hash,f.Path);
                Require(File.ReadAllText(Path.Combine(home,"BunkerVR/shared.txt"))=="shared asset","shared asset lost");
                Package.Remove(home);
                Require(!File.Exists(Path.Combine(home,"BunkerVR/bunker_vr.dll")),"uninstall failed");
            }
            string target=Path.Combine(args[0],"epic");
            epic.RemoveAt(1);save();Rejected(()=>Package.Install(target,stage));
            epic.Add(epic[0]);save();Rejected(()=>Package.Install(target,stage));
            payload.Schema=1;payload.NativeVariants=null;payload.ExecutableHashes=null;
            save();Rejected(()=>Package.Install(target,stage));
            Require(!File.Exists(Path.Combine(target,"BunkerVR/bunker_vr.dll")),"failed install wrote payload");
            Console.WriteLine("PASS Steam and Epic native selection, common assets, uninstall, missing/duplicate binaries and old Steam-only payload rejection");
            return 0;
        }catch(Exception ex){Console.Error.WriteLine(ex);return 1;}
    }
}
