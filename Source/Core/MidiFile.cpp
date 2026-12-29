#include "MidiFile.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <string>

namespace ccp {namespace {
void be16(std::vector<uint8_t>&o,uint16_t x){o.push_back(x>>8);o.push_back(x);}void be32(std::vector<uint8_t>&o,uint32_t x){o.push_back(x>>24);o.push_back(x>>16);o.push_back(x>>8);o.push_back(x);}void vlq(std::vector<uint8_t>&o,uint32_t v){uint8_t b[5];int n=0;b[n++]=v&127;while((v>>=7))b[n++]=128|(v&127);while(n)o.push_back(b[--n]);}
struct Event{int tick;bool on;int note;int velocity;};
std::vector<uint8_t>track(std::vector<Event>events,const char*name,int channel){std::sort(events.begin(),events.end(),[](const Event&a,const Event&b){if(a.tick!=b.tick)return a.tick<b.tick;return a.on<b.on;});std::vector<uint8_t>tr;if(name){const auto len=std::char_traits<char>::length(name);vlq(tr,0);tr.insert(tr.end(),{0xff,0x03});vlq(tr,(uint32_t)len);tr.insert(tr.end(),name,name+len);}int last=0;for(const auto&e:events){vlq(tr,(uint32_t)std::max(0,e.tick-last));last=e.tick;tr.push_back((uint8_t)((e.on?0x90:0x80)|(channel&15)));tr.push_back((uint8_t)e.note);tr.push_back((uint8_t)(e.on?e.velocity:0));}vlq(tr,0);tr.insert(tr.end(),{0xff,0x2f,0});std::vector<uint8_t>out{'M','T','r','k'};be32(out,(uint32_t)tr.size());out.insert(out.end(),tr.begin(),tr.end());return out;}
std::vector<uint8_t>header(int format,int tracks){std::vector<uint8_t>out{'M','T','h','d'};be32(out,6);be16(out,(uint16_t)format);be16(out,(uint16_t)tracks);be16(out,MidiFile::ppq);return out;}
std::vector<uint8_t>encode(std::vector<Event>events,const MidiOptions&){auto out=header(0,1);const auto t=track(std::move(events),nullptr,0);out.insert(out.end(),t.begin(),t.end());return out;}
// SEPARADO: format 1, track 1 "Acordes" (channel 1), track 2 "Baixo" (channel 2). DAWs open it as two tracks.
std::vector<uint8_t>encodeSplit(std::vector<Event>chords,std::vector<Event>bass){auto out=header(1,2);const auto a=track(std::move(chords),"Acordes",0),b=track(std::move(bass),"Baixo",1);out.insert(out.end(),a.begin(),a.end());out.insert(out.end(),b.begin(),b.end());return out;}
std::vector<int>pulseOffsets(Style style,int length){if(style==Style::house||style==Style::edm){std::vector<int>x;for(int t=0;t<length;t+=MidiFile::ppq)x.push_back(t);return x;}if(style==Style::latin||style==Style::funkBrasileiro)return{0,std::min(length-1,MidiFile::ppq+MidiFile::ppq/2),std::min(length-1,MidiFile::ppq*3)};if(style==Style::trap||style==Style::hipHop||style==Style::phonk)return{0,std::min(length-1,MidiFile::ppq*3)};return{0,std::min(length-1,MidiFile::ppq*2)};}
bool writeBytes(const std::vector<uint8_t>&b,const std::filesystem::path&f){std::ofstream s(f,std::ios::binary);s.write((const char*)b.data(),(std::streamsize)b.size());return s.good();}
}
double legacyChordLengthBeats(const MidiOptions&o,int index){
 const bool first=index%2==0;
 switch(o.groove){case Groove::longShort:return o.beatsPerChord*(first?1.5:0.5);case Groove::shortLong:return o.beatsPerChord*(first?0.5:1.5);default:return o.beatsPerChord;}
}
double legacyChordStartBeats(const MidiOptions&o,int index){return o.beatsPerChord*(index-index%2)+(index%2?legacyChordLengthBeats(o,index-1):0.0);}
std::vector<ArrangedNote> arrangeLoop(const Progression&p,const MidiOptions&o){
 std::vector<ArrangedNote>all;
 for(int ci=0;ci<p.chordCount;++ci){const auto&c=p.chords[(size_t)ci];
  auto notes=arrangeChord(c,o.rhythm,c.length,ci,o.velocity);
  if(c.noteCount>0){int low=c.notes[0];for(int i=1;i<c.noteCount;++i)low=std::min(low,c.notes[(size_t)i]);for(auto&n:notes)n.bass=n.note==low;}
  filterLayer(notes,c,o.layer);
  humanizeNotes(notes,o.humanize,o.swing,ci,c.start);
  for(auto n:notes){n.start+=c.start;all.push_back(n);}
 }
 return all;
}
std::vector<uint8_t>MidiFile::bytes(const Progression&p,const MidiOptions&o){
 std::vector<Event>events,bass;
 for(const auto&n:arrangeLoop(p,o)){
  const int on=std::max(0,(int)std::lround(n.start*ppq)),off=std::max(on+24,(int)std::lround((n.start+n.length)*ppq));
  auto&to=o.layer==Layer::split&&n.bass?bass:events;
  to.push_back({on,true,n.note,n.velocity});to.push_back({off,false,n.note,0});}
 if(o.layer==Layer::split)return encodeSplit(std::move(events),std::move(bass));
 return encode(std::move(events),o);
}
std::vector<uint8_t>MidiFile::basslineBytes(const Progression&p,const MidiOptions&o){std::vector<Event>events;for(int ci=0;ci<p.chordCount;++ci){const auto&c=p.chords[(size_t)ci];const int length=std::max(120,(int)std::lround(c.length*ppq));int note=48+c.root;while(note>52)note-=12;while(note<36)note+=12;int base=(int)std::lround(c.start*ppq);auto pulses=pulseOffsets(o.style,length);if(o.style==Style::standard||o.style==Style::cinematic||o.style==Style::rnb)pulses={0};for(size_t i=0;i<pulses.size();++i){int start=base+pulses[i],end=base+(i+1<pulses.size()?pulses[i+1]:length)-36;events.push_back({start,true,note,std::clamp(o.velocity-12,1,127)});events.push_back({std::max(start+60,end),false,note,0});}}return encode(std::move(events),o);}
bool MidiFile::write(const Progression&p,const std::filesystem::path&f,const MidiOptions&o){return writeBytes(bytes(p,o),f);}bool MidiFile::writeBassline(const Progression&p,const std::filesystem::path&f,const MidiOptions&o){return writeBytes(basslineBytes(p,o),f);}
}

