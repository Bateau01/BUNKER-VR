// SPDX-License-Identifier: GPL-3.0-or-later
using System;
using System.IO;
using System.Linq;
using System.Drawing;
using System.ComponentModel;
using System.Drawing.Drawing2D;
using System.Reflection;
using System.Windows.Forms;
using System.Collections.Generic;
namespace BunkerVR.Installation {
public sealed class SetupWindow:Form {
    readonly string source,logPath;
    readonly ComboBox game=new ComboBox();
    readonly TextBox profile=new TextBox();
    readonly Button browseProfile=new Button();
    readonly string detectedProfile=Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.MyDocuments),@"My Games\Amnesia The Bunker\Main");
    readonly TextBox output=new TextBox();
    readonly Label status=new Label();
    readonly Button browse=new Button(),install=new Button(),remove=new Button(),recover=new Button();
    static readonly Color paper=Color.FromArgb(236,230,212), muted=Color.FromArgb(188,185,169),
        brass=Color.FromArgb(209,177,118), field=Color.FromArgb(35,36,31), edge=Color.FromArgb(83,80,65);
    readonly TableLayoutPanel layout=new TableLayoutPanel();
    readonly ArtPanel art;
    bool busy;
    string autoProfile;   // the settings folder this window filled in from a receipt (null: none)
    string missingNoted;  // R88l: the missing recorded settings folder already reported

    sealed class ArtPanel:Panel {
        readonly Image poster,capsule;
        readonly string version;
        readonly Font creditFont=new Font("Segoe UI",10), versionFont=new Font("Consolas",9);
        public bool Compact;
        public string Version {get{return version;}}
        static Image LoadArt(string name) {
            using(var stream=typeof(SetupWindow).Assembly.GetManifestResourceStream("BunkerVR."+name+".jpg"))
            using(var image=Image.FromStream(stream))return new Bitmap(image);
        }
        public ArtPanel() {
            poster=LoadArt("poster");capsule=LoadArt("capsule");
            var info=(AssemblyInformationalVersionAttribute)Attribute.GetCustomAttribute(
                typeof(SetupWindow).Assembly,typeof(AssemblyInformationalVersionAttribute));
            version=info==null?"Development":info.InformationalVersion;
            AccessibleRole=AccessibleRole.Graphic;
            AccessibleName="Amnesia: The Bunker VR, "+version+", created by Bateau1";
            DoubleBuffered=true;ResizeRedraw=true;BackColor=Color.Black;
        }
        protected override void OnPaint(PaintEventArgs e) {
            base.OnPaint(e);
            var g=e.Graphics;float unit=g.DpiX/96f;
            int w=ClientSize.Width,h=ClientSize.Height;
            if(w<=0||h<=0)return;
            g.InterpolationMode=InterpolationMode.HighQualityBicubic;
            int pad=(int)(20*unit);
            Rectangle text;
            if(Compact) {
                int width=Math.Min(w/2,(int)(h*capsule.Width/(float)capsule.Height));
                g.DrawImage(capsule,new Rectangle(pad,0,width,h));
                text=new Rectangle(width+2*pad,0,w-width-3*pad,h);
            } else {
                int foot=Math.Min(h/3,(int)(104*unit));
                int height=h-foot;
                // Keep the complete game title inside the crop at narrow aspect ratios.
                float zoom=Math.Min(Math.Max((float)w/poster.Width,(float)height/poster.Height),w/(poster.Width*.49f));
                int iw=(int)Math.Ceiling(poster.Width*zoom),ih=(int)Math.Ceiling(poster.Height*zoom);
                g.DrawImage(poster,new Rectangle((w-iw)/2,(height-ih)/2,iw,ih));
                int fade=Math.Min(height,(int)(50*unit));
                if(fade>0)using(var shade=new LinearGradientBrush(new Point(0,height-fade),new Point(0,height),Color.Transparent,Color.Black))
                    g.FillRectangle(shade,0,height-fade,w,fade);
                g.FillRectangle(Brushes.Black,0,height,w,foot);
                text=new Rectangle(pad,height,w-2*pad,foot);
            }
            int line=(int)(21*unit);
            var first=new Rectangle(text.X,text.Y+(text.Height-(Compact?2:3)*line)/2,text.Width,line);
            var second=new Rectangle(first.X,first.Bottom,first.Width,line);
            var flags=TextFormatFlags.HorizontalCenter|TextFormatFlags.VerticalCenter|TextFormatFlags.NoPadding;
            TextRenderer.DrawText(g,"Bunker VR   "+version,versionFont,first,brass,flags);
            TextRenderer.DrawText(g,"Mod created by Bateau1",creditFont,second,paper,flags);
            if(!Compact)TextRenderer.DrawText(g,"Unofficial community mod",creditFont,
                new Rectangle(second.X,second.Bottom,second.Width,line),muted,flags);
        }
        protected override void Dispose(bool disposing) {
            if(disposing){poster.Dispose();capsule.Dispose();creditFont.Dispose();versionFont.Dispose();}
            base.Dispose(disposing);
        }
    }
    static Label Caption(string word,Font font,Color color) {
        return new Label{Text=word,Font=font,ForeColor=color,AutoSize=true,Dock=DockStyle.Fill,Margin=Padding.Empty};
    }
    static void StyleButton(Button b,bool primary) {
        b.AutoSize=true;b.FlatStyle=FlatStyle.Flat;b.UseVisualStyleBackColor=false;
        b.Padding=new Padding(primary?12:9,4,primary?12:9,4);
        b.BackColor=primary?brass:field;b.ForeColor=primary?Color.FromArgb(31,28,19):paper;
        b.FlatAppearance.BorderColor=primary?brass:edge;
        b.FlatAppearance.MouseOverBackColor=primary?Color.FromArgb(232,201,143):Color.FromArgb(56,57,48);
    }
    public SetupWindow(string payload,string logDirectory) {
        source=Path.GetFullPath(payload);
        logPath=Path.Combine(logDirectory,"setup-"+DateTime.UtcNow.ToString("yyyyMMdd-HHmmss")+"-"+Guid.NewGuid().ToString("N")+".log");
        // Installer notes (settings restore, metadata cleanup) arrive on the worker thread.
        Package.Notice=message=>{try{if(IsHandleCreated&&!IsDisposed)BeginInvoke((Action)(()=>Log(message)));else Console.WriteLine(message);}catch(InvalidOperationException){}};
        Icon=Icon.ExtractAssociatedIcon(Assembly.GetExecutingAssembly().Location);
        BackColor=Color.FromArgb(25,26,23);ForeColor=paper;ShowIcon=true;
        Font=new Font("Segoe UI",10);AutoScaleDimensions=new SizeF(96,96);AutoScaleMode=AutoScaleMode.Dpi;
        ClientSize=new Size(1030,685);MinimumSize=new Size(560,460);StartPosition=FormStartPosition.CenterScreen;
        var body=new Panel{Dock=DockStyle.Fill,AutoScroll=true};
        art=new ArtPanel{Dock=DockStyle.Left,Width=320};
        Text="Bunker VR | "+art.Version;
        Controls.Add(body);Controls.Add(art);
        layout.Dock=DockStyle.Fill;layout.ColumnCount=1;layout.RowCount=9;
        layout.Margin=Padding.Empty;layout.ColumnStyles.Add(new ColumnStyle(SizeType.Percent,100));
        for(int i=0;i<9;++i)layout.RowStyles.Add(new RowStyle(i==7?SizeType.Percent:SizeType.AutoSize,i==7?100:0));
        body.Controls.Add(layout);
        var heading=Caption("BUNKER VR SETUP",new Font("Georgia",24),paper);
        layout.Controls.Add(heading,0,0);
        var instruction=Caption("Install, update or repair your VR installation.",Font,muted);
        instruction.Margin=new Padding(0,5,0,16);layout.Controls.Add(instruction,0,1);
        layout.Controls.Add(Caption("Game location",Font,brass),0,2);
        var location=new TableLayoutPanel{AutoSize=true,Dock=DockStyle.Fill,ColumnCount=2,RowCount=1,Margin=new Padding(0,4,0,10)};
        location.ColumnStyles.Add(new ColumnStyle(SizeType.Percent,100));location.ColumnStyles.Add(new ColumnStyle(SizeType.AutoSize));
        game.Anchor=AnchorStyles.Left|AnchorStyles.Right;game.DropDownStyle=ComboBoxStyle.DropDown;
        game.BackColor=field;game.ForeColor=paper;game.FlatStyle=FlatStyle.Flat;game.AccessibleName="Game folder";
        game.Margin=new Padding(0,0,8,0);
        browse.Text="Browse…";StyleButton(browse,false);browse.Margin=Padding.Empty;
        location.Controls.Add(game,0,0);location.Controls.Add(browse,1,0);layout.Controls.Add(location,0,3);
        var configLabel=Caption("User configuration",Font,brass);
        configLabel.Margin=new Padding(0,14,0,5);
        location.Controls.Add(configLabel,0,1);
        profile.Dock=DockStyle.Fill;profile.BackColor=field;profile.ForeColor=paper;
        profile.AccessibleName="VR settings folder";profile.Margin=new Padding(0,4,8,0);
        browseProfile.Text="Browse…";StyleButton(browseProfile,false);browseProfile.Margin=Padding.Empty;
        location.Controls.Add(profile,0,2);location.Controls.Add(browseProfile,1,2);
        var hint=Caption("Leave blank to use Windows Documents.  Detected: "+detectedProfile,new Font("Segoe UI",9),muted);
        hint.MaximumSize=new Size(520,0);hint.Margin=new Padding(0,5,0,12);
        location.Controls.Add(hint,0,3);location.SetColumnSpan(hint,2);
        browseProfile.Click+=(s,e)=>{using(var d=new FolderBrowserDialog{Description="Select the folder containing the native user settings files",SelectedPath=profile.Text.Length==0?detectedProfile:profile.Text})if(d.ShowDialog(this)==DialogResult.OK)profile.Text=d.SelectedPath;};
        var actions=new TableLayoutPanel{AutoSize=true,Dock=DockStyle.Fill,ColumnCount=2,RowCount=2,Margin=Padding.Empty};
        actions.ColumnStyles.Add(new ColumnStyle(SizeType.Percent,50));actions.ColumnStyles.Add(new ColumnStyle(SizeType.Percent,50));
        install.Text="Install / update / repair";remove.Text="Uninstall";recover.Text="Recover interrupted install";
        foreach(var b in new[]{install,remove,recover}){StyleButton(b,b==install);b.Dock=DockStyle.Fill;}
        actions.Controls.Add(install,0,0);actions.SetColumnSpan(install,2);
        actions.Controls.Add(remove,0,1);actions.Controls.Add(recover,1,1);
        layout.Controls.Add(actions,0,4);
        var rule=new Panel{Height=1,Dock=DockStyle.Top,BackColor=edge,Margin=new Padding(0,14,0,12)};
        layout.Controls.Add(rule,0,5);
        var activity=new TableLayoutPanel{Dock=DockStyle.Fill,AutoSize=true,ColumnCount=2,RowCount=1,Margin=new Padding(0,0,0,7)};
        activity.ColumnStyles.Add(new ColumnStyle(SizeType.AutoSize));activity.ColumnStyles.Add(new ColumnStyle(SizeType.Percent,100));
        activity.Controls.Add(Caption("Installation activity",Font,paper),0,0);
        status.AutoSize=true;status.ForeColor=muted;status.Dock=DockStyle.Fill;status.TextAlign=ContentAlignment.MiddleRight;status.Margin=new Padding(8,0,0,0);
        status.Text="Choose a game folder.";activity.Controls.Add(status,1,0);layout.Controls.Add(activity,0,6);
        var logFrame=new Panel{Dock=DockStyle.Fill,BackColor=Color.FromArgb(17,18,16),Padding=new Padding(10),Margin=Padding.Empty};
        output.Multiline=true;output.ReadOnly=true;output.WordWrap=true;
        output.Dock=DockStyle.Fill;output.AccessibleName="Installer activity log";output.BorderStyle=BorderStyle.None;
        output.BackColor=logFrame.BackColor;output.ForeColor=muted;output.Font=new Font("Consolas",9);
        output.ScrollBars=ScrollBars.Vertical;
        logFrame.Controls.Add(output);layout.Controls.Add(logFrame,0,7);
        var footer=Caption(@"Launch in VR with BunkerVR\Launch-Bunker-VR.cmd",new Font("Segoe UI",9),brass);
        footer.Margin=new Padding(0,10,0,0);layout.Controls.Add(footer,0,8);
        Resize+=(s,e)=>ArrangeArtwork();
        ArrangeArtwork();
        browse.Click+=(s,e)=>{using(var dialog=new FolderBrowserDialog{Description="Select the Amnesia: The Bunker game folder",SelectedPath=game.Text})if(dialog.ShowDialog(this)==DialogResult.OK)game.Text=dialog.SelectedPath;};
        install.Click+=(s,e)=>StartOperation("install");remove.Click+=(s,e)=>StartOperation("remove");recover.Click+=(s,e)=>StartOperation("recover");
        // R88i (audit: every keystroke in the game path cleared a settings folder the player had typed): the
        // field shows the folder recorded by a selected installation; a folder the player typed is kept, and
        // only a value this window filled in itself is cleared when the game folder changes.
        game.TextChanged+=(s,e)=>{if(!busy)status.Text=ReadyStatus();
            string recorded=null,missing=null;
            try{
                if(Directory.Exists(game.Text))recorded=Package.SettingsDirectory(game.Text,out missing);
            }catch(IOException ex){Log(ex.Message);}
             catch(UnauthorizedAccessException ex){Log(ex.Message);}
            // R88l (audit: a recorded folder that no longer exists was filled in and Install then refused it): the
            // field stays blank (the Documents profile, as an update falls back since R88i) and the player is told once.
            if(missing!=null&&!String.Equals(missing,missingNoted,StringComparison.OrdinalIgnoreCase)){
                missingNoted=missing;
                Log("The settings folder recorded for this installation no longer exists ("+missing+"). Install will use the Windows Documents profile ("+detectedProfile+") unless you choose another folder.");
            }
            if(!String.IsNullOrEmpty(recorded)){profile.Text=recorded;autoProfile=recorded;}
            else if(autoProfile!=null&&profile.Text==autoProfile){profile.Text="";autoProfile=null;}
            RefreshControls();};
        FormClosing+=(s,e)=>{if(busy){e.Cancel=true;status.Text="Please wait for the current operation to finish.";}};
        Shown+=(s,e)=>Discover();RefreshControls();
    }
    void ArrangeArtwork() {
        float unit;
        using(var g=CreateGraphics())unit=g.DpiX/96f;
        bool compact=ClientSize.Width<790*unit;
        art.Compact=compact;art.Dock=compact?DockStyle.Top:DockStyle.Left;
        if(compact)art.Height=(int)(74*unit);else art.Width=Math.Min(ClientSize.Width/3,(int)(365*unit));
        int pad=(int)((compact?16:26)*unit);
        layout.Padding=new Padding(pad,compact?pad/2:pad,pad,pad);
        layout.MinimumSize=new Size(0,(int)((compact?520:545)*unit));
        art.Invalidate();
    }
    void RefreshControls(){bool selected=!String.IsNullOrWhiteSpace(game.Text);game.Enabled=browse.Enabled=profile.Enabled=browseProfile.Enabled=!busy;install.Enabled=remove.Enabled=recover.Enabled=!busy&&selected;UseWaitCursor=busy;}
    string ReadyStatus(){return String.IsNullOrWhiteSpace(game.Text)?"Choose a game folder.":"Ready to install.";}
    void Log(string message,string details=null) {
        string line=DateTime.UtcNow.ToString("o")+" "+message;
        output.AppendText(DateTime.Now.ToString("HH:mm:ss")+"   "+message+Environment.NewLine);
        output.SelectionStart=output.TextLength;output.ScrollToCaret();
        try{Directory.CreateDirectory(Path.GetDirectoryName(logPath));File.AppendAllText(logPath,line+Environment.NewLine+(details==null?"":details+Environment.NewLine));}
        catch(Exception e){output.AppendText("Could not save installer log: "+e.Message+Environment.NewLine);}
    }
    void Discover() {
        busy=true;RefreshControls();status.Text="Looking for Steam, Epic and GOG installations…";
        var worker=new BackgroundWorker();worker.DoWork+=(s,e)=>e.Result=Discovery.Local();
        worker.RunWorkerCompleted+=(s,e)=>BeginInvoke((Action)(()=> {
            busy=false;
            if(e.Error!=null)Log("Discovery failed: "+e.Error.Message);
            else{
                var paths=(List<string>)e.Result;
                foreach(string path in paths){game.Items.Add(path);Log("Found "+path);}
                if(paths.Count==0)Log("No installation found. Browse to the game folder.");
                if(paths.Count==1&&game.Text.Length==0)game.Text=paths[0];
            }
            status.Text=ReadyStatus();
            RefreshControls();worker.Dispose();
        }));worker.RunWorkerAsync();
    }
    // Same entry used by the buttons and the isolated installer integration test.
    internal void StartOperation(string operation) {
        if(busy)return;
        if(operation!="install"&&operation!="remove"&&operation!="recover")throw new ArgumentException("Unknown installer action");
        string selectedProfile=profile.Text.Trim();
        string directory=game.Text.Trim();if(directory.Length==0)return;
        // R88l (audit: Epic/GOG default folders under C:\Program Files need administrator rights): Setup restarts
        // itself through UAC with its own arguments and closes; the elevated window finds the installation again.
        if(Elevation.Needed(directory)) {
            Log("Changing "+directory+" needs administrator rights. Setup restarts as administrator; choose the folder and "+operation+" again there.");
            try {
                Elevation.Restart(Environment.GetCommandLineArgs().Skip(1),false);
                Close();
            } catch(Exception failure){Log(failure.Message);status.Text="Administrator rights are needed for this game folder.";}
            return;
        }
        busy=true;RefreshControls();status.Text="Working — please keep this window open.";Log(operation+" in "+directory);
        var worker=new BackgroundWorker();
        worker.DoWork+=(s,e)=>{
            if(operation=="install")Package.Install(directory,source,selectedProfile);
            else if(operation=="remove"){Package.Remove(directory,source);Package.RemoveUserCaches(directory,Discovery.Local());}
            else Package.Recover(directory);};
        worker.RunWorkerCompleted+=(s,e)=>BeginInvoke((Action)(()=> {
            busy=false;status.Text=e.Error==null?"Completed "+operation+".":"Operation did not complete. See the details below.";
            Log(e.Error==null?"Completed "+operation:e.Error.Message,e.Error==null?null:e.Error.ToString());RefreshControls();worker.Dispose();
            if(OperationCompleted!=null)OperationCompleted(e.Error);
        }));worker.RunWorkerAsync();
    }
    internal event Action<Exception> OperationCompleted;
    internal bool IsBusy {get{return busy;}}
    internal void SelectGame(string path){game.Text=path;}
}
}
