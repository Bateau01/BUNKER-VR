// SPDX-License-Identifier: GPL-3.0-or-later
// Developer command entry; no embedded payload and no release UI.
using System;
using BunkerVR.Installation;
static class PackageCommand {
    static int Main(string[] args) {
        Transaction.Initialize();
        try {
            if(args.Length==1&&args[0]=="discover") {
                Console.WriteLine("Detected candidates; executable support is checked before installation:");
                foreach(string candidate in Discovery.Local())Console.WriteLine(candidate);
                return 0;
            }
            else if(args.Length==3&&args[0]=="install")Package.Install(args[1],args[2]);
            else if(args.Length==2&&args[0]=="remove")Package.Remove(args[1]);
            else if(args.Length==2&&args[0]=="recover")Package.Recover(args[1]);
            else if(args.Length==2&&args[0]=="check")Package.ValidateGame(args[1]);
            else {Console.Error.WriteLine("Developer use: discover | install GAME PAYLOAD | remove GAME | recover GAME | check GAME");return 2;}
            Console.WriteLine("Completed "+args[0]);return 0;
        }catch(Exception e){Console.Error.WriteLine(e.Message);return 1;}
    }
}
