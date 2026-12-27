// Air Combat - Flight Deck. Offline install and removal for this account.
// BuildSetup.ps1 compiles the launcher installer, removal helper and sandbox
// check from this file. Only the installer carries the portable ZIP.
using System;
using System.IO;
using System.IO.Compression;
using System.Collections.Generic;
using System.Diagnostics;
using System.Linq;
using System.Reflection;
using System.Security.Cryptography;
using System.Threading.Tasks;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Markup;
using Microsoft.Win32;

[assembly:System.Runtime.Versioning.TargetFramework(".NETFramework,Version=v4.8")]
[assembly:AssemblyProduct("Air Combat - Flight Deck")]
[assembly:AssemblyTitle("Flight Deck Setup")]

internal static class Package {
    internal const string Product="Air Combat - Flight Deck";
    internal const string Launcher="Flight Deck.exe", Helper="Uninstall Flight Deck.exe";
    internal static readonly string Version=Assembly.GetExecutingAssembly().GetName().Version.ToString(3);
#if TEST
    // The sandbox has no reference to real Windows user paths or HKCU.
    internal static readonly string Home=Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"Sandbox");
    internal static readonly string Start=Path.Combine(Home,"Start Menu"), Desktop=Path.Combine(Home,"Desktop");
    internal static readonly string Record=Path.Combine(Home,"Registration.txt");
    internal static bool Fault;
#else
    internal static readonly string Home=Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData);
    internal static readonly string Start=Environment.GetFolderPath(Environment.SpecialFolder.Programs);
    internal static readonly string Desktop=Environment.GetFolderPath(Environment.SpecialFolder.DesktopDirectory);
    const string Entry=@"Software\Microsoft\Windows\CurrentVersion\Uninstall\AirCombatFlightDeck";
#endif
    internal static readonly string Root=Path.Combine(Home,"Programs",Product);
    internal static readonly string Exe=Path.Combine(Root,Launcher), RemoveExe=Path.Combine(Root,Helper);
    static Stream Resource(string name) { return Assembly.GetExecutingAssembly().GetManifestResourceStream(name); }
    internal static void Require(bool ok,string message) { if(!ok)throw new IOException(message); }
    internal static string Digest(Stream input) {
        using(var sha=SHA256.Create())return BitConverter.ToString(sha.ComputeHash(input)).Replace("-","");
    }
    static Dictionary<string,string> Inventory() {
        var files=new Dictionary<string,string>(StringComparer.OrdinalIgnoreCase);
        using(var r=new StreamReader(Resource("files"))) {
            string row;
            while((row=r.ReadLine())!=null)files.Add(row.Substring(65),row.Substring(0,64));
        }
        Require(files.ContainsKey(Launcher),"The launcher is missing from the package.");
        return files;
    }
    static void Regular(string path) {
        if(Directory.Exists(path)||File.Exists(path))
            Require((File.GetAttributes(path)&FileAttributes.ReparsePoint)==0,"A link was found at "+path+". Select a regular folder.");
    }
    internal static string Inside(string folder,string relative) {
        Require(!Path.IsPathRooted(relative)&&relative.IndexOf(':')<0,"Invalid package path.");
        string path=Path.GetFullPath(Path.Combine(folder,relative));
        Require(path.StartsWith(folder+"\\",StringComparison.OrdinalIgnoreCase),"Invalid package path.");
        for(string p=path;p!=folder;p=Path.GetDirectoryName(p))Regular(p);
        return path;
    }
    internal static bool Installed {get{return File.Exists(Exe)&&File.Exists(RemoveExe);}}
    static void Closed() {
        Regular(Root);
        Regular(Exe);
        Regular(RemoveExe);
        if(!File.Exists(Exe))return;
        try {using(File.Open(Exe,FileMode.Open,FileAccess.ReadWrite,FileShare.None)){}}
        catch(IOException){throw new IOException("Close Flight Deck and finish your flight before you try again.");}
    }
    internal static string Link(string where) { return Path.Combine(where,Product+".lnk"); }
    static bool Shortcut(string where,bool create) {
        if(String.IsNullOrEmpty(where))return false;
        string path=Link(where);
        Regular(path);
        if(!File.Exists(path)&&!create)return false;
        if(create)Directory.CreateDirectory(where);
        dynamic shell=Activator.CreateInstance(Type.GetTypeFromProgID("WScript.Shell"));
        dynamic link=shell.CreateShortcut(path);
        if(File.Exists(path))return String.Equals((string)link.TargetPath,Exe,StringComparison.OrdinalIgnoreCase);
        link.TargetPath=Exe;
        link.WorkingDirectory=Root;
        link.Description=Product;
        link.IconLocation=Exe+",0";
        link.Save();
        return true;
    }
    static void DropShortcut(string where) { if(Shortcut(where,false))File.Delete(Link(where)); }
    static void Unregister() {
#if TEST
        File.Delete(Record);
#else
        using(var key=Registry.CurrentUser.OpenSubKey(Entry)) {
            if(key==null||!String.Equals(key.GetValue("InstallLocation") as string,Root,StringComparison.OrdinalIgnoreCase))return;
        }
        Registry.CurrentUser.DeleteSubKey(Entry,false);
#endif
    }
    // Never enumerate a user data folder. Even in the program directory only
    // remove files still matching the hashes embedded in this release.
    internal static void Remove() {
        Closed();
        var dirs=new HashSet<string>();
        foreach(var entry in Inventory()) {
            string path=Inside(Root,entry.Key);
            if(File.Exists(path)) {
                using(var input=File.OpenRead(path))if(Digest(input)!=entry.Value)continue;
                File.Delete(path);
            }
            for(string dir=Path.GetDirectoryName(path);dir!=Root;dir=Path.GetDirectoryName(dir))dirs.Add(dir);
        }
        foreach(string dir in dirs.OrderByDescending(p=>p.Length))
            if(Directory.Exists(dir)&&!Directory.EnumerateFileSystemEntries(dir).Any())Directory.Delete(dir);
        DropShortcut(Start);
        DropShortcut(Desktop);
        Unregister();
#if TEST
        File.Delete(RemoveExe);
#else
        // The running helper is locked. Move that single EXE out of Programs.
        // The local application data folder and Programs are on the same volume.
        string temp=Path.Combine(Home,"Temp");
        Directory.CreateDirectory(temp);
        File.Move(RemoveExe,Path.Combine(temp,"Remove-AirCombat-"+Guid.NewGuid().ToString("N")+".tmp"));
#endif
        if(!Directory.EnumerateFileSystemEntries(Root).Any())Directory.Delete(Root);
    }
