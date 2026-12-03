// SPDX-License-Identifier: GPL-3.0-or-later
using System;
using System.IO;
using System.IO.Compression;
using System.Reflection;
using System.Windows.Forms;
using BunkerVR.Installation;
static class SetupCommand {
    [STAThread] static int Main(string[] args) {
        Transaction.Initialize();Application.EnableVisualStyles();Application.SetCompatibleTextRenderingDefault(false);
        string staging=null;
        bool update=args.Length==4 && args[0]=="--update" && args[2]=="--expected-build";
        try {
            if(!update&&args.Length!=0&&(args.Length!=2||args[0]!="--payload"))throw new ArgumentException("Open Bunker VR Setup without arguments, or specify --payload DIRECTORY.");
            string source=args.Length==2?args[1]:Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"payload");
            if(args.Length==0||update)using(var payload=Assembly.GetExecutingAssembly().GetManifestResourceStream("BunkerVR.payload.zip")){
                if(payload!=null){
                    staging=Path.Combine(Path.GetTempPath(),"BunkerVR-"+Guid.NewGuid().ToString("N"));
                    Directory.CreateDirectory(staging);
                    using(var zip=new ZipArchive(payload,ZipArchiveMode.Read))
                        foreach(var entry in zip.Entries){
                            string target=Transaction.Safe(staging,entry.FullName.Replace('\\','/'));
                            Directory.CreateDirectory(Path.GetDirectoryName(target));
                            using(var input=entry.Open())using(var output=new FileStream(target,FileMode.CreateNew,FileAccess.Write))
                                input.CopyTo(output);
                        }
                    source=staging;
                }
            }
            string logs=Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),"BunkerVR","Installer");
            if(update){
                long build;
                Version version;
                var info=(AssemblyFileVersionAttribute)Attribute.GetCustomAttribute(Assembly.GetExecutingAssembly(),typeof(AssemblyFileVersionAttribute));
                if(staging==null || info==null || !Version.TryParse(info.Version,out version) ||
                   !Int64.TryParse(args[3],out build) || build<=0 || version.Revision!=build)
                    throw new InvalidDataException("Downloaded installer build mismatch.");
                // R88l (audit: an accepted update of a game under C:\Program Files failed and stopped the launch):
                // a game folder this process cannot write is updated by the same setup restarted through UAC
                // with the same arguments; its exit code is the update's result.
                if(Elevation.Needed(args[1]))return Elevation.Restart(args,true);
                Package.Install(args[1],source,null,build);return 0;
            }
            Application.Run(new SetupWindow(source,logs));return 0;
        }catch(Exception e){if(update){
            Console.Error.WriteLine(e.Message);
            try {
                string folder=Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),"BunkerVR","Installer");
                Directory.CreateDirectory(folder);
                File.WriteAllText(Path.Combine(folder,"last-update-error.txt"),DateTime.UtcNow.ToString("o")+" "+e.Message);
            }catch(IOException){}catch(UnauthorizedAccessException){}
            return 1;
        }MessageBox.Show(e.Message,"Bunker VR setup",MessageBoxButtons.OK,MessageBoxIcon.Error);return 1;}
        finally{if(staging!=null && Directory.Exists(staging))try{Directory.Delete(staging,true);}catch(IOException){}catch(UnauthorizedAccessException){}}
    }
}
