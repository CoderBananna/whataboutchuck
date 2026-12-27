// Air Combat • Flight Deck. GPL-2.0-or-later.
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Text;
using System.Threading.Tasks;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Data;
using System.Windows.Input;
using System.Windows.Markup;
using System.Windows.Media;
using System.Windows.Media.Imaging;
using System.Windows.Threading;

internal sealed class Explorer {
    sealed class Entry {
        public string Name {get;set;}
        public string Group {get;set;}
        public string key,info,trigger;
        public int views,mask;
    }
    readonly string[] banks={"retail","native","gus"};
    readonly string[] names={"Original DOS","Flight Deck","Gravis UltraSound"};
    readonly string[] levels={"Original","High resolution","Textured"};
    readonly List<Entry> art=new List<Entry>(),sounds=new List<Entry>();
    readonly string folder="Preview_"+Guid.NewGuid().ToString("N");
    string root {get{return Path.Combine(Library.Game,folder);}}
    readonly MediaPlayer player=new MediaPlayer();
    readonly DispatcherTimer timer=new DispatcherTimer{Interval=TimeSpan.FromMilliseconds(40)};
    readonly DispatcherTimer debounce=new DispatcherTimer{Interval=TimeSpan.FromMilliseconds(180)};
    readonly Dictionary<string,string> cache=new Dictionary<string,string>();
    readonly List<Task> jobs=new List<Task>();
    Window w;
    ListBox items;
    Entry entry;
    bool audio,loop,burn,playing,testing,closed,changing,loaded,resume,hasGus;
    int angle,bank,layer=2,level,serial,generation;
    double seconds;
    T Get<T>(string id) where T:class{return (T)w.FindName(id);}
    void Text(string id,string value){Get<TextBlock>(id).Text=value;}
    void Show(string id,bool yes){Get<UIElement>(id).Visibility=yes?Visibility.Visible:Visibility.Collapsed;}
    void Bind(string id,Action a){Get<Button>(id).Click+=delegate{a();};}
    void Mark(string id,bool selected){
        var b=Get<Button>(id);
        b.Background=new SolidColorBrush(selected?Color.FromRgb(255,190,96):Color.FromRgb(22,43,61));
        b.Foreground=new SolidColorBrush(selected?Color.FromRgb(16,35,52):Color.FromRgb(223,236,245));
    }
    void Notice(string t){Show("Notice",t!=null);Text("Message",t??"");}
    static string Run(bool graphic,string args){
        var exe=Path.Combine(Library.App,"Engine",graphic?"Catalog.exe":"Sortie.exe");
        var info=new ProcessStartInfo(exe,args){CreateNoWindow=true,UseShellExecute=false,WorkingDirectory=Library.Game,RedirectStandardOutput=true,StandardOutputEncoding=Encoding.UTF8};
        using(var p=Process.Start(info)){
            var output=p.StandardOutput.ReadToEndAsync();
            if(!p.WaitForExit(90000)){p.Kill();p.WaitForExit();throw new IOException("The preview timed out.");}
            if(p.ExitCode!=0)throw new IOException("This preview could not be read. Check your game files and sound bank.");
            return output.Result;
        }
    }
    void Read(bool graphic){
        string data=Run(graphic,graphic?"--list":"--audio-list");
        foreach(string line in data.Split('\n')){
            var cells=line.TrimEnd('\r').Split('\t');
            if(cells.Length<6||!System.Text.RegularExpressions.Regex.IsMatch(cells[0],@"^[A-Za-z0-9_.-]+$"))continue;
            var e=new Entry{key=cells[0],Group=cells[1].ToUpperInvariant(),Name=cells[2],info=cells[3],trigger=cells[5]};
            if(graphic){
                e.views=int.Parse(cells[4]);e.mask=(1<<int.Parse(cells[5]))-1;
                art.Add(e);
            }else{
                for(int i=0;i<3;i++)if(cells[4].Split(',').Contains(banks[i]))e.mask|=1<<i;
                if(!hasGus)e.mask&=3;
                if(e.mask!=0)sounds.Add(e);
            }
        }
    }
    void Tab(bool sound){
        audio=sound;
        Mark("Audio",audio);Mark("Visuals",!audio);
        Text("Keys",audio?"Space   Play or pause      /      Click the waveform to seek      /      Esc   Back":"←  →   Rotate      /      1  2  3   Change detail      /      Esc   Back");
        changing=true;Get<TextBox>("Search").Clear();changing=false;Filter();
    }
    void Filter(){
        if(changing)return;
        string q=Get<TextBox>("Search").Text.Trim();
        Show("Hint",q=="");
        var matches=(audio?sounds:art).Where(e=>(e.Name+" "+e.key+" "+e.Group+" "+e.info+" "+e.trigger).IndexOf(q,StringComparison.OrdinalIgnoreCase)>=0).ToList();
        var view=CollectionViewSource.GetDefaultView(matches);
        view.GroupDescriptions.Add(new PropertyGroupDescription("Group"));
        changing=true;items.ItemsSource=view;changing=false;
        Text("Count",matches.Count+(audio?"   AUDIO CLIPS":"   VISUAL ASSETS"));
        if(matches.Count>0){items.SelectedIndex=0;items.ScrollIntoView(items.SelectedItem);}
        else Select(null);
    }
    void Select(Entry e){
        entry=e;angle=0;resume=false;burn=false;Mark("Burn",false);
        if(e==null){Cancel();Notice("No matches. Try another search.");Show("Levels",false);Text("Name","");Text("Info","");return;}
        Show("Levels",true);Text("Name",e.Name);Text("Info",e.info);
        Show("Studio",audio);Show("Picture",!audio);Show("Angles",!audio&&e.views>1);
        int pref=audio?bank:layer;
        level=(e.mask&(1<<pref))!=0?pref:(e.mask&4)!=0?2:(e.mask&1)!=0?0:1;
        for(int i=0;i<3;i++){
            var b=Get<Button>("L"+i);
            b.Content=(audio?names:levels)[i];
            b.IsEnabled=(e.mask&(1<<i))!=0;
            b.ToolTip=b.IsEnabled?null:audio&&i==2&&!hasGus?"Import the Gravis disks in Display and sound › Sound bank.":"No matching version in this collection.";
        }
        Text("Trigger",e.trigger+((e.key=="mig17"||e.key=="f105")?". Afterburner is a preview using the shared jet sound.":""));
        Text("FileId",e.key);
        Show("Power",e.Group=="ENGINES");
        Get<Button>("Burn").IsEnabled=new[]{"f4","mig21","mig17","f105"}.Contains(e.key);
        Load();
    }
    void Change(int i){
        if(entry==null||(entry.mask&(1<<i))==0||level==i)return;
        if(audio)bank=i;else layer=i;
        level=i;resume|=playing;Load();
    }
    void Rotate(int n){
        if(audio||entry==null||entry.views<2)return;
        angle=(angle+n+entry.views)%entry.views;Load();
    }
    void Cancel(){
        generation++;debounce.Stop();timer.Stop();player.Close();playing=loaded=false;
        Get<Button>("Play").Content="▶   Play";Get<Image>("Picture").Source=null;
    }
    void Load(){
        Cancel();
        if(entry==null||closed)return;
        int rev=generation;
        for(int i=0;i<3;i++)Mark("L"+i,i==level);
        Text("Angle","VIEW   "+(angle+1)+" / "+entry.views);
        int power=entry.Group=="ENGINES"?(int)Get<Slider>("Throttle").Value:0;
        Text("Setting","THROTTLE   "+power+"%");
        bool graphic=!audio;
        string id=entry.key,code=graphic?"image/"+id+"/"+angle:banks[level]+"/"+id+"/"+power+"/"+burn;
        string result;
        if(cache.TryGetValue(code,out result)){Display(result);return;}
        var path=folder+"/"+(++serial).ToString("D5");
        var args=graphic?"--render "+id+" "+angle+" "+path:"--preview "+banks[level]+" "+id+" "+power+" "+(burn?1:0)+" "+path+".wav";
        if(graphic)Directory.CreateDirectory(Path.Combine(Library.Game,path));else path+=".wav";
        result=Path.Combine(Library.Game,path);
        Notice(audio?(id=="title"&&level==0?"Playing the DOS title into a preview file. Allow a few seconds…":"Preparing audio…"):"Rendering view…");
        if(testing){Run(graphic,args);cache[code]=result;Display(result);return;}
        var work=Task.Run(()=>Run(graphic,args));
        jobs.RemoveAll(t=>t.IsCompleted);jobs.Add(work);
        work.ContinueWith(t=>w.Dispatcher.BeginInvoke(new Action(delegate{
            if(closed)return;
            if(!t.IsFaulted){
                cache[code]=result;
                // Bound the scratch area even after rotating the whole fleet.
                if(cache.Count>32){
                    string first=cache.Keys.First(k=>k!=code);
                    string old=cache[first];cache.Remove(first);
                    try{if(Directory.Exists(old))Directory.Delete(old,true);else File.Delete(old);}
                    catch(IOException){}catch(UnauthorizedAccessException){}
                }
            }else{var ignored=t.Exception;}
            if(rev!=generation)return;
            if(t.IsFaulted){Notice(t.Exception.GetBaseException().Message);resume=false;}
            else Display(result);
        })));
    }
    void Display(string path){
        try{
            if(!audio){
                using(var f=File.OpenRead(Path.Combine(path,new[]{"original","enhanced","textured"}[level]+".bmp"))){
                    var pic=Get<Image>("Picture");
                    RenderOptions.SetBitmapScalingMode(pic,level==0?BitmapScalingMode.NearestNeighbor:BitmapScalingMode.HighQuality);
                    pic.Source=BitmapFrame.Create(f,BitmapCreateOptions.None,BitmapCacheOption.OnLoad);
                }
            }else{
                Waveform(path);
                if(!testing)player.Open(new Uri(path));
            }
            Notice(null);loaded=true;if(resume)Play();resume=false;
        }catch(Exception e){if(testing)throw;Notice(e.Message);}
    }
    // Read sample peaks, not a decorative or simulated waveform.
    void Waveform(string file){
        byte[] b=File.ReadAllBytes(file);
        int pos=12,rate=0,bits=0,align=0,size=0;
        while(pos+8<=b.Length){
            int n=BitConverter.ToInt32(b,pos+4);
            if(n<0||n>b.Length-pos-8)throw new InvalidDataException("Invalid audio block.");
            string id=Encoding.ASCII.GetString(b,pos,4);pos+=8;
            if(id=="data"){size=n;break;}
            if(id=="fmt "&&n>=16){rate=BitConverter.ToInt32(b,pos+4);align=BitConverter.ToInt16(b,pos+12);bits=BitConverter.ToInt16(b,pos+14);}
            pos+=n+(n&1);
        }
        if(rate<=0||align<=0||size<align||(bits!=16&&bits!=8))throw new InvalidDataException("Invalid PCM preview.");
        seconds=(double)size/(rate*align);
        Text("Format",rate.ToString("N0")+" Hz     /     "+bits+" bit     /     "+(align*8/bits==1?"Mono":"Stereo"));
        var g=new StreamGeometry();const int bars=210;
        double[] peaks=new double[bars];int step=bits/8;
        for(int i=0;i<size-step+1;i+=step){
            int k=(int)((long)i*bars/size);
            peaks[k]=Math.Max(peaks[k],Math.Abs(step==2?BitConverter.ToInt16(b,pos+i)/32768.0:(b[pos+i]-128)/128.0));
        }
        double gain=45/Math.Max(.02,peaks.Max());
        using(var c=g.Open()){
            for(int i=0;i<bars;i++){
                double x=i*3,h=Math.Max(1,peaks[i]*gain);
                c.BeginFigure(new Point(x,47-h),true,true);
                c.LineTo(new Point(x+2,47-h),false,false);c.LineTo(new Point(x+2,47+h),false,false);c.LineTo(new Point(x,47+h),false,false);
            }
        }
        g.Freeze();Get<System.Windows.Shapes.Path>("Wave").Data=g;Position(0);
    }
    void Position(double now){
        Text("Time",now.ToString("0.00")+"  /  "+seconds.ToString("0.00")+" s");
        Get<FrameworkElement>("Head").Margin=new Thickness(626*Math.Min(1,now/seconds),0,0,0);
    }
    void Play(){
        if(!audio||!loaded||testing)return;
        if(playing){player.Pause();timer.Stop();}else{player.Play();timer.Start();}
        playing=!playing;Get<Button>("Play").Content=playing?"Ⅱ   Pause":"▶   Play";
    }
    void Stop(){
        resume=false;
        if(!loaded)return;
        if(playing)Play();
        player.Position=TimeSpan.Zero;Position(0);
    }
    void Capture(string name){
        var grid=Get<Grid>("Board");
        grid.Measure(new Size(1120,736));grid.Arrange(new Rect(0,0,1120,736));grid.UpdateLayout();
        var bmp=new RenderTargetBitmap(1120,736,96,96,PixelFormats.Pbgra32);bmp.Render(grid);
        var enc=new PngBitmapEncoder();enc.Frames.Add(BitmapFrame.Create(bmp));
        using(var f=File.Create(Path.Combine(Library.Home,name+".png")))enc.Save(f);
    }
    public void Open(Window owner,int initial,bool check){
        testing=check;bank=initial;hasGus=Gravis.Ready();
        using(var f=Library.Resource("Explorer.xaml"))w=(Window)XamlReader.Load(f);
        if(owner!=null){w.Owner=owner;w.Width=owner.Width;w.Height=owner.Height;}
        items=Get<ListBox>("Items");
        Bind("Close",w.Close);Bind("Audio",()=>Tab(true));Bind("Visuals",()=>Tab(false));
        Bind("Prev",()=>Rotate(-1));Bind("Next",()=>Rotate(1));
        Bind("L0",()=>Change(0));Bind("L1",()=>Change(1));Bind("L2",()=>Change(2));
        items.SelectionChanged+=delegate{if(!changing)Select(items.SelectedItem as Entry);};
        Get<TextBox>("Search").TextChanged+=delegate{Filter();};
        Bind("Play",Play);Bind("Stop",Stop);Bind("Loop",delegate{loop=!loop;Mark("Loop",loop);});
        Bind("Burn",delegate{burn=!burn;Mark("Burn",burn);resume|=playing;Load();});
        Get<Slider>("Throttle").ValueChanged+=delegate{
            Text("Setting","THROTTLE   "+(int)Get<Slider>("Throttle").Value+"%");
            debounce.Stop();debounce.Start();
        };
        debounce.Tick+=delegate{debounce.Stop();resume|=playing;Load();};
        player.MediaEnded+=delegate{Stop();if(loop)Play();};
        player.MediaFailed+=delegate(object sender,ExceptionEventArgs e){if(!closed)Notice("Windows couldn’t play this preview. "+e.ErrorException.Message);};
        timer.Tick+=delegate{if(playing)Position(player.Position.TotalSeconds);};
        Get<Grid>("Scope").MouseLeftButtonDown+=delegate(object s,MouseButtonEventArgs e){
            if(!loaded)return;
            var b=(Grid)s;
            player.Position=TimeSpan.FromSeconds(seconds*e.GetPosition(b).X/b.ActualWidth);if(!playing)Play();
        };
        w.PreviewKeyDown+=delegate(object s,KeyEventArgs e){
            if(e.Key==Key.Escape){w.Close();e.Handled=true;return;}
            if(e.OriginalSource is TextBox)return;
            if(audio&&e.Key==Key.Space)Play();
            else if(!audio&&(e.Key==Key.Left||e.Key==Key.Right))Rotate(e.Key==Key.Left?-1:1);
            else if(e.Key>=Key.D1&&e.Key<=Key.D3)Change(e.Key-Key.D1);
            else return;
            e.Handled=true;
        };
        Directory.CreateDirectory(root);
        try{
            Read(true);Read(false);
            string[] order={"ENGINES","WEAPONS","EFFECTS","WARNINGS","SPEECH","MUSIC","SAMPLES","INSTRUMENTS"};
            var sorted=sounds.OrderBy(e=>Array.IndexOf(order,e.Group)).ToArray();
            sounds.Clear();sounds.AddRange(sorted);
            Tab(false);
            if(!check){w.ShowDialog();return;}
            items.SelectedItem=art.First(e=>e.key=="b29");
            Rotate(1);Change(0);Change(1);Change(2);Capture("Explorer");
            Tab(true);items.SelectedItem=sounds.First(e=>e.key=="f4");Change(0);Change(1);if(hasGus)Change(2);Capture("Engines");
            if(hasGus){
                items.SelectedItem=sounds.First(e=>e.key.ToUpperInvariant()=="WELCOME1");
                Change(0);Change(2);Capture("Voice");
                items.SelectedItem=sounds.First(e=>e.key=="title");Capture("Music");
            }
        }finally{
            closed=true;Cancel();
            string tmp=root;
            Action clean=delegate{try{Directory.Delete(tmp,true);}catch(IOException){}catch(UnauthorizedAccessException){}};
            if(jobs.All(t=>t.IsCompleted))clean();else Task.WhenAll(jobs).ContinueWith(t=>clean());
        }
    }
}
