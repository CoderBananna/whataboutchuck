// Air Combat - Flight Deck. GPL-2.0-or-later.
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Text;
using System.Threading;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Controls.Primitives;
using System.Windows.Input;
using System.Windows.Markup;
using System.Windows.Media;
using System.Windows.Media.Imaging;
using System.Windows.Shapes;
using System.Windows.Threading;
using FilePath=System.IO.Path;
using Microsoft.Win32;
[assembly:System.Runtime.Versioning.TargetFramework(".NETFramework,Version=v4.8")]
[assembly:System.Reflection.AssemblyVersion("7.6.0.0")]
[assembly:System.Reflection.AssemblyTitle("Air Combat - Flight Deck")]
[assembly:System.Reflection.AssemblyProduct("Air Combat - Flight Deck")]

internal class Deck {
    Window window;
    bool ready,waiting,checking,closing,havePair;
    readonly int[] widths={800,960,1024,1280,1440,1600,1920};
    readonly string[] scenes={"CREDITS","P-51 MUSTANG","FW 190","F-86 SABRE","MiG-15","F-4 PHANTOM","MiG-21"};
    int resolution=2,device=-1,scene,galleryStyle=2;
    int modern {get{return On("Seat")?4:On("Photo")?3:On("HD")?1:2;}}
    readonly string[] styles={"Original VGA","Upscaled","Redrawn","Photo cockpit","3D cockpit"};
    string preferred="";
    string[] devices=new string[0];
    Process monitor;
    DispatcherTimer refresh=new DispatcherTimer();
    Dictionary<string,string> options=new Dictionary<string,string>();
    string ini { get{return FilePath.Combine(Library.Home,"Flight Deck.ini");} }
    string engine { get{return FilePath.Combine(Library.App,"Engine","Sortie.exe");} }
    T Get<T>(string id) where T:class{return (T)window.FindName(id);}
    bool On(string id){return Get<ToggleButton>(id).IsChecked==true;}
    void Set(string id,bool value){Get<ToggleButton>(id).IsChecked=value;}
    void Text(string id,string text){Get<TextBlock>(id).Text=text;}
    void Show(string id,bool value){Get<UIElement>(id).Visibility=value?Visibility.Visible:Visibility.Collapsed;}
    bool Visible(string id){return Get<UIElement>(id).Visibility==Visibility.Visible;}
    void Bind(string id,Action action){Get<Button>(id).Click+=delegate{Safe(action);};}
    static void Alert(string message){MessageBox.Show(message,Library.Product,MessageBoxButton.OK,MessageBoxImage.Information);}
    void Safe(Action action){try{action();}catch(Exception e){if(checking)throw;Alert(e.Message);}}
    int Value(string key,int def,int max){
        string s;int n;
        if(options.TryGetValue(key,out s)&&Int32.TryParse(s,out n)&&n>=0&&n<=max)return n;
        return def;
    }
    void Save(){
        var v=new List<string>();
        foreach(string id in new[]{"Classic","Mouse","Stick","Full","Geo","Assist","Invert","Skin","Native","Gus","Far","ShowQuiz","Labels","PeriodGrid","PeriodShadows","SunGlare","GroundArt","SamPass","Breakable","Chuck"})v.Add(id+"="+(On(id)?1:0));
        v.Add("Edition=6");v.Add("Effects="+(int)Get<Slider>("Effects").Value);v.Add("Speech="+(int)Get<Slider>("Speech").Value);
        v.Add("Rate="+(On("Fast")?2:On("Medium")?1:0));v.Add("Style="+modern);v.Add("Size="+resolution);v.Add("Zone="+(int)Get<Slider>("Zone").Value);v.Add("Device="+preferred);
        File.WriteAllLines(ini,v);
    }
    void Restore(){
        if(File.Exists(ini))foreach(string row in File.ReadAllLines(ini)){
            var i=row.IndexOf('=');if(i>0)options[row.Substring(0,i)]=row.Substring(i+1);
        }
        resolution=Value("Size",2,widths.Length-1);
        Set(new[]{"Slow","Medium","Fast"}[Value("Rate",2,2)],true);
        if(options.ContainsKey("Device"))preferred=options["Device"];
        Get<Slider>("Speech").Value=Value("Speech",100,100);Get<Slider>("Effects").Value=Value("Effects",85,100);
        Set(Value("Edition",0,6)<6?"Seat":Value("Classic",0,1)==1?"Classic":new[]{"Redraw","HD","Redraw","Photo","Seat"}[Value("Style",4,4)],true);
        Set(Value("Stick",0,1)==1?"Stick":Value("Mouse",0,1)==1?"Mouse":"Keys",true);
        foreach(string id in new[]{"Full","Geo","Assist","Invert","Skin","Native","Gus","Far","ShowQuiz","Labels","PeriodGrid","PeriodShadows","SunGlare","GroundArt","SamPass","Breakable","Chuck"})Set(id,Value(id,(id=="Geo"||id=="Far"||id=="Labels"||id=="Skin"||id=="SunGlare"||id=="GroundArt"||id=="Chuck")?1:0,1)==1);
        Get<Slider>("Zone").Value=Value("Zone",0,30);
    }
    void Update(){
        Get<CheckBox>("Skin").IsEnabled=On("Geo")||On("Seat");
        Text("Dimensions",On("Full")?"Full screen  •  4:3":widths[resolution]+" × "+widths[resolution]*3/4);
        Get<Button>("Smaller").IsEnabled=!On("Full")&&resolution>0;
        Get<Button>("Larger").IsEnabled=!On("Full")&&resolution<widths.Length-1;
        Get<TextBlock>("Dimensions").Opacity=On("Full")?.88:1;
        Text("ModeText",On("Stick")?"Press Esc in flight, then select System › Joystick to calibrate.":On("Mouse")?"Click inside the game to take control. Press Ctrl + F10 to release the mouse.":"Fly with the arrow keys. The keyboard works in every mode.");
        Text("FlyText",ready?"Fly now":"Find game");
        Get<Button>("Explore").IsEnabled=ready;
        Get<Button>("Compare").IsEnabled=ready;
        Get<Button>("Folder").IsEnabled=ready;
        Get<Ellipse>("Light").Fill=ready?Brushes.MediumAquamarine:Brushes.Orange;
        Text("Status",ready?"Game files verified    /    YEAGER.EXE and six libraries":"Choose the original DOS ZIP or its extracted YEAGER.EXE.");
    }
    bool Browse(){
        var d=new OpenFileDialog{Title="Find your copy of Chuck Yeager’s Air Combat",Filter="Air Combat DOS files|*.zip;yeager.exe|ZIP archives|*.zip|DOS program|yeager.exe",InitialDirectory=FilePath.GetDirectoryName(Library.Downloads)};
        if(d.ShowDialog(window)!=true)return false;
        Library.Import(d.FileName);ready=true;Update();return true;
    }
    ProcessStartInfo LaunchInfo(string args,bool pipe){
        return new ProcessStartInfo(engine,args){UseShellExecute=false,WorkingDirectory=Directory.Exists(Library.Game)?Library.Game:Library.Home,
            CreateNoWindow=pipe,RedirectStandardOutput=pipe,StandardOutputEncoding=pipe?Encoding.UTF8:null};
    }
    string Args(){
        return " --device "+device+" --zone "+(int)Get<Slider>("Zone").Value+(On("Assist")?" --assist":"")+(On("Invert")?" --invert":"");
    }
    string FlightArgs(bool formation=false){
        bool seat=formation||On("Seat");
        return (!On("ShowQuiz")?"--skip-quiz ":"")+(On("Labels")?"":"--no-labels ")+(seat?"--hangar ":"")+(On("Gus")?"--gus-audio ":On("Native")?"--native-audio ":"")+"--speech "+(int)Get<Slider>("Speech").Value+" --effects "+(int)Get<Slider>("Effects").Value+" --record --hz "+(On("Fast")?120:On("Medium")?90:60)+(On("Mouse")?" --mouse":"")+" --style "+(formation?4:modern)+(seat&&On("Breakable")?" --destruction":"")+(On("Chuck")&&Get<CheckBox>("Chuck").IsEnabled?"":" --no-chuck")+(seat&&On("SamPass")?" --sam-pass":"")+(On("GroundArt")?"":" --plain-scenery")+(On("SunGlare")?"":" --no-sun-glare")+(On("PeriodGrid")?" --reference-grid":"")+(On("PeriodShadows")?" --period-shadows":"")+(On("Far")?"":" --short-range")+(On("XR")&&seat?" --xr":"")+" --width "+widths[resolution]+(On("Skin")&&(On("Geo")||seat)?" --livery":"")+(On("Full")?" --full":"")+(!formation&&On("Classic")?" --classic":"")+((formation||On("Geo"))?" --geometry":"")+(On("Stick")?" --stick"+Args():"");
    }
    string hostBind="0.0.0.0",guestIP="",hostRoom="",guestRoom="",editing="";
    void FormationPage(){
        if(editing=="host"){hostBind=Get<TextBox>("Address").Text;hostRoom=Get<TextBox>("RoomCode").Text;}
        if(editing=="join"){guestIP=Get<TextBox>("Address").Text;guestRoom=Get<TextBox>("RoomCode").Text;}
        bool demo=On("Crowd"),host=On("Host"),duel=On("Duel")&&!demo;
        editing=demo?"demo":host?"host":"join";
        if(host&&hostRoom.Length==0)hostRoom=Guid.NewGuid().ToString("N").Substring(0,8).ToUpperInvariant();
        Show("NetworkFields",!demo);Show("CrowdHelp",demo);
        Get<TextBox>("Address").Text=host?hostBind:guestIP;
        Get<TextBox>("RoomCode").Text=host?hostRoom:guestRoom;
        Text("AddressLabel",host?"LISTEN ON   /   LOCAL IPv4":"HOST IPv4 ADDRESS");
        Text("AddressHelp",host?"0.0.0.0 listens on all adapters. Give your mates your PC’s LAN or VPN address, port and room code.":"Use the host’s LAN or VPN address and the same port and room code.");
        Show("Duel",!demo);
        Text("Takeoff",duel?"Both pilots tick Mustang duel. Press Enter in the hangar, take off and climb past 80 ft.":"Choose your aircraft with the arrows, then select Test flight or press Enter.");
        Text("Meeting",duel?"The host starts on the other pilot’s tail. Fire with Space, your stick or the right VR trigger. After the result, both tap fire to swap roles.":demo?"Use right-drag to look around on a monitor, or turn your head in OpenXR. The planes hold station as you fly.":"Pick the same aircraft to share a map. Look right from the host or left from the second plane. Weapons, collisions and mission results stay local.");
        Text("Scope",demo?"Fly now starts a solo flight. Alt + N hides the formation readout.":"Use a trusted LAN or private VPN. The room code groups flights. Traffic is unencrypted. This app leaves firewall settings alone.");
        Get<Button>("FormationGo").Content=demo?"Fly offline":duel?(host?"Host duel":"Join duel"):host?"Host flight":"Join flight";
        Text("Rig",On("XR")?"3D cockpit    /    OpenXR":"3D cockpit    /    Monitor");
    }
    string SessionArgs(){
        if(On("Crowd"))return " --formation demo";
        string a=Get<TextBox>("Address").Text.Trim(),room=Get<TextBox>("RoomCode").Text.Trim();
        var octets=a.Split('.');
        byte n;int port;
        if(octets.Length!=4||!octets.All(t=>Byte.TryParse(t,out n)&&t==n.ToString())||
           (On("Join")&&octets[0]=="0")||Int32.Parse(octets[0])>=224)
            throw new IOException("Enter a dotted IPv4 address, such as 192.168.1.42.");
        if(!Int32.TryParse(Get<TextBox>("Port").Text,out port)||port<1||port>65535)
            throw new IOException("Choose a UDP port from 1 to 65535.");
        if(!System.Text.RegularExpressions.Regex.IsMatch(room,"^[a-zA-Z0-9]{4,16}$"))
            throw new IOException("Use 4 to 16 letters or digits for the room code.");
        return " --formation "+(On("Duel")?"duel-":"")+(On("Host")?"host":"join")+" --formation-ip "+a+" --formation-port "+port;
    }
    void Fly(){StartFlight(false);}
    void StartFlight(bool shared){
        if(shared)SessionArgs();
        if(shared)Back();
        if(waiting||Visible("Overlay"))return;
        if(!Library.Ready()&&!Browse())return;
        if(On("Stick")){
            Enumerate();
            if(device<0||device>=devices.Length){
                Controller();
                Alert("Connect your controller, press Refresh and choose a device. You can also go back and select Keyboard.");
                return;
            }
        }
        Save();
        Library.Prepare(On("Stick")?"joystick":On("Mouse")?"mouse":"keyboard");
        var p=new Process{StartInfo=LaunchInfo(FlightArgs(shared)+(shared?SessionArgs():""),false),EnableRaisingEvents=true};
        if(shared&&!On("Crowd"))p.StartInfo.EnvironmentVariables["FLIGHT_DECK_ROOM"]=Get<TextBox>("RoomCode").Text.Trim();
        p.Exited+=delegate{
            window.Dispatcher.BeginInvoke(new Action(delegate{
                waiting=false;window.Show();window.Activate();
                if(p.ExitCode==2)Alert("The game window couldn’t display the next frame. Try a smaller window or Original VGA.");
                else if(p.ExitCode!=0&&p.ExitCode!=1)Alert("Air Combat closed unexpectedly. Exit code "+p.ExitCode+".");
                p.Dispose();Update();
            }));
        };
        if(p.Start()){waiting=true;window.Hide();}
    }
    void Pane(string which){
        bool open=which.Length>0;
        Show("Overlay",open);Show("FormationPane",which=="formation");Show("AudioPane",which=="sound");Show("DisplayPane",which=="display");Show("PadPane",which=="pad");Show("ViewPane",which=="view");
        foreach(UIElement e in Get<Grid>("Board").Children)if(e!=Get<Grid>("Overlay"))e.IsEnabled=!open;
        Get<Button>("Fly").IsDefault=!open;
        if(!open){Update();Get<Button>("Fly").Focus();}
        else Get<Button>(which=="formation"?"FormationGo":which=="sound"?"AudioBack":which=="pad"?"Device":which=="display"?"DisplayBack":"Next").Focus();
    }
    void Back(){StopMonitor();refresh.Stop();Pane("");}
    void Enumerate(){
        using(var p=Process.Start(LaunchInfo("--devices",true))){
            string text=p.StandardOutput.ReadToEnd();p.WaitForExit();
            devices=text.Split(new[]{'\r','\n'},StringSplitOptions.RemoveEmptyEntries);
        }
        var all=(string[])devices.Clone();
        for(int i=0;i<devices.Length;i++)if(all.Count(s=>s==all[i])>1)
            devices[i]=all[i]+"   ("+all.Take(i+1).Count(s=>s==all[i])+")";
        device=Array.IndexOf(devices,preferred);
        if(device<0&&preferred==""&&devices.Length>0)device=0;
        string name=device<0?(preferred==""?"No controller detected":"Missing • "+preferred):devices[device];
        Text("DeviceName",name);Get<Button>("Device").ToolTip=name;
    }
    void ReadValues(int[] data){
        int x=data[1],y=data[2];
        Canvas.SetLeft(Get<Ellipse>("Dot"),93+96*x/32768.0);Canvas.SetTop(Get<Ellipse>("Dot"),93+96*y/32768.0);
        Canvas.SetLeft(Get<Ellipse>("Raw"),95+96*data[5]/32768.0);Canvas.SetTop(Get<Ellipse>("Raw"),95+96*data[6]/32768.0);
        Text("Reading",data[0]==1?String.Format("X {0,4}%     Y {1,4}%",Math.Round(100.0*x/32768),Math.Round(100.0*y/32768)):"No controller connected");
        for(int j=1;j<=2;j++){
            var b=Get<TextBlock>("B"+j);
            b.Background=data[j+2]!=0?Brushes.MediumAquamarine:new SolidColorBrush(Color.FromRgb(34,55,75));
            b.Foreground=data[j+2]!=0?Brushes.Black:Brushes.White;
        }
        Get<Button>("Use").IsEnabled=data[0]==1;
    }
    void StopMonitor(){
        var p=monitor;monitor=null;
        if(p==null)return;
        try{if(!p.HasExited){p.Kill();p.WaitForExit(1500);}}catch(InvalidOperationException){}
        p.Dispose();
    }
    void StartMonitor(){
        refresh.Stop();StopMonitor();ReadValues(new int[7]);
        if(device==-1||closing)return;
        var p=new Process{StartInfo=LaunchInfo("--monitor"+Args(),true)};
        p.OutputDataReceived+=delegate(object sender,DataReceivedEventArgs e){
            if(e.Data==null||closing)return;
            string[] parts=e.Data.Split(' ');if(parts.Length!=7)return;
            int[] d=new int[7];for(int j=0;j<7;j++)if(!int.TryParse(parts[j],out d[j]))return;
            window.Dispatcher.BeginInvoke(new Action(delegate{if(p==monitor)ReadValues(d);}));
        };
        p.Start();monitor=p;p.BeginOutputReadLine();
    }
    void Changed(){
        double z=Get<Slider>("Zone").Value;
        Text("Percent",z+"%");var e=Get<Ellipse>("ZoneRing");
        e.Width=e.Height=1.92*z;Canvas.SetLeft(e,100-.96*z);Canvas.SetTop(e,100-.96*z);
        if(!Visible("PadPane"))return;
        refresh.Stop();refresh.Start();
    }
    void Controller(){Enumerate();Pane("pad");StartMonitor();}
    string pair {get{return FilePath.Combine(Library.Home,"Comparison.bin");}}
    void LoadPhoto(){
        string path=pair;
        if(scene>=0){
            using(var p=Process.Start(LaunchInfo("--gallery "+scene+" --style "+galleryStyle,true))){
                p.WaitForExit();if(p.ExitCode!=0)throw new IOException("The game picture could not be read. Choose the original ZIP again.");
            }
            path=FilePath.Combine(Library.Home,"Gallery.bin");
        }
        var raw=File.ReadAllBytes(path);
        if(raw.Length!=4352000)throw new IOException("Press F12 during your next flight to save a fresh comparison.");
        var hd=new byte[4096000];Buffer.BlockCopy(raw,256000,hd,0,hd.Length);
        Get<Image>("Before").Source=BitmapSource.Create(320,200,96,96,PixelFormats.Bgr32,null,raw,1280);
        Get<Image>("After").Source=BitmapSource.Create(1280,800,96,96,PixelFormats.Bgr32,null,hd,5120);
        Show("GalleryStyle",scene>0);
        Text("RightStyle",scene<0?"Last modern view":scene==0?styles[1]:styles[galleryStyle]);
        Text("Scene",scene<0?"LAST SWITCH":scenes[scene]);Split();
    }
    void Split(){
        var x=Get<Slider>("Split").Value;
        Get<Image>("After").Clip=new RectangleGeometry(new Rect(x,0,784-x,588));Canvas.SetLeft(Get<Rectangle>("Edge"),x);
    }
    void Compare(){
        havePair=File.Exists(pair)&&new FileInfo(pair).Length==4352000;
        scene=havePair?-1:1;galleryStyle=Math.Min(3,modern);
        Get<Slider>("Split").Value=392;LoadPhoto();Pane("view");
    }

