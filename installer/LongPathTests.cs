// SPDX-License-Identifier: GPL-3.0-or-later
using System;
using System.IO;
using System.Text;
using BunkerVR.Installation;
static class LongPathTests {
    static int Main(string[] args) {
        Transaction.Initialize();
        try {
            string root=Path.GetFullPath(args[0]);Directory.CreateDirectory(root);
            string relative="BunkerVR/";
            for(int i=0;i<6;++i)relative+=new string((char)('a'+i),45)+"/";
            relative+="É漢字.bin";
            byte[] data=Encoding.UTF8.GetBytes("long-path-payload");
            Transaction.Commit(root,new[]{new Change{Path=relative,Before=null,Data=data}});
            string target=Transaction.Safe(root,relative);
            if(target.Length<=260||Transaction.Hash(File.ReadAllBytes(target))!=Transaction.Hash(data))throw new Exception("Long target did not install");
            Transaction.Commit(root,new[]{new Change{Path=relative,Before=Transaction.Hash(data),Data=null}});
            if(File.Exists(target))throw new Exception("Long target did not remove");
            Console.WriteLine("PASS long Unicode file install/remove, pathLength="+target.Length);return 0;
        }catch(Exception e){Console.Error.WriteLine(e);return 1;}
    }
}