namespace ccp {
const char* rhythmName(MidiRhythm r){static const char*n[]{"RETO","HUMANIZE","STRUM","ARPEJO","ARPEJO DESCENDO","ARPEJO SOBE E DESCE","ARPEJO RÁPIDO",
 "PULSO","SÍNCOPE POP","CONTRATEMPO HOUSE","BALADA","BAIXO E ACORDE","TRAP","TAMBORZÃO","REGGAETON","BOSSA","DEDILHADO",
 "COMPING JAZZ","GROOVE R&B","GUITARRA AFRO"};
 return n[std::clamp((int)r,0,(int)MidiRhythm::count-1)];}

std::vector<ArrangedNote> arrangeChord(const Chord&c,MidiRhythm r,double L,int ci,int velocity){
 std::vector<ArrangedNote>out;if(c.noteCount<=0||L<=0)return out;
 std::vector<int>all(c.notes.begin(),c.notes.begin()+c.noteCount);std::sort(all.begin(),all.end());
 const int bass=all.front();std::vector<int>upper(all.begin()+(all.size()>3?1:0),all.end());
 auto vel=[&](double scale,int salt){int v=(int)std::lround(velocity*scale)+((ci*13+salt*7)%7)-3;return std::clamp(v,1,127);};
 auto add=[&](double at,double len,int note,double scale,int salt){if(at>=L-0.01)return;len=std::min(len,L-at-0.02);if(len<0.04)len=0.04;out.push_back({at,len,note,vel(scale,salt)});};
 auto block=[&](double at,double len,const std::vector<int>&notes,double scale){for(size_t i=0;i<notes.size();++i)add(at,len,notes[i],scale,(int)i);};
 // tiles a pattern of (start, length, part, accent) over the chord, cycle beats long. part: 0 all, 1 bass, 2 upper
 struct H{double t,len;int part;double acc;};
 auto tile=[&](double cycle,std::initializer_list<H>hits){for(double b=0;b<L-0.01;b+=cycle)for(const auto&h:hits){const double at=b+h.t;if(at>=L-0.01)continue;
   const auto&notes=h.part==1?std::vector<int>{bass}:h.part==2?upper:all;block(at,h.len,notes,h.acc);}};
 auto arp=[&](const std::vector<int>&seq,double step,double gate){int k=0;for(double t=0;t<L-0.01;t+=step,++k){const double accent=k%4==0?1.0:.82;add(t,step*gate,seq[(size_t)k%seq.size()],accent,k);}};
 const double hold=L-0.04;
 switch(r){
  case MidiRhythm::straight: block(0,hold,all,1.0);break;
  case MidiRhythm::humanize: for(size_t i=0;i<all.size();++i)add(0.02+0.01*(double)((ci*17+(int)i*23)%5),hold,all[i],1.0,(int)i*3);break;
  case MidiRhythm::strum: for(size_t i=0;i<all.size();++i)add(0.055*(double)i,hold-0.055*(double)i,all[i],1.0-0.03*(double)i,(int)i);break;
  case MidiRhythm::arpeggio: arp(all,std::max(0.25,std::min(0.5,L/(double)all.size())),0.92);break;
  case MidiRhythm::arpDown:{auto d=all;std::reverse(d.begin(),d.end());arp(d,std::max(0.25,std::min(0.5,L/(double)all.size())),0.92);break;}
  case MidiRhythm::arpUpDown:{auto d=all;for(int i=(int)all.size()-2;i>0;--i)d.push_back(all[(size_t)i]);arp(d,0.25,0.9);break;}
  case MidiRhythm::arpFast:{auto d=upper;for(int i=(int)upper.size()-2;i>0;--i)d.push_back(upper[(size_t)i]);add(0,hold,bass,1.0,99);arp(d,0.125,0.85);break;}
  case MidiRhythm::pulse: tile(0.5,{{0,.42,0,1.0},{.5,.42,0,.78}});break;
  case MidiRhythm::popSync: add(0,hold,bass,1.0,1);tile(2.0,{{0,.45,2,1.0},{.75,.4,2,.85},{1.5,.45,2,.9}});break;
  case MidiRhythm::offbeat: add(0,hold,bass,.9,1);tile(1.0,{{.5,.28,2,1.0}});break;
  case MidiRhythm::ballad: add(0,hold,bass,1.0,1);tile(1.0,{{0,.95,2,.85}});break;
  case MidiRhythm::bassChord: tile(2.0,{{0,.9,1,1.0},{1,.6,2,.85}});break;
  case MidiRhythm::trap: tile(4.0,{{0,1.3,0,1.0},{1.5,.6,2,.85},{2.5,.9,0,.95},{3.5,.4,2,.75}});break;
  case MidiRhythm::tamborzao: tile(2.0,{{0,.32,0,1.0},{.75,.32,2,.9},{1.5,.4,0,.95}});break;
  case MidiRhythm::reggaeton: tile(1.0,{{0,.3,1,1.0},{.75,.2,2,.9},{.5,.2,2,.7}});break;
  case MidiRhythm::bossa: tile(2.0,{{0,.9,1,1.0},{1,.9,1,.9},{0,.45,2,.8},{.75,.4,2,.85},{1.5,.4,2,.8}});break;
  case MidiRhythm::fingerpick:{std::vector<int>seq{bass};for(size_t i=0;i<upper.size();++i)seq.push_back(upper[(i*2)%upper.size()]);
   int k=0;for(double t=0;t<L-0.01;t+=0.5,++k){const int note=k%4==0?bass:seq[(size_t)(1+(k-1)%(int)(seq.size()-1))];add(t,k%4==0?std::min(2.0,L-t):1.0,note,k%4==0?1.0:.8,k);}break;}
  // Charleston comping: on 1 and on the "and" of 2, bass held (jazz)
  case MidiRhythm::jazzComp: add(0,hold,bass,.95,1);tile(4.0,{{0,.7,2,1.0},{1.5,.45,2,.88},{2.5,.3,2,.7},{3.5,.4,2,.82}});break;
  // R&B: the chord lands, breathes and is pushed again on the "and" of 3
  case MidiRhythm::rnbGroove: for(size_t i=0;i<all.size();++i)add(0.03*(double)i,std::min(hold,2.4)-0.03*(double)i,all[i],1.0-0.025*(double)i,(int)i);
   if(L>3.0)for(size_t i=0;i<upper.size();++i)add(2.5+0.025*(double)i,L-2.5-0.06,upper[i],.82,(int)i+20);break;
  // highlife / afrobeats guitar: short syncopated upper chords over a held bass
  case MidiRhythm::afroGuitar: add(0,hold,bass,.9,1);tile(2.0,{{0,.2,2,.95},{.75,.2,2,.8},{1.25,.2,2,.85},{1.75,.15,2,.7}});break;
  default: block(0,hold,all,1.0);break;
 }
 return out;}

void filterLayer(std::vector<ArrangedNote>&notes,const Chord&c,Layer layer){
 if(layer==Layer::all||layer==Layer::split||c.noteCount<=0)return;
 int bass=c.notes[0];for(int i=1;i<c.noteCount;++i)bass=std::min(bass,c.notes[(size_t)i]);
 std::vector<ArrangedNote>kept;
 for(const auto&n:notes){const bool isBass=n.note==bass;if((layer==Layer::bass)==isBass)kept.push_back(n);}
 notes.swap(kept);
}

void humanizeNotes(std::vector<ArrangedNote>&notes,int level,double swing,int ci,double chordStart){
 if(swing>0.0)for(auto&n:notes){
  // an eighth that falls on an off-beat moves late (up to a triplet eighth)
  const double at=chordStart+n.start,frac=at-std::floor(at);
  if(std::abs(frac-0.5)<0.03){const double shift=swing*(1.0/6.0);n.start+=shift;n.length=std::max(0.04,n.length-shift);}
 }
 if(level<=0)return;
 static constexpr double timing[]{0,0.012,0.022,0.035},strum[]{0,0.008,0.014,0.024},layBack[]{0,0,0.006,0.015};static constexpr int vel[]{0,5,9,14};
 const int l=std::clamp(level,0,3);
 for(size_t k=0;k<notes.size();++k){auto&n=notes[k];
  // a fixed pseudo-random value per note, so the same chord always plays the same way
  uint32_t h=(uint32_t)(ci*7919+(int)k*104729+n.note*31+(int)std::lround(n.start*96.0)*613);h^=h>>13;h*=0x5bd1e995u;h^=h>>15;
  const double r1=((h&1023u)/1023.0)*2.0-1.0,r2=(((h>>10)&1023u)/1023.0)*2.0-1.0;
  int rank=0;for(const auto&m:notes)if(std::abs(m.start-n.start)<0.01&&m.note<n.note)++rank;   // notes struck together roll upwards
  const double shift=std::max(0.0,r1*timing[l]+rank*strum[l]+layBack[l]);
  n.start+=shift;n.length=std::max(0.04,n.length-shift);
  n.velocity=std::clamp(n.velocity+(int)std::lround(r2*vel[l]),1,127);
 }
}
}
