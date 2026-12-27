// Air Combat - Flight Deck. GPL-2.0-or-later.
using System;
using System.IO;
using System.IO.Compression;
using System.Collections.Generic;
using System.Linq;
using System.Reflection;
using System.Security.Cryptography;

internal static class Library {
    public const string Product = "Air Combat - Flight Deck";
    public static readonly string App = AppDomain.CurrentDomain.BaseDirectory;
    public static string Home = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), Product);
    public static string Game {get{return Path.Combine(Home,"Game");}}
    public static readonly string Downloads = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.UserProfile),"Downloads","Chuck-Yeagers-Air-Combat_DOS_EN.zip");
    public static Stream Resource(string name){return Assembly.GetExecutingAssembly().GetManifestResourceStream(name);}
    static IEnumerable<string[]> Inventory(){
        using(var r=new StreamReader(Resource("Disks.txt"))){
            string line;
            while((line=r.ReadLine())!=null)yield return line.Split(' ');
        }
    }
    static byte[] Read(Stream stream,string[] item){
        using(stream){
            var content=new byte[int.Parse(item[1])];
            int n=0,k;
            while(n<content.Length&&(k=stream.Read(content,n,content.Length-n))>0)n+=k;
            using(var sha=SHA256.Create()){
                if(n==content.Length&&stream.ReadByte()==-1&&String.Equals(BitConverter.ToString(sha.ComputeHash(content)).Replace("-",""),item[2],StringComparison.OrdinalIgnoreCase))return content;
            }
        }
        throw new InvalidDataException("This edition of "+item[0]+" differs from the tested DOS release. Please choose the original Air Combat ZIP or its extracted YEAGER.EXE.");
    }
    public static bool Ready(){
        try {
            foreach(var item in Inventory())Read(File.OpenRead(Path.Combine(Game,item[0])),item);
            return true;
        } catch(IOException){return false;}catch(InvalidDataException){return false;}catch(UnauthorizedAccessException){return false;}
    }
    public static void Import(string path){
        // Only the DOS program and six original libraries can be imported.
        // Leave launch scripts, third-party programs and the old settings alone.
        var contents=new Dictionary<string,byte[]>();
        if(Directory.Exists(path)||String.Equals(Path.GetFileName(path),"yeager.exe",StringComparison.OrdinalIgnoreCase)){
            var folder=Directory.Exists(path)?path:Path.GetDirectoryName(path);
            foreach(var item in Inventory())contents.Add(item[0],Read(File.OpenRead(Path.Combine(folder,item[0])),item));
        }else{
            using(var z=ZipFile.OpenRead(path)){
                foreach(var item in Inventory()){
                    var e=z.Entries.FirstOrDefault(t=>String.Equals(t.Name,item[0],StringComparison.OrdinalIgnoreCase)&&t.Length==int.Parse(item[1]));
                    if(e==null)throw new InvalidDataException("Couldn’t find the expected "+item[0]+" in this archive. Choose the DOS ZIP with all six libraries.");
                    contents.Add(item[0],Read(e.Open(),item));
                }
            }
        }
        Directory.CreateDirectory(Game);
        string backup=Path.Combine(Home,"Previous "+DateTime.Now.ToString("yyyyMMdd-HHmmss-fff"));
        foreach(var entry in contents){
            string dest=Path.Combine(Game,entry.Key);
            if(File.Exists(dest)){
                if(new FileInfo(dest).Length==entry.Value.Length&&File.ReadAllBytes(dest).SequenceEqual(entry.Value))continue;
                Directory.CreateDirectory(backup);
                File.Copy(dest,Path.Combine(backup,entry.Key));
            }
            File.WriteAllBytes(dest,entry.Value);
        }
        if(!Ready())throw new IOException("The copied files could not be verified.");
    }
    public static void Prepare(string input){
        if(input!="keyboard"&&input!="joystick"&&input!="mouse")throw new ArgumentException();
        if(!Ready())throw new IOException("Choose your original game files before flying.");
        Directory.CreateDirectory(Path.Combine(Game,"soundfonts"));
        File.WriteAllLines(Path.Combine(Game,"AIR.conf"),new[]{
          "[dosbox]","memsize=16","machine=svga_s3","[cpu]","core=normal","cycles=fixed 12000",
          "[sblaster]","irq=5","[midi]","mididevice=none","[joystick]","joysticktype="+(input=="joystick"?"2axis":"none"),"timed=false",
          "[autoexec]","@echo off","mount c .","c:","yeager vga blaster high large "+input,"exit"
        },System.Text.Encoding.ASCII);
    }
}