#if !REMOVE
    static void Register(bool desktop) {
        var additions=new List<string>();
        try {
            foreach(string where in desktop ? new[]{Start,Desktop} : new[]{Start}) {
                bool fresh=!File.Exists(Link(where));
                Require(Shortcut(where,true),"There’s already a shortcut to another copy at "+Link(where)+". Rename it and try again.");
                if(fresh)additions.Add(where);
            }
#if TEST
            if(Fault)throw new IOException("Simulated error while registering the installer.");
            File.WriteAllText(Record,Root);
#else
            using(var key=Registry.CurrentUser.CreateSubKey(Entry)) {
                string location=key.GetValue("InstallLocation") as string;
                Require(location==null||String.Equals(location,Root,StringComparison.OrdinalIgnoreCase),
                    "Another Flight Deck installation is already registered. Remove that copy first.");
                var before=key.GetValueNames().ToDictionary(n=>n,n=>key.GetValue(n));
                try {
                    key.SetValue("InstallLocation",Root);
                    key.SetValue("DisplayName",Product);
                    key.SetValue("DisplayIcon",Exe);
                    key.SetValue("DisplayVersion",Version);
                    key.SetValue("Publisher","Flight Deck community");
                    key.SetValue("NoModify",1);
                    key.SetValue("NoRepair",1);
                    key.SetValue("UninstallString","\""+RemoveExe+"\"");
                } catch {
                    foreach(string name in key.GetValueNames())if(!before.ContainsKey(name))key.DeleteValue(name,false);
                    foreach(var item in before)key.SetValue(item.Key,item.Value);
                    throw;
                }
            }
#endif
        } catch {
            foreach(string dir in additions)DropShortcut(dir);
            throw;
        }
    }
    internal static string Install(bool desktop,Action<int,string> progress) {
        Require(Environment.Is64BitOperatingSystem,"Air Combat needs 64-bit Windows.");
        Closed();
        bool update=Directory.Exists(Root);
        Require(!update||Installed,"There’s already a folder here. Move it somewhere safe before installing Flight Deck.");
        var files=Inventory();
        string parent=Path.GetDirectoryName(Root);
        string staging=Path.Combine(parent,".air-"+Guid.NewGuid().ToString("N"));
        string backup=update?Root+" backup "+DateTime.Now.ToString("yyyyMMdd-HHmmss-fff"):null;
        Directory.CreateDirectory(staging);
        try {
            using(var input=Resource("payload"))
            using(var zip=new ZipArchive(input,ZipArchiveMode.Read)) {
                int total=files.Count, count=0;
                foreach(var item in zip.Entries) {
                    string name=item.FullName.Replace('/','\\');
                    if(name.EndsWith("\\"))continue;
                    Require(files.ContainsKey(name),"Unexpected file in the package.");
                    string path=Inside(staging,name);
                    Directory.CreateDirectory(Path.GetDirectoryName(path));
                    using(var output=new FileStream(path,FileMode.CreateNew,FileAccess.Write))
                    using(var data=item.Open())data.CopyTo(output);
                    using(var data=File.OpenRead(path))Require(Digest(data)==files[name],"The file check failed for "+name+".");
                    files.Remove(name);
                    progress(94*(++count)/total,name);
                }
            }
            Require(files.Count==0,"The package is missing files.");
            using(var output=new FileStream(Path.Combine(staging,Helper),FileMode.CreateNew,FileAccess.Write))
            using(var input=Resource("remove"))input.CopyTo(output);
            progress(96,"Adding shortcuts");
            if(update)Directory.Move(Root,backup);
            try {
                Directory.Move(staging,Root);
                try {Register(desktop);}
                catch {Directory.Move(Root,staging);throw;}
            } catch {
                if(update&&!Directory.Exists(Root))Directory.Move(backup,Root);
                throw;
            }
            return backup;
        } finally {
            // Only this call's newly-created staging folder can be cleaned up.
            if(Directory.Exists(staging))Directory.Delete(staging,true);
        }
    }
