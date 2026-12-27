// Flight Deck, GPL-2.0-or-later. Optional companion to a DOS film.
// No changes to the game, its recorder or the bytes in a .F file.
namespace cargo {
namespace fs=std::filesystem;
struct Sample {
 uint32_t tick,actor;
 int32_t x,y,z;
 uint32_t mask;
};
using Records=std::vector<Sample>;
static Records live,review;
static bool library=false;
static unsigned lastTick=0;
static int matches=0,unknown=0,others=0;
static void record(unsigned tick,unsigned actor,const uint8_t* body,unsigned mask){
 if(live.size()>=180000)live.erase(live.begin(),live.begin()+18000);
 live.push_back({tick,actor,i32(body+6),i32(body+10),i32(body+14),mask});
}
// The recorder allocates a different handle for the player. Match the
// original flight path and descriptor as well as the simulation clock.
// With no unambiguous evidence, omit the rails and missiles entirely.
static bool find(unsigned tick,unsigned actor,const uint8_t* body,Bank* banks,bool pilot=false,unsigned* result=nullptr){
 const auto& list=library?review:live;
 auto at=std::lower_bound(list.begin(),list.end(),tick>72?tick-72:0,
                         [](const Sample& s,unsigned t){return s.tick<t;});
 unsigned mask=0;double best=1e20;bool found=false;
 for(;at!=list.end()&&at->tick<=tick+72;++at){
  if((at->actor>>16)!=(actor>>16)||bool(at->mask&0x1000)!=pilot)continue;
  double x=double(i32(body+6))-at->x,y=double(i32(body+10))-at->y,z=double(i32(body+14))-at->z;
  double dt=double(tick)-at->tick;
  double dist=(x*x+y*y+z*z)*unit*unit;
  if(dist>std::pow(4.+std::abs(dt)*3.5,2))continue;
  double score=dist+dt*dt;
  if(score<best){best=score;mask=at->mask;found=true;}
  else if(score==best&&mask!=at->mask)found=false;
 }
 if(found){
  for(int i=0;i<3;i++)banks[i].loaded=(mask>>(4*i))&15;
  if(result)*result=mask;
  ++matches;
 }else ++unknown;
 return found;
}
static uint64_t identity(const fs::path& path){
 std::ifstream data(path,std::ios::binary);
 if(!data)return 0;
 uint64_t code=14695981039346656037ull;
 char buf[4096];unsigned n=0;
 while(data){
  data.read(buf,sizeof buf);
  for(int j=0;j<data.gcount();++j)code=(code^uint8_t(buf[j]))*1099511628211ull;
  n+=unsigned(data.gcount());if(n>16*1024*1024)return 0;
 }
 return n&&data.eof()?code:0;
}
static const uint64_t magic=0x32534b4341524446ull;
static void save(const fs::path& film){
 const auto& list=library?review:live;
 if(list.empty())return;
 uint64_t hdr[]={magic,identity(film),list.size()};
 if(!hdr[1])return;
 auto file=film;file+=L".stores";
 // Refuse to replace an unrelated user file with a matching suffix.
 std::error_code ec;
 if(fs::exists(file,ec)){
  uint64_t mark=0;std::ifstream prior(file,std::ios::binary);
  if(!prior.read((char*)&mark,sizeof mark)||mark!=magic)return;
 }
 if(ec)return;
 std::ofstream out(file,std::ios::binary|std::ios::trunc);
 out.write((const char*)hdr,sizeof hdr);
 out.write((const char*)list.data(),list.size()*sizeof(Sample));
}
static void load(std::string name){
 library=true;review.clear();
 if(name.empty()||name.size()>8||name.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-$!~#%&'()@^{} ")!=std::string::npos)return;
 name+=".F";
 std::ifstream in(name+".stores",std::ios::binary);
 uint64_t hdr[3]{};
 if(!in.read((char*)hdr,sizeof hdr)||hdr[0]!=magic||!hdr[1]||hdr[1]!=identity(name)||!hdr[2]||hdr[2]>180000)return;
 review.resize(hdr[2]);
 if(!in.read((char*)review.data(),review.size()*sizeof(Sample))||
    !std::is_sorted(review.begin(),review.end(),[](auto a,auto b){return a.tick<b.tick;}))review.clear();
}
using Files=std::map<fs::path,fs::file_time_type>;
static Files known;
static bool ready=false;
// Scan only at recorder transitions and when a sortie ends. Never write
// over the actual film. An old companion cannot match a changed reel.
static void check(){
 Files current;std::error_code ec;
 for(fs::directory_iterator it(L".",ec),end;it!=end&&!ec;it.increment(ec)){
  auto p=it->path();
  if((p.extension()!=L".F"&&p.extension()!=L".f")||!it->is_regular_file(ec))continue;
  auto t=it->last_write_time(ec);if(ec)break;
  current[p]=t;
  if(ready&&(!known.count(p)||known.at(p)!=t))save(p);
 }
 if(!ec){known.swap(current);ready=true;}
}
static void begin(unsigned tick){
 if(!ready)check();
 if(library||tick<lastTick){live.clear();review.clear();library=false;}
 lastTick=tick;
}
} // cargo
