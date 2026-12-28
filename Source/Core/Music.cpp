#include "Music.h"
#include "Genres.h"
#include <algorithm>
#include <cmath>
#include <functional>
#include <limits>
#include <map>
#include <numeric>
#include <set>
#include <sstream>

namespace ccp { namespace {
constexpr const char* noteNames[]{"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
int wrap(int n){n%=12;return n<0?n+12:n;}

std::array<double,7> degreeWeights(const GenerationSettings&s){
 std::array<double,7>w{9,3,5,5,8,4,6};auto add=[&](int d,double v){w[(size_t)d]+=v;};
 switch(s.style){case Style::pop:add(0,8);add(3,5);add(4,6);add(5,5);break;case Style::trap:add(0,7);add(5,7);add(2,4);break;case Style::hipHop:add(0,5);add(3,4);add(5,6);break;case Style::rnb:case Style::neoSoul:add(1,4);add(3,7);add(5,7);break;case Style::edm:add(0,8);add(3,6);add(5,6);break;case Style::house:add(0,6);add(3,5);add(4,5);add(5,5);break;case Style::loFi:add(1,5);add(3,7);add(5,7);break;case Style::phonk:add(0,8);add(1,5);add(5,7);break;case Style::indie:add(0,5);add(2,5);add(3,5);break;case Style::funkBrasileiro:add(0,9);add(3,4);add(4,6);break;case Style::latin:add(0,8);add(3,6);add(4,8);break;case Style::cinematic:add(0,6);add(1,4);add(5,6);add(6,5);break;case Style::jazz:add(1,10);add(4,11);add(0,9);add(5,7);break;case Style::reggaeton:add(0,8);add(5,7);add(2,5);add(6,5);break;case Style::afrobeats:add(0,8);add(3,7);add(5,5);add(4,4);break;default:break;}
 switch(s.mood){case Mood::melancholic:add(5,8);add(3,6);add(1,4);break;case Mood::emotional:add(3,6);add(4,6);add(5,5);break;case Mood::atmospheric:add(1,5);add(3,5);add(5,7);break;case Mood::fun:add(0,9);add(3,6);add(4,7);break;case Mood::dark:add(0,7);add(1,7);add(5,6);break;case Mood::romantic:add(1,5);add(3,7);add(5,8);break;case Mood::nostalgic:add(0,5);add(3,7);add(5,7);break;case Mood::hopeful:add(0,10);add(3,5);add(4,5);break;case Mood::mysterious:add(1,7);add(2,6);add(6,7);break;case Mood::tense:add(1,7);add(4,8);add(6,8);break;case Mood::epic:add(0,9);add(3,6);add(4,8);break;case Mood::aggressive:add(0,9);add(1,6);add(4,7);break;default:break;}return w;
}
std::vector<int> chordIntervals(const std::array<int,7>&scale,int degree,ChordKind kind){
 auto rel=[&](int step){int idx=degree+step;int n=scale[(size_t)(idx%7)]-scale[(size_t)degree]+12*(idx/7);while(n<0)n+=12;return n;};
 // Suspensions and added tones are always the perfect/major intervals the name promises.
 if(kind==ChordKind::sus2)return{0,2,rel(4)};if(kind==ChordKind::sus4)return{0,5,rel(4)};if(kind==ChordKind::dominant7)return{0,4,7,10};if(kind==ChordKind::minorMajor7)return{0,3,7,11};
 std::vector<int>v{0,rel(2),rel(4)};if(kind==ChordKind::seventh||kind==ChordKind::ninth||kind==ChordKind::eleventh)v.push_back(rel(6));if(kind==ChordKind::ninth||kind==ChordKind::add9||kind==ChordKind::eleventh)v.push_back(14);if(kind==ChordKind::sixth||kind==ChordKind::sixthNinth)v.push_back(9);if(kind==ChordKind::sixthNinth)v.push_back(14);if(kind==ChordKind::eleventh){v.erase(v.begin()+2);v.push_back(17);}return v;
}
std::string chordName(int root,const std::vector<int>&iv,ChordKind kind){
 const int third=wrap(iv[1]),fifth=kind==ChordKind::eleventh?7:(iv.size()>2?wrap(iv[2]):7);std::string q;if(kind==ChordKind::sus2)return std::string(noteNames[root])+"sus2";if(kind==ChordKind::sus4)return std::string(noteNames[root])+"sus4";if(kind==ChordKind::dominant7)return std::string(noteNames[root])+"7";if(kind==ChordKind::minorMajor7)return std::string(noteNames[root])+"mMaj7";if(third==3&&fifth==6)q="dim";else if(third==4&&fifth==8)q="aug";else if(third==3)q="m";if(kind==ChordKind::triad)return std::string(noteNames[root])+q;if(kind==ChordKind::add9)return std::string(noteNames[root])+q+"add9";if(kind==ChordKind::sixth)return std::string(noteNames[root])+q+"6";if(kind==ChordKind::sixthNinth)return std::string(noteNames[root])+q+"6/9";if(kind==ChordKind::eleventh)return std::string(noteNames[root])+q+"11";const int seventh=iv.size()>3?wrap(iv[3]):0;if(kind==ChordKind::seventh){if(q.empty()&&seventh==11)return std::string(noteNames[root])+"maj7";if(q=="m"&&seventh==10)return std::string(noteNames[root])+"m7";if(q=="dim"&&seventh==10)return std::string(noteNames[root])+"m7b5";return std::string(noteNames[root])+q+"7";}if(q.empty()&&seventh==11)return std::string(noteNames[root])+"maj9";if(q=="m"&&seventh==10)return std::string(noteNames[root])+"m9";return std::string(noteNames[root])+q+"9";
}
double transitionScore(int from,int to){static constexpr double t[7][7]={{0,2,2,6,7,6,1},{2,0,1,3,10,2,5},{1,2,0,5,2,9,2},{7,3,1,0,10,4,4},{12,1,4,2,0,9,1},{5,9,2,8,6,0,2},{12,2,6,1,5,2,0}};return t[from][to];}
using KindWeights=std::array<double,(size_t)ChordKind::count>;
KindWeights kindWeights(const GenerationSettings&s,int position,int degree){const Complexity c=HarmonyEngine::resolve(s);KindWeights w{};if(c==Complexity::simple)w={12,1,.2,2,2,2,.4,1,.1,.1,.1};else if(c==Complexity::colorful)w={4,3,1.5,5,3,3,1.2,3,.4,1.5,.8};else if(c==Complexity::rich)w={1.2,6,6,2.5,1.5,1.5,2.5,2.5,1.5,5,4};else w={.3,4,9,3,1,1,2,1.5,1.5,7,6};
 // suspensions come mostly from MOVIMENTO (sus -> resolution), so a plain sus chord is rarer here
 w[(size_t)ChordKind::sus2]*=.35;w[(size_t)ChordKind::sus4]*=.25;auto add=[&](ChordKind k,double v){w[(size_t)k]+=v;};
 if(s.style==Style::jazz){add(ChordKind::seventh,9);add(ChordKind::ninth,10);add(ChordKind::sixthNinth,7);add(ChordKind::eleventh,6);if(degree==4)add(ChordKind::dominant7,22);w[(size_t)ChordKind::triad]*=.2;}
 if(s.style==Style::rnb||s.style==Style::loFi||s.style==Style::neoSoul){add(ChordKind::seventh,6);add(ChordKind::ninth,8);add(ChordKind::sixthNinth,5);add(ChordKind::eleventh,s.style==Style::neoSoul?8:4);}
 if(s.style==Style::cinematic||s.style==Style::indie||s.mood==Mood::atmospheric){add(ChordKind::add9,6);add(ChordKind::sus2,5);add(ChordKind::eleventh,4);}
 if(s.style==Style::latin||s.style==Style::funkBrasileiro||s.mood==Mood::fun){add(ChordKind::sixth,6);add(ChordKind::dominant7,5);add(ChordKind::sus4,3);}
 if(s.style==Style::afrobeats){add(ChordKind::seventh,4);add(ChordKind::add9,4);add(ChordKind::sixth,3);}
 if(s.style==Style::house){add(ChordKind::seventh,5);add(ChordKind::ninth,3);}
 if(s.style==Style::trap||s.style==Style::phonk||s.style==Style::reggaeton){add(ChordKind::triad,4);add(ChordKind::add9,2);}
 if(s.mood==Mood::romantic||s.mood==Mood::emotional){add(ChordKind::seventh,5);add(ChordKind::ninth,5);add(ChordKind::sixthNinth,4);}if(s.mood==Mood::mysterious||s.mood==Mood::tense||s.mood==Mood::dark){add(ChordKind::minorMajor7,degree==0||degree==5?7:3);add(ChordKind::sus2,4);add(ChordKind::dominant7,3);}
 if(s.tension==Tension::soft){add(ChordKind::sixth,4);add(ChordKind::add9,4);add(ChordKind::sus2,3);}if(s.tension==Tension::medium){add(ChordKind::seventh,5);add(ChordKind::dominant7,5);add(ChordKind::sus4,3);}if(s.tension==Tension::high){add(ChordKind::dominant7,12);add(ChordKind::minorMajor7,10);add(ChordKind::eleventh,8);w[(size_t)ChordKind::triad]*=.25;}
 if(degree==4&&(position%4==1||position%4==2))add(ChordKind::dominant7,4);
 if(c==Complexity::simple)for(size_t k=1;k<w.size();++k)if(k!=(size_t)ChordKind::sus2&&k!=(size_t)ChordKind::sus4)w[k]*=.08;
 if(c==Complexity::full)w[(size_t)ChordKind::triad]*=.2;
 if(s.tension==Tension::none){w[(size_t)ChordKind::dominant7]*=.2;w[(size_t)ChordKind::minorMajor7]*=.1;}
 {const auto sc=HarmonyEngine::scaleNotes(s.key,s.scale);const int fifth=wrap(sc[(size_t)((degree+4)%7)]-sc[(size_t)degree]);
  if(fifth!=7)for(auto k:{ChordKind::sus2,ChordKind::sus4,ChordKind::add9,ChordKind::sixth,ChordKind::sixthNinth,ChordKind::ninth,ChordKind::eleventh})w[(size_t)k]=0;
  // a dominant 7th only where the chord already has a major third and a perfect fifth
  const int third=wrap(sc[(size_t)((degree+2)%7)]-sc[(size_t)degree]);if(third!=4||fifth!=7)w[(size_t)ChordKind::dominant7]=0;
  if(third!=3||fifth!=7||(degree!=0&&degree!=5))w[(size_t)ChordKind::minorMajor7]=0;}   // mMaj7 only as the minor tonic colour
 return w;}
}

std::vector<int> HarmonyEngine::scaleIntervals(ScaleType s){switch(s){case ScaleType::major:return{0,2,4,5,7,9,11};case ScaleType::naturalMinor:return{0,2,3,5,7,8,10};case ScaleType::harmonicMinor:return{0,2,3,5,7,8,11};case ScaleType::melodicMinor:return{0,2,3,5,7,9,11};case ScaleType::dorian:return{0,2,3,5,7,9,10};case ScaleType::phrygian:return{0,1,3,5,7,8,10};case ScaleType::lydian:return{0,2,4,6,7,9,11};case ScaleType::mixolydian:return{0,2,4,5,7,9,10};case ScaleType::phrygianDominant:return{0,1,4,5,7,8,10};default:return{0,2,4,5,7,9,11};}}
std::array<int,7> HarmonyEngine::scaleNotes(int key,ScaleType s){auto iv=scaleIntervals(s);std::array<int,7>o{};for(int i=0;i<7;++i)o[(size_t)i]=wrap(key+iv[(size_t)i]);return o;}
namespace {
// ---- Voicing: a bass note on its own, then an upper structure that is spread like a keyboard player
// would: no mud low down, extensions on top, smooth inner voices and a singing top line. The genre sets
// the register and the spread; RIQUEZA thins it out or doubles it.
struct Tone { int pc; int interval; int role; };   // role: 0 root, 1 third, 2 fifth, 3 seventh/sixth, 4 extension
int roleOf(int interval){const int i=interval%12;if(interval==0)return 0;if(interval>=13&&interval!=19)return 4;if(i==3||i==4||(i==2&&interval<12)||(i==5&&interval<12))return 1;if(i==7||i==6||i==8)return 2;if(i==9||i==10||i==11)return 3;return 4;}
std::vector<int> upperOf(const Chord*p){std::vector<int>u;if(!p)return u;for(int i=1;i<p->noteCount;++i)if(p->notes[(size_t)i]>=50)u.push_back(p->notes[(size_t)i]);if(u.empty())for(int i=0;i<p->noteCount;++i)u.push_back(p->notes[(size_t)i]);return u;}
std::vector<int> voiceChord(const GenerationSettings&s,int root,const std::vector<int>&iv,const Chord*previous,int position){
 const Complexity cx=HarmonyEngine::resolve(s);
 const auto&profile=profileFor(s.style);
 const int rich=std::clamp(s.richness,0,3);
 int bassInterval=0;
 if(s.voicing==Voicing::inverted&&iv.size()>=3){const int pick=1+position%2;bassInterval=iv[(size_t)std::min<int>(pick,(int)iv.size()-1)]%12;}
 const int bassPc=wrap(root+bassInterval);
 int bass=36+bassPc;if(bass<40)bass+=12;   // 40..51 (E2..D#3)
 if(rich>=3&&bass-12>=36)bass-=12;
 if(previous&&previous->noteCount>0){const int pb=previous->notes[0];if(bass-pb>7&&bass-12>=36)bass-=12;else if(pb-bass>7&&bass+12<=52)bass+=12;}
 std::vector<Tone>tones;for(int x:iv)tones.push_back({wrap(root+x),x,roleOf(x)});
 const bool coloured=iv.size()>=4;
 std::vector<Tone>upper;
 for(const auto&t:tones){if(t.role==0&&coloured&&rich<3)continue;if(t.role==2&&iv.size()>=5&&rich<3&&t.interval==7)continue;upper.push_back(t);}
 if(s.voicing==Voicing::inverted){bool hasRoot=false;for(auto&t:upper)hasRoot|=t.role==0;if(!hasRoot)upper.push_back({wrap(root),0,0});}
 if(upper.size()<3)for(const auto&t:tones){bool have=false;for(auto&u:upper)have|=u.pc==t.pc;if(!have)upper.push_back(t);if(upper.size()>=3)break;}
 // ENXUTO: three voices at most (third, seventh, the top colour)
 if(rich==0&&upper.size()>3){std::stable_sort(upper.begin(),upper.end(),[](const Tone&a,const Tone&b){auto rank=[](int r){return r==1?0:r==3?1:r==4?2:r==2?3:4;};return rank(a.role)<rank(b.role);});upper.resize(3);}
 const int n=(int)upper.size();
 double spanTarget=cx==Complexity::simple?std::min(9.0,profile.voiceSpan):profile.voiceSpan,centre=profile.voiceCentre;int lo=50,hi=84;
 if(s.voicing==Voicing::closed||s.voicing==Voicing::drop2){spanTarget=std::min(spanTarget,10.0);}
 if(s.voicing==Voicing::open){spanTarget=20;hi=88;}
 if(s.voicing==Voicing::spread){spanTarget=26;hi=91;centre+=2;}
 if(rich>=3){spanTarget=std::max(spanTarget,19.0);hi=88;centre+=2;}
 if(rich==2){spanTarget=std::max(spanTarget,15.0);hi=std::max(hi,86);}
 const auto prev=upperOf(previous);int prevTop=prev.empty()?0:*std::max_element(prev.begin(),prev.end());
 std::vector<int>best;double bestCost=1e18;std::vector<int>cur((size_t)n);
 std::vector<std::vector<int>>choices((size_t)n);for(int i=0;i<n;++i)for(int o=36;o<=hi;o+=12){const int note=o+upper[(size_t)i].pc;if(note>=lo&&note<=hi)choices[(size_t)i].push_back(note);}
 std::function<void(int)>walk=[&](int i){
  if(i==n){std::vector<int>v=cur;std::sort(v.begin(),v.end());for(size_t k=1;k<v.size();++k)if(v[k]==v[k-1])return;
   double c=0;const int span=v.back()-v.front();c+=std::abs(span-spanTarget)*1.4;if((s.voicing==Voicing::closed||s.voicing==Voicing::drop2)&&span>12)c+=60;
   double mean=0;for(int x:v)mean+=x;mean/=v.size();if(prev.empty())c+=std::abs(mean-centre)*1.2;else c+=std::abs(mean-centre)*.35;
   for(size_t k=1;k<v.size();++k){const int gap=v[k]-v[k-1];if(gap==1)c+=v[k]<72?22:9;if(gap<=2&&v[k-1]<57)c+=14;if(gap>9)c+=(gap-9)*(s.voicing==Voicing::spread?1.0:2.5);}
   if(v.front()<bass+7)c+=25;if(v.front()-bass>22)c+=(v.front()-bass-22)*1.5;
   int lowest=v.front();for(int k=0;k<n;++k)if(cur[(size_t)k]==lowest&&upper[(size_t)k].role==4)c+=9;
   int topRole=0;for(int k=0;k<n;++k)if(cur[(size_t)k]==v.back())topRole=upper[(size_t)k].role;if(topRole==0&&coloured)c+=3;
   if(!prev.empty()){for(int x:v){int bestD=99;for(int y:prev)bestD=std::min(bestD,std::abs(x-y));c+=bestD*.9;}const int topMove=std::abs(v.back()-prevTop);c+=topMove>5?(topMove-5)*2.0+2.5:topMove*.5;}
   if(c<bestCost){bestCost=c;best=v;}return;}
  for(int note:choices[(size_t)i]){cur[(size_t)i]=note;walk(i+1);}};
 walk(0);
 if(best.empty()){for(const auto&t:upper)best.push_back(60+t.pc);std::sort(best.begin(),best.end());}
 // DROP 2: the second voice from the top goes down an octave
 if(s.voicing==Voicing::drop2&&best.size()>=4){int& second=best[best.size()-2];if(second-12>=bass+7){second-=12;std::sort(best.begin(),best.end());}}
 std::vector<int>out{bass};
 if(rich>=2){
  const int oct=bass+12,fifth=bass+19;
  if(oct<best.front()-2)out.push_back(oct);
  if(rich>=3&&bassInterval==0&&fifth<best.front()-2&&fifth>=55)out.push_back(fifth);
  if(rich>=3){int topDouble=-1;
   for(const auto&t:tones)if(t.role==0||t.role==2){int note=best.back();while(wrap(note)!=t.pc||note<=best.back()+2)++note;if(note<=91){topDouble=note;break;}}
   for(int x:best)out.push_back(x);if(topDouble>0)out.push_back(topDouble);}
  else for(int x:best)out.push_back(x);
 } else for(int x:best)out.push_back(x);
 std::sort(out.begin(),out.end());out.erase(std::unique(out.begin(),out.end()),out.end());
 if((int)out.size()>maxNotes)out.resize((size_t)maxNotes);
 return out;}

struct ChromaticQuality { const char* suffix; std::vector<int> intervals; };
const std::array<ChromaticQuality,chromaticQualityCount>& chromaticQualities(){
 // Indices are saved in sessions: new qualities go at the end.
 static const std::array<ChromaticQuality,chromaticQualityCount> q{{{"",{0,4,7}},{"m",{0,3,7}},{"7",{0,4,7,10}},{"maj7",{0,4,7,11}},{"m7",{0,3,7,10}},
  {"dim",{0,3,6}},{"m7b5",{0,3,6,10}},{"dim7",{0,3,6,9}},{"aug",{0,4,8}},{"sus2",{0,2,7}},
  {"sus4",{0,5,7}},{"add9",{0,4,7,14}},{"9",{0,4,7,10,14}},{"maj9",{0,4,7,11,14}},{"m9",{0,3,7,10,14}},
  {"m11",{0,3,7,10,14,17}},{"13",{0,4,10,14,21}},{"7sus4",{0,5,7,10}},{"6",{0,4,7,9}},{"m6",{0,3,7,9}},
  {"6/9",{0,4,7,9,14}},{"7b9",{0,4,7,10,13}},{"7#9",{0,4,7,10,15}}}};
 return q;
}
void applyShape(Chord&c){
 // INVERSÃO: the third or the fifth goes to the bass; OITAVA moves everything.
 if(c.inversion>0&&c.noteCount>=3){
  int third=-1,fifth=-1;
  if(c.quality>=0){const auto&iv=chromaticQualities()[(size_t)std::clamp(c.quality,0,chromaticQualityCount-1)].intervals;if(iv.size()>1)third=wrap(c.root+iv[1]);if(iv.size()>2)fifth=wrap(c.root+iv[2]);}
  else{for(int i=1;i<c.noteCount;++i){const int d=wrap(c.notes[(size_t)i]-c.root);if(third<0&&(d==3||d==4||d==2||d==5))third=wrap(c.notes[(size_t)i]);if(fifth<0&&(d==7||d==6||d==8))fifth=wrap(c.notes[(size_t)i]);}}
  const int pc=c.inversion==1?third:fifth;
  if(pc>=0){int bass=c.notes[0];int nb=bass-wrap(bass-pc);if(nb<36)nb+=12;if(nb+12<=c.notes[1]-3&&nb<bass-6)nb+=12;
   std::vector<int>v{nb};for(int i=1;i<c.noteCount;++i)if(c.notes[(size_t)i]!=nb)v.push_back(c.notes[(size_t)i]);std::sort(v.begin(),v.end());
   c.noteCount=(int)std::min<size_t>(maxNotes,v.size());for(int i=0;i<c.noteCount;++i)c.notes[(size_t)i]=v[(size_t)i];
   const auto slash=c.name.find('/');if(slash!=std::string::npos)c.name=c.name.substr(0,slash);c.name+=std::string("/")+noteNames[pc];}
 }
 if(c.octave!=0)for(int i=0;i<c.noteCount;++i)c.notes[(size_t)i]=std::clamp(c.notes[(size_t)i]+12*c.octave,0,127);
}
}
const char* chromaticQualitySuffix(int quality){return chromaticQualities()[(size_t)std::clamp(quality,0,chromaticQualityCount-1)].suffix;}
const std::vector<int>& chromaticQualityIntervals(int quality){return chromaticQualities()[(size_t)std::clamp(quality,0,chromaticQualityCount-1)].intervals;}
Chord HarmonyEngine::buildChord(const GenerationSettings&s,int degree,ChordKind kind,const Chord*previous,int position){degree=(degree%7+7)%7;auto scale=scaleNotes(s.key,s.scale);{const int fifth=wrap(scale[(size_t)((degree+4)%7)]-scale[(size_t)degree]);if(fifth!=7){const bool dim=fifth==6;if(kind==ChordKind::sus2||kind==ChordKind::sus4||kind==ChordKind::add9||kind==ChordKind::sixth)kind=ChordKind::triad;else if(kind==ChordKind::sixthNinth||kind==ChordKind::ninth||kind==ChordKind::eleventh)kind=dim?ChordKind::seventh:ChordKind::triad;}}auto iv=chordIntervals(scale,degree,kind);const int root=scale[(size_t)degree];auto best=voiceChord(s,root,iv,previous,position);Chord out;out.degree=degree;out.root=root;out.kind=kind;out.noteCount=(int)std::min<size_t>(maxNotes,best.size());for(int i=0;i<out.noteCount;++i)out.notes[(size_t)i]=best[(size_t)i];out.name=chordName(root,iv,kind);if(s.voicing==Voicing::inverted&&out.noteCount&&wrap(out.notes[0])!=root)out.name+=std::string("/")+noteNames[wrap(out.notes[0])];out.velocity=(s.mood==Mood::atmospheric||s.voicing==Voicing::open)?82:88;out.function=functionOf(s,out);return out;}
Chord HarmonyEngine::buildChromaticChord(const GenerationSettings&s,int root,int quality,const Chord*previous,int position){
 root=wrap(root);quality=std::clamp(quality,0,chromaticQualityCount-1);const auto&q=chromaticQualities()[(size_t)quality];
 auto scale=scaleNotes(s.key,s.scale);int degree=0;
 for(int d=0;d<7;++d)if(wrap(root-scale[(size_t)d])<wrap(root-scale[(size_t)degree]))degree=d;
 auto best=voiceChord(s,root,q.intervals,previous,position);Chord out;out.degree=degree;out.root=root;out.kind=ChordKind::triad;out.quality=quality;
 out.noteCount=(int)std::min<size_t>(maxNotes,best.size());for(int i=0;i<out.noteCount;++i)out.notes[(size_t)i]=best[(size_t)i];
 out.name=std::string(noteNames[root])+q.suffix;if(s.voicing==Voicing::inverted&&out.noteCount&&wrap(out.notes[0])!=root)out.name+=std::string("/")+noteNames[wrap(out.notes[0])];out.velocity=(s.mood==Mood::atmospheric||s.voicing==Voicing::open)?82:88;out.function=functionOf(s,out);return out;
}
Chord HarmonyEngine::rebuild(const GenerationSettings&s,const Chord&c,const Chord*previous,int position){
 if(c.edited)return c;
 GenerationSettings local=s;if(c.form>=0&&c.form<(int)Voicing::count)local.voicing=(Voicing)c.form;
 Chord out=c.quality>=0?buildChromaticChord(local,c.root,c.quality,previous,position):buildChord(local,c.degree,c.kind,previous,position);
 out.start=c.start;out.length=c.length;out.transition=c.transition;out.form=c.form;out.inversion=c.inversion;out.octave=c.octave;out.velocity=c.velocity;
 applyShape(out);
 return out;
}
Function HarmonyEngine::functionOf(const GenerationSettings&s,const Chord&c){
 const int fromKey=wrap(c.root-s.key);
 if(c.quality>=0){
  const auto&iv=chromaticQualities()[(size_t)std::clamp(c.quality,0,chromaticQualityCount-1)].intervals;
  const bool dominantShape=iv.size()>=4&&wrap(iv[1])==4&&wrap(iv[3])==10;
  const bool diminished=iv.size()>=3&&wrap(iv[1])==3&&wrap(iv[2])==6;
  if(dominantShape||diminished)return Function::dominant;
  switch(fromKey){case 0:case 3:case 4:case 9:return Function::tonic;case 2:case 5:case 8:return Function::subdominant;default:return Function::dominant;}
 }
 switch(c.degree){case 0:case 2:return Function::tonic;case 5:return wrap(scaleNotes(s.key,s.scale)[2]-s.key)==3?Function::subdominant:Function::tonic;case 1:case 3:return Function::subdominant;default:return Function::dominant;}
}
Complexity HarmonyEngine::resolve(const GenerationSettings&s){if(s.complexity!=Complexity::automatic)return s.complexity;if(s.style==Style::jazz||s.style==Style::neoSoul)return Complexity::rich;if(s.style==Style::rnb||s.style==Style::loFi||s.mood==Mood::romantic||s.mood==Mood::mysterious)return Complexity::rich;if(s.style==Style::pop||s.style==Style::indie||s.style==Style::cinematic||s.style==Style::house||s.style==Style::afrobeats||s.mood==Mood::atmospheric||s.mood==Mood::emotional)return Complexity::colorful;return Complexity::simple;}
void HarmonyEngine::revoice(Progression&p){const Chord*prev=nullptr;for(int i=0;i<p.chordCount;++i){p.chords[(size_t)i]=rebuild(p.settings,p.chords[(size_t)i],prev,i);prev=&p.chords[(size_t)i];}}
Progression HarmonyEngine::transpose(const Progression&p,int newKey){Progression o=p;o.settings.key=wrap(newKey);const Chord*prev=nullptr;const int shift=o.settings.key-p.settings.key;for(int i=0;i<o.chordCount;++i){auto c=p.chords[(size_t)i];c.root=wrap(c.root+shift);if(c.edited){for(int n=0;n<c.noteCount;++n)c.notes[(size_t)n]=std::clamp(c.notes[(size_t)n]+(shift>6?shift-12:shift<-6?shift+12:shift),0,127);
   std::string rest=c.name.size()>1&&(c.name[1]=='#')?c.name.substr(2):c.name.substr(1);c.name=std::string(noteNames[c.root])+rest;}
  o.chords[(size_t)i]=rebuild(o.settings,c,prev,i);prev=&o.chords[(size_t)i];}return o;}
bool HarmonyEngine::valid(const Progression&p){if(p.bars!=2&&p.bars!=4&&p.bars!=8)return false;if(p.chordCount<1||p.chordCount>maxChords)return false;double end=0;for(int ci=0;ci<p.chordCount;++ci){const auto&c=p.chords[(size_t)ci];if(c.noteCount<1||c.noteCount>maxNotes||!nameMatches(c))return false;if(c.length<=0.0||std::abs(c.start-end)>1e-6)return false;end=c.start+c.length;for(int i=0;i<c.noteCount;++i)if(c.notes[(size_t)i]<0||c.notes[(size_t)i]>127||(i&&c.notes[(size_t)i]<=c.notes[(size_t)(i-1)]))return false;}return std::abs(end-loopBeats(p))<1e-6;}
bool HarmonyEngine::nameMatches(const Chord&c){return!c.name.empty();}int HarmonyEngine::movement(const Chord&a,const Chord&b){int total=0;for(int i=0;i<b.noteCount;++i){int best=99;for(int j=0;j<a.noteCount;++j)best=std::min(best,std::abs(b.notes[(size_t)i]-a.notes[(size_t)j]));total+=best;}return total;}

// ============================================================================================
// Generator 2.0: phrase -> harmonic rhythm -> function -> colour -> voicing -> evaluation.
// ============================================================================================
namespace {
enum Family { major, minor, dominant, dim7, halfDim, sus };
struct Token {
 enum Type { diatonic, chromatic, fixed } type{diatonic};
 int degree{};             // diatonic
 int offset{}; Family family{major};   // chromatic: semitones from the key
 bool susp{};              // diatonic played as sus4
 bool forceDominant{};     // diatonic V7 written as a chromatic V that is in the scale
 Chord chord;              // fixed (locked, kept)
 bool outside() const { return type==chromatic; }
 std::string key() const { std::ostringstream o; o<<type<<":"<<degree<<":"<<offset<<":"<<family<<":"<<susp<<":"<<chord.name; return o.str(); }
};
struct Slot { double start{}, length{}; Token token; bool transition{}; };

// Turns a chromatic chord that the scale already has into the scale's own chord.
Token normalise(Token t,const std::vector<int>&iv){
 if(t.type!=Token::chromatic)return t;
 for(int d=0;d<7;++d){if(iv[(size_t)d]!=wrap(t.offset))continue;
  auto rel=[&](int step){return wrap(iv[(size_t)((d+step)%7)]-iv[(size_t)d]);};
  const int third=rel(2),fifth=rel(4),seventh=rel(6);
  bool match=false;bool dom=false;
  switch(t.family){case major:match=third==4&&fifth==7;break;case minor:match=third==3&&fifth==7;break;case dominant:match=third==4&&fifth==7&&seventh==10;dom=match;break;
   case halfDim:match=third==3&&fifth==6;break;case dim7:match=false;break;case sus:match=fifth==7;break;}
  if(match){Token o;o.type=Token::diatonic;o.degree=d;o.forceDominant=dom;o.susp=t.family==sus;return o;}
 }
 return t;
}
Token parseToken(const std::string&raw,const std::vector<int>&iv){
 Token t;std::string s=raw;
 auto chrom=[&](int off,Family f){t.type=Token::chromatic;t.offset=wrap(off);t.family=f;};
 const auto slash=s.find('/');
 if(slash!=std::string::npos){
  const std::string head=s.substr(0,slash);const int n=std::clamp(std::atoi(s.c_str()+slash+1),1,7);const int target=iv[(size_t)(n-1)];
  if(head=="V")chrom(target+7,dominant);else if(head=="ii")chrom(target+2,minor);else if(head=="dim")chrom(target-1,dim7);else if(head=="sub")chrom(target+1,dominant);else chrom(target+7,dominant);
  return normalise(t,iv);
 }
 if(!s.empty()&&s[0]>='1'&&s[0]<='7'){t.type=Token::diatonic;t.degree=s[0]-'1';t.susp=s.size()>1&&s[1]=='s';return t;}
 static const std::map<std::string,std::pair<int,Family>>names{{"I",{0,major}},{"i",{0,minor}},{"I7",{0,dominant}},{"ii",{2,minor}},{"iiø",{2,halfDim}},{"bII",{1,major}},{"II",{2,major}},
  {"bIII",{3,major}},{"III",{4,dominant}},{"iv",{5,minor}},{"IV",{5,major}},{"#iv°",{6,dim7}},{"V",{7,dominant}},{"v",{7,minor}},{"bVI",{8,major}},{"VI",{9,major}},{"vi",{9,minor}},{"bVII",{10,major}}};
 const auto it=names.find(s);
 if(it!=names.end())chrom(it->second.first,it->second.second);else{t.type=Token::diatonic;t.degree=0;}
 return normalise(t,iv);
}
// "1|6|2 5|1" -> slots over 4 beats a bar
std::vector<Slot> parseBars(const std::string&text,const std::vector<int>&iv,double offset=0.0){
 std::vector<Slot>out;std::vector<std::string>bars;{std::string cur;for(char c:text){if(c=='|'){bars.push_back(cur);cur.clear();}else cur+=c;}bars.push_back(cur);}
 for(size_t b=0;b<bars.size();++b){
  std::vector<std::pair<std::string,double>>items;std::istringstream in(bars[b]);std::string w;
  while(in>>w){double beats=-1;const auto colon=w.find(':');if(colon!=std::string::npos){beats=std::atof(w.c_str()+colon+1);w=w.substr(0,colon);}items.push_back({w,beats});}
  if(items.empty())continue;
  double fixedSum=0;int open=0;for(auto&i:items){if(i.second>0)fixedSum+=i.second;else ++open;}
  const double each=open>0?std::max(0.5,(4.0-fixedSum)/open):0.0;
  double t=offset+4.0*(double)b;
  for(auto&i:items){Slot s;s.start=t;s.length=i.second>0?i.second:each;s.token=parseToken(i.first,iv);out.push_back(s);t+=s.length;}
 }
 return out;
}
int outsideCount(const std::vector<Slot>&slots){int n=0;for(const auto&s:slots)n+=s.token.outside()?1:0;return n;}
bool commonBorrow(const Token&t){
 // the outside chords every genre uses without sounding "out": V in minor, iv and bVII in major, bVI
 if(t.type!=Token::chromatic)return true;
 return (t.offset==7&&t.family==dominant)||(t.offset==5&&t.family==minor)||t.offset==10||t.offset==8;
}
int effectiveTension(const GenerationSettings&s){
 switch(s.tension){case Tension::none:return 0;case Tension::soft:return 1;case Tension::medium:return 2;case Tension::high:return 3;default:break;}
 int t=profileFor(s.style).autoTension;if(s.mood==Mood::tense||s.mood==Mood::mysterious)++t;return std::clamp(t,0,3);
}
bool tensionAllows(const std::vector<Slot>&slots,int E){
 const int out=outsideCount(slots);if(out==0||E>=3)return true;if(E==0)return false;
 if(E==1){if(out>2)return false;for(const auto&s:slots)if(!commonBorrow(s.token))return false;return true;}
 return out<=3;
}
double moodFactor(const GenerationSettings&s,const std::vector<Slot>&slots){
 double f=1.0;std::set<std::string>seen;
 for(const auto&sl:slots){const auto k=sl.token.key();if(!seen.insert(k).second)continue;const auto&t=sl.token;
  const bool dark=t.type==Token::chromatic&&(t.offset==1||t.offset==8||t.family==dim7);
  const bool bright=t.type==Token::diatonic&&(t.degree==3||t.degree==4);
  const bool sad=t.type==Token::diatonic&&(t.degree==5||t.degree==3);
  switch(s.mood){
   case Mood::dark:case Mood::tense:case Mood::aggressive:case Mood::mysterious:if(dark)f*=1.4;break;
   case Mood::hopeful:case Mood::fun:if(bright)f*=1.15;if(dark)f*=.7;break;
   case Mood::epic:if(t.type==Token::chromatic&&(t.offset==8||t.offset==10))f*=1.35;if(bright)f*=1.1;break;
   case Mood::melancholic:case Mood::emotional:case Mood::nostalgic:if(sad)f*=1.2;if(t.type==Token::chromatic&&t.offset==5&&t.family==minor)f*=1.3;break;
   case Mood::romantic:if(t.type==Token::diatonic&&t.degree==1)f*=1.2;if(t.family==dominant&&t.type==Token::chromatic)f*=1.1;break;
   default:break;}
 }
 return std::min(f,2.2);
}
int qualityFor(Family f,Complexity cx,std::mt19937&rng){
 std::uniform_real_distribution<double>u(0,1);const double r=u(rng);
 switch(f){
  case major:return cx==Complexity::simple?0:cx==Complexity::colorful?(r<.5?11:(r<.75?3:18)):cx==Complexity::rich?(r<.6?3:13):(r<.5?13:20);
  case minor:return cx==Complexity::simple?1:cx==Complexity::colorful?(r<.6?4:1):cx==Complexity::rich?(r<.55?4:14):(r<.5?14:15);
  case dominant:return cx==Complexity::simple?(r<.6?0:2):cx==Complexity::colorful?2:cx==Complexity::rich?(r<.6?12:(r<.8?2:17)):(r<.4?16:(r<.6?12:(r<.8?21:22)));
  case dim7:return cx==Complexity::simple?5:7;
  case halfDim:return cx==Complexity::simple?5:6;
  case sus:return cx==Complexity::simple?10:17;
 }
 return 0;
}
// Next diatonic degree reached from `t` (or -1 when it is chromatic).
int degreeOf(const Token&t){return t.type==Token::diatonic?t.degree:t.type==Token::fixed&&t.chord.quality<0?t.chord.degree:-1;}
int rootOf(const Token&t,const std::vector<int>&iv){if(t.type==Token::diatonic)return iv[(size_t)t.degree];if(t.type==Token::chromatic)return t.offset;return -1;}
}

struct ProgressionGenerator::Plan { std::vector<Slot> slots; double weight{1.0}; int bars{4}; };

namespace {
template<class T> const T& pickWeighted(const std::vector<T>&items,const std::vector<double>&w,std::mt19937&rng){std::discrete_distribution<size_t>d(w.begin(),w.end());return items[d(rng)];}

Token approachTo(const Token&next,const std::vector<int>&iv,int E,const GenreProfile&P,bool minorKey,std::mt19937&rng,const Token&avoid){
 std::vector<std::string>opts;std::vector<double>w;
 const int d=degreeOf(next);const int r=next.type==Token::fixed?wrap(next.chord.root-0):rootOf(next,iv);
 auto addOpt=[&](std::string s,double weight){opts.push_back(std::move(s));w.push_back(weight);};
 if(d==0){addOpt("5",3);addOpt("7",minorKey?2:0.6);addOpt("4",1);if(E>=1)addOpt("V",minorKey?5:3);if(E>=1)addOpt("5s",1);}
 else if(d>0){addOpt(std::to_string((d+4)%7+1),2);addOpt(std::to_string((d+1)%7+1),1);addOpt(std::to_string((d+6)%7+1),1);if(E>=1)addOpt("V/"+std::to_string(d+1),3);}
 else{ // chromatic or fixed target: its dominant
  if(r>=0&&E>=1){opts.push_back("");w.push_back(3);}
  addOpt("5",1);
 }
 if(E>=2&&d>=0){addOpt("sub/"+std::to_string(d+1),P.moves.passing+(P.iiVPairs>0.4?1.0:0.2));addOpt("dim/"+std::to_string(d+1),P.moves.passing);}
 for(int tries=0;tries<6;++tries){
  const auto&pick=pickWeighted(opts,w,rng);Token t;
  if(pick.empty()){t.type=Token::chromatic;t.offset=wrap(r+7);t.family=dominant;t=normalise(t,iv);}else t=parseToken(pick,iv);
  if(t.key()!=avoid.key()&&t.key()!=next.key())return t;
 }
 Token t;t.type=Token::diatonic;t.degree=4;return t;
}

// MOVIMENTO: collapses or splits bars until the loop has the number of chords the genre and the knob ask for.
void applyMovement(std::vector<Slot>&slots,const GenerationSettings&s,const GenreProfile&P,int E,int bars,std::mt19937&rng,bool minorKey,int cap=maxChords){
 std::uniform_real_distribution<double>u(0,1);
 const int level=std::clamp(s.movement,0,4);
 auto collapseBar=[&](int bar){
  std::vector<Slot>out;for(auto&sl:slots){const int b=(int)std::floor(sl.start/4.0+1e-6);if(b!=bar){out.push_back(sl);continue;}
   if(std::abs(sl.start-4.0*bar)<1e-6){Slot k=sl;k.length=4.0;k.transition=false;out.push_back(k);}
   else if(!out.empty()&&std::floor(out.back().start/4.0+1e-6)<bar&&out.back().start+out.back().length>4.0*bar+1e-6){}  // covered by a longer chord
  }
  // a bar whose first chord started in the previous bar keeps that chord running
  slots.swap(out);
 };
 const double scale=bars/4.0;
 if(level==0){for(int b=0;b<bars;++b)collapseBar(b);return;}
 static constexpr double delta[]{0,-0.8,0,1.8,4.0};
 double want=P.chordsPerFourBars*scale+delta[level]*scale;if(level==4)want=std::max(want,1.75*bars);
 want=std::clamp(want,(double)bars*(level==1?0.75:1.0),(double)std::min(maxChords,bars*3));
 int target=(int)std::floor(want+u(rng));target=std::clamp(target,1,cap);
 // too many (a busy template on LEVE): collapse split bars, the last bar last
 for(int guard=0;guard<16&&(int)slots.size()>target;++guard){
  std::vector<int>split;for(int b=0;b<bars;++b){int n=0;for(auto&sl:slots)if((int)std::floor(sl.start/4.0+1e-6)==b)++n;if(n>1)split.push_back(b);}
  if(split.empty())break;std::sort(split.begin(),split.end(),[&](int a,int b2){return (a==bars-1)<(b2==bars-1);});
  collapseBar(split[(size_t)(u(rng)<.7?0:split.size()-1)]);
 }
 for(int guard=0;guard<40&&(int)slots.size()<target;++guard){
  // where: the end of each phrase first (turnaround), then any chord long enough to share its time
  std::vector<int>cand;std::vector<double>cw;
  for(int i=0;i<(int)slots.size();++i){const auto&sl=slots[(size_t)i];if(sl.length<2.0-1e-6||sl.token.type==Token::fixed||sl.transition)continue;if(slots[(size_t)((i+1)%slots.size())].transition)continue;
   const double end=sl.start+sl.length;const bool phraseEnd=std::fmod(end,16.0)<1e-6;cand.push_back(i);cw.push_back((phraseEnd?3.5:1.0)*(sl.length>=4?1.5:0.6));}
  if(cand.empty())break;
  const int idx=pickWeighted(cand,cw,rng);Slot X=slots[(size_t)idx];
  const Slot&N=slots[(size_t)((idx+1)%slots.size())];
  std::vector<int>types{0,1,2,3};std::vector<double>tw{P.moves.transition,P.moves.alternation,P.moves.suspension,E>=2?P.moves.passing:0.0};
  if(degreeOf(X.token)<0){tw[1]=0;tw[2]=0;}
  if(X.length<4.0-1e-6){tw[1]*=.3;tw[2]*=.3;}
  if(std::accumulate(tw.begin(),tw.end(),0.0)<=0)break;
  const int type=pickWeighted(types,tw,rng);
  std::vector<Slot>ins;
  if(type==0||type==3){
   double x=(type==0&&u(rng)<P.twoBeatTransition&&X.length>=4.0-1e-6)?2.0:1.0;if(X.length-x<1.0-1e-6)x=X.length/2.0;
   Slot A=X;A.length=X.length-x;ins.push_back(A);
   if(type==0&&E>=2&&x>=2.0&&u(rng)<P.iiVPairs&&degreeOf(N.token)>=0){
    const int d=degreeOf(N.token);Slot ii,V;ii.start=A.start+A.length;ii.length=x/2;V.start=ii.start+ii.length;V.length=x/2;ii.transition=V.transition=true;
    if(d==0){ii.token=parseToken(minorKey?"iiø":"2",HarmonyEngine::scaleIntervals(s.scale));V.token=parseToken("V",HarmonyEngine::scaleIntervals(s.scale));}
    else{const auto iv=HarmonyEngine::scaleIntervals(s.scale);ii.token=parseToken("ii/"+std::to_string(d+1),iv);V.token=parseToken("V/"+std::to_string(d+1),iv);}
    ins.push_back(ii);ins.push_back(V);
   }else{
    const auto iv=HarmonyEngine::scaleIntervals(s.scale);Slot T;T.start=A.start+A.length;T.length=x;T.transition=true;
    T.token=type==3&&degreeOf(N.token)>=0?parseToken("dim/"+std::to_string(degreeOf(N.token)+1),iv):approachTo(N.token,iv,E,P,minorKey,rng,X.token);
    ins.push_back(T);
   }
  }else if(type==1){
   const auto iv=HarmonyEngine::scaleIntervals(s.scale);const int d=degreeOf(X.token);
   const int step=P.alternationSteps.empty()?3:P.alternationSteps[(size_t)std::uniform_int_distribution<int>(0,(int)P.alternationSteps.size()-1)(rng)];
   const double half=X.length/2.0;Slot A=X;A.length=half;Slot B=X;B.start=X.start+half;B.length=half;B.transition=false;
   B.token=parseToken(std::to_string((d+step)%7+1),iv);if(B.token.key()==N.token.key())B.token=parseToken(std::to_string((d+(step==3?5:3))%7+1),iv);
   ins.push_back(A);ins.push_back(B);
  }else{
   const auto iv=HarmonyEngine::scaleIntervals(s.scale);const int d=degreeOf(X.token);
   const int fifth=wrap(iv[(size_t)((d+4)%7)]-iv[(size_t)d]);if(fifth!=7)continue;
   const double first=X.length>=4.0-1e-6?2.0:X.length/2.0;Slot A=X;A.length=first;A.token.susp=true;Slot B=X;B.start=X.start+first;B.length=X.length-first;B.token.susp=false;
   ins.push_back(A);ins.push_back(B);
  }
  slots.erase(slots.begin()+idx);slots.insert(slots.begin()+idx,ins.begin(),ins.end());
 }
}

// One chord per bar written twice in a row becomes one longer chord.
void mergeRepeats(std::vector<Slot>&slots){
 std::vector<Slot>out;for(const auto&sl:slots){if(!out.empty()&&out.back().token.key()==sl.token.key()&&!out.back().transition&&!sl.transition&&std::fmod(out.back().start,8.0)<1e-6&&out.back().length>=4-1e-6&&sl.length>=4-1e-6&&out.back().length<8-1e-6){out.back().length+=sl.length;continue;}out.push_back(sl);}
 slots.swap(out);
}
}

ProgressionGenerator::ProgressionGenerator(uint32_t seed):rng(seed){}
uint64_t ProgressionGenerator::nextIdentity(){return counter++;}
ChordKind ProgressionGenerator::chooseKind(const GenerationSettings&s,int position,int degree){auto w=kindWeights(s,position,degree);std::discrete_distribution<int>d(w.begin(),w.end());return(ChordKind)d(rng);}
uint64_t ProgressionGenerator::signature(const Progression&p)const{uint64_t h=1469598103934665603ull;auto mix=[&](uint64_t v){h^=v+1;h*=1099511628211ull;};mix((uint64_t)p.bars);mix((uint64_t)p.chordCount);for(int i=0;i<p.chordCount;++i){const auto&c=p.chords[(size_t)i];mix((uint64_t)c.root);mix((uint64_t)(c.quality+1));mix((uint64_t)c.kind);mix((uint64_t)std::llround(c.start*4));}return h;}
bool ProgressionGenerator::recentlyUsed(uint64_t v)const{return std::find(recentProgressions.begin(),recentProgressions.end(),v)!=recentProgressions.end();}
void ProgressionGenerator::remember(const Progression&p){recentProgressions.push_back(signature(p));while(recentProgressions.size()>64)recentProgressions.pop_front();}

Progression ProgressionGenerator::build(const GenerationSettings&s,const Plan&plan)const{
 auto&self=const_cast<ProgressionGenerator&>(*this);
 Progression p;p.settings=s;p.bars=plan.bars;p.chordCount=std::min<int>((int)plan.slots.size(),maxChords);
 const Complexity cx=HarmonyEngine::resolve(s);const Chord*prev=nullptr;
 for(int i=0;i<p.chordCount;++i){const auto&sl=plan.slots[(size_t)i];Chord c;
  if(sl.token.type==Token::fixed){c=sl.token.chord;if(!c.edited&&!sl.token.chord.name.empty()&&sl.token.forceDominant==false)c=HarmonyEngine::rebuild(s,c,prev,i);}
  else if(sl.token.type==Token::diatonic){
   ChordKind kind=sl.token.susp?ChordKind::sus4:sl.token.forceDominant?ChordKind::dominant7:self.chooseKind(s,i,sl.token.degree);
   if(sl.token.susp&&(cx==Complexity::rich||cx==Complexity::full)){const auto sc=HarmonyEngine::scaleNotes(s.key,s.scale);c=HarmonyEngine::buildChromaticChord(s,sc[(size_t)sl.token.degree],17,prev,i);}
   else if(sl.token.forceDominant&&(cx==Complexity::rich||cx==Complexity::full)){const auto sc=HarmonyEngine::scaleNotes(s.key,s.scale);c=HarmonyEngine::buildChromaticChord(s,sc[(size_t)sl.token.degree],qualityFor(dominant,cx,self.rng),prev,i);}
   else c=HarmonyEngine::buildChord(s,sl.token.degree,kind,prev,i);
  }else c=HarmonyEngine::buildChromaticChord(s,s.key+sl.token.offset,qualityFor(sl.token.family,cx,self.rng),prev,i);
  c.start=sl.start;c.length=sl.length;c.transition=sl.transition;c.function=HarmonyEngine::functionOf(s,c);
  if(sl.token.type==Token::fixed){c.form=sl.token.chord.form;c.inversion=sl.token.chord.inversion;c.octave=sl.token.chord.octave;c.edited=sl.token.chord.edited;}
  p.chords[(size_t)i]=c;prev=&p.chords[(size_t)i];
 }
 return p;
}

// The evaluator: genre fit, a singing top line, smooth voices, a loop that returns, no dead repeats.
double ProgressionGenerator::score(const Progression&p,double templateWeight)const{
 double sc=std::log(templateWeight+1.0)*4.0;const int n=p.chordCount;if(n==0)return -1e9;
 std::vector<int>tops;for(int i=0;i<n;++i){const auto&c=p.chords[(size_t)i];int t=0;for(int k=0;k<c.noteCount;++k)t=std::max(t,c.notes[(size_t)k]);tops.push_back(t);}
 for(int i=1;i<n;++i)sc-=HarmonyEngine::movement(p.chords[(size_t)(i-1)],p.chords[(size_t)i])*0.06;
 for(int i=0;i<n;++i){const int d=std::abs(tops[(size_t)i]-tops[(size_t)((i+n-1)%n)]);sc+=d==0?0.6:d<=2?2.0:d<=4?1.2:d<=7?0.0:-(d-7)*1.2;}
 const int hi=*std::max_element(tops.begin(),tops.end()),lo=*std::min_element(tops.begin(),tops.end());if(hi-lo>12)sc-=(hi-lo-12)*1.0;
 {int at=-1,count=0;for(int i=0;i<n;++i)if(tops[(size_t)i]==hi){++count;at=i;}if(count==1&&at>0&&at<n-1)sc+=2.0;}
 for(int i=1;i<n;++i){const auto&a=p.chords[(size_t)(i-1)];const auto&b=p.chords[(size_t)i];if(a.name==b.name)sc-=8.0;else if(a.root==b.root&&!(a.kind==ChordKind::sus4||a.kind==ChordKind::sus2||a.quality==17||a.quality==9||a.quality==10))sc-=4.0;}
 if(n>1){const auto&last=p.chords[(size_t)(n-1)];const auto&first=p.chords[(size_t)0];
  if(last.name==first.name)sc-=6.0;
  if(first.function==Function::tonic&&last.function!=Function::tonic)sc+=2.0;}
 for(int i=0;i<n;++i){const auto&c=p.chords[(size_t)i];if(!c.transition)continue;const auto&next=p.chords[(size_t)((i+1)%n)];const int fall=wrap(c.root-next.root);
  if(fall==7||fall==1||fall==11)sc+=1.5;if(c.name==next.name)sc-=6.0;}
 return sc;
}

Progression ProgressionGenerator::generate(const GenerationSettings&s,const Progression*current,const std::array<bool,maxChords>&locked,int bars){
 bars=bars>=8?8:(bars<=2?2:4);
 const auto&P=profileFor(s.style);const auto iv=HarmonyEngine::scaleIntervals(s.scale);const bool minorKey=wrap(iv[2])==3;
 const int E=effectiveTension(s);
 const auto&primary=minorKey?(P.minor.empty()?P.major:P.minor):(P.major.empty()?P.minor:P.major);
 bool anyLocked=false;if(current&&current->bars==bars)for(int i=0;i<current->chordCount;++i)anyLocked|=locked[(size_t)i];
 std::uniform_real_distribution<double>jitter(-2.0,2.0),u(0,1);
 // which templates the TENSÃO allows, weighted by the vibe
 std::vector<std::vector<Slot>>parsed;std::vector<double>tw;
 for(const auto&t:primary){auto sl=parseBars(t.bars,iv);if(!tensionAllows(sl,E))continue;double w=t.weight*moodFactor(s,sl);if(E>=2&&outsideCount(sl)>0)w*=1.4;parsed.push_back(std::move(sl));tw.push_back(w);}
 if(parsed.empty()){parsed.push_back(parseBars("1|6|4|5",iv));tw.push_back(1.0);}
 auto makeHalf=[&](double offset,size_t&which){which=std::discrete_distribution<size_t>(tw.begin(),tw.end())(rng);auto sl=parsed[which];for(auto&x:sl)x.start+=offset;return sl;};
 Progression best;double bestScore=-1e18;
 for(int attempt=0;attempt<180;++attempt){
  Plan plan;plan.bars=bars;size_t which=0;
  if(anyLocked){
   // keep the harmonic rhythm: each chord takes the template chord sounding at its start
   auto half=makeHalf(0.0,which);plan.weight=tw[which];
   for(int i=0;i<current->chordCount;++i){const auto&c=current->chords[(size_t)i];Slot sl;sl.start=c.start;sl.length=c.length;sl.transition=c.transition;
    if(locked[(size_t)i]){sl.token.type=Token::fixed;sl.token.chord=c;}
    else{const double at=std::fmod(c.start,16.0);for(const auto&h:half)if(h.start<=at+1e-6)sl.token=h.token;}
    plan.slots.push_back(sl);}
   for(size_t i=0;i<plan.slots.size();++i)if(plan.slots[i].transition&&plan.slots[i].token.type!=Token::fixed)plan.slots[i].token=approachTo(plan.slots[(i+1)%plan.slots.size()].token,iv,E,P,minorKey,rng,plan.slots[i>0?i-1:0].token);
  }else{
   auto half=makeHalf(0.0,which);plan.weight=tw[which];
   if(bars==2){std::vector<Slot>two;for(auto&x:half)if(x.start<8.0-1e-6){two.push_back(x);two.back().length=std::min(x.length,8.0-x.start);}half.swap(two);}
   mergeRepeats(half);
   applyMovement(half,s,P,E,std::min(bars,4),rng,minorKey,bars==8?7:maxChords);
   plan.slots=half;
   if(bars==8){
    std::vector<Slot>second;
    if(u(rng)<P.answerIsRepeat){
     // A A': the answer keeps the first three bars and closes differently
     for(auto x:half){if(x.start<12.0-1e-6){x.start+=16.0;x.length=std::min(x.length,28.0-x.start);second.push_back(x);}}
     std::vector<std::string>cad(P.cadences.begin(),P.cadences.end());std::shuffle(cad.begin(),cad.end(),rng);
     std::string lastBarKey;for(auto&x:half)if(x.start>=12.0-1e-6)lastBarKey+=x.token.key()+",";
     for(const auto&c:cad){auto cs=parseBars(c,iv,28.0);std::string k;for(auto&x:cs)k+=x.token.key()+",";if(k==lastBarKey||!tensionAllows(cs,E))continue;for(auto&x:cs)x.transition=x.length<4.0-1e-6&&&x!=&cs.front();second.insert(second.end(),cs.begin(),cs.end());break;}
     if(second.empty()||second.back().start<28.0-1e-6){for(auto x:half)if(x.start>=12.0-1e-6){x.start+=16.0;second.push_back(x);}}
    }else{size_t w2=0;second=makeHalf(16.0,w2);mergeRepeats(second);for(auto&x:second)x.start-=16.0;applyMovement(second,s,P,E,4,rng,minorKey,maxChords-(int)half.size());for(auto&x:second)x.start+=16.0;plan.weight=(plan.weight+tw[w2])/2.0;}
    plan.slots.insert(plan.slots.end(),second.begin(),second.end());
   }
  }
  if(s.movement<=0&&!anyLocked){
   // PARADO: one chord per bar, whatever the cadence added
   std::vector<Slot>kept;for(const auto&x:plan.slots)if(std::fmod(x.start,4.0)<1e-6)kept.push_back(x);
   for(size_t k=0;k<kept.size();++k){kept[k].length=(k+1<kept.size()?kept[k+1].start:bars*4.0)-kept[k].start;kept[k].transition=false;}
   plan.slots.swap(kept);
  }
  if((int)plan.slots.size()>maxChords)continue;
  auto p=build(s,plan);
  if(!HarmonyEngine::valid(p)||recentlyUsed(signature(p)))continue;
  if(current&&signature(p)==signature(*current))continue;
  const double sc=score(p,plan.weight)+jitter(rng);
  if(sc>bestScore){bestScore=sc;best=p;}
 }
 if(bestScore<-1e17){if(!recentProgressions.empty()||anyLocked){recentProgressions.clear();return generate(s,nullptr,{},bars);}
  Plan plan;plan.bars=bars;for(int b=0;b<bars;++b){Slot sl;sl.start=4.0*b;sl.length=4.0;static constexpr int fallbackDegrees[]{0,5,3,4};sl.token.degree=fallbackDegrees[b%4];plan.slots.push_back(sl);}best=build(s,plan);}
 best.identity=nextIdentity();remember(best);return best;
}

Progression ProgressionGenerator::variation(const Progression&p,const std::array<bool,maxChords>&locked){
 const auto&s=p.settings;const auto iv=HarmonyEngine::scaleIntervals(s.scale);const bool minorKey=wrap(iv[2])==3;const auto&P=profileFor(s.style);const int E=effectiveTension(s);
 std::uniform_real_distribution<double>u(0,1),jitter(-1.5,1.5);
 static const std::array<std::vector<int>,3>sameJob{{{0,2,5},{1,3},{4,6}}};
 Progression best;double bestScore=-1e18;const uint64_t original=signature(p);
 for(int attempt=0;attempt<60;++attempt){
  Plan plan;plan.bars=p.bars;
  for(int i=0;i<p.chordCount;++i){const auto&c=p.chords[(size_t)i];Slot sl;sl.start=c.start;sl.length=c.length;sl.transition=c.transition;sl.token.type=Token::fixed;sl.token.chord=c;plan.slots.push_back(sl);}
  int changed=0;
  for(int i=0;i<p.chordCount;++i){if(locked[(size_t)i]||p.chords[(size_t)i].edited)continue;if(u(rng)>0.42)continue;auto&sl=plan.slots[(size_t)i];const auto&c=p.chords[(size_t)i];
   if(sl.transition){sl.token=approachTo(plan.slots[(size_t)((i+1)%p.chordCount)].token,iv,E,P,minorKey,rng,sl.token);++changed;continue;}
   if(c.quality<0){
    if(u(rng)<.35){sl.token=Token{};sl.token.type=Token::diatonic;sl.token.degree=c.degree;++changed;continue;}   // same chord, new colour
    for(const auto&group:sameJob)if(std::find(group.begin(),group.end(),c.degree)!=group.end()){std::vector<int>others;for(int d:group)if(d!=c.degree)others.push_back(d);
     if(!others.empty()){sl.token=Token{};sl.token.type=Token::diatonic;sl.token.degree=others[(size_t)std::uniform_int_distribution<int>(0,(int)others.size()-1)(rng)];++changed;}}
   }else{sl.token=Token{};sl.token.type=Token::chromatic;sl.token.offset=wrap(c.root-s.key);
    const auto&ivq=chromaticQualityIntervals(c.quality);sl.token.family=ivq.size()>=4&&wrap(ivq[1])==4&&wrap(ivq[3])==10?dominant:wrap(ivq[1])==3?(ivq.size()>2&&wrap(ivq[2])==6?halfDim:minor):major;++changed;}
  }
  if(changed==0)continue;
  auto q=build(s,plan);q.bars=p.bars;
  if(!HarmonyEngine::valid(q)||signature(q)==original)continue;
  const double sc=score(q,1.0)+jitter(rng)-(recentlyUsed(signature(q))?6.0:0.0);
  if(sc>bestScore){bestScore=sc;best=q;}
 }
 if(bestScore<-1e17)return generate(s,&p,locked,p.bars);
 best.identity=nextIdentity();remember(best);return best;
}

Progression ProgressionGenerator::resize(const Progression&p,int bars){
 bars=bars>=8?8:(bars<=2?2:4);
 if(bars==p.bars)return p;
 if(bars<p.bars){
  Progression o=p;o.bars=bars;int n=0;const double end=bars*4.0;
  for(int i=0;i<p.chordCount;++i){auto c=p.chords[(size_t)i];if(c.start>=end-1e-6)break;c.length=std::min(c.length,end-c.start);o.chords[(size_t)n++]=c;}
  o.chordCount=std::max(1,n);o.identity=nextIdentity();return o;
 }
 // grow: keep what is there, write the rest
 Progression cur=p;
 while(cur.bars<bars){
  const int target=cur.bars*2;const double offset=cur.bars*4.0;
  Progression best;double bestScore=-1e18;
  for(int attempt=0;attempt<80;++attempt){
   auto fresh=generate(p.settings,nullptr,{},target>=8?4:target);
   Plan plan;plan.bars=target;
   for(int i=0;i<cur.chordCount;++i){Slot sl;sl.start=cur.chords[(size_t)i].start;sl.length=cur.chords[(size_t)i].length;sl.transition=cur.chords[(size_t)i].transition;sl.token.type=Token::fixed;sl.token.chord=cur.chords[(size_t)i];plan.slots.push_back(sl);}
   std::uniform_real_distribution<double>u(0,1);
   const bool answer=target==8&&u(rng)<profileFor(p.settings.style).answerIsRepeat;
   if(answer){
    // A A': repeat the first three bars, then the new loop's last bar as the new ending
    for(int i=0;i<cur.chordCount;++i){const auto&c=cur.chords[(size_t)i];if(c.start>=offset-4.0-1e-6)continue;Slot sl;sl.start=c.start+offset;sl.length=std::min(c.length,offset-4.0-c.start);sl.transition=c.transition;sl.token.type=Token::fixed;sl.token.chord=c;plan.slots.push_back(sl);}
    for(int i=0;i<fresh.chordCount;++i){const auto&c=fresh.chords[(size_t)i];if(c.start<fresh.bars*4.0-4.0-1e-6)continue;Slot sl;sl.start=c.start-(fresh.bars*4.0-4.0)+offset*2-4.0;sl.length=c.length;sl.transition=c.transition;sl.token.type=Token::fixed;sl.token.chord=c;plan.slots.push_back(sl);}
   }else{
    for(int i=0;i<fresh.chordCount;++i){const auto&c=fresh.chords[(size_t)i];if(c.start>=offset-1e-6)break;Slot sl;sl.start=c.start+offset;sl.length=std::min(c.length,offset-c.start);sl.transition=c.transition;sl.token.type=Token::fixed;sl.token.chord=c;plan.slots.push_back(sl);}
   }
   if((int)plan.slots.size()>maxChords)continue;
   auto q=build(p.settings,plan);q.bars=target;
   // the copied chords are re-voiced for the new neighbours (hand edits stay)
   for(int i=cur.chordCount;i<q.chordCount;++i)q.chords[(size_t)i]=HarmonyEngine::rebuild(q.settings,q.chords[(size_t)i],&q.chords[(size_t)(i-1)],i);
   if(!HarmonyEngine::valid(q))continue;
   const double sc=score(q,1.0);
   if(sc>bestScore){bestScore=sc;best=q;}
   if(attempt>=20&&bestScore>-1e17)break;
  }
  if(bestScore<-1e17)return generate(p.settings,nullptr,{},bars);
  cur=best;
 }
 cur.identity=nextIdentity();remember(cur);return cur;
}

Progression ProgressionGenerator::regenerateChord(const Progression&p,int index){
 Progression o=p;if(index<0||index>=p.chordCount)return o;
 const auto&s=p.settings;const auto iv=HarmonyEngine::scaleIntervals(s.scale);const bool minorKey=wrap(iv[2])==3;const int E=effectiveTension(s);
 struct Option{Chord chord;double score;uint64_t id;};std::vector<Option>options;
 const Chord*prev=index>0?&p.chords[(size_t)(index-1)]:nullptr;
 auto consider=[&](Chord c){c.start=p.chords[(size_t)index].start;c.length=p.chords[(size_t)index].length;c.transition=p.chords[(size_t)index].transition;
  c.form=p.chords[(size_t)index].form;c.function=HarmonyEngine::functionOf(s,c);
  Progression q=p;q.chords[(size_t)index]=c;
  const uint64_t id=std::hash<std::string>{}(c.name);options.push_back({c,score(q,1.0),id});};
 auto dw=degreeWeights(s);
 for(int d=0;d<7;++d){auto kw=kindWeights(s,index,d);for(int k=0;k<(int)ChordKind::count;++k){if(kw[(size_t)k]<.5)continue;auto c=HarmonyEngine::buildChord(s,d,(ChordKind)k,prev,index);consider(c);options.back().score+=std::log1p(kw[(size_t)k])+std::log1p(dw[(size_t)d])*.5;}}
 if(p.chords[(size_t)index].transition||E>=2){const auto&next=p.chords[(size_t)((index+1)%p.chordCount)];
  for(int q:{2,12,17,21})consider(HarmonyEngine::buildChromaticChord(s,next.root+7,q,prev,index));
  if(E>=2)consider(HarmonyEngine::buildChromaticChord(s,next.root+1,2,prev,index));}
 (void)minorKey;
 std::sort(options.begin(),options.end(),[](const Option&a,const Option&b){return a.score>b.score;});
 auto&history=recentChordChoices[(size_t)index];const uint64_t current=std::hash<std::string>{}(p.chords[(size_t)index].name);
 const Option*selected=nullptr;const size_t top=std::min<size_t>(options.size(),12);size_t start=chordCursor[(size_t)index]++%std::max<size_t>(1,top);
 for(size_t n=0;n<top;++n){const auto&c=options[(start+n)%top];if(c.id!=current&&std::find(history.begin(),history.end(),c.id)==history.end()){selected=&c;break;}}
 if(!selected){history.clear();for(auto&c:options)if(c.id!=current){selected=&c;break;}}
 if(!selected)return o;
 o.chords[(size_t)index]=selected->chord;o.chords[(size_t)index].inversion=0;o.chords[(size_t)index].octave=0;
 for(int i=index+1;i<o.chordCount;++i)o.chords[(size_t)i]=HarmonyEngine::rebuild(o.settings,o.chords[(size_t)i],&o.chords[(size_t)(i-1)],i);
 o.identity=nextIdentity();history.push_back(selected->id);while(history.size()>32)history.pop_front();remember(o);return o;
}

namespace {
// The chord's base: its third (3, 4, or 2/5 for sus), its fifth (6, 7, 8, or -1 when the voicing leaves it out)
// and whether it has a seventh (10 minor, 11 major, 9 for dim7).
struct Base { int third{-1}; int fifth{-1}; int seventh{-1}; };
Base baseOf(const std::vector<int>&iv){Base b;for(int x:iv){const int d=wrap(x);if(x==0)continue;
  if(b.third<0&&(d==3||d==4))b.third=d;if(b.fifth<0&&(d==6||d==7||d==8)&&x<12)b.fifth=d;if(b.seventh<0&&(d==10||d==11||(d==9&&x<12)))b.seventh=d;}
 if(b.third<0)for(int x:iv){const int d=wrap(x);if(x<12&&(d==2||d==5)){b.third=d;break;}}
 return b;}
std::vector<int> intervalsOf(const GenerationSettings&s,const Chord&c){
 if(c.quality>=0)return chromaticQualityIntervals(c.quality);
 return chordIntervals(HarmonyEngine::scaleNotes(s.key,s.scale),c.degree,c.kind);}
bool sameBase(const Base&a,const Base&b){
 if(a.third!=b.third)return false;
 if(a.fifth>=0&&b.fifth>=0&&a.fifth!=b.fifth)return false;
 // a dominant stays dominant, a plain major or minor chord does not turn into a dominant
 if((a.seventh==10&&a.third==4)!=(b.seventh==10&&b.third==4))return false;
 if((a.seventh==9&&a.fifth==6)!=(b.seventh==9&&b.fifth==6))return false;
 return true;}
}

Progression ProgressionGenerator::recolor(const Progression&p,const GenerationSettings&settings,const std::array<bool,maxChords>&locked){
 Progression o=p;GenerationSettings s=settings;s.key=p.settings.key;s.scale=p.settings.scale;o.settings=s;
 const Complexity cx=HarmonyEngine::resolve(s);
 for(int i=0;i<o.chordCount;++i){
  const Chord old=p.chords[(size_t)i];if(old.edited||locked[(size_t)i])continue;
  Base want=baseOf(intervalsOf(p.settings,old));
  // a borrowed major chord that falls a fifth into the next one is a secondary dominant: its colour is the dominant one
  if(old.quality>=0&&want.third==4&&want.seventh<0&&want.fifth!=8&&p.chordCount>1&&wrap(p.chords[(size_t)((i+1)%p.chordCount)].root-old.root)==5)want.seventh=10;
  const Chord*prev=i>0?&o.chords[(size_t)(i-1)]:nullptr;Chord c=old;bool found=false;
  for(int attempt=0;attempt<24&&!found;++attempt){
   Chord t;
   if(old.quality<0){ChordKind k=cx==Complexity::simple?ChordKind::triad:chooseKind(s,i,old.degree);
    if(attempt>=16)k=attempt%2?ChordKind::seventh:ChordKind::triad;
    if(k==ChordKind::eleventh&&want.third==4)continue;   // an 11th on a major third rubs
    if(baseOf(chordIntervals(HarmonyEngine::scaleNotes(s.key,s.scale),old.degree,k)).third!=want.third&&attempt<16)continue;
    t=HarmonyEngine::buildChord(s,old.degree,k,prev,i);}
   else{Family f=want.third==3?(want.fifth==6?(want.seventh==9?dim7:halfDim):minor):want.third==4?(want.seventh==10?dominant:major):sus;
    int q=qualityFor(f,cx,rng);if(attempt>=16)q=f==dominant&&old.quality==0?2:old.quality;
    t=HarmonyEngine::buildChromaticChord(s,old.root,q,prev,i);}
   // diatonic sevenths stay in the scale (V gets its b7, I its maj7), so only the third and fifth are checked there
   Base got=baseOf(intervalsOf(s,t));if(old.quality<0&&t.quality<0){got.seventh=want.seventh;}
   if(wrap(t.root)!=wrap(old.root)||!sameBase(want,got))continue;
   c=t;found=true;}
  if(!found)c=HarmonyEngine::rebuild(s,old,prev,i);
  c.start=old.start;c.length=old.length;c.transition=old.transition;c.form=old.form;c.inversion=old.inversion;c.octave=old.octave;c.velocity=old.velocity;
  if(found){GenerationSettings local=s;if(c.form>=0&&c.form<(int)Voicing::count)local.voicing=(Voicing)c.form;
   c=c.quality>=0?HarmonyEngine::buildChromaticChord(local,c.root,c.quality,prev,i):HarmonyEngine::buildChord(local,c.degree,c.kind,prev,i);
   c.start=old.start;c.length=old.length;c.transition=old.transition;c.form=old.form;c.inversion=old.inversion;c.octave=old.octave;c.velocity=old.velocity;applyShape(c);}
  c.function=HarmonyEngine::functionOf(s,c);
  o.chords[(size_t)i]=c;}
 o.identity=nextIdentity();return o;
}

std::vector<Alternative> ProgressionGenerator::alternatives(const Progression&p,int index)const{
 std::vector<Alternative>out;if(index<0||index>=p.chordCount)return out;
 const auto&s=p.settings;const auto&c=p.chords[(size_t)index];const Chord*prev=index>0?&p.chords[(size_t)(index-1)]:nullptr;
 const auto&next=p.chords[(size_t)((index+1)%p.chordCount)];const auto sc=HarmonyEngine::scaleNotes(s.key,s.scale);const auto iv=HarmonyEngine::scaleIntervals(s.scale);
 const bool minorKey=wrap(iv[2])==3;
 std::set<std::string>names{c.name};
 auto offer=[&](Chord a,const char*why){if(a.noteCount<3||!names.insert(a.name).second||out.size()>=4)return;a.start=c.start;a.length=c.length;a.transition=c.transition;a.form=c.form;a.function=HarmonyEngine::functionOf(s,a);out.push_back({a,why});};
 // simpler
 if(c.quality<0){if(c.kind!=ChordKind::triad)offer(HarmonyEngine::buildChord(s,c.degree,ChordKind::triad,prev,index),"mais simples");
  else offer(HarmonyEngine::buildChord(s,c.degree,ChordKind::seventh,prev,index),"com sétima");}
 else{const auto&q=chromaticQualityIntervals(c.quality);offer(HarmonyEngine::buildChromaticChord(s,c.root,wrap(q.size()>1?q[1]:4)==3?1:0,prev,index),"mais simples");}
 // same job, another degree
 {static const std::array<std::vector<int>,3>groups{{{0,2,5},{1,3},{4,6}}};const int d=c.degree;
  for(const auto&g:groups)if(std::find(g.begin(),g.end(),d)!=g.end())for(int o:g)if(o!=d){const auto k=c.quality<0&&c.kind!=ChordKind::triad?ChordKind::seventh:ChordKind::triad;offer(HarmonyEngine::buildChord(s,o,k,prev,index),"mesma função");break;}}
 // borrowed from the parallel key
 {const int fromKey=wrap(c.root-s.key);
  if(!minorKey){if(fromKey==5)offer(HarmonyEngine::buildChromaticChord(s,c.root,c.kind==ChordKind::triad?1:4,prev,index),"empréstimo");
   else offer(HarmonyEngine::buildChromaticChord(s,s.key+(fromKey==9?8:10),c.kind==ChordKind::triad?0:3,prev,index),"empréstimo");}
  else{if(fromKey==7)offer(HarmonyEngine::buildChromaticChord(s,c.root,2,prev,index),"V maior");
   else if(fromKey==5)offer(HarmonyEngine::buildChromaticChord(s,c.root,0,prev,index),"IV dórico");
   else offer(HarmonyEngine::buildChromaticChord(s,s.key+1,c.kind==ChordKind::triad?0:3,prev,index),"empréstimo frígio");}}
 // richer
 if(c.quality<0)offer(HarmonyEngine::buildChord(s,c.degree,c.kind==ChordKind::ninth?ChordKind::eleventh:ChordKind::ninth,prev,index),"mais rico");
 else offer(HarmonyEngine::buildChromaticChord(s,c.root,c.quality==2?12:c.quality==4?14:c.quality==3?13:c.quality,prev,index),"mais rico");
 // leads into the next chord
 offer(HarmonyEngine::buildChromaticChord(s,next.root+7,2,prev,index),"prepara o próximo");
 (void)sc;
 return out;
}

const char* scaleName(ScaleType x){static const char*n[]{"MAIOR","MENOR NATURAL","MENOR HARMÔNICA","MENOR MELÓDICA","DÓRICA","FRÍGIA","LÍDIA","MIXOLÍDIA","FRÍGIA DOMINANTE"};return n[(int)x];}
const char* styleName(Style x){static const char*n[]{"PADRÃO","POP","TRAP","HIP-HOP","R&B","EDM","HOUSE","LO-FI","PHONK","INDIE","FUNK BRASILEIRO","LATIN","CINEMATIC","JAZZ","REGGAETON","AFROBEATS","NEO SOUL"};return n[std::clamp((int)x,0,(int)Style::count-1)];}
const char* moodName(Mood x){static const char*n[]{"PADRÃO","MELANCÓLICO","EMOCIONAL","ATMOSFÉRICO","DIVERTIDO","SOMBRIO","ROMÂNTICO","NOSTÁLGICO","ESPERANÇOSO","MISTERIOSO","TENSO","ÉPICO","AGRESSIVO"};return n[(int)x];}
const char* complexityName(Complexity x){static const char*n[]{"SIMPLES","COLORIDO","RICO","SOFISTICADO","AUTOMÁTICO"};return n[(int)x];}
const char* tensionName(Tension x){static const char*n[]{"AUTOMÁTICA","LEVE","MÉDIA","ALTA","NENHUMA"};return n[(int)x];}
const char* voicingName(Voicing x){static const char*n[]{"PADRÃO","FECHADO","ABERTO","INVERTER","DROP 2","SPREAD"};return n[(int)x];}
const char* timbreName(Timbre x){static const char*n[]{"PIANO","PIANO CINEMA","PIANO LO-FI","RHODES","RHODES SUITCASE","WURLITZER","PIANO FM 80s","VIBRAFONE","ÓRGÃO HOUSE","PAD QUENTE","CORDAS","STAB DEEP","CORDAS DRILL","PAD ESCURO","PAD JUNO","PAD DARK TRAP","SYNTHWAVE","SUPERSAW EDM","SAW STAB","CLAV","BELL KEYS","CHIPTUNE","8-BIT ARPEJO","GAME BOY"};return n[(int)x];}
const char* functionName(Function f){static const char*n[]{"TÔNICA","SUBDOMINANTE","DOMINANTE"};return n[(int)f];}
}