#endif
}

#if REMOVE
internal static class Uninstall {
    [STAThread] static int Main() {
        if(!String.Equals(Assembly.GetExecutingAssembly().Location,Package.RemoveExe,StringComparison.OrdinalIgnoreCase))return 1;
        if(MessageBox.Show("Remove Air Combat – Flight Deck from this account?\n\nYour DOS game, settings, saved flights and any previous backups will stay on this PC.",
            "Remove Flight Deck",MessageBoxButton.OKCancel,MessageBoxImage.Question)!=MessageBoxResult.OK)return 0;
        try {
            // A direct launch from Explorer can inherit the install folder.
            Environment.CurrentDirectory=Package.Home;
            Package.Remove();
            MessageBox.Show("Flight Deck has been removed. Your game and saves are still on this PC.",Package.Product);
            return 0;
        }catch(Exception error){MessageBox.Show(error.Message,"Couldn’t remove Flight Deck",MessageBoxButton.OK,MessageBoxImage.Warning);return 1;}
    }
}
#else
internal sealed class Setup {
    const string Layout=@"<Window xmlns='http://schemas.microsoft.com/winfx/2006/xaml/presentation'
        Title='Air Combat  •  Flight Deck Setup' FontFamily='Segoe UI' Background='#0A1726' Foreground='#F2F6FA'
        WindowStartupLocation='CenterScreen' ResizeMode='CanMinimize' SizeToContent='WidthAndHeight'>
      <Window.Resources>
        <Style TargetType='TextBlock'><Setter Property='TextWrapping' Value='Wrap'/></Style>
        <Style TargetType='Button'>
          <Setter Property='Foreground' Value='#ECF4FB'/><Setter Property='Background' Value='#263D53'/>
          <Setter Property='MinWidth' Value='108'/><Setter Property='Height' Value='42'/><Setter Property='FontSize' Value='15'/>
          <Setter Property='Template'><Setter.Value><ControlTemplate TargetType='Button'>
            <Border Name='Shape' Background='{TemplateBinding Background}' CornerRadius='4' BorderBrush='Transparent' BorderThickness='2' Padding='11,2'>
              <ContentPresenter HorizontalAlignment='Center' VerticalAlignment='Center' RecognizesAccessKey='True'/>
            </Border>
            <ControlTemplate.Triggers>
              <Trigger Property='IsKeyboardFocused' Value='True'><Setter TargetName='Shape' Property='BorderBrush' Value='#FFFFFF'/></Trigger>
              <Trigger Property='IsMouseOver' Value='True'><Setter TargetName='Shape' Property='BorderBrush' Value='#FFFFFF'/></Trigger>
              <Trigger Property='IsPressed' Value='True'><Setter TargetName='Shape' Property='Opacity' Value='0.75'/></Trigger>
              <Trigger Property='IsEnabled' Value='False'><Setter TargetName='Shape' Property='Opacity' Value='0.5'/></Trigger>
            </ControlTemplate.Triggers>
          </ControlTemplate></Setter.Value></Setter>
        </Style>
      </Window.Resources>
      <Viewbox Name='Scale'>
        <Grid Width='884' Height='464'>
          <Grid.ColumnDefinitions><ColumnDefinition Width='327'/><ColumnDefinition Width='*'/></Grid.ColumnDefinitions>
          <Border Background='#0D2235' BorderThickness='0,0,1,0' BorderBrush='#334D61'>
            <Grid Margin='28,27,28,25'>
              <StackPanel>
                <TextBlock FontFamily='Consolas' FontSize='15' Foreground='#83DCD6' Text='FLIGHT DECK   /   WINDOWS'/>
                <TextBlock FontSize='35' FontWeight='Bold' Foreground='#FFC35C' Text='Air Combat' Margin='0,5,0,1'/>
                <TextBlock Name='Version' FontSize='14' Foreground='#A4BACA'/>
              </StackPanel>
              <Canvas VerticalAlignment='Center' HorizontalAlignment='Center' Width='266' Height='200' Margin='0,8,0,0'>
                <Path Stroke='#26495F' StrokeThickness='1' Data='M2 100 H264 M133 0 V200 M40 52 H226 M40 148 H226 M86 10 V190 M180 10 V190'/>
                <Ellipse Canvas.Left='41' Canvas.Top='8' Width='184' Height='184' Stroke='#387182' StrokeDashArray='5 4'/>
                <Ellipse Canvas.Left='69' Canvas.Top='36' Width='128' Height='128' Stroke='#2A596D'/>
                <Path Stroke='#7DDBD5' StrokeThickness='1.5' Data='M7 100 H33 M233 100 H259 M133 0 V12 M133 188 V200'/>
                <Canvas Width='266' Height='200' RenderTransformOrigin='0.5,0.5'>
                  <Canvas.RenderTransform><RotateTransform Angle='29'/></Canvas.RenderTransform>
                  <Path Fill='#9DDCD9' Stroke='#B1E9E5' StrokeThickness='1' StrokeLineJoin='Round'
                    Data='M133 10 Q142 15 144 46 L145 64 L224 119 L224 129 L145 102 L141 152 L167 174 L167 183 L139 174 L133 188 L127 174 L99 183 L99 174 L125 152 L121 102 L42 129 L42 119 L121 64 L122 46 Q124 15 133 10 Z'/>
                  <Path Fill='#5EAFB7' Data='M133 10 Q142 15 144 46 L145 64 L224 119 L224 129 L145 102 L141 152 L167 174 L167 183 L139 174 L133 188 Z'/>
                  <Path Fill='#12364B' Data='M133 33 Q144 45 137 66 L129 66 Q122 45 133 33 Z M130 104 L136 104 L133 165 Z'/>
                  <Path Stroke='#E8BB63' StrokeThickness='4' Data='M60 108 L61 122 M206 108 L205 122'/>
                </Canvas>
              </Canvas>
              <StackPanel VerticalAlignment='Bottom'>
                <TextBlock Name='State' FontFamily='Consolas' Foreground='#FFC35C' FontSize='14' Margin='0,0,0,10'/>
                <ProgressBar Name='Progress' Height='5' BorderThickness='0' Background='#2B465A' Foreground='#81DAD1'/>
                <TextBlock Name='Current' FontSize='13' FontFamily='Consolas' Foreground='#B0C6D7' Height='33' TextTrimming='CharacterEllipsis' Margin='0,10,0,0'/>
              </StackPanel>
            </Grid>
          </Border>
          <Grid Grid.Column='1' Margin='32,29,32,26'>
            <StackPanel>
              <TextBlock Name='Step' Foreground='#FFC35C' FontFamily='Consolas' FontSize='14'/>
              <TextBlock Name='Title' FontSize='29' FontWeight='SemiBold' Margin='0,7,0,9'/>
              <TextBlock Name='Lead' Foreground='#DDE7EF' FontSize='16' LineHeight='23' MaxHeight='70' TextTrimming='CharacterEllipsis'/>
              <Border Padding='14,11' Background='#102539' BorderThickness='1' BorderBrush='#314C61' CornerRadius='4' Margin='0,17,0,17'>
                <StackPanel>
                  <TextBlock Text='INSTALL FOLDER   /   THIS ACCOUNT' FontFamily='Consolas' FontSize='13' Foreground='#83DCD6'/>
                  <TextBlock Name='Folder' FontFamily='Consolas' FontSize='14' Margin='0,7,0,0' MaxHeight='51' TextTrimming='CharacterEllipsis'/>
                </StackPanel>
              </Border>
              <CheckBox Name='Desktop' FontSize='16' Foreground='White' Content='Add a _desktop shortcut' VerticalContentAlignment='Center' Margin='0,0,0,14'/>
              <TextBlock Name='Note' FontSize='15' Foreground='#B2C5D6' LineHeight='21' MaxHeight='63' TextTrimming='CharacterEllipsis'/>
            </StackPanel>
            <StackPanel VerticalAlignment='Bottom' Orientation='Horizontal' HorizontalAlignment='Right'>
              <Button Content='_Cancel' Name='Cancel' IsCancel='True' Margin='0,0,10,0'/>
              <Button Name='Next' Background='#FFC35C' Foreground='#102030' FontWeight='SemiBold' MinWidth='132' IsDefault='True'/>
            </StackPanel>
          </Grid>
        </Grid>
      </Viewbox>
    </Window>";
    readonly Window window;
    readonly Button next,cancel;
    readonly CheckBox desktop;
    readonly ProgressBar bar;
    bool busy,done;
    T Get<T>(string name) where T:class { return (T)window.FindName(name); }
    void Text(string name,string value) {
        var block=Get<TextBlock>(name);
        block.Text=value;
        block.ToolTip=value;
    }
    Setup() {
        window=(Window)XamlReader.Parse(Layout);
        Get<Viewbox>("Scale").Width=884*Math.Min(1,Math.Min((SystemParameters.WorkArea.Width-35)/884,(SystemParameters.WorkArea.Height-72)/464));
        next=Get<Button>("Next");
        cancel=Get<Button>("Cancel");
        desktop=Get<CheckBox>("Desktop");
        bar=Get<ProgressBar>("Progress");
        bool update=Package.Installed;
        Text("Version","Windows setup    /    v"+Package.Version);
        Text("Step","01    /    SETUP");
        Text("Title",update?"Update Flight Deck":"Install Flight Deck");
        Text("Lead","Setup adds Flight Deck to your Start menu. When you first open it, you’ll need your own copy of Chuck Yeager’s Air Combat.");
        Text("Folder",Package.Root);
        Text("State","READY");
        Text("Current","Offline setup for this account");
        Text("Note",update?"Setup keeps a backup of the previous installation. Your game and saved flights stay where they are.":"You won’t need administrator access. Your game files and saves stay separate from the launcher.");
        next.Content=update?"_Update":"_Install";
        next.Click+=Clicked;
        cancel.Click+=(s,e)=>window.Close();
        window.Closing+=(s,e)=>e.Cancel=busy;
    }
    async void Clicked(object sender,RoutedEventArgs args) {
        if(done) {
            try {
                if(desktop.IsChecked==true)Process.Start(new ProcessStartInfo(Package.Exe){WorkingDirectory=Package.Root});
                window.Close();
            }catch(Exception error){MessageBox.Show(window,error.Message,Package.Product);}
            return;
        }
        bool add=desktop.IsChecked==true;
        busy=true;
        desktop.Visibility=Visibility.Hidden;
        next.IsEnabled=cancel.IsEnabled=false;
        Text("Step","02    /    INSTALLATION");
        Text("Title","Installing Flight Deck");
        Text("Lead","Setup checks each file before moving the launcher into place.");
        Text("State","CHECKING FILES");
        Text("Note","Please keep this window open until setup finishes.");
        try {
            int last=-1;
            string backup=await Task.Run(()=>Package.Install(add,(percent,path)=>{
                if(percent==last)return;
                last=percent;
                window.Dispatcher.Invoke(new Action(()=>{bar.Value=percent;Text("Current",path);}));
            }));
            done=true;
            bar.Value=100;
            Text("Step","03    /    COMPLETE");
            Text("Title","Flight Deck is installed");
            Text("State","INSTALLED");
            Text("Current","Start menu shortcut added");
            Text("Lead","Open Flight Deck to select your copy of the game and check your controls.");
            Text("Note",backup==null?"You can remove Flight Deck later from Installed apps in Windows Settings.":"The previous version is in "+backup);
            cancel.Visibility=Visibility.Collapsed;
            desktop.Content="_Open Flight Deck";
            desktop.IsChecked=true;
            next.Content="_Finish";
        }catch(Exception error) {
            Text("Step","02    /    SETUP");
            Text("Title","Setup couldn’t finish");
            Text("Lead",error.Message);
            Text("State","STOPPED");
            Text("Current","Check the message and try again.");
            Text("Note","Your game and saved flights are untouched.");
            next.Content="_Retry";
            MessageBox.Show(window,error.Message,Package.Product,MessageBoxButton.OK,MessageBoxImage.Warning);
        }finally{
            busy=false;
            desktop.Visibility=Visibility.Visible;
            next.IsEnabled=cancel.IsEnabled=true;
        }
    }
#if TEST
    static void ExpectFailure(Action step) {
        try { step(); }catch(IOException){return;}
        throw new Exception("An operation succeeded when it should have failed.");
    }
    [STAThread] static int Main() {
        try {
            var ui=new Setup();
            ui.window.Measure(new Size(1024,768));
            ui.window.Arrange(new Rect(ui.window.DesiredSize));
            ui.window.Close();
            Action<int,string> tick=(n,s)=>{};
            string home=Path.Combine(Package.Home,Package.Product);
            Directory.CreateDirectory(home);
            string save=Path.Combine(home,"pilot.sav");
            File.WriteAllText(save,"original");
            ExpectFailure(()=>Package.Inside(Package.Root,@"..\outside.txt"));
            Directory.CreateDirectory(Package.Root);
            ExpectFailure(()=>Package.Install(false,tick));
            Directory.Delete(Package.Root);
            Package.Fault=true;
            ExpectFailure(()=>Package.Install(true,tick));
            Package.Require(!Directory.Exists(Package.Root)&&!File.Exists(Package.Link(Package.Start))&&!File.Exists(Package.Link(Package.Desktop)),"Fresh install rollback failed.");
            Package.Fault=false;
            Package.Install(false,tick);
            Package.Require(Package.Installed&&File.Exists(Package.Link(Package.Start))&&!File.Exists(Package.Link(Package.Desktop)),"Shortcut selection failed.");
            string extra=Path.Combine(Package.Root,"notes.txt");
            File.WriteAllText(extra,"notes");
            Package.Fault=true;
            ExpectFailure(()=>Package.Install(true,tick));
            Package.Require(File.ReadAllText(extra)=="notes"&&Package.Installed&&!File.Exists(Package.Link(Package.Desktop)),"Update rollback failed.");
            Package.Fault=false;
            string backup=Package.Install(true,tick);
            Package.Require(File.Exists(Package.Link(Package.Desktop))&&File.ReadAllText(Path.Combine(backup,"notes.txt"))=="notes","Update backup failed.");
            Package.Remove();
            Package.Require(!Directory.Exists(Package.Root)&&!File.Exists(Package.Link(Package.Start))&&!File.Exists(Package.Link(Package.Desktop))&&!File.Exists(Package.Record),"Removal incomplete.");
            Package.Install(false,tick);
            File.WriteAllText(extra,"keep me");
            File.AppendAllText(Package.Exe,"edited");
            Package.Remove();
            Package.Require(File.ReadAllText(extra)=="keep me"&&File.Exists(Package.Exe)&&File.ReadAllText(save)=="original","Removal lost user files.");
            Console.WriteLine("PASS WPF, staging, path checks, shortcuts, install, rollback, update, backup, uninstall, saved and edited files.");
            return 0;
        }catch(Exception e){Console.Error.WriteLine(e.ToString());return 1;}
    }
#else
    [STAThread] static int Main() {
        try {
            var app=new Application();
            var setup=new Setup();
            return app.Run(setup.window);
        }catch(Exception e){MessageBox.Show(e.Message,"Flight Deck Setup",MessageBoxButton.OK,MessageBoxImage.Warning);return 1;}
    }
#endif
}
#endif
