#pragma once
// Parámetros y presets de fábrica (C++ puro, sin JUCE, para poder probarlos aparte).
namespace rp {
enum P { Type, Mix, Decay, PreDelay, Size, Damping, Width, Level, LowCut, LowFreq, LowGain,
         MidFreq, MidGain, HighFreq, HighGain, HighCut, Rate, Depth, Diffusion, Early, Bypass, NumParams };

struct Info { const char* id; const char* name; float min, max, def, centre; }; // centre = valor a mitad de recorrido (0 = lineal)
inline const Info info[NumParams] = {
 {"type","Type",0,7,0,0},            {"mix","Mix",0,100,40,0},          {"decay","Decay",0.1f,10,1.8f,1.8f},
 {"predelay","Pre Delay",0,200,20,50},{"size","Size",0,100,70,0},        {"damping","Damping",0,100,50,0},
 {"width","Width",0,150,100,0},      {"level","Level",-24,12,0,0},      {"lowcut","Low Cut",20,1000,20,140},
 {"lowfreq","Low Freq",40,400,80,126},{"lowgain","Low Gain",-12,12,5.5f,0},{"midfreq","Mid Freq",200,5000,1200,1000},
 {"midgain","Mid Gain",-12,12,1,0},  {"highfreq","High Freq",2000,16000,11000,5600},{"highgain","High Gain",-12,12,2,0},
 {"highcut","High Cut",1000,20000,12000,6000},{"rate","Mod Rate",0.05f,5,0.3f,0.8f},{"depth","Mod Depth",0,100,25,0},
 {"diffusion","Diffusion",0,100,70,0},{"early","Early Reflections",0,100,50,0},{"bypass","Bypass",0,1,0,0}
};
inline const char* typeNames[8] = {"Drum Room","Drum Hall","Percussion Plate","Percussion Hall",
                                   "Short Reverb","Long Reverb","Ambient Perc","Vintage Room"};
// Ajustes que se cargan al elegir un tipo en la interfaz: decay, predelay, size, damping, diffusion, early
inline const float typeDefaults[8][6] = {
 {1.8f,20,70,50,70,50},{2.8f,28,80,45,75,35},{1.9f,8,55,28,92,15},{3.2f,30,75,48,80,35},
 {0.6f,5,35,55,65,70},{5.5f,40,90,42,82,25},{4.2f,55,85,35,95,10},{1.4f,14,50,78,55,65}};

struct Preset { const char* name; float type, mix, decay, pre, size, damp, width, lowCut, lowG, midG, highG, highCut, depth, diff, early; };
inline const Preset presets[] = {
 {"Kick Tight Room",   0,18,0.5f, 4,30,65, 60,120, 1,-3, 0, 6000, 8,65,70},
 {"Kick Deep Space",   1,22,2.4f,30,75,70, 90, 90, 2,-4,-2, 5000,15,80,30},
 {"Snare Plate",       2,30,1.6f,12,55,30,110,180, 0, 0, 2,12000,18,90,15},
 {"Snare Big Hall",    1,32,3.0f,35,85,45,125,160, 0,-1, 1,10000,22,80,35},
 {"Snare Short Room",  4,28,0.7f, 8,40,45, 90,150, 0, 1, 1,11000,10,70,70},
 {"Tom Room",          0,25,1.1f,12,55,55,100, 90, 2,-2, 0, 9000,14,70,55},
 {"Tom Arena",         1,35,3.6f,40,95,50,135, 80, 2,-2, 0, 8500,20,78,40},
 {"Toms Big Impact",   5,30,2.8f,55,90,55,130, 70, 4,-3, 1, 9000,20,75,55},
 {"Cymbal Wash",       6,30,4.5f,25,85,30,145,500,-4, 0, 1,14000,35,95,10},
 {"Hi-Hat Short",      4,18,0.35f,2,25,35, 80,600,-3, 0, 1,13000, 5,60,75},
 {"Shaker Room",       0,22,0.8f,10,45,40,115,400,-2, 0, 2,13000,15,75,55},
 {"Tambourine Space",  6,25,2.2f,30,70,35,140,450,-3,-1, 1,12500,30,90,20},
 {"Conga Room",        0,26,1.2f,14,50,52,105,100, 1, 1, 0,10000,12,70,60},
 {"Bongo Hall",        3,28,2.3f,24,70,48,120,150, 0, 1, 1,11000,18,80,35},
 {"Percussion Plate",  2,32,1.8f,10,55,30,115,200, 0, 0, 2,13000,20,92,15},
 {"Latin Percussion",  3,24,1.5f,18,60,45,120,160, 0, 1, 1,12000,16,75,50},
 {"Gospel Drums",      1,27,2.2f,32,72,42,120,110, 2,-2, 2,12000,20,80,45},
 {"Ambient Drums",     6,45,5.0f,60,88,40,140,130, 0,-2, 0, 9000,40,95,12},
 {"Vintage Percussion",7,35,1.5f,16,50,75, 80,180, 1, 2,-4, 6000,30,55,65},
 {"Massive Drum Hall", 5,40,6.5f,45,100,45,150,100, 2,-2, 0, 9000,28,85,30}};
constexpr int numPresets = (int) (sizeof(presets) / sizeof(presets[0]));

inline void defaults(float* v) { for (int i = 0; i < NumParams; ++i) v[i] = info[i].def; }
inline void applyPreset(const Preset& s, float* v) {
  defaults(v);
  const int ids[] = {Type,Mix,Decay,PreDelay,Size,Damping,Width,LowCut,LowGain,MidGain,HighGain,HighCut,Depth,Diffusion,Early};
  const float val[] = {s.type,s.mix,s.decay,s.pre,s.size,s.damp,s.width,s.lowCut,s.lowG,s.midG,s.highG,s.highCut,s.depth,s.diff,s.early};
  for (int i = 0; i < 15; ++i) v[ids[i]] = val[i];
}
}
