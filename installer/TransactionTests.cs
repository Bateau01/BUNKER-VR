// SPDX-License-Identifier: GPL-3.0-or-later
using System;
using System.IO;
using System.Linq;
using System.Text;
using System.Diagnostics;
using System.Collections.Generic;
using BunkerVR.Installation;

static class TransactionTests {
    static string suite;static int passed;
    static byte[] B(string text){return Encoding.UTF8.GetBytes(text);}
    static string New(string name){string root=Path.Combine(suite,name);Directory.CreateDirectory(root);return root;}
    static void Put(string root,string file,string text){string p=Transaction.Safe(root,file);Directory.CreateDirectory(Path.GetDirectoryName(p));File.WriteAllBytes(p,B(text));}
    static string Get(string root,string file){string p=Transaction.Safe(root,file);return File.Exists(p)?File.ReadAllText(p):null;}
    static void Check(bool yes,string reason){if(!yes)throw new Exception(reason);}
    static void Refused(Action action){bool failed=false;try{action();}catch(IOException){failed=true;}Check(failed,"Expected rejection");}
    static List<Change> Changes(){return new List<Change>{
        new Change{Path="script/original.hps",Before=Transaction.Hash(B("original")),Data=B("patched")},
        new Change{Path="BunkerVR/runtime.dll",Before=null,Data=B("runtime")},
        new Change{Path="BunkerVR/obsolete.dat",Before=Transaction.Hash(B("old")),Data=null}};}
    static void Seed(string root){Put(root,"script/original.hps","original");Put(root,"BunkerVR/obsolete.dat","old");Put(root,"settings.cfg","personal");}
    static void Before(string root){Check(Get(root,"script/original.hps")=="original"&&Get(root,"BunkerVR/runtime.dll")==null&&Get(root,"BunkerVR/obsolete.dat")=="old"&&Get(root,"settings.cfg")=="personal","Original snapshot differs");}
    static void After(string root){Check(Get(root,"script/original.hps")=="patched"&&Get(root,"BunkerVR/runtime.dll")=="runtime"&&Get(root,"BunkerVR/obsolete.dat")==null&&Get(root,"settings.cfg")=="personal","Committed snapshot differs");}
    static void Pass(string name){++passed;Console.WriteLine("PASS "+name);}
    static void Crash(string root,int boundary) {
        var info=new ProcessStartInfo {
            FileName=System.Reflection.Assembly.GetExecutingAssembly().Location,
            Arguments="--crash \""+root+"\" "+boundary,
            UseShellExecute=false,CreateNoWindow=true,RedirectStandardOutput=true,RedirectStandardError=true};
        using(var child=Process.Start(info)) {
            Check(child.WaitForExit(15000),"Crash child timed out");
            Check(child.ExitCode==71,"Crash child did not reach boundary: "+child.StandardError.ReadToEnd());
        }
    }
    static int Main(string[] args) {
        Transaction.Initialize();
        try {
            if(args.Length==2&&args[0]=="--link-only") {
                Refused(()=>Transaction.Safe(args[1],"linked/asset"));
                Refused(()=>Transaction.Root(Path.Combine(args[1],"linked")));
                Console.WriteLine("PASS existing junction rejected as root and descendant");return 0;
            }
            if(args.Length==3&&args[0]=="--crash") {
                int boundary=int.Parse(args[2]);
                Transaction.CommitChecked(args[1],Changes(),i=>{if(i==boundary)Environment.Exit(71);});
                return 72;
            }
            suite=Path.GetFullPath(args[0]);Directory.CreateDirectory(suite);
            string root=New("normal-É漢字");Seed(root);Transaction.Commit(root,Changes());After(root);
            Check(!Directory.Exists(Transaction.Safe(root,Transaction.Meta+"/pending")),"Pending after commit");
            Transaction.Recover(root);After(root);Pass("atomic replace/add/delete and Unicode path");
            for(int boundary=0;boundary<=3;++boundary) {
                root=New("exception"+boundary);Seed(root);int stop=boundary;
                Refused(()=>Transaction.CommitChecked(root,Changes(),i=>{if(i==stop)throw new IOException("Injected");}));
                Before(root);Transaction.Recover(root);Before(root);
            }
            Pass("exception rollback at all precommit boundaries");
            for(int boundary=0;boundary<=4;++boundary) {
                root=New("crash"+boundary);Seed(root);Crash(root,boundary);
                Refused(()=>Transaction.Commit(root,Changes()));
                Transaction.Recover(root);if(boundary==4)After(root);else Before(root);
                Transaction.Recover(root);if(boundary==4)After(root);else Before(root);
            }
            Pass("process interruption and idempotent recovery including committed marker");
            root=New("backup-corrupt");Seed(root);Crash(root,3);
            Put(root,Transaction.Meta+"/pending/original/000002","damaged");
            Refused(()=>Transaction.Recover(root));After(root);
            Check(Directory.Exists(Transaction.Safe(root,Transaction.Meta+"/pending")),"Lost corrupt backup evidence");
            Pass("all-backup preflight before any rollback writes");
            root=New("user-change");Seed(root);Crash(root,3);Put(root,"BunkerVR/runtime.dll","user edit");
            Refused(()=>Transaction.Recover(root));
            Check(Get(root,"script/original.hps")=="patched"&&Get(root,"BunkerVR/runtime.dll")=="user edit","Recovery touched a destination before preflight");
            Pass("unknown postcrash content preserved");
            root=New("stale-start");Seed(root);Put(root,"script/original.hps","another mod");
            Refused(()=>Transaction.Commit(root,Changes()));Check(Get(root,"BunkerVR/runtime.dll")==null,"Partial stale install");
            Pass("expected original hash required");
            root=New("duplicate");Seed(root);var duplicated=Changes();duplicated.Add(new Change{Path="SCRIPT/ORIGINAL.HPS",Data=B("x")});
            Refused(()=>Transaction.Commit(root,duplicated));Before(root);
            duplicated=Changes();duplicated.Add(new Change{Path="BunkerVR/runtime.dll/child",Data=B("x")});
            Refused(()=>Transaction.Commit(root,duplicated));Before(root);Pass("case duplicate and parent/child file conflict");
            root=New("unsafe");Seed(root);
            foreach(string bad in new[]{"../escape","/absolute","C:/absolute","a\\b","a//b","a/./b","a/../b","a. ","NUL.txt","con","LPT1","COM¹.log","a:stream","a?","a\n",Transaction.Meta+"/lock",Transaction.Meta+"/pending/journal.json"}) {
                var changes=new[]{new Change{Path=bad,Data=B("x")}};Refused(()=>Transaction.Commit(root,changes));Before(root);
            }
            Pass("Windows path aliases, traversal and transaction-target rejection");
            root=New("locked");Seed(root);Directory.CreateDirectory(Transaction.Safe(root,Transaction.Meta));
            using(var held=new FileStream(Transaction.Safe(root,Transaction.Meta+"/lock"),FileMode.OpenOrCreate,FileAccess.ReadWrite,FileShare.None)) {
                Refused(()=>Transaction.Commit(root,Changes()));Refused(()=>Transaction.Recover(root));
            }
            Before(root);Pass("exclusive transaction lock");
            root=New("staging-interrupt");Seed(root);Put(root,Transaction.Meta+"/pending/original/000000","incomplete");
            Transaction.Recover(root);Before(root);Pass("incomplete backup staging has no target writes");
            root=New("marker-corrupt");Seed(root);Crash(root,4);Put(root,Transaction.Meta+"/pending/committed","wrong");
            Refused(()=>Transaction.Recover(root));After(root);Pass("commit marker bound to exact journal");
            root=New("source-mutation");Seed(root);var snapshot=Changes();
            Transaction.CommitChecked(root,snapshot,i=>{if(i==0)snapshot[0].Data[0]=(byte)'X';});After(root);
            Pass("prepared payload is immutable during writes");
            root=New("concurrent-edit");Seed(root);
            Refused(()=>Transaction.CommitChecked(root,Changes(),i=>{if(i==1)Put(root,"BunkerVR/obsolete.dat","user changed old");}));
            Check(Get(root,"script/original.hps")=="patched"&&Get(root,"BunkerVR/obsolete.dat")=="user changed old","Concurrent edit overwritten");
            Check(Directory.Exists(Transaction.Safe(root,Transaction.Meta+"/pending")),"Missing blocked recovery evidence");
            Pass("mid-transaction edit refuses write and preserves recovery evidence");
            Console.WriteLine("RESULT passed="+passed+" root="+suite);return 0;
        } catch(Exception e){Console.Error.WriteLine(e);return 1;}
    }
}