    void Bank(){
        Text("SourceText","Audio    /    "+(On("Gus")?"Gravis UltraSound":On("Native")?"Flight Deck":"Original DOS"));
    }
    void Disks(string reason){
        bool ok=Gravis.Ready();
        if((!ok&&On("Gus"))||(!On("Gus")&&!On("Native")))Set("Retail",true);
        Get<RadioButton>("Gus").IsEnabled=ok;
        Get<CheckBox>("Chuck").IsEnabled=ok;
        Text("ChuckHint",ok?"Use the Gravis warning recordings with any bank. Shift + 4 toggles the card.":"Import the Gravis disks to hear the recorded warnings.");
        Text("DiskStatus",ok?"Gravis banks ready. The original game files stay in place.":reason??"Select the Gravis ZIP or the first of four disk images to enable UltraSound.");
        Bank();
    }
    void BindUI(){
        foreach(string id in new[]{"Host","Join","Crowd"})Get<RadioButton>(id).Checked+=delegate{FormationPage();};
        Set("Host",true);
        Get<CheckBox>("Duel").Checked+=delegate{FormationPage();};
        Get<CheckBox>("Duel").Unchecked+=delegate{FormationPage();};
        Bind("Formation",delegate{FormationPage();Pane("formation");});
        Bind("FormationBack",Back);
        Bind("FormationGo",delegate{StartFlight(true);});
        Bind("Explore",delegate{new Explorer().Open(window,On("Gus")?2:On("Native")?1:0,false);});
        foreach(string id in new[]{"Retail","Native","Gus"})Get<RadioButton>(id).Checked+=delegate{Bank();};
        Bind("Disk",delegate{
            var d=new OpenFileDialog{Title="Find the Gravis UltraSound edition",Filter="Air Combat Gravis disks|*.zip;*.img",InitialDirectory=FilePath.GetDirectoryName(Gravis.Downloads)};
            if(d.ShowDialog(window)!=true)return;
            Gravis.Import(d.FileName);Disks(null);Set("Gus",true);
        });
        Bind("Browse",delegate{Browse();});Bind("Fly",Fly);
        Bind("Folder",delegate{Process.Start("explorer.exe","\""+Library.Game+"\"");});
        Bind("Quiz",delegate{
            string path=FilePath.Combine(Library.App,"Startup quiz.pdf");
            if(!File.Exists(path))throw new IOException("Keep Startup quiz.pdf next to Flight Deck.exe.");
            if(checking){
                using(var f=new StreamReader(path)){if(!f.ReadLine().StartsWith("%PDF-"))throw new IOException("Invalid startup reference.");}
                return;
            }
            Process.Start(new ProcessStartInfo(path){UseShellExecute=true});
        });
        Get<CheckBox>("XR").Click+=delegate{if(On("XR"))Set("Seat",true);};
        foreach(string id in new[]{"Classic","Redraw","HD","Photo"})Get<RadioButton>(id).Checked+=delegate{Set("XR",false);};
        Bind("Audit",delegate{Process.Start(new ProcessStartInfo(FilePath.Combine(Library.App,"Controls and audit.html")){UseShellExecute=true});});
        Bind("Guide",delegate{Process.Start(new ProcessStartInfo(FilePath.Combine(Library.App,"Pilot's notes.html")){UseShellExecute=true});});
        Bind("Display",delegate{Pane("display");});
        Bind("Mix",delegate{
            var folder=FilePath.Combine(Library.Home,"Sounds");
            int n=Directory.Exists(folder)?Directory.GetFiles(folder,"*.wav").Length:0;
            Text("BankStatus",n==0?"No custom WAV files in the sound folder.":n==1?"One WAV in the sound folder.":n+" WAV files in the sound folder.");
            Pane("sound");
        });
        Bind("AudioBack",delegate{Pane("display");});
        Bind("AudioNotes",delegate{Process.Start(new ProcessStartInfo("notepad.exe","\""+FilePath.Combine(Library.App,"Source","Sound bank.md")+"\""){UseShellExecute=false});});
        Bind("Sounds",delegate{
            var folder=FilePath.Combine(Library.Home,"Sounds");
            Directory.CreateDirectory(folder);
            Process.Start("explorer.exe","\""+folder+"\"");
        });Bind("DisplayBack",Back);
        Bind("Timing",delegate{
            var file=FilePath.Combine(Library.Home,"Flight timing.log");
            if(!File.Exists(file))throw new IOException("Start a flight and exit normally to save a timing log.");
            Process.Start(new ProcessStartInfo("notepad.exe","\""+file+"\""){UseShellExecute=false});
        });
        Bind("Virtual",delegate{Process.Start(new ProcessStartInfo(Study()){UseShellExecute=true});});
        Bind("Overrides",delegate{
            var folder=FilePath.Combine(Library.Home,"ArtOverrides");
            foreach(string layer in new[]{"Photo","Redraw","Skins","Materials","Map"})Directory.CreateDirectory(FilePath.Combine(folder,layer));
            Process.Start("explorer.exe","\""+folder+"\"");
        });
        Bind("GalleryStyle",delegate{galleryStyle=galleryStyle%3+1;LoadPhoto();});
        Bind("Compare",Compare);Bind("Return",Back);Bind("Next",delegate{if(++scene>=scenes.Length)scene=havePair?-1:0;LoadPhoto();});
        Bind("Larger",delegate{resolution=Math.Min(resolution+1,widths.Length-1);Update();});
        Bind("Smaller",delegate{resolution=Math.Max(resolution-1,0);Update();});
        Bind("Configure",Controller);Bind("Cancel",Back);
        Bind("Use",delegate{preferred=devices[device];Set("Stick",true);Back();});
        Bind("Device",delegate{if(devices.Length!=0)preferred=devices[(device+1)%devices.Length];Controller();});
        Bind("Refresh",delegate{StopMonitor();Controller();});
        foreach(string id in new[]{"Keys","Mouse","Stick","Full","Geo"})Get<ToggleButton>(id).Click+=delegate{Update();};
        foreach(string id in new[]{"Assist","Invert"})Get<ToggleButton>(id).Click+=delegate{Changed();};
        Get<Slider>("Zone").ValueChanged+=delegate{Changed();};
        refresh.Interval=TimeSpan.FromMilliseconds(240);refresh.Tick+=delegate{Safe(StartMonitor);};
        Get<Slider>("Split").ValueChanged+=delegate{Split();};
        var frame=Get<Grid>("Frames");frame.Cursor=Cursors.SizeWE;
        frame.MouseLeftButtonDown+=delegate(object s,MouseButtonEventArgs e){frame.CaptureMouse();Get<Slider>("Split").Value=e.GetPosition(frame).X;};
        frame.MouseMove+=delegate(object s,MouseEventArgs e){if(frame.IsMouseCaptured)Get<Slider>("Split").Value=e.GetPosition(frame).X;};
        frame.MouseLeftButtonUp+=delegate{frame.ReleaseMouseCapture();};
        window.PreviewKeyDown+=delegate(object s,KeyEventArgs e){if(e.Key==Key.Escape&&Visible("Overlay")){e.Handled=true;Back();}};
        window.Closing+=delegate{closing=true;refresh.Stop();StopMonitor();if(!checking)Safe(Save);};
        window.AllowDrop=true;window.Drop+=delegate(object s,DragEventArgs e){
            if(Visible("Overlay")||!e.Data.GetDataPresent(DataFormats.FileDrop))return;
            string[] paths=(string[])e.Data.GetData(DataFormats.FileDrop);
            if(paths.Length>0)Safe(delegate{Library.Import(paths[0]);ready=true;Update();});
        };
    }
    void Initialise(){
        using(var f=Library.Resource("Deck.xaml"))window=(Window)XamlReader.Load(f);
        using(var f=Library.Resource("Sabre.png"))Get<Image>("Sky").Source=BitmapFrame.Create(f,BitmapCreateOptions.None,BitmapCacheOption.OnLoad);
        double ratio=Math.Min(1,Math.Min((SystemParameters.WorkArea.Width-24)/1136,(SystemParameters.WorkArea.Height-38)/775));
        window.Width=1136*ratio;window.Height=775*ratio;
        Directory.CreateDirectory(Library.Home);
        Restore();BindUI();Changed();
        string warning=null;
        if(!Gravis.Ready()&&File.Exists(Gravis.Downloads)){
            try{Gravis.Import(Gravis.Downloads);}catch(Exception e){if(checking)throw;warning=e.Message;}
        }
        Disks(warning);
        ready=Library.Ready();
        if(!ready&&File.Exists(Library.Downloads)){
            try{Library.Import(Library.Downloads);ready=true;}catch(Exception){if(checking)throw;}
        }
        Update();
    }
    void Capture(string file){
        var b=Get<Grid>("Board");b.Measure(new Size(1120,736));b.Arrange(new Rect(0,0,1120,736));b.UpdateLayout();
        var bmp=new RenderTargetBitmap(1120,736,96,96,PixelFormats.Pbgra32);bmp.Render(b);
        var enc=new PngBitmapEncoder();enc.Frames.Add(BitmapFrame.Create(bmp));
        using(var f=File.Create(FilePath.Combine(Library.Home,file+".png")))enc.Save(f);
    }
    // Feed only validated numeric angles into the bundled 3D viewer.
    string Study(){
        string template=FilePath.Combine(Library.App,"Virtual cockpit.html");
        string csv=FilePath.Combine(Library.Home,"P-51 instruments.csv");
        if(!File.Exists(csv)||new FileInfo(csv).Length>400000)return template;
        var rows=new List<string>();
        int last=0;
        foreach(var line in File.ReadLines(csv).Skip(1)){
            var cells=line.Split(',');
            if(cells.Length!=11||rows.Count>=4096)return template;
            int[] values=new int[11];
            for(int j=0;j<11;j++){
                if(!int.TryParse(cells[j],System.Globalization.NumberStyles.None,System.Globalization.CultureInfo.InvariantCulture,out values[j])
                   ||(j==0?values[j]<=last:values[j]>=2880))return template;
            }
            last=values[0];
            rows.Add("["+String.Join(",",values.Select(n=>n.ToString(System.Globalization.CultureInfo.InvariantCulture)))+"]");
        }
        if(rows.Count<2)return template;
        string file=FilePath.Combine(Library.Home,"Mustang replay.html");
        string page=File.ReadAllText(template).Replace("null/*P51_DATA*/","["+String.Join(",",rows)+"]");
        File.WriteAllText(file,page,Encoding.UTF8);
        return file;
    }
    void Check(){
        Study();
        if(!ready)throw new IOException("No recognised ZIP or game files.");
        Library.Prepare("keyboard");Save();
        bool preference=On("ShowQuiz");
        Set("ShowQuiz",true);
        if(FlightArgs().Contains("--skip-quiz"))throw new IOException("Show startup quiz is on.");
        Set("ShowQuiz",false);
        if(!FlightArgs().Contains("--skip-quiz"))throw new IOException("Show startup quiz is off.");
        Set("ShowQuiz",preference);
        Pane("formation");Set("Host",true);Get<TextBox>("RoomCode").Text="FLIGHT47";FormationPage();Capture("Formation");
        if(!SessionArgs().Contains("--formation host")||SessionArgs().Contains("FLIGHT47"))throw new IOException("Host setup failed.");
        Set("Duel",true);Capture("Duel");
        if(!SessionArgs().Contains("--formation duel-host")||SessionArgs().Contains("FLIGHT47"))throw new IOException("Duel host failed.");
        Set("Join",true);Get<TextBox>("Address").Text="127.0.0.1";Get<TextBox>("RoomCode").Text="FLIGHT47";
        bool originalXR=On("XR");Set("XR",true);
        if(!SessionArgs().Contains("--formation duel-join")||!FlightArgs(true).Contains("--xr")||FlightArgs().Contains("--formation"))throw new IOException("Duel join failed.");
        Set("XR",originalXR);Set("Duel",false);
        if(!SessionArgs().Contains("--formation join --formation-ip 127.0.0.1"))throw new IOException("Join setup failed.");
        Get<TextBox>("Address").Text="300.1.2.3";
        bool rejected=false;try{SessionArgs();}catch(IOException){rejected=true;}
        if(!rejected)throw new IOException("Bad address accepted.");
        Set("Duel",true);Set("Crowd",true);Capture("Formation32");
        if(SessionArgs()!=" --formation demo"||FlightArgs().Contains("--formation")||!FlightArgs(true).Contains("--style 4"))throw new IOException("Formation mode leaked into solo.");
        Set("Duel",false);Set("Host",true);Back();
        bool savedDamage=On("Breakable"),savedVoice=On("Chuck");
        bool sam=On("SamPass"),xr=On("XR");
        string model=new[]{"Classic","Redraw","HD","Photo","Seat"}.First(On);
        Set("Seat",true);Set("SamPass",false);Set("Breakable",false);Set("Chuck",false);
        if(FlightArgs().Contains("--destruction")||!FlightArgs().Contains("--no-chuck"))throw new IOException("New settings stayed on.");
        Set("Breakable",true);Set("Chuck",true);
        if(!FlightArgs().Contains("--destruction")||FlightArgs().Contains("--no-chuck")==Gravis.Ready())throw new IOException("Damage or voice option unavailable.");
        Pane("display");Capture("Damage");Back();
        if(FlightArgs().Contains("--sam-pass"))throw new IOException("SAM effects stayed on.");
        Set("SamPass",true);
        if(!FlightArgs().Contains("--sam-pass"))throw new IOException("SAM effects stayed off.");
        Set("Photo",true);
        if(FlightArgs().Contains("--sam-pass"))throw new IOException("SAM effects escaped the 3D cockpit.");
        if(FlightArgs().Contains("--destruction"))throw new IOException("Scenery damage escaped the 3D cockpit.");
        Set("Breakable",savedDamage);Set("Chuck",savedVoice);
        Set(model,true);Set("SamPass",sam);Set("XR",xr);
        bool textured=On("GroundArt");
        Set("GroundArt",false);
        if(!FlightArgs().Contains("--plain-scenery"))throw new IOException("Scenery stayed textured.");
        Set("GroundArt",true);
        if(FlightArgs().Contains("--plain-scenery"))throw new IOException("Scenery stayed flat.");
        Set("GroundArt",textured);
        bool wash=On("SunGlare");
        Set("SunGlare",false);
        if(!FlightArgs().Contains("--no-sun-glare"))throw new IOException("Glare stayed on.");
        Set("SunGlare",true);
        if(FlightArgs().Contains("--no-sun-glare"))throw new IOException("Glare stayed off.");
        Set("SunGlare",wash);
        bool dots=On("PeriodGrid"),period=On("PeriodShadows");
        Set("PeriodGrid",true);Set("PeriodShadows",true);
        if(!FlightArgs().Contains("--reference-grid")||!FlightArgs().Contains("--period-shadows"))throw new IOException("Shadow options missing.");
        Set("PeriodGrid",false);Set("PeriodShadows",false);
        if(FlightArgs().Contains("--reference-grid")||FlightArgs().Contains("--period-shadows"))throw new IOException("Shadow options stayed on.");
        Set("PeriodGrid",dots);Set("PeriodShadows",period);
        Get<Button>("Quiz").RaiseEvent(new RoutedEventArgs(Button.ClickEvent));
        bool wasGus=On("Gus"),wasNative=On("Native");
        if(Gravis.Ready()){
            Set("Gus",true);
            if(!FlightArgs().Contains("--gus-audio")||FlightArgs().Contains("--native-audio"))throw new IOException("Incorrect Gravis mode.");
            Save();Set("Retail",true);Restore();
            if(!On("Gus"))throw new IOException("Gravis mode was lost on restore.");
            Set(wasGus?"Gus":wasNative?"Native":"Retail",true);Save();
        }
        new Explorer().Open(null,Gravis.Ready()?2:0,true);
        Capture("Launcher");Pane("display");Capture("Options");Pane("sound");Capture("Sound");Back();Compare();Capture("Compare");galleryStyle=3;scene=1;LoadPhoto();Capture("Photographic");
        for(scene=0;scene<7;scene++){LoadPhoto();if(scene==1)Capture("Mustang");}
        Back();Controller();Capture("Controller");Back();
        var info=LaunchInfo("--verify 170 --shots 170 "+FlightArgs(),true);
        using(var p=Process.Start(info)){
            if(!p.WaitForExit(45000)||p.ExitCode!=0)throw new IOException("Launch check failed.");
        }
    }
    [STAThread] public static int Main(string[] args){
        bool check=args.Length==2&&args[0]=="--check";
        if(check)Library.Home=FilePath.GetFullPath(args[1]);
        try{
            bool first;
            using(var guard=new Mutex(true,check?null:@"Local\AirCombatFlightDeckV1",out first)){
                if(!first){Alert("Air Combat is already open. Switch back to it with Alt + Tab.");return 0;}
                var app=new Application();var deck=new Deck{checking=check};deck.Initialise();
                if(check){deck.Check();return 0;}
                return app.Run(deck.window);
            }
        }catch(Exception ex){
            if(check)Console.Error.WriteLine(ex.ToString());else Alert(ex.Message);
            return 1;
        }
    }
}
