// Air Combat - Flight Deck. GPL-2.0-or-later.
using System;
using System.Collections.Generic;
using System.IO;
using System.IO.Compression;
using System.Linq;
using System.Security.Cryptography;
using System.Text;

// Import the four 720 KiB UltraSound floppies as data. Their executable, DOS
// libraries, demos and installer never enter Game or the audio directory.
internal static class Gravis {
    public static readonly string Downloads = Path.Combine(
        Environment.GetFolderPath(Environment.SpecialFolder.UserProfile),"Downloads","pc_cyac_gus_img.zip");
    public static string Folder { get { return Path.Combine(Library.Home,"Gravis"); } }

    const int DiskBytes=737280;
    static readonly string[] Images={
        "5eb6e031a0a9acde602f767d4a35ab9009ebeebc3bc19b1b9096be4f03e0b42a",
        "7d3bf60e5c6a9eb0f651f54dc0a856a8f6ab8dfbd4ef5c791a16953d5d851db5",
        "56cbd212f77941084aecdb539816e825e156978ab9c99a590d8dae520b9062b7",
        "817518a2c7076f6208cc5db6aa1e446fa6cd403e87ea0e5191dc565a0d702f2b"
    };
    // SHA-256 of the 55 original audio files in Inventory order. Each file
    // is prefixed by its 32-bit little-endian length to preserve boundaries.
    const string BankHash="65b50dc7c187ae42561ffaae050aadf5e7ea22f78051d90d924271ed3626231f";
    static IEnumerable<string> Inventory(){
        yield return "BANK0.PAT";
        foreach(var name in new[]{"TITLE","SCREENS","WIN"}){
            yield return name+".CFG";
            yield return name+".KMS";
        }
        for(int bank=0;bank<=32;bank++){
            if(bank>1 && bank<11)continue;
            yield return "TIMB"+bank+".TIM";
            yield return "WAVE"+bank+".TIM";
        }
    }
    static string Digest(byte[] bytes){
        using(var sha=SHA256.Create())
            return BitConverter.ToString(sha.ComputeHash(bytes)).Replace("-","").ToLowerInvariant();
    }
    static byte[] Read(Stream stream,int size){
        using(stream){
            var bytes=new byte[size];
            int pos=0,n;
            while(pos<size && (n=stream.Read(bytes,pos,size-pos))>0)pos+=n;
            if(pos!=size || stream.ReadByte()!=-1)throw new InvalidDataException("Incomplete UltraSound file.");
            return bytes;
        }
    }
    static bool Valid(string folder){
        using(var data=new MemoryStream()){
            foreach(var name in Inventory()){
                var info=new FileInfo(Path.Combine(folder,name));
                if(!info.Exists || info.Length<1 || info.Length>240000)return false;
                int size=(int)info.Length;
                data.Write(BitConverter.GetBytes(size),0,4);
                data.Write(Read(info.OpenRead(),size),0,size);
            }
            return Digest(data.ToArray())==BankHash;
        }
    }
    public static bool Ready(){
        try {return Valid(Folder);}
        catch(IOException){return false;}
        catch(InvalidDataException){return false;}
        catch(UnauthorizedAccessException){return false;}
    }
    static void Extract(byte[] disk,HashSet<string> pending,string stage){
        // Only the four verified FAT12 images above can reach this reader.
        // 512-byte boot sector, two 3-sector FATs, 112 root directory slots.
        const int root=3584,data=7168,block=1024;
        for(int i=root;i<data;i+=32){
            if(disk[i]==0 || disk[i]==0xe5 || (disk[i+11]&0x18)!=0)continue;
            string name=Encoding.ASCII.GetString(disk,i,8).TrimEnd()+"."+Encoding.ASCII.GetString(disk,i+8,3).TrimEnd();
            if(!pending.Remove(name))continue;
            int remaining=BitConverter.ToInt32(disk,i+28), cluster=BitConverter.ToUInt16(disk,i+26);
            using(var target=File.Create(Path.Combine(stage,name))){
                while(remaining>0){
                    int count=Math.Min(remaining,block);
                    target.Write(disk,data+(cluster-2)*block,count);
                    remaining-=count;
                    int pair=BitConverter.ToUInt16(disk,512+cluster*3/2);
                    cluster=(pair>>(4*(cluster&1)))&0xfff;
                }
            }
        }
    }
    static IEnumerable<byte[]> Disks(string path){
        if(Directory.Exists(path) || string.Equals(Path.GetExtension(path),".img",StringComparison.OrdinalIgnoreCase)){
            string folder=Directory.Exists(path)?path:Path.GetDirectoryName(Path.GetFullPath(path));
            foreach(var file in new DirectoryInfo(folder).EnumerateFiles("*.img"))
                if(file.Length==DiskBytes)yield return Read(file.OpenRead(),DiskBytes);
        }else{
            using(var z=ZipFile.OpenRead(path))
                foreach(var e in z.Entries)
                    if(e.Name.EndsWith(".img",StringComparison.OrdinalIgnoreCase) && e.Length==DiskBytes)
                        yield return Read(e.Open(),DiskBytes);
        }
    }
    public static void Import(string path){
        string suffix=Guid.NewGuid().ToString("N");
        string stage=Path.Combine(Library.Home,"Gravis.import-"+suffix);
        string previous=Path.Combine(Library.Home,"Gravis.previous-"+suffix);
        Directory.CreateDirectory(stage);
        try {
            var pending=new HashSet<string>(Inventory());
            var missing=new HashSet<string>(Images);
            foreach(var disk in Disks(path)){
                if(missing.Remove(Digest(disk)))Extract(disk,pending,stage);
                if(missing.Count==0)break;
            }
            if(missing.Count!=0){
                string numbers=string.Join(", ",Enumerable.Range(1,4).Where(n=>missing.Contains(Images[n-1])));
                throw new InvalidDataException("Missing or unrecognised UltraSound disk(s) "+numbers+". Choose pc_cyac_gus_img.zip or the folder with all four original 720 KiB images.");
            }
            if(pending.Count!=0 || !Valid(stage))throw new InvalidDataException("Could not verify the UltraSound audio files.");
            if(Ready())return;
            if(Directory.Exists(Folder))Directory.Move(Folder,previous);
            try {Directory.Move(stage,Folder);}
            catch {
                if(Directory.Exists(previous) && !Directory.Exists(Folder))Directory.Move(previous,Folder);
                throw;
            }
        } finally {
            if(Directory.Exists(stage)){
                foreach(var name in Inventory())File.Delete(Path.Combine(stage,name));
                Directory.Delete(stage);
            }
        }
    }
}
