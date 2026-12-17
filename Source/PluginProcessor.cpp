#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <complex>

namespace
{
const juce::StringArray bandIDs { "HPF", "LOW", "LOWMID", "MID", "HIGHMID", "HIGH", "LPF" };
constexpr int fftHopSize = AnalogEQAudioProcessor::fftSize;
const juce::StringArray factoryPresetCategoryNames {
    "Drums", "Guitars", "Bass", "Vocal", "Mix", "Mastering", "Creative FX"
};

struct FactoryPreset
{
    const char* name;
    const char* description;
    float drive, saturation, output;
    std::array<float, 7> frequency;
    std::array<float, 7> gain;
    std::array<float, 7> q;
    int instrument = -1; // 0 = guitar, 1 = bass
    int stringCount = 0;
    const char* tuningName = nullptr;
};

int getFactoryPresetCategory(const FactoryPreset& preset)
{
    const juce::String name(preset.name);

    if (name.startsWith("DRUMS |"))
        return 0;

    if (name.startsWith("BASS |") || name == "METAL | Bass Grind"
        || name == "ROCK | Classic Bass")
        return 2;

    if (name.startsWith("VOCAL |") || name == "Warm Vocal")
        return 3;

    if (name.startsWith("MASTERING |") || name == "Gentle Master")
        return 5;

    if (name.startsWith("FX |"))
        return 6;

    if (name.startsWith("MIX |") || name == "Init / Flat"
        || name == "Air & Clarity" || name == "Punchy Mix")
        return 4;

    return 1; // Guitar-oriented profiles: Metal, Rock, extended range, Tube and Modern.
}


// Profiles are starting points for different sources and arrangements.
// Values are intentionally moderate; the correct setting depends on the recording,
// tuning, pickups, microphone, arrangement and gain staging.
const std::array<FactoryPreset, 107> factoryPresets {{
    { "Init / Flat", "Neutral starting point with no added EQ or saturation.", 0.0f, 0.0f, 0.0f,
      {{35, 100, 350, 1800, 5000, 12000, 19000}},
      {{0, 0, 0, 0, 0, 0, 0}},
      {{0.707f, 0.8f, 1.0f, 1.0f, 1.0f, 0.707f, 0.707f}} },
    { "Warm Vocal", "Gentle warmth, presence and a restrained top-end lift.", 12.0f, 24.0f, -0.5f,
      {{75, 120, 280, 3000, 6500, 14000, 19000}},
      {{0, 1.2f, -1.5f, 2.2f, -0.8f, 1.8f, 0}},
      {{0.707f, 0.8f, 1.1f, 0.85f, 1.1f, 0.707f, 0.707f}} },
    { "Air & Clarity", "Subtle low-mid cleanup with added upper-air detail.", 4.0f, 8.0f, -0.2f,
      {{65, 110, 350, 2400, 5200, 12500, 19500}},
      {{0, -0.5f, -1.0f, 1.0f, 0.8f, 2.8f, 0}},
      {{0.707f, 0.8f, 1.0f, 0.9f, 1.0f, 0.707f, 0.707f}} },
    { "Punchy Mix", "Broad low-end weight and upper-mid punch for a dense mix.", 22.0f, 38.0f, -1.0f,
      {{32, 90, 250, 1200, 4500, 11500, 19500}},
      {{0, 2.5f, -2.0f, 1.5f, 1.0f, 1.0f, 0}},
      {{0.707f, 0.8f, 1.1f, 0.9f, 1.0f, 0.707f, 0.707f}} },
    { "Gentle Master", "Small tonal contour and light harmonic density for a mix bus.", 5.0f, 10.0f, -0.3f,
      {{30, 75, 300, 2000, 6000, 12000, 19500}},
      {{0, 0.7f, -0.7f, 0.5f, -0.5f, 1.0f, 0}},
      {{0.707f, 0.8f, 1.0f, 0.9f, 1.0f, 0.707f, 0.707f}} },

    // METAL — electric guitars and bass
    { "METAL | Modern Rhythm", "Tight low end, reduced mud and defined pick attack.", 10.0f, 22.0f, -0.6f,
      {{85, 110, 300, 950, 3500, 10500, 15000}},
      {{0, -1.0f, -3.0f, -1.0f, 3.0f, 1.5f, 0}},
      {{0.707f, 0.8f, 1.15f, 1.0f, 0.9f, 0.707f, 0.707f}} },
    { "METAL | Drop-Tuned Tight", "Controls extended low-string energy and adds note definition.", 16.0f, 30.0f, -1.0f,
      {{75, 95, 250, 900, 4200, 11000, 13800}},
      {{0, -2.0f, -2.8f, -0.8f, 3.4f, 1.0f, 0}},
      {{0.707f, 0.85f, 1.1f, 1.0f, 0.85f, 0.707f, 0.707f}} },
    { "METAL | Thrash Rhythm", "Fast, forward rhythm tone with trimmed low mids and bite.", 13.0f, 27.0f, -0.8f,
      {{90, 125, 350, 1300, 3300, 8200, 15000}},
      {{0, -1.2f, -2.2f, -0.4f, 2.8f, 0.8f, 0}},
      {{0.707f, 0.8f, 1.1f, 0.95f, 0.9f, 0.707f, 0.707f}} },
    { "METAL | Death Grind", "Aggressive pick and grind presence with controlled boom.", 20.0f, 38.0f, -1.2f,
      {{80, 105, 430, 1500, 4500, 9500, 14500}},
      {{0, -0.8f, -3.0f, 0.6f, 3.2f, 0.6f, 0}},
      {{0.707f, 0.8f, 1.2f, 0.95f, 0.9f, 0.707f, 0.707f}} },
    { "METAL | Black Metal Bite", "Leaner lows and upper-mid edge while retaining some atmosphere.", 17.0f, 34.0f, -1.0f,
      {{115, 175, 500, 1600, 5400, 12000, 17200}},
      {{0, -2.0f, -2.2f, 0.8f, 2.2f, 1.0f, 0}},
      {{0.707f, 0.8f, 1.15f, 1.0f, 0.95f, 0.707f, 0.707f}} },
    { "METAL | Doom / Stoner", "Thick low mids, softer top and heavier harmonic texture.", 24.0f, 46.0f, -1.3f,
      {{55, 110, 300, 900, 2500, 7200, 10800}},
      {{0, 2.2f, 1.0f, -1.8f, -1.0f, -2.0f, 0}},
      {{0.707f, 0.9f, 1.0f, 1.0f, 1.0f, 0.8f, 0.707f}} },
    { "METAL | Djent Attack", "Tight transient focus, reduced boxiness and a crisp upper-mid edge.", 18.0f, 34.0f, -1.0f,
      {{90, 100, 280, 1100, 4100, 10200, 16000}},
      {{0, -2.0f, -3.0f, 0.5f, 3.8f, 1.2f, 0}},
      {{0.707f, 0.8f, 1.15f, 1.0f, 0.85f, 0.707f, 0.707f}} },
    { "METAL | Lead Guitar", "Forward lead tone with focused mids and smoother low end.", 12.0f, 22.0f, -0.6f,
      {{110, 180, 480, 1600, 3300, 8500, 14200}},
      {{0, -2.0f, -1.2f, 2.0f, 2.4f, 0.8f, 0}},
      {{0.707f, 0.8f, 1.0f, 0.9f, 0.9f, 0.707f, 0.707f}} },
    { "METAL | Vintage Heavy", "Fuller vintage voicing with a less sharp upper edge.", 22.0f, 34.0f, -1.0f,
      {{75, 120, 350, 950, 3000, 6800, 11200}},
      {{0, 1.0f, -1.0f, 1.4f, 1.2f, 0.4f, 0}},
      {{0.707f, 0.9f, 1.0f, 1.0f, 0.95f, 0.8f, 0.707f}} },
    { "METAL | Bass Grind", "Low-end foundation with upper-mid articulation for busy bass lines.", 14.0f, 28.0f, -0.8f,
      {{35, 75, 220, 700, 1800, 5000, 9800}},
      {{0, 1.5f, -2.0f, 1.2f, 2.4f, 0.8f, 0}},
      {{0.707f, 0.85f, 1.0f, 0.95f, 0.9f, 0.707f, 0.707f}} },

    // ROCK — guitars, bass and vocal character
    { "ROCK | Classic Rhythm", "Balanced classic-rock body with a little midrange push.", 16.0f, 26.0f, -0.6f,
      {{75, 120, 300, 1200, 3000, 9000, 13200}},
      {{0, 1.0f, -1.0f, 1.0f, 1.6f, 0.6f, 0}},
      {{0.707f, 0.9f, 1.0f, 1.0f, 0.95f, 0.707f, 0.707f}} },
    { "ROCK | Hard Crunch", "Punchy hard-rock crunch with a cleaner low-mid pocket.", 20.0f, 32.0f, -0.9f,
      {{85, 110, 350, 1300, 3600, 8500, 14200}},
      {{0, 0.5f, -2.0f, 1.0f, 2.5f, 0.9f, 0}},
      {{0.707f, 0.85f, 1.1f, 0.95f, 0.9f, 0.707f, 0.707f}} },
    { "ROCK | Alternative", "Modern alternative-rock balance with weight and clear presence.", 12.0f, 18.0f, -0.5f,
      {{70, 100, 280, 1000, 3200, 10000, 16200}},
      {{0, 1.0f, -1.5f, 0.5f, 1.5f, 1.0f, 0}},
      {{0.707f, 0.9f, 1.0f, 1.0f, 0.95f, 0.707f, 0.707f}} },
    { "ROCK | Punk Drive", "Lean, energetic voicing with a tight low end and cutting mids.", 22.0f, 34.0f, -1.0f,
      {{95, 130, 400, 1500, 4000, 9500, 14200}},
      {{0, -1.0f, -1.8f, 1.0f, 2.0f, 0.5f, 0}},
      {{0.707f, 0.8f, 1.1f, 0.95f, 0.9f, 0.707f, 0.707f}} },
    { "ROCK | Grunge Wall", "Dense midrange wall with softened upper treble.", 20.0f, 40.0f, -1.2f,
      {{70, 100, 350, 1400, 2800, 7000, 11800}},
      {{0, 1.5f, -1.0f, 1.0f, 1.8f, -0.5f, 0}},
      {{0.707f, 0.9f, 1.0f, 1.0f, 0.9f, 0.8f, 0.707f}} },
    { "ROCK | Blues Lead", "Warm lead tone with vocal-like mids and a rounded top.", 15.0f, 23.0f, -0.5f,
      {{100, 180, 400, 1200, 2800, 6500, 12600}},
      {{0, -1.5f, -1.0f, 2.0f, 2.0f, 0.8f, 0}},
      {{0.707f, 0.9f, 1.0f, 0.9f, 0.95f, 0.8f, 0.707f}} },
    { "ROCK | Indie Clean", "Cleaner guitar voicing with less low-mid congestion and extra air.", 5.0f, 9.0f, -0.2f,
      {{100, 200, 450, 1800, 4000, 10000, 17200}},
      {{0, -2.0f, -1.0f, 1.0f, 1.5f, 1.4f, 0}},
      {{0.707f, 0.8f, 1.0f, 0.95f, 0.95f, 0.707f, 0.707f}} },
    { "ROCK | Classic Bass", "Rounded bass foundation with enough upper-mid note definition.", 8.0f, 15.0f, -0.3f,
      {{35, 80, 250, 800, 2200, 6000, 10200}},
      {{0, 2.0f, -1.5f, 0.6f, 1.1f, 0.4f, 0}},
      {{0.707f, 0.9f, 1.0f, 0.95f, 0.9f, 0.707f, 0.707f}} },


    // EXTENDED-RANGE GUITAR PRESETS
    { "GTR 7 | B Standard Tight", "Seven-string standard B setup with tight low end and pick definition.", 12.0f, 24.0f, -0.8f,
      {{78, 105, 290, 950, 3600, 10500, 15000}},
      {{0, -1.0f, -2.6f, -0.7f, 3.0f, 1.0f, 0}},
      {{0.707f, 0.8f, 1.1f, 1.0f, 0.9f, 0.707f, 0.707f}}, 0, 7, "B Standard" },
    { "GTR 7 | Drop A Tight", "Seven-string Drop A: retains the low A fundamental while controlling bloom.", 14.0f, 27.0f, -0.9f,
      {{48, 95, 270, 900, 3900, 10800, 14800}},
      {{0, -1.5f, -2.8f, -0.6f, 3.2f, 1.0f, 0}},
      {{0.707f, 0.85f, 1.1f, 1.0f, 0.88f, 0.707f, 0.707f}}, 0, 7, "Drop A" },
    { "GTR 7 | Drop G Extended", "Seven-string Drop G with controlled sub energy and clear upper mids.", 17.0f, 31.0f, -1.0f,
      {{42, 85, 250, 850, 4100, 10500, 14500}},
      {{0, -1.8f, -2.5f, -0.4f, 3.4f, 0.8f, 0}},
      {{0.707f, 0.85f, 1.1f, 1.0f, 0.85f, 0.707f, 0.707f}}, 0, 7, "Drop G" },
    { "GTR 8 | F# Standard", "Eight-string F# standard: extended low range with precise attack.", 18.0f, 32.0f, -1.1f,
      {{38, 90, 260, 900, 4200, 11200, 15200}},
      {{0, -2.0f, -2.6f, -0.5f, 3.4f, 1.0f, 0}},
      {{0.707f, 0.85f, 1.1f, 1.0f, 0.85f, 0.707f, 0.707f}}, 0, 8, "F# Standard" },
    { "GTR 8 | Drop E", "Eight-string Drop E: deep fundamental with focused low-mid control.", 20.0f, 35.0f, -1.2f,
      {{34, 82, 240, 850, 4000, 10800, 14800}},
      {{0, -2.0f, -2.8f, -0.5f, 3.2f, 0.9f, 0}},
      {{0.707f, 0.85f, 1.15f, 1.0f, 0.88f, 0.707f, 0.707f}}, 0, 8, "Drop E" },
    { "GTR 8 | Drop D", "Eight-string Drop D: preserves the low D attack and avoids excessive sub build-up.", 22.0f, 36.0f, -1.3f,
      {{31, 78, 230, 900, 4200, 11000, 15000}},
      {{0, -1.8f, -2.6f, -0.4f, 3.5f, 1.0f, 0}},
      {{0.707f, 0.85f, 1.15f, 1.0f, 0.88f, 0.707f, 0.707f}}, 0, 8, "Drop D" },
    { "GTR 9 | C# Standard", "Nine-string C# standard: extended-range voicing with a firm low register.", 20.0f, 34.0f, -1.2f,
      {{30, 80, 250, 900, 4300, 11200, 15000}},
      {{0, -2.0f, -2.5f, -0.4f, 3.1f, 1.0f, 0}},
      {{0.707f, 0.85f, 1.1f, 1.0f, 0.88f, 0.707f, 0.707f}}, 0, 9, "C# Standard" },
    { "GTR 9 | Drop B", "Nine-string Drop B: keeps the extreme low B readable in dense arrangements.", 22.0f, 37.0f, -1.4f,
      {{28, 75, 230, 850, 4200, 11000, 14800}},
      {{0, -2.0f, -2.8f, -0.4f, 3.3f, 0.9f, 0}},
      {{0.707f, 0.85f, 1.15f, 1.0f, 0.88f, 0.707f, 0.707f}}, 0, 9, "Drop B" },
    { "GTR 9 | Drop A", "Nine-string Drop A: low-end-aware contour for extreme low tunings.", 24.0f, 40.0f, -1.5f,
      {{26, 72, 220, 820, 4200, 10800, 14500}},
      {{0, -2.0f, -2.7f, -0.3f, 3.4f, 0.8f, 0}},
      {{0.707f, 0.85f, 1.15f, 1.0f, 0.88f, 0.707f, 0.707f}}, 0, 9, "Drop A" },

    // CLASSIC VALVE / TUBE-AMP INSPIRED STARTING POINTS
    { "TUBE | British Plexi", "Classic British-style mid push, open top and restrained low-end weight.", 18.0f, 28.0f, -0.8f,
      {{78, 120, 330, 850, 2800, 7200, 12500}},
      {{0, 1.0f, -0.8f, 1.6f, 1.7f, 0.3f, 0}},
      {{0.707f, 0.9f, 1.0f, 0.95f, 0.95f, 0.8f, 0.707f}}, 0, 6, "E Standard" },
    { "TUBE | British EL34 Stack", "Thick EL34-inspired body with forward upper mids and softened highs.", 22.0f, 36.0f, -1.0f,
      {{82, 115, 360, 950, 3200, 6800, 11200}},
      {{0, 1.2f, -1.0f, 1.4f, 2.2f, -0.2f, 0}},
      {{0.707f, 0.9f, 1.0f, 1.0f, 0.9f, 0.85f, 0.707f}}, 0, 6, "E Standard" },
    { "TUBE | American 6L6", "Wide low end, scooped low mids and smooth upper presence.", 14.0f, 22.0f, -0.7f,
      {{75, 105, 300, 750, 3600, 8500, 14000}},
      {{0, 1.0f, -1.8f, -0.6f, 2.2f, 0.8f, 0}},
      {{0.707f, 0.85f, 1.1f, 1.0f, 0.95f, 0.75f, 0.707f}}, 0, 6, "E Standard" },
    { "TUBE | Tweed Crunch", "Mid-forward vintage crunch with warm low mids and rounded treble.", 24.0f, 42.0f, -1.2f,
      {{90, 130, 320, 1000, 2600, 6200, 10500}},
      {{0, 1.5f, 0.4f, 1.4f, 1.4f, -0.5f, 0}},
      {{0.707f, 0.9f, 1.0f, 1.0f, 0.95f, 0.9f, 0.707f}}, 0, 6, "E Standard" },
    { "TUBE | EL84 Chime", "Bright EL84-inspired clean/crunch with reduced low-mid congestion.", 9.0f, 16.0f, -0.4f,
      {{100, 150, 400, 1500, 3800, 9500, 16000}},
      {{0, -0.8f, -1.5f, 1.2f, 1.8f, 1.8f, 0}},
      {{0.707f, 0.8f, 1.0f, 0.9f, 0.9f, 0.707f, 0.707f}}, 0, 6, "E Standard" },

    // MODERN HIGH-GAIN / CLEAN GUITAR STARTING POINTS
    { "MODERN | Tight High Gain", "Modern high-gain contour with tight lows, controlled mud and pick attack.", 18.0f, 32.0f, -1.0f,
      {{82, 100, 280, 900, 4200, 10800, 15500}},
      {{0, -1.8f, -2.8f, -0.5f, 3.6f, 1.1f, 0}},
      {{0.707f, 0.85f, 1.15f, 1.0f, 0.85f, 0.707f, 0.707f}}, 0, 6, "E Standard" },
    { "MODERN | Extended Range Lead", "Lead contour for extended-range guitars with focused sustain and note separation.", 15.0f, 26.0f, -0.8f,
      {{65, 110, 340, 1400, 3300, 9200, 14500}},
      {{0, -1.4f, -1.6f, 2.0f, 2.6f, 0.8f, 0}},
      {{0.707f, 0.85f, 1.0f, 0.9f, 0.9f, 0.707f, 0.707f}}, 0, 7, "B Standard" },
    { "MODERN | Drop-Tuned Chug", "Gate-friendly low-end shaping and clear attack for drop-tuned rhythm parts.", 22.0f, 38.0f, -1.2f,
      {{38, 82, 240, 880, 4300, 11200, 15000}},
      {{0, -2.0f, -2.8f, -0.4f, 3.5f, 1.0f, 0}},
      {{0.707f, 0.85f, 1.15f, 1.0f, 0.85f, 0.707f, 0.707f}}, 0, 8, "Drop E" },
    { "MODERN | Modern Clean", "Clean extended-range-friendly tone with controlled lows and clear upper detail.", 5.0f, 10.0f, -0.3f,
      {{80, 120, 320, 1800, 4200, 11500, 17500}},
      {{0, -0.8f, -1.2f, 0.8f, 1.2f, 1.8f, 0}},
      {{0.707f, 0.8f, 1.0f, 0.95f, 0.95f, 0.707f, 0.707f}}, 0, 6, "E Standard" },

    // BASS GUITAR / EXTENDED-RANGE BASS STARTING POINTS
    { "BASS | 5-String B Standard", "Five-string bass with a firm low B and articulate upper mids.", 12.0f, 22.0f, -0.7f,
      {{32, 65, 220, 650, 1700, 4800, 9500}},
      {{0, 1.6f, -1.8f, 0.8f, 2.2f, 0.5f, 0}},
      {{0.707f, 0.9f, 1.0f, 0.95f, 0.9f, 0.707f, 0.707f}}, 1, 5, "B Standard" },
    { "BASS | 5-String Drop A", "Five-string Drop A bass with controlled sub weight and note definition.", 15.0f, 27.0f, -0.9f,
      {{28, 58, 210, 620, 1600, 4500, 9000}},
      {{0, 1.4f, -2.0f, 0.8f, 2.4f, 0.5f, 0}},
      {{0.707f, 0.9f, 1.05f, 0.95f, 0.9f, 0.707f, 0.707f}}, 1, 5, "Drop A" },
    { "BASS | 6-String F# Standard", "Six-string F# bass with a broad low foundation and clear upper register.", 15.0f, 26.0f, -1.0f,
      {{24, 55, 190, 580, 1500, 4200, 9200}},
      {{0, 1.6f, -1.8f, 0.6f, 2.2f, 0.8f, 0}},
      {{0.707f, 0.9f, 1.0f, 0.95f, 0.9f, 0.707f, 0.707f}}, 1, 6, "F# Standard" },
    { "BASS | 6-String Low E", "Six-string low-E setup with extra depth while maintaining upper-string definition.", 18.0f, 30.0f, -1.1f,
      {{22, 52, 180, 550, 1450, 4200, 9000}},
      {{0, 1.5f, -1.8f, 0.6f, 2.0f, 0.8f, 0}},
      {{0.707f, 0.9f, 1.0f, 0.95f, 0.9f, 0.707f, 0.707f}}, 1, 6, "Low E" },
    { "BASS | Tube Grind", "Warm tube-style bass drive with body, harmonic edge and controlled top end.", 24.0f, 42.0f, -1.3f,
      {{32, 70, 260, 780, 1900, 5200, 9800}},
      {{0, 2.0f, -1.8f, 1.0f, 2.5f, 0.5f, 0}},
      {{0.707f, 0.9f, 1.0f, 0.95f, 0.9f, 0.707f, 0.707f}}, 1, 5, "B Standard" },

    // MIX AND SOURCE SUPPORT
    { "MIX | Metal Bus Tight", "Subtle mix-bus contour for a dense metal arrangement.", 4.0f, 9.0f, -0.8f,
      {{28, 70, 250, 1000, 4000, 12000, 18500}},
      {{0, 0.5f, -1.0f, 0.0f, 1.0f, 1.0f, 0}},
      {{0.707f, 0.8f, 1.0f, 1.0f, 0.95f, 0.707f, 0.707f}} },
    { "MIX | Rock Bus Glue", "Gentle low-mid cleanup and top-end openness for a rock bus.", 6.0f, 12.0f, -0.6f,
      {{25, 80, 300, 1500, 3500, 12000, 18800}},
      {{0, 0.8f, -0.8f, 0.5f, 0.8f, 1.0f, 0}},
      {{0.707f, 0.8f, 1.0f, 1.0f, 0.95f, 0.707f, 0.707f}} },
    { "DRUMS | Metal Kick", "Kick weight and beater attack with a restrained low-mid cut.", 10.0f, 18.0f, -0.5f,
      {{30, 65, 250, 3500, 5200, 10500, 16500}},
      {{0, 2.0f, -2.0f, 1.5f, 2.0f, 0.5f, 0}},
      {{0.707f, 0.9f, 1.0f, 0.9f, 0.9f, 0.707f, 0.707f}} },
    { "DRUMS | Snare Crack", "Snare body and crack with reduced boxiness.", 8.0f, 15.0f, -0.4f,
      {{90, 180, 450, 1500, 4500, 10000, 17600}},
      {{0, 1.0f, -2.0f, 0.5f, 2.5f, 1.2f, 0}},
      {{0.707f, 0.9f, 1.1f, 1.0f, 0.9f, 0.707f, 0.707f}} },
    { "VOCAL | Rock Presence", "Rock vocal focus: controlled lows, presence and a touch of air.", 4.0f, 7.0f, -0.3f,
      {{100, 180, 320, 2000, 4200, 12000, 18500}},
      {{0, -1.0f, -1.5f, 1.0f, 2.0f, 1.0f, 0}},
      {{0.707f, 0.8f, 1.0f, 0.95f, 0.9f, 0.707f, 0.707f}} },

    // VOCAL COLLECTION — starting points for different vocal registers and recording styles.
    { "VOCAL | Intimate Lead", "Close vocal tone with gentle proximity control, forward articulation and soft air.", 2.0f, 4.0f, -0.4f,
      {{85, 140, 280, 2600, 5200, 14500, 19000}},
      {{0, -0.8f, -1.0f, 1.4f, 1.2f, 1.8f, 0}},
      {{0.707f, 0.8f, 1.0f, 0.9f, 0.95f, 0.707f, 0.707f}} },
    { "VOCAL | Low Male Body", "Low-register vocal weight with a controlled proximity region and clear consonants.", 2.0f, 4.0f, -0.5f,
      {{65, 110, 260, 1800, 3800, 10500, 18500}},
      {{0, 1.0f, -1.5f, 1.0f, 1.6f, 0.8f, 0}},
      {{0.707f, 0.85f, 1.0f, 0.95f, 0.9f, 0.707f, 0.707f}} },
    { "VOCAL | Bright Lead", "Adds controlled upper presence and air while keeping the low end tidy.", 3.0f, 5.0f, -0.6f,
      {{100, 160, 320, 2500, 4800, 13500, 19000}},
      {{0, -1.0f, -1.0f, 1.2f, 2.0f, 2.0f, 0}},
      {{0.707f, 0.8f, 1.0f, 0.9f, 0.9f, 0.707f, 0.707f}} },
    { "VOCAL | Acoustic Vocal", "Natural acoustic-vocal balance with reduced boxiness and gentle intelligibility.", 2.0f, 3.0f, -0.3f,
      {{90, 150, 400, 2200, 4200, 11500, 18500}},
      {{0, -0.5f, -1.8f, 0.8f, 1.3f, 1.0f, 0}},
      {{0.707f, 0.8f, 1.0f, 0.95f, 0.95f, 0.707f, 0.707f}} },
    { "VOCAL | Broadcast Spoken", "Speech-focused curve with low rumble reduction and intelligible midrange.", 0.0f, 0.0f, -0.2f,
      {{100, 150, 300, 1800, 3600, 9000, 16000}},
      {{0, -1.0f, -1.0f, 1.5f, 1.5f, 0.5f, 0}},
      {{0.707f, 0.8f, 1.0f, 0.9f, 0.9f, 0.707f, 0.707f}} },
    { "VOCAL | Rap Clarity", "Firm low-frequency cleanup with a forward, articulate upper-mid presence.", 4.0f, 7.0f, -0.7f,
      {{90, 130, 300, 2200, 4500, 10000, 18000}},
      {{0, -0.5f, -1.6f, 1.3f, 2.0f, 0.7f, 0}},
      {{0.707f, 0.8f, 1.0f, 0.9f, 0.9f, 0.707f, 0.707f}} },
    { "VOCAL | Backing Vocal", "Softer low end and restrained presence to keep backing parts behind the lead.", 2.0f, 3.0f, -0.8f,
      {{140, 190, 350, 2400, 4200, 10500, 17500}},
      {{0, -1.5f, -1.0f, 0.4f, 0.8f, 0.8f, 0}},
      {{0.707f, 0.8f, 1.0f, 1.0f, 1.0f, 0.707f, 0.707f}} },
    { "VOCAL | Dark Voice Air", "Opens a darker recording with a gentle high shelf and controlled low mids.", 3.0f, 5.0f, -0.5f,
      {{80, 130, 320, 2000, 4500, 13500, 19000}},
      {{0, 0.5f, -1.2f, 0.8f, 1.0f, 2.4f, 0}},
      {{0.707f, 0.8f, 1.0f, 0.9f, 0.95f, 0.707f, 0.707f}} },
    { "VOCAL | Harsh Control", "Broad tonal softening for aggressive upper mids; not a substitute for dynamic de-essing.", 1.0f, 2.0f, -0.4f,
      {{100, 160, 350, 2600, 5200, 8500, 17500}},
      {{0, -0.5f, -0.8f, 0.8f, -1.8f, -0.5f, 0}},
      {{0.707f, 0.8f, 1.0f, 0.9f, 1.15f, 0.707f, 0.707f}} },

    // DRUM COLLECTION — individual close mics, cymbals and stereo drum buses.
    { "DRUMS | Deep Kick", "Sub foundation and controlled low-mid bloom for a deep kick drum.", 7.0f, 12.0f, -0.6f,
      {{28, 58, 220, 3200, 5200, 9500, 17000}},
      {{0, 2.8f, -2.0f, 1.2f, 1.5f, 0.4f, 0}},
      {{0.707f, 0.9f, 1.0f, 0.9f, 0.9f, 0.707f, 0.707f}} },
    { "DRUMS | Kick Click", "Emphasizes beater definition and attack without excessive sub boost.", 5.0f, 9.0f, -0.5f,
      {{32, 75, 250, 1800, 4200, 8500, 17500}},
      {{0, 1.4f, -1.2f, 0.8f, 2.8f, 0.5f, 0}},
      {{0.707f, 0.9f, 1.0f, 0.9f, 0.85f, 0.707f, 0.707f}} },
    { "DRUMS | Snare Body", "Adds controlled fundamental body and keeps the cardboard region in check.", 4.0f, 7.0f, -0.4f,
      {{85, 190, 480, 1600, 4200, 9500, 18000}},
      {{0, 1.8f, -1.8f, 0.8f, 1.8f, 0.8f, 0}},
      {{0.707f, 0.9f, 1.1f, 1.0f, 0.9f, 0.707f, 0.707f}} },
    { "DRUMS | Snare Vintage", "Rounded snare tone with warm body, softened crack and restrained brightness.", 7.0f, 14.0f, -0.7f,
      {{90, 180, 520, 2200, 4800, 9000, 16000}},
      {{0, 1.2f, -1.0f, 0.5f, 1.2f, -0.8f, 0}},
      {{0.707f, 0.9f, 1.0f, 1.0f, 0.95f, 0.707f, 0.707f}} },
    { "DRUMS | Rack Toms", "Tight rack-tom low end, reduced boxiness and a focused stick attack.", 4.0f, 7.0f, -0.5f,
      {{55, 110, 380, 2600, 5200, 10500, 17500}},
      {{0, 1.6f, -2.0f, 0.8f, 1.6f, 0.5f, 0}},
      {{0.707f, 0.9f, 1.1f, 0.95f, 0.9f, 0.707f, 0.707f}} },
    { "DRUMS | Floor Tom", "Deeper floor-tom weight with reduced low-mid resonance and clear attack.", 6.0f, 10.0f, -0.6f,
      {{38, 78, 280, 1800, 4300, 9000, 16500}},
      {{0, 2.0f, -1.8f, 0.7f, 1.2f, 0.3f, 0}},
      {{0.707f, 0.9f, 1.0f, 0.95f, 0.9f, 0.707f, 0.707f}} },
    { "DRUMS | Overheads Smooth", "Tames harsh cymbal range and keeps a natural stereo-kit top end.", 0.0f, 0.0f, -0.4f,
      {{230, 400, 900, 3500, 6500, 10500, 19000}},
      {{0, -0.5f, -0.8f, 0.2f, -1.2f, 0.8f, 0}},
      {{0.707f, 0.8f, 1.0f, 1.0f, 1.0f, 0.707f, 0.707f}} },
    { "DRUMS | Cymbal Air", "High-pass cleanup with smooth upper presence and controlled brittle frequencies.", 0.0f, 0.0f, -0.5f,
      {{280, 500, 1400, 4200, 7200, 14500, 19500}},
      {{0, -0.5f, -0.5f, 0.2f, -0.7f, 1.6f, 0}},
      {{0.707f, 0.8f, 1.0f, 1.0f, 0.9f, 0.707f, 0.707f}} },
    { "DRUMS | Drum Bus Punch", "Gentle bus contour for low-end definition, punch and cymbal detail.", 8.0f, 14.0f, -0.8f,
      {{30, 75, 260, 1800, 4800, 11500, 19000}},
      {{0, 1.2f, -1.2f, 0.8f, 1.2f, 0.8f, 0}},
      {{0.707f, 0.85f, 1.0f, 0.95f, 0.9f, 0.707f, 0.707f}} },
    { "DRUMS | Room Weight", "Adds low-mid room body and a little transient presence for room microphones.", 10.0f, 20.0f, -1.0f,
      {{45, 100, 320, 1600, 4200, 9000, 17000}},
      {{0, 1.5f, -1.0f, 0.8f, 1.0f, 0.3f, 0}},
      {{0.707f, 0.9f, 1.0f, 0.95f, 0.9f, 0.707f, 0.707f}} },

    // BASS COLLECTION — preset metadata also selects a matching instrument/string count/tuning.
    { "BASS | 4-String Fingerstyle", "Round fundamental with a gentle finger attack and reduced low-mid cloud.", 5.0f, 9.0f, -0.4f,
      {{32, 82, 240, 700, 1800, 5200, 10500}},
      {{0, 1.8f, -1.5f, 0.5f, 1.2f, 0.2f, 0}},
      {{0.707f, 0.9f, 1.0f, 0.95f, 0.9f, 0.707f, 0.707f}}, 1, 4, "E Standard" },
    { "BASS | 4-String Pick Attack", "More pick definition and upper-mid articulation for rock and metal bass.", 9.0f, 16.0f, -0.7f,
      {{35, 75, 220, 850, 2400, 6200, 11500}},
      {{0, 1.5f, -1.7f, 0.7f, 2.2f, 0.6f, 0}},
      {{0.707f, 0.9f, 1.0f, 0.95f, 0.85f, 0.707f, 0.707f}}, 1, 4, "E Standard" },
    { "BASS | Slap", "Supports slap articulation with firm lows, a focused mid scoop and clean highs.", 6.0f, 10.0f, -0.6f,
      {{38, 90, 350, 650, 3200, 8500, 14500}},
      {{0, 2.0f, -2.5f, -0.5f, 2.2f, 1.2f, 0}},
      {{0.707f, 0.85f, 1.0f, 1.0f, 0.9f, 0.707f, 0.707f}}, 1, 4, "E Standard" },
    { "BASS | 5-String B Tight", "Five-string low-B control with upper-mid definition for note separation.", 10.0f, 18.0f, -0.8f,
      {{28, 58, 190, 650, 1800, 5000, 10500}},
      {{0, 2.0f, -2.2f, 0.4f, 1.8f, 0.5f, 0}},
      {{0.707f, 0.9f, 1.1f, 0.95f, 0.9f, 0.707f, 0.707f}}, 1, 5, "B Standard" },
    { "BASS | 5-String Drop A Tight", "Extended low-A bass with carefully controlled sub energy and attack.", 12.0f, 22.0f, -1.0f,
      {{25, 52, 175, 580, 1700, 4800, 9800}},
      {{0, 2.0f, -2.0f, 0.5f, 2.0f, 0.4f, 0}},
      {{0.707f, 0.9f, 1.1f, 0.95f, 0.85f, 0.707f, 0.707f}}, 1, 5, "Drop A" },
    { "BASS | 6-String Clear", "Six-string B-standard bass with clear upper-register definition and balanced lows.", 8.0f, 14.0f, -0.7f,
      {{28, 60, 200, 720, 2100, 6200, 12000}},
      {{0, 1.8f, -1.8f, 0.5f, 1.7f, 0.6f, 0}},
      {{0.707f, 0.9f, 1.0f, 0.95f, 0.9f, 0.707f, 0.707f}}, 1, 6, "B Standard" },
    { "BASS | Fretless Warm", "Smooth fretless sustain with focused body and rounded upper harmonics.", 10.0f, 18.0f, -0.7f,
      {{35, 85, 300, 900, 2400, 6000, 10500}},
      {{0, 1.8f, -1.2f, 0.6f, 1.4f, -0.4f, 0}},
      {{0.707f, 0.9f, 1.0f, 0.95f, 1.0f, 0.707f, 0.707f}}, 1, 4, "E Standard" },
    { "BASS | Modern Metal Growl", "Tight low end, a deliberate low-mid pocket and assertive pick articulation.", 20.0f, 35.0f, -1.1f,
      {{28, 60, 220, 900, 2500, 6500, 11000}},
      {{0, 1.8f, -2.4f, 0.7f, 2.8f, 0.7f, 0}},
      {{0.707f, 0.9f, 1.1f, 0.95f, 0.85f, 0.707f, 0.707f}}, 1, 5, "B Standard" },
    { "BASS | Vintage Round", "Vintage bass weight and smooth top with restrained upper-mid attack.", 12.0f, 22.0f, -0.8f,
      {{30, 70, 260, 800, 2200, 5200, 9000}},
      {{0, 2.2f, -1.4f, 0.5f, 0.8f, -0.5f, 0}},
      {{0.707f, 0.9f, 1.0f, 0.95f, 1.0f, 0.707f, 0.707f}}, 1, 4, "E Standard" },
    { "BASS | DI Clean", "Clean DI starting point with controlled rumble and even note definition.", 0.0f, 0.0f, -0.2f,
      {{28, 75, 230, 750, 2000, 6000, 11500}},
      {{0, 1.2f, -1.0f, 0.2f, 1.0f, 0.3f, 0}},
      {{0.707f, 0.9f, 1.0f, 1.0f, 0.95f, 0.707f, 0.707f}}, 1, 4, "E Standard" },

    // MIX COLLECTION — practical starting points for instrument and subgroup buses.
    { "MIX | Acoustic Ensemble Glue", "Gentle low-mid separation and natural presence for an acoustic ensemble bus.", 2.0f, 4.0f, -0.4f,
      {{38, 90, 280, 900, 3200, 10500, 18500}},
      {{0, 0.6f, -1.0f, 0.4f, 0.8f, 0.6f, 0}},
      {{0.707f, 0.8f, 1.0f, 1.0f, 0.95f, 0.707f, 0.707f}} },
    { "MIX | Electronic Bus Control", "Controlled sub energy, focused low mids and a clean, extended top for electronic arrangements.", 3.0f, 5.0f, -0.6f,
      {{28, 65, 240, 900, 4200, 11500, 19000}},
      {{0, 0.8f, -1.2f, 0.4f, 0.8f, 0.5f, 0}},
      {{0.707f, 0.8f, 1.0f, 0.95f, 0.9f, 0.707f, 0.707f}} },
    { "MIX | Dense Rock Bus", "Keeps a dense rock arrangement controlled while retaining punch and upper-mid definition.", 4.0f, 7.0f, -0.8f,
      {{32, 75, 260, 850, 3600, 10500, 18500}},
      {{0, 0.7f, -1.3f, 0.5f, 1.0f, 0.6f, 0}},
      {{0.707f, 0.85f, 1.0f, 1.0f, 0.95f, 0.707f, 0.707f}} },
    { "MIX | Low-End Cohesion", "Balances shared low-frequency energy without aggressively thinning individual sources.", 1.0f, 2.0f, -0.5f,
      {{30, 75, 180, 500, 2200, 6500, 17000}},
      {{0, 0.8f, -0.8f, 0.0f, 0.4f, 0.2f, 0}},
      {{0.707f, 0.85f, 1.0f, 1.0f, 0.95f, 0.707f, 0.707f}} },
    { "MIX | Vocal Bus Focus", "Subtle vocal-group cleanup and intelligibility without the brightness of a solo vocal preset.", 1.0f, 2.0f, -0.4f,
      {{90, 150, 320, 2200, 4200, 10500, 18500}},
      {{0, -0.5f, -0.8f, 0.6f, 1.0f, 0.5f, 0}},
      {{0.707f, 0.8f, 1.0f, 0.95f, 0.95f, 0.707f, 0.707f}} },

    // MASTERING COLLECTION — deliberately restrained tonal finishing curves.
    { "MASTERING | Transparent Finish", "Very light broad balancing for a mix that is already close to finished.", 0.0f, 0.0f, -0.3f,
      {{25, 70, 260, 1000, 4200, 12500, 19500}},
      {{0, 0.3f, -0.4f, 0.2f, 0.4f, 0.5f, 0}},
      {{0.707f, 0.8f, 1.0f, 1.0f, 0.9f, 0.707f, 0.707f}} },
    { "MASTERING | Warm Broad Polish", "A gentle low shelf and smooth upper contour for a slightly warmer master.", 1.0f, 2.0f, -0.4f,
      {{28, 80, 300, 1200, 4500, 11000, 19000}},
      {{0, 0.6f, -0.3f, 0.1f, 0.2f, -0.2f, 0}},
      {{0.707f, 0.8f, 1.0f, 1.0f, 1.0f, 0.707f, 0.707f}} },
    { "MASTERING | Low-End Translation", "Tightens the sub and low-mid region for more consistent playback translation.", 0.0f, 0.0f, -0.5f,
      {{28, 65, 180, 420, 2200, 6500, 18500}},
      {{0, -0.3f, -0.7f, 0.2f, 0.3f, 0.2f, 0}},
      {{0.707f, 0.85f, 1.0f, 1.0f, 0.95f, 0.707f, 0.707f}} },
    { "MASTERING | Air & Detail", "Adds a restrained high-frequency opening while keeping presence smooth.", 0.0f, 0.0f, -0.4f,
      {{30, 80, 300, 1500, 4800, 13500, 19500}},
      {{0, 0.0f, -0.2f, 0.2f, 0.5f, 0.8f, 0}},
      {{0.707f, 0.8f, 1.0f, 1.0f, 0.95f, 0.707f, 0.707f}} },
    { "MASTERING | Dense Mix Control", "Softens congested low mids and reins in aggressive upper presence.", 1.0f, 2.0f, -0.6f,
      {{30, 75, 250, 650, 3800, 9000, 18500}},
      {{0, 0.2f, -0.8f, -0.2f, -0.4f, 0.2f, 0}},
      {{0.707f, 0.8f, 1.0f, 1.0f, 1.0f, 0.707f, 0.707f}} },
    { "MASTERING | Gentle Tilt", "A subtle warm-to-open tonal tilt for balancing an otherwise even stereo mix.", 0.0f, 0.0f, -0.3f,
      {{30, 80, 300, 1200, 4000, 12000, 19500}},
      {{0, 0.5f, 0.2f, 0.0f, 0.2f, 0.6f, 0}},
      {{0.707f, 0.8f, 1.0f, 1.0f, 1.0f, 0.707f, 0.707f}} },
    { "MASTERING | Midrange Translation", "A conservative midrange contour to improve balance across common playback systems.", 0.0f, 0.0f, -0.4f,
      {{30, 80, 300, 1000, 3200, 9000, 19000}},
      {{0, 0.2f, -0.4f, 0.2f, 0.3f, 0.0f, 0}},
      {{0.707f, 0.8f, 1.0f, 1.0f, 0.95f, 0.707f, 0.707f}} },
    { "MASTERING | Streaming Headroom", "A restrained tonal starting point with conservative output level for delivery preparation.", 0.0f, 0.0f, -1.0f,
      {{28, 70, 260, 900, 4200, 12000, 19500}},
      {{0, 0.2f, -0.3f, 0.1f, 0.3f, 0.4f, 0}},
      {{0.707f, 0.8f, 1.0f, 1.0f, 0.95f, 0.707f, 0.707f}} },

    // CREATIVE FX — tonal transformations built from the seven EQ bands and Analog Character.
    { "FX | Telephone Handset", "Classic narrow telephone-band voice with reduced lows, softened top and forward midrange.", 2.0f, 10.0f, -1.2f,
      {{300, 360, 750, 1450, 2850, 3400, 3600}},
      {{0, -5.0f, -1.8f, 2.4f, 1.8f, -5.0f, 0}},
      {{0.707f, 0.85f, 1.1f, 1.45f, 1.25f, 0.85f, 0.707f}} },
    { "FX | Megaphone PA", "Aggressive small-PA voice with a nasal forward midrange and tightly limited bandwidth.", 8.0f, 24.0f, -1.5f,
      {{330, 420, 850, 1500, 3200, 4900, 6200}},
      {{0, -4.5f, -1.5f, 3.2f, 4.0f, -3.2f, 0}},
      {{0.707f, 0.85f, 1.0f, 1.5f, 1.25f, 0.85f, 0.707f}} },
    { "FX | AM Radio", "Nostalgic AM broadcast bandwidth with dense mids and a slightly gritty signal edge.", 12.0f, 30.0f, -1.4f,
      {{140, 220, 650, 1550, 3600, 5200, 6200}},
      {{0, -3.5f, -1.2f, 2.6f, 2.0f, -3.0f, 0}},
      {{0.707f, 0.9f, 1.0f, 1.35f, 1.1f, 0.9f, 0.707f}} },
    { "FX | Walkie Talkie", "Very restricted two-way radio character with a sharp, compressed-sounding mid focus.", 16.0f, 42.0f, -2.0f,
      {{430, 520, 1050, 1750, 2750, 3100, 3400}},
      {{0, -5.0f, 1.0f, 3.8f, 2.4f, -4.0f, 0}},
      {{0.707f, 0.8f, 1.1f, 1.7f, 1.35f, 0.8f, 0.707f}} },
    { "FX | Vintage Intercom", "Old building intercom voicing: boxy low mids, a focused speech band and a muted top.", 6.0f, 18.0f, -1.0f,
      {{240, 300, 620, 1150, 2600, 3900, 4500}},
      {{0, -3.0f, 2.0f, 2.5f, 1.2f, -3.5f, 0}},
      {{0.707f, 0.9f, 1.2f, 1.4f, 1.1f, 0.9f, 0.707f}} },
    { "FX | Pocket Transistor", "Tiny transistor-speaker impression with a papery centre and sharply curtailed extremes.", 5.0f, 16.0f, -1.0f,
      {{380, 520, 950, 1900, 3600, 4300, 5100}},
      {{0, -4.0f, 0.8f, 2.5f, 1.6f, -4.5f, 0}},
      {{0.707f, 0.85f, 1.0f, 1.45f, 1.2f, 0.85f, 0.707f}} },
    { "FX | Broken Speaker", "Ragged lo-fi speaker tone with uneven low mids, a brittle upper-mid edge and extra saturation.", 22.0f, 48.0f, -2.2f,
      {{170, 260, 700, 1350, 4100, 5600, 6800}},
      {{0, -3.0f, 2.0f, -1.2f, 3.5f, -2.8f, 0}},
      {{0.707f, 0.9f, 1.45f, 1.0f, 1.55f, 0.9f, 0.707f}} },
    { "FX | Underwater Voice", "Muted submerged impression with a low-mid bloom and strongly softened upper frequencies.", 3.0f, 8.0f, -1.0f,
      {{55, 100, 260, 620, 1250, 1650, 1850}},
      {{0, 1.0f, 2.0f, 1.2f, -2.5f, -5.0f, 0}},
      {{0.707f, 0.9f, 1.15f, 1.0f, 1.2f, 0.9f, 0.707f}} },
    { "FX | Hollow Robot", "Synthetic hollow voice colour with resonant mid bands and a restrained saturated edge.", 14.0f, 34.0f, -1.6f,
      {{380, 500, 780, 1450, 2650, 5900, 7800}},
      {{0, -3.5f, 3.2f, -1.8f, 3.8f, -1.5f, 0}},
      {{0.707f, 0.85f, 2.0f, 1.0f, 2.1f, 0.85f, 0.707f}} },
    { "FX | Alien Glass", "Unfamiliar glassy spectral contour with a hollow lower midrange and bright, narrow upper formants.", 10.0f, 28.0f, -1.8f,
      {{650, 900, 1250, 2350, 5100, 9200, 12800}},
      {{0, -4.0f, 2.0f, -2.5f, 4.2f, 1.2f, 0}},
      {{0.707f, 0.9f, 1.8f, 1.0f, 2.0f, 0.9f, 0.707f}} },
    { "FX | Neon Formant", "Stylised voice-like peaks at several formant regions for a vivid, animated-sounding tone.", 7.0f, 20.0f, -1.0f,
      {{120, 180, 520, 1450, 3150, 7200, 10500}},
      {{0, -2.5f, 3.0f, -1.5f, 3.5f, 1.0f, 0}},
      {{0.707f, 0.9f, 1.8f, 1.0f, 1.65f, 0.9f, 0.707f}} },
    { "FX | Shellac Gramophone", "Old record playback colour with a rounded bass, woody midrange and rolled-off shellac-era top.", 9.0f, 26.0f, -1.5f,
      {{150, 210, 480, 1050, 2850, 4200, 5200}},
      {{0, -2.5f, 1.8f, 1.2f, -0.5f, -4.0f, 0}},
      {{0.707f, 0.9f, 1.15f, 1.0f, 1.0f, 0.85f, 0.707f}} },
    { "FX | Lo-Fi Cassette", "Softened cassette-style bandwidth, slightly thickened mids and warm analogue drive.", 18.0f, 36.0f, -1.2f,
      {{55, 90, 280, 900, 4200, 9800, 11200}},
      {{0, 0.8f, -1.0f, 0.8f, -0.8f, -2.0f, 0}},
      {{0.707f, 0.9f, 1.0f, 0.95f, 1.1f, 0.85f, 0.707f}} },
    { "FX | Cathedral PA", "Distant public-address tone with reduced bass, a broad speech presence and a softened ceiling.", 5.0f, 14.0f, -1.2f,
      {{260, 340, 700, 1750, 3400, 6200, 7200}},
      {{0, -4.0f, 0.5f, 2.0f, 2.5f, -2.0f, 0}},
      {{0.707f, 0.9f, 1.0f, 1.2f, 1.1f, 0.9f, 0.707f}} }

}};

struct TuningEntry
{
    int instrument; // 0 = electric guitar, 1 = bass guitar
    int strings;
    const char* name;
    const char* notes;
    const char* lowestNote;
    int lowestMidi;
};

const std::array<TuningEntry, 70> tuningEntries {{
    // Guitar 6-string
    {0, 6, "E Standard", "E2 A2 D3 G3 B3 E4", "E2", 40},
    {0, 6, "Drop D", "D2 A2 D3 G3 B3 E4", "D2", 38},
    {0, 6, "D Standard", "D2 G2 C3 F3 A3 D4", "D2", 38},
    {0, 6, "Drop C", "C2 G2 C3 F3 A3 D4", "C2", 36},
    {0, 6, "C Standard", "C2 F2 Bb2 Eb3 G3 C4", "C2", 36},
    {0, 6, "B Standard", "B1 E2 A2 D3 F#3 B3", "B1", 35},
    // Guitar 7-string
    {0, 7, "B Standard", "B1 E2 A2 D3 G3 B3 E4", "B1", 35},
    {0, 7, "Drop A", "A1 E2 A2 D3 G3 B3 E4", "A1", 33},
    {0, 7, "A Standard", "A1 D2 G2 C3 F3 A3 D4", "A1", 33},
    {0, 7, "Drop G", "G1 D2 G2 C3 F3 A3 D4", "G1", 31},
    // Guitar 8-string
    {0, 8, "F# Standard", "F#1 B1 E2 A2 D3 G3 B3 E4", "F#1", 30},
    {0, 8, "Drop E", "E1 B1 E2 A2 D3 G3 B3 E4", "E1", 28},
    {0, 8, "Drop D", "D1 A1 D2 G2 C3 F3 A3 D4", "D1", 26},
    // Guitar 9-string
    {0, 9, "C# Standard", "C#1 F#1 B1 E2 A2 D3 G3 B3 E4", "C#1", 25},
    {0, 9, "Drop B", "B0 F#1 B1 E2 A2 D3 G3 B3 E4", "B0", 23},
    {0, 9, "Drop A", "A0 E1 A1 D2 G2 B2 E3 A3 D4", "A0", 21},

    // Bass 4-string
    {1, 4, "E Standard", "E1 A1 D2 G2", "E1", 28},
    {1, 4, "Drop D", "D1 A1 D2 G2", "D1", 26},
    {1, 4, "D Standard", "D1 G1 C2 F2", "D1", 26},
    {1, 4, "C Standard", "C1 F1 Bb1 Eb2", "C1", 24},
    // Bass 5-string
    {1, 5, "B Standard", "B0 E1 A1 D2 G2", "B0", 23},
    {1, 5, "Drop A", "A0 E1 A1 D2 G2", "A0", 21},
    {1, 5, "E A D G C", "E1 A1 D2 G2 C3", "E1", 28},
    // Bass 6-string
    {1, 6, "B Standard", "B0 E1 A1 D2 G2 C3", "B0", 23},
    {1, 6, "F# Standard", "F#0 B0 E1 A1 D2 G2", "F#0", 18},
    {1, 6, "Low E", "E0 A0 D1 G1 C2 F2", "E0", 16},
    // Bass 7-string
    {1, 7, "F# Standard", "F#0 B0 E1 A1 D2 G2 C3", "F#0", 18},
    {1, 7, "C# Standard", "C#0 F#0 B0 E1 A1 D2 G2", "C#0", 13},
    // Bass 8-string
    {1, 8, "C# Standard", "C#0 F#0 B0 E1 A1 D2 G2 C3", "C#0", 13},
    // Bass 9-string (custom extended-range example)
    {1, 9, "B Extended", "B0 F#1 B1 E2 A2 D3 G3 C4 F4", "B0", 23},

    // Additional 6-string guitar tunings: alternate standards, open, modal and baritone.
    {0, 6, "Eb Standard", "Eb2 Ab2 Db3 Gb3 Bb3 Eb4", "Eb2", 39},
    {0, 6, "Drop Db", "Db2 Ab2 Db3 Gb3 Bb3 Eb4", "Db2", 37},
    {0, 6, "C# Standard", "C#2 F#2 B2 E3 G#3 C#4", "C#2", 37},
    {0, 6, "Drop B", "B1 F#2 B2 E3 G#3 C#4", "B1", 35},
    {0, 6, "Drop A", "A1 E2 A2 D3 F#3 B3", "A1", 33},
    {0, 6, "Open D", "D2 A2 D3 F#3 A3 D4", "D2", 38},
    {0, 6, "Open E", "E2 B2 E3 G#3 B3 E4", "E2", 40},
    {0, 6, "Open G", "D2 G2 D3 G3 B3 D4", "D2", 38},
    {0, 6, "Open A", "E2 A2 E3 A3 C#4 E4", "E2", 40},
    {0, 6, "Open C", "C2 G2 C3 G3 C4 E4", "C2", 36},
    {0, 6, "DADGAD", "D2 A2 D3 G3 A3 D4", "D2", 38},
    {0, 6, "Double Drop D", "D2 A2 D3 G3 B3 D4", "D2", 38},
    {0, 6, "Nashville High-Strung", "E3 A3 D4 G4 B3 E4", "E3", 52},
    {0, 6, "FACGCE", "F2 A2 C3 G3 C4 E4", "F2", 41},
    {0, 6, "CGCGCE", "C2 G2 C3 G3 C4 E4", "C2", 36},
    {0, 6, "CGDGAD", "C2 G2 D3 G3 A3 D4", "C2", 36},
    {0, 6, "Orkney", "C2 G2 D3 G3 C4 D4", "C2", 36},
    {0, 6, "Open D Minor", "D2 A2 D3 F3 A3 D4", "D2", 38},
    {0, 6, "Open G Minor", "D2 G2 D3 G3 Bb3 D4", "D2", 38},
    {0, 6, "Baritone A Standard", "A1 D2 G2 C3 E3 A3", "A1", 33},
    {0, 6, "Baritone G Standard", "G1 C2 F2 Bb2 D3 G3", "G1", 31},

    // Additional 7-string guitar tunings.
    {0, 7, "G# Standard", "G#1 C#2 F#2 B2 E3 G#3 C#4", "G#1", 32},
    {0, 7, "Drop G#", "G#1 D#2 G#2 C#3 F#3 A#3 D#4", "G#1", 32},
    {0, 7, "Drop F#", "F#1 C#2 F#2 B2 E3 G#3 C#4", "F#1", 30},
    {0, 7, "Drop C", "C2 G2 C3 F3 A3 D4 G4", "C2", 36},
    {0, 7, "G Standard", "G1 C2 F2 Bb2 D3 G3 C4", "G1", 31},
    {0, 7, "Open G", "D2 G2 D3 G3 B3 D4 G4", "D2", 38},
    {0, 7, "Open D", "D2 A2 D3 F#3 A3 D4 A4", "D2", 38},
    {0, 7, "A# Standard", "A#1 D#2 G#2 C#3 F3 A#3 D#4", "A#1", 34},

    // Additional 8-string guitar tunings.
    {0, 8, "Drop C", "C1 G1 C2 F2 A2 D3 G3 B3", "C1", 24},
    {0, 8, "Drop B", "B0 F#1 B1 E2 A2 D3 F#3 B3", "B0", 23},
    {0, 8, "E Standard", "E1 A1 D2 G2 C3 F3 A3 D4", "E1", 28},
    {0, 8, "F Standard", "F1 Bb1 Eb2 Ab2 Db3 Gb3 Bb3 Eb4", "F1", 29},
    {0, 8, "A Standard", "A0 D1 G1 C2 F2 A2 D3 G3", "A0", 21},
    {0, 8, "Drop A", "A0 E1 A1 D2 G2 C3 E3 A3", "A0", 21},

    // Additional 9-string guitar tunings for extended-range instruments.
    {0, 9, "Drop G", "G0 D1 G1 C2 F2 A2 D3 G3 C4", "G0", 19},
    {0, 9, "C Standard", "C1 G1 C2 F2 A2 D3 G3 B3 E4", "C1", 24},
    {0, 9, "B Standard", "B0 F#1 B1 E2 A2 D3 G3 B3 E4", "B0", 23},
    {0, 9, "Drop F#", "F#0 C#1 F#1 B1 E2 A2 D3 G3 C#4", "F#0", 18},
    {0, 9, "G# Standard", "G#0 D#1 G#1 C#2 F#2 B2 E3 G#3 C#4", "G#0", 20}
}};

juce::StringArray getAllTuningParameterChoices()
{
    juce::StringArray choices;
    for (const auto& tuning : tuningEntries)
    {
        const auto instrumentName = tuning.instrument == 0 ? "Guitar" : "Bass";
        choices.add(juce::String(instrumentName) + " " + juce::String(tuning.strings)
                    + "-string | " + tuning.name);
    }
    return choices;
}

int findTuningIndex(int instrument, int stringCount, const juce::String& name)
{
    for (size_t i = 0; i < tuningEntries.size(); ++i)
        if (tuningEntries[i].instrument == instrument
            && tuningEntries[i].strings == stringCount
            && name == tuningEntries[i].name)
            return static_cast<int>(i);
    return -1;
}


}

AnalogEQAudioProcessor::AnalogEQAudioProcessor()
    : AudioProcessor(BusesProperties()
          .withInput("Input", juce::AudioChannelSet::stereo(), true)
          .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      juce::Thread("Analog EQ FFT"),
      parameters(*this, nullptr, "ANALOG_EQ_STATE", createParameterLayout())
{
    for (auto& sample : inputSpectrum)
        sample.store(0.0f, std::memory_order_relaxed);
    for (auto& sample : outputSpectrum)
        sample.store(0.0f, std::memory_order_relaxed);
    for (auto& band : responseCoefficients)
        for (auto& coefficient : band)
            coefficient.store(0.0f, std::memory_order_relaxed);
    for (auto& enabled : responseBandEnabled)
        enabled.store(false, std::memory_order_relaxed);

    for (int i = 0; i < bandIDs.size(); ++i)
    {
        auto& refs = filterParameters[(size_t)i];
        refs.frequency = parameters.getRawParameterValue(bandIDs[i] + "FREQ");
        refs.gain = parameters.getRawParameterValue(bandIDs[i] + "GAIN");
        refs.q = parameters.getRawParameterValue(bandIDs[i] + "Q");
        refs.enabled = parameters.getRawParameterValue(bandIDs[i] + "ON");
        responseBandEnabled[(size_t)i].store(true, std::memory_order_relaxed);
    }

}

AnalogEQAudioProcessor::~AnalogEQAudioProcessor()
{
    stopThread(2000);
}

juce::AudioProcessorValueTreeState::ParameterLayout AnalogEQAudioProcessor::createParameterLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> params;

    params.push_back(std::make_unique<AudioParameterBool>("ANALOG", "Analog Character", true));
    params.push_back(std::make_unique<AudioParameterFloat>("DRIVE", "Drive", NormalisableRange<float>(0.0f, 100.0f, 0.1f), 8.0f));
    params.push_back(std::make_unique<AudioParameterFloat>("SATURATION", "Saturation", NormalisableRange<float>(0.0f, 100.0f, 0.1f), 12.0f));
    params.push_back(std::make_unique<AudioParameterFloat>("OUTPUT", "Output", NormalisableRange<float>(-18.0f, 18.0f, 0.1f), 0.0f));
    params.push_back(std::make_unique<AudioParameterChoice>("INSTRUMENT", "Instrument",
        StringArray { "Electric Guitar", "Bass Guitar" }, 0));
    params.push_back(std::make_unique<AudioParameterChoice>("STRINGCOUNT", "String Count",
        StringArray { "4", "5", "6", "7", "8", "9" }, 2));
    params.push_back(std::make_unique<AudioParameterChoice>("TUNING", "Tuning",
        getAllTuningParameterChoices(), 0));

    struct Defaults { float freq, gain, q; };
    const Defaults defaults[] {
        { 35.0f, 0.0f, 0.707f }, { 110.0f, 2.0f, 0.8f },
        { 320.0f, 0.0f, 1.0f }, { 1800.0f, 0.0f, 1.0f },
        { 4800.0f, 0.0f, 1.0f }, { 12000.0f, 1.5f, 0.707f },
        { 19000.0f, 0.0f, 0.707f }
    };

    for (int i = 0; i < bandIDs.size(); ++i)
    {
        const auto id = bandIDs[i];
        params.push_back(std::make_unique<AudioParameterBool>(id + "ON", id + " On", true));
        params.push_back(std::make_unique<AudioParameterFloat>(id + "FREQ", id + " Frequency",
            NormalisableRange<float>(20.0f, 20000.0f, 1.0f, 0.25f), defaults[i].freq));
        params.push_back(std::make_unique<AudioParameterFloat>(id + "GAIN", id + " Gain",
            NormalisableRange<float>(-18.0f, 18.0f, 0.1f), defaults[i].gain));
        params.push_back(std::make_unique<AudioParameterFloat>(id + "Q", id + " Q",
            NormalisableRange<float>(0.1f, 10.0f, 0.01f, 0.5f), defaults[i].q));
    }

    return { params.begin(), params.end() };
}

float AnalogEQAudioProcessor::value(const juce::String& id) const
{
    if (auto* p = parameters.getRawParameterValue(id))
        return p->load(std::memory_order_relaxed);
    return 0.0f;
}

void AnalogEQAudioProcessor::setParameterValue(const juce::String& id, float newValue)
{
    if (auto* parameter = parameters.getParameter(id))
        parameter->setValueNotifyingHost(parameter->convertTo0to1(newValue));
}

juce::StringArray AnalogEQAudioProcessor::getFactoryPresetCategories()
{
    return factoryPresetCategoryNames;
}

juce::StringArray AnalogEQAudioProcessor::getFactoryPresetNames()
{
    juce::StringArray names;
    for (const auto& preset : factoryPresets)
        names.add(preset.name);
    return names;
}

juce::StringArray AnalogEQAudioProcessor::getFactoryPresetNames(int categoryIndex)
{
    juce::StringArray names;
    if (!juce::isPositiveAndBelow(categoryIndex, factoryPresetCategoryNames.size()))
        return names;

    for (const auto& preset : factoryPresets)
        if (getFactoryPresetCategory(preset) == categoryIndex)
            names.add(preset.name);

    return names;
}

int AnalogEQAudioProcessor::getFactoryPresetIndexForCategoryOption(int categoryIndex, int optionIndex)
{
    if (!juce::isPositiveAndBelow(categoryIndex, factoryPresetCategoryNames.size()) || optionIndex < 0)
        return -1;

    int currentOption = 0;
    for (size_t i = 0; i < factoryPresets.size(); ++i)
    {
        if (getFactoryPresetCategory(factoryPresets[i]) == categoryIndex)
        {
            if (currentOption == optionIndex)
                return static_cast<int>(i);
            ++currentOption;
        }
    }
    return -1;
}

juce::String AnalogEQAudioProcessor::getFactoryPresetDescription(int presetIndex)
{
    if (!juce::isPositiveAndBelow(presetIndex, (int)factoryPresets.size()))
        return {};
    return factoryPresets[(size_t)presetIndex].description;
}

juce::StringArray AnalogEQAudioProcessor::getTuningOptions(int instrument, int stringCount)
{
    juce::StringArray options;
    for (const auto& tuning : tuningEntries)
        if (tuning.instrument == instrument && tuning.strings == stringCount)
            options.add(juce::String(tuning.name) + "  (" + tuning.notes + ")");
    return options;
}

int AnalogEQAudioProcessor::getTuningCount()
{
    return static_cast<int>(tuningEntries.size());
}

int AnalogEQAudioProcessor::getTuningIndexForOption(int instrument, int stringCount, int optionIndex)
{
    int currentOption = 0;
    for (size_t i = 0; i < tuningEntries.size(); ++i)
    {
        const auto& tuning = tuningEntries[i];
        if (tuning.instrument == instrument && tuning.strings == stringCount)
        {
            if (currentOption == optionIndex)
                return static_cast<int>(i);
            ++currentOption;
        }
    }
    return -1;
}

int AnalogEQAudioProcessor::getTuningIndexByName(int instrument, int stringCount, const juce::String& name)
{
    return findTuningIndex(instrument, stringCount, name);
}

juce::String AnalogEQAudioProcessor::getTuningSummary(int tuningIndex)
{
    if (!juce::isPositiveAndBelow(tuningIndex, (int)tuningEntries.size()))
        return "Select an available tuning.";

    const auto& tuning = tuningEntries[(size_t)tuningIndex];
    const auto frequency = 440.0 * std::pow(2.0, (tuning.lowestMidi - 69) / 12.0);
    return juce::String("NOTES: ") + tuning.notes + "   |   LOWEST STRING: "
        + tuning.lowestNote + "  (" + juce::String(frequency, 2) + " Hz)";
}

void AnalogEQAudioProcessor::loadFactoryPreset(int presetIndex)
{
    if (!juce::isPositiveAndBelow(presetIndex, (int)factoryPresets.size()))
        return;

    const auto& preset = factoryPresets[(size_t)presetIndex];
    setParameterValue("ANALOG", 1.0f);
    setParameterValue("DRIVE", preset.drive);
    setParameterValue("SATURATION", preset.saturation);
    setParameterValue("OUTPUT", preset.output);

    if (preset.instrument >= 0 && preset.stringCount >= 4 && preset.stringCount <= 9)
    {
        setParameterValue("INSTRUMENT", static_cast<float>(preset.instrument));
        setParameterValue("STRINGCOUNT", static_cast<float>(preset.stringCount - 4));
        const auto tuningIndex = findTuningIndex(preset.instrument, preset.stringCount,
                                                   preset.tuningName != nullptr ? preset.tuningName : "");
        if (tuningIndex >= 0)
            setParameterValue("TUNING", static_cast<float>(tuningIndex));
    }

    for (int i = 0; i < bandIDs.size(); ++i)
    {
        const auto id = bandIDs[i];
        setParameterValue(id + "ON", 1.0f);
        setParameterValue(id + "FREQ", preset.frequency[(size_t)i]);
        setParameterValue(id + "GAIN", preset.gain[(size_t)i]);
        setParameterValue(id + "Q", preset.q[(size_t)i]);
    }
}

juce::File AnalogEQAudioProcessor::getUserPresetDirectory() const
{
    auto directory = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
        .getChildFile("MikeTheGrind Audio")
        .getChildFile("Analog EQ")
        .getChildFile("Presets");
    directory.createDirectory();
    return directory;
}

bool AnalogEQAudioProcessor::saveUserPreset(const juce::File& destination)
{
    auto target = destination.withFileExtension("xml");
    if (!target.getParentDirectory().exists())
        target.getParentDirectory().createDirectory();

    auto state = parameters.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    if (xml == nullptr)
        return false;

    xml->setAttribute("plugin", "MIKETHEGRIND AUDIO - ANALOG EQ");
    return xml->writeTo(target);
}

bool AnalogEQAudioProcessor::loadUserPreset(const juce::File& source)
{
    auto xml = juce::XmlDocument::parse(source);
    if (xml == nullptr || !xml->hasTagName(parameters.state.getType()))
        return false;

    auto restoredState = juce::ValueTree::fromXml(*xml);
    if (!restoredState.isValid())
        return false;

    parameters.replaceState(restoredState);
    return true;
}

bool AnalogEQAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto input = layouts.getMainInputChannelSet();
    const auto output = layouts.getMainOutputChannelSet();
    return input == output && (input == juce::AudioChannelSet::mono()
                            || input == juce::AudioChannelSet::stereo());
}

void AnalogEQAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    // Force coefficient recalculation when the host changes the sample rate.
    filterParametersInitialised = false;
    spec.sampleRate = sampleRate;
    spec.maximumBlockSize = static_cast<juce::uint32>(samplesPerBlock);
    spec.numChannels = static_cast<juce::uint32>(getTotalNumOutputChannels());

    for (auto& filter : filters)
        filter.prepare(spec);

    saturatorOversampling = std::make_unique<juce::dsp::Oversampling<float>>(
        static_cast<size_t>(getTotalNumOutputChannels()), 1,
        juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true);
    saturatorOversampling->initProcessing(static_cast<size_t>(samplesPerBlock));
    saturatorOversampling->reset();
    setLatencySamples(juce::roundToInt(saturatorOversampling->getLatencyInSamples()));

    const auto oversampledRate = sampleRate * (double)saturatorOversampling->getOversamplingFactor();
    driveSmoother.reset(oversampledRate, 0.025);
    saturationSmoother.reset(oversampledRate, 0.025);
    // Output gain is also used when the nonlinear stage is bypassed, so smooth at base rate.
    outputGainSmoother.reset(sampleRate, 0.020);
    analogBlendSmoother.reset(oversampledRate, 0.020);
    driveSmoother.setCurrentAndTargetValue(value("DRIVE"));
    saturationSmoother.setCurrentAndTargetValue(value("SATURATION"));
    outputGainSmoother.setCurrentAndTargetValue(juce::Decibels::decibelsToGain(value("OUTPUT")));
    analogBlendSmoother.setCurrentAndTargetValue(value("ANALOG") >= 0.5f ? 1.0f : 0.0f);

    analyzerInputBuffer.setSize(1, samplesPerBlock, false, true, true);
    analyzerPostEQBuffer.setSize(1, samplesPerBlock, false, true, true);
    inputFifo.fill(0.0f);
    outputFifo.fill(0.0f);
    analyzerWritePosition = 0;
    analyzerSamplesSinceFFT = 0;
    for (auto& sample : inputSpectrum)
        sample.store(0.0f, std::memory_order_relaxed);
    for (auto& sample : outputSpectrum)
        sample.store(0.0f, std::memory_order_relaxed);

    updateFilters();
}

void AnalogEQAudioProcessor::releaseResources()
{
}

void AnalogEQAudioProcessor::updateFilters()
{
    if (spec.sampleRate <= 0.0)
        return;

    const auto sr = spec.sampleRate;
    const auto maxFrequency = static_cast<float>(sr * 0.45);
    const auto safeFrequency = [maxFrequency](float frequency)
    {
        return juce::jlimit(10.0f, maxFrequency, frequency);
    };
    const auto read = [](const std::atomic<float>* parameter, float fallback)
    {
        return parameter != nullptr ? parameter->load(std::memory_order_relaxed) : fallback;
    };

    for (size_t i = 0; i < filterParameters.size(); ++i)
    {
        auto& refs = filterParameters[i];
        const float frequency = safeFrequency(read(refs.frequency, 1000.0f));
        const float gain = read(refs.gain, 0.0f);
        const float q = juce::jmax(0.05f, read(refs.q, 0.707f));
        const bool enabled = read(refs.enabled, 1.0f) >= 0.5f;

        const bool changed = !filterParametersInitialised
            || frequency != refs.lastFrequency || gain != refs.lastGain || q != refs.lastQ;

        responseBandEnabled[i].store(enabled, std::memory_order_relaxed);

        if (!changed)
            continue;

        std::array<float, 6> coefficients {};
        switch (i)
        {
            case 0:
                coefficients = juce::dsp::IIR::ArrayCoefficients<float>::makeHighPass(sr, frequency, 0.707f);
                break;
            case 1:
                coefficients = juce::dsp::IIR::ArrayCoefficients<float>::makeLowShelf(
                    sr, frequency, q, juce::Decibels::decibelsToGain(gain));
                break;
            case 2:
            case 3:
            case 4:
                coefficients = juce::dsp::IIR::ArrayCoefficients<float>::makePeakFilter(
                    sr, frequency, q, juce::Decibels::decibelsToGain(gain));
                break;
            case 5:
                coefficients = juce::dsp::IIR::ArrayCoefficients<float>::makeHighShelf(
                    sr, frequency, q, juce::Decibels::decibelsToGain(gain));
                break;
            case 6:
                coefficients = juce::dsp::IIR::ArrayCoefficients<float>::makeLowPass(sr, frequency, 0.707f);
                break;
            default:
                break;
        }

        // Assign into the already allocated coefficient state; never allocate in processBlock().
        *filters[i].state = coefficients;
        for (size_t coefficient = 0; coefficient < coefficients.size(); ++coefficient)
            responseCoefficients[i][coefficient].store(coefficients[coefficient], std::memory_order_relaxed);

        refs.lastFrequency = frequency;
        refs.lastGain = gain;
        refs.lastQ = q;
    }

    filterParametersInitialised = true;
}

void AnalogEQAudioProcessor::calculateEQResponse(const double* frequenciesHz,
                                                  double* responseDb,
                                                  size_t numPoints) const
{
    if (responseDb == nullptr || frequenciesHz == nullptr || numPoints == 0)
        return;

    std::fill(responseDb, responseDb + numPoints, 0.0);
    const auto sr = getSampleRate();
    if (sr <= 0.0)
        return;

    // Calculate from live APVTS values rather than coefficients last published by
    // processBlock(). The graph therefore follows knob/node edits immediately,
    // including while the host transport is stopped.
    const auto safeFrequency = [sr](float frequency)
    {
        return juce::jlimit(10.0f, static_cast<float>(sr * 0.45), frequency);
    };
    const auto gainToLinear = [](float gainDb)
    {
        return juce::Decibels::decibelsToGain(gainDb);
    };

    std::array<std::array<float, 6>, 7> coefficients {};
    coefficients[0] = juce::dsp::IIR::ArrayCoefficients<float>::makeHighPass(
        sr, safeFrequency(value("HPFFREQ")), 0.707f);
    coefficients[1] = juce::dsp::IIR::ArrayCoefficients<float>::makeLowShelf(
        sr, safeFrequency(value("LOWFREQ")), value("LOWQ"), gainToLinear(value("LOWGAIN")));
    coefficients[2] = juce::dsp::IIR::ArrayCoefficients<float>::makePeakFilter(
        sr, safeFrequency(value("LOWMIDFREQ")), value("LOWMIDQ"), gainToLinear(value("LOWMIDGAIN")));
    coefficients[3] = juce::dsp::IIR::ArrayCoefficients<float>::makePeakFilter(
        sr, safeFrequency(value("MIDFREQ")), value("MIDQ"), gainToLinear(value("MIDGAIN")));
    coefficients[4] = juce::dsp::IIR::ArrayCoefficients<float>::makePeakFilter(
        sr, safeFrequency(value("HIGHMIDFREQ")), value("HIGHMIDQ"), gainToLinear(value("HIGHMIDGAIN")));
    coefficients[5] = juce::dsp::IIR::ArrayCoefficients<float>::makeHighShelf(
        sr, safeFrequency(value("HIGHFREQ")), value("HIGHQ"), gainToLinear(value("HIGHGAIN")));
    coefficients[6] = juce::dsp::IIR::ArrayCoefficients<float>::makeLowPass(
        sr, safeFrequency(value("LPFFREQ")), 0.707f);

    constexpr double twoPi = juce::MathConstants<double>::twoPi;
    for (size_t band = 0; band < coefficients.size(); ++band)
    {
        if (value(bandIDs[(int) band] + "ON") < 0.5f)
            continue;

        const auto& c = coefficients[band];
        const double a0 = juce::jmax(1.0e-12, (double) c[3]);
        const double b0 = (double) c[0] / a0;
        const double b1 = (double) c[1] / a0;
        const double b2 = (double) c[2] / a0;
        const double a1 = (double) c[4] / a0;
        const double a2 = (double) c[5] / a0;

        for (size_t point = 0; point < numPoints; ++point)
        {
            const auto frequency = juce::jlimit(1.0, sr * 0.499, frequenciesHz[point]);
            const auto angle = -twoPi * frequency / sr;
            const std::complex<double> z(std::cos(angle), std::sin(angle));
            const auto z2 = z * z;
            const std::complex<double> numerator = b0 + b1 * z + b2 * z2;
            const std::complex<double> denominator = 1.0 + a1 * z + a2 * z2;
            const auto magnitude = std::abs(numerator / denominator);
            responseDb[point] += 20.0 * std::log10(juce::jmax(magnitude, 1.0e-6));
        }
    }
}

float AnalogEQAudioProcessor::calculateBandGainForResponse(int band, double frequencyHz,
                                                                       float targetCombinedDb) const
{
    if (band < 1 || band > 5)
        return 0.0f;

    const auto sr = getSampleRate();
    if (sr <= 0.0)
        return value(bandIDs[band] + "GAIN");

    const auto bandID = bandIDs[band];
    const auto frequency = juce::jlimit(10.0f, static_cast<float>(sr * 0.45),
                                         value(bandID + "FREQ"));
    const auto q = juce::jmax(0.05f, value(bandID + "Q"));
    const auto safeHz = juce::jlimit(1.0, sr * 0.499, frequencyHz);

    const auto responseForGain = [&](float gainDb)
    {
        const auto linearGain = juce::Decibels::decibelsToGain(gainDb);
        std::array<float, 6> c {};
        if (band == 1)
            c = juce::dsp::IIR::ArrayCoefficients<float>::makeLowShelf(sr, frequency, q, linearGain);
        else if (band == 5)
            c = juce::dsp::IIR::ArrayCoefficients<float>::makeHighShelf(sr, frequency, q, linearGain);
        else
            c = juce::dsp::IIR::ArrayCoefficients<float>::makePeakFilter(sr, frequency, q, linearGain);

        const double a0 = juce::jmax(1.0e-12, (double)c[3]);
        const double angle = -juce::MathConstants<double>::twoPi * safeHz / sr;
        const std::complex<double> z(std::cos(angle), std::sin(angle));
        const auto z2 = z * z;
        const std::complex<double> numerator = ((double)c[0] / a0)
            + ((double)c[1] / a0) * z + ((double)c[2] / a0) * z2;
        const std::complex<double> denominator = 1.0
            + ((double)c[4] / a0) * z + ((double)c[5] / a0) * z2;
        return (float)(20.0 * std::log10(juce::jmax(std::abs(numerator / denominator), 1.0e-6)));
    };

    double combinedNow = 0.0;
    calculateEQResponse(&safeHz, &combinedNow, 1);
    const auto currentGain = value(bandID + "GAIN");
    const bool bandIsEnabled = value(bandID + "ON") >= 0.5f;
    const auto otherBandsDb = combinedNow - (bandIsEnabled ? responseForGain(currentGain) : 0.0f);

    // Invert the selected band's response so the dragged handle lands exactly on
    // the composite EQ curve, even when neighbouring filters overlap.
    float low = -18.0f;
    float high = 18.0f;
    for (int iteration = 0; iteration < 26; ++iteration)
    {
        const auto middle = (low + high) * 0.5f;
        const auto combined = otherBandsDb + responseForGain(middle);
        if (combined < targetCombinedDb)
            low = middle;
        else
            high = middle;
    }

    return (low + high) * 0.5f;
}

float AnalogEQAudioProcessor::getSpectrumMagnitude(bool postEQ, int bin) const noexcept
{
    if (bin < 0 || bin >= fftBins)
        return 0.0f;

    return (postEQ ? outputSpectrum[(size_t)bin] : inputSpectrum[(size_t)bin])
        .load(std::memory_order_relaxed);
}

void AnalogEQAudioProcessor::enqueueAnalyzerSamples(int numSamples)
{
    const int requestedWrite = juce::jmin(numSamples, analyzerQueue.getFreeSpace());
    if (requestedWrite <= 0)
        return;

    int start1 = 0, size1 = 0, start2 = 0, size2 = 0;
    analyzerQueue.prepareToWrite(requestedWrite, start1, size1, start2, size2);
    const int numToWrite = size1 + size2;

    if (numToWrite <= 0)
        return;

    const auto copySegment = [this](int queueStart, int sourceStart, int count)
    {
        for (int i = 0; i < count; ++i)
        {
            queuedInputSamples[(size_t)(queueStart + i)] = analyzerInputBuffer.getSample(0, sourceStart + i);
            queuedOutputSamples[(size_t)(queueStart + i)] = analyzerPostEQBuffer.getSample(0, sourceStart + i);
        }
    };

    copySegment(start1, 0, size1);
    copySegment(start2, size1, size2);
    analyzerQueue.finishedWrite(numToWrite);
}

void AnalogEQAudioProcessor::processAnalyzerSamples(const float* input, const float* postEQ, int numSamples)
{
    for (int sample = 0; sample < numSamples; ++sample)
    {
        inputFifo[(size_t)analyzerWritePosition] = input[sample];
        outputFifo[(size_t)analyzerWritePosition] = postEQ[sample];
        analyzerWritePosition = (analyzerWritePosition + 1) % fftSize;

        if (++analyzerSamplesSinceFFT >= fftHopSize)
        {
            analyzerSamplesSinceFFT = 0;

            for (int i = 0; i < fftSize; ++i)
            {
                const int index = (analyzerWritePosition + i) % fftSize;
                fftInputData[(size_t)i] = inputFifo[(size_t)index];
                fftOutputData[(size_t)i] = outputFifo[(size_t)index];
            }
            std::fill(fftInputData.begin() + fftSize, fftInputData.end(), 0.0f);
            std::fill(fftOutputData.begin() + fftSize, fftOutputData.end(), 0.0f);

            fftWindow.multiplyWithWindowingTable(fftInputData.data(), fftSize);
            fftWindow.multiplyWithWindowingTable(fftOutputData.data(), fftSize);
            fft.performFrequencyOnlyForwardTransform(fftInputData.data());
            fft.performFrequencyOnlyForwardTransform(fftOutputData.data());

            for (int bin = 0; bin < fftBins; ++bin)
            {
                const auto inputMagnitude = fftInputData[(size_t)bin] * (4.0f / static_cast<float>(fftSize));
                const auto outputMagnitude = fftOutputData[(size_t)bin] * (4.0f / static_cast<float>(fftSize));

                const auto oldInput = inputSpectrum[(size_t)bin].load(std::memory_order_relaxed);
                const auto oldOutput = outputSpectrum[(size_t)bin].load(std::memory_order_relaxed);
                inputSpectrum[(size_t)bin].store(juce::jmax(inputMagnitude, oldInput * 0.78f),
                                                  std::memory_order_relaxed);
                outputSpectrum[(size_t)bin].store(juce::jmax(outputMagnitude, oldOutput * 0.78f),
                                                   std::memory_order_relaxed);
            }
        }
    }
}

void AnalogEQAudioProcessor::run()
{
    while (!threadShouldExit())
    {
        const int ready = analyzerQueue.getNumReady();
        if (ready <= 0)
        {
            wait(10);
            continue;
        }

        int start1 = 0, size1 = 0, start2 = 0, size2 = 0;
        const int requestedRead = juce::jmin(ready, 4096);
        analyzerQueue.prepareToRead(requestedRead, start1, size1, start2, size2);
        const int numToRead = size1 + size2;

        if (numToRead > 0)
        {
            processAnalyzerSamples(queuedInputSamples.data() + start1,
                                   queuedOutputSamples.data() + start1, size1);
            if (size2 > 0)
                processAnalyzerSamples(queuedInputSamples.data() + start2,
                                       queuedOutputSamples.data() + start2, size2);
            analyzerQueue.finishedRead(numToRead);
        }
    }
}

void AnalogEQAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    for (int ch = getTotalNumInputChannels(); ch < getTotalNumOutputChannels(); ++ch)
        buffer.clear(ch, 0, buffer.getNumSamples());

    const int numSamples = buffer.getNumSamples();
    const int inputChannels = juce::jmax(1, getTotalNumInputChannels());
    const bool canAnalyze = analysisEnabled.load(std::memory_order_relaxed)
                         && numSamples <= analyzerInputBuffer.getNumSamples();

    if (canAnalyze)
    {
        float blockPeak = 0.0f;
        for (int sample = 0; sample < numSamples; ++sample)
        {
            float mono = 0.0f;
            for (int channel = 0; channel < getTotalNumInputChannels(); ++channel)
            {
                const auto inputSample = buffer.getSample(channel, sample);
                mono += inputSample;
                blockPeak = juce::jmax(blockPeak, std::abs(inputSample));
            }
            analyzerInputBuffer.setSample(0, sample, mono / static_cast<float>(inputChannels));
        }

        const auto newDb = juce::Decibels::gainToDecibels(blockPeak, -60.0f);
        const auto oldDb = inputMeterDb.load(std::memory_order_relaxed);
        inputMeterDb.store(juce::jmax(newDb, oldDb - 0.8f), std::memory_order_relaxed);
    }

    updateFilters();
    juce::dsp::AudioBlock<float> block(buffer);

    for (size_t i = 0; i < filters.size(); ++i)
    {
        if (filterParameters[i].enabled != nullptr
            && filterParameters[i].enabled->load(std::memory_order_relaxed) >= 0.5f)
        {
            juce::dsp::ProcessContextReplacing<float> context(block);
            filters[i].process(context);
        }
        else
        {
            filters[i].reset();
        }
    }

    // Capture the corrected signal before the analog/output stage so the FFT comparison
    // isolates the EQ curve itself: INPUT versus POST-EQ.
    if (canAnalyze)
    {
        for (int sample = 0; sample < numSamples; ++sample)
        {
            float mono = 0.0f;
            for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
                mono += buffer.getSample(channel, sample);
            analyzerPostEQBuffer.setSample(0, sample, mono / static_cast<float>(juce::jmax(1, buffer.getNumChannels())));
        }
    }

    // The output gain remains active independently. The nonlinear 2x stage is bypassed
    // entirely when Analog Character is off, avoiding needless interpolation and filtering.
    driveSmoother.setTargetValue(value("DRIVE"));
    saturationSmoother.setTargetValue(value("SATURATION"));
    outputGainSmoother.setTargetValue(juce::Decibels::decibelsToGain(value("OUTPUT")));
    analogBlendSmoother.setTargetValue(value("ANALOG") >= 0.5f ? 1.0f : 0.0f);

    const bool needsAnalogStage = analogBlendSmoother.isSmoothing()
                               || analogBlendSmoother.getTargetValue() > 0.0001f;

    if (!needsAnalogStage)
    {
        if (outputGainSmoother.isSmoothing())
        {
            for (int sample = 0; sample < numSamples; ++sample)
            {
                const float gain = outputGainSmoother.getNextValue();
                for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
                    buffer.setSample(channel, sample, buffer.getSample(channel, sample) * gain);
            }
        }
        else
        {
            const float gain = outputGainSmoother.getCurrentValue();
            if (std::abs(gain - 1.0f) > 1.0e-6f)
                buffer.applyGain(gain);
        }
    }
    else
    {
        juce::dsp::AudioBlock<const float> inputBlock(buffer);
        auto oversampledBlock = saturatorOversampling->processSamplesUp(inputBlock);
        const auto oversamplingFactor = saturatorOversampling->getOversamplingFactor();
        float frameOutputGain = outputGainSmoother.getCurrentValue();

        for (size_t sample = 0; sample < oversampledBlock.getNumSamples(); ++sample)
        {
            // Advance the output smoother once per original-rate frame, not once per oversampled sample.
            if (sample % oversamplingFactor == 0)
                frameOutputGain = outputGainSmoother.getNextValue();

            const float drivePercent = driveSmoother.getNextValue();
            const float saturation = juce::jlimit(0.0f, 1.0f, saturationSmoother.getNextValue() * 0.01f);
            const float analogBlend = analogBlendSmoother.getNextValue();

            const float driveDb = drivePercent * 0.18f;
            const float driveGain = juce::Decibels::decibelsToGain(driveDb);
            const float makeup = juce::Decibels::decibelsToGain(-driveDb * 0.35f);
            const float curve = 1.0f + saturation * 5.0f;
            const float bias = saturation * 0.10f;
            const float biasTanh = std::tanh(bias * curve);
            const float slope = juce::jmax(0.001f, curve * (1.0f - biasTanh * biasTanh));
            const float asymmetryMix = saturation * 0.25f;

            for (size_t channel = 0; channel < oversampledBlock.getNumChannels(); ++channel)
            {
                auto* samples = oversampledBlock.getChannelPointer(channel);
                const float dry = samples[sample];
                float wet = dry * driveGain;

                if (saturation > 0.0001f)
                {
                    const float symmetric = std::tanh(wet * curve) / curve;
                    const float asymmetric = (std::tanh((wet + bias) * curve) - biasTanh) / slope;
                    const float shaped = symmetric * (1.0f - asymmetryMix) + asymmetric * asymmetryMix;
                    wet += (shaped - wet) * saturation;
                }

                wet *= makeup;
                const float analogOutput = dry + (wet - dry) * analogBlend;
                samples[sample] = analogOutput * frameOutputGain;
            }
        }

        juce::dsp::AudioBlock<float> outputBlock(buffer);
        saturatorOversampling->processSamplesDown(outputBlock);
    }

    if (canAnalyze)
    {
        float blockPeak = 0.0f;
        for (int sample = 0; sample < numSamples; ++sample)
            for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
                blockPeak = juce::jmax(blockPeak, std::abs(buffer.getSample(channel, sample)));

        const auto newDb = juce::Decibels::gainToDecibels(blockPeak, -60.0f);
        const auto oldDb = outputMeterDb.load(std::memory_order_relaxed);
        outputMeterDb.store(juce::jmax(newDb, oldDb - 0.8f), std::memory_order_relaxed);

        enqueueAnalyzerSamples(numSamples);
    }
}

void AnalogEQAudioProcessor::getStateInformation(juce::MemoryBlock& destination)
{
    auto state = parameters.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destination);
}

void AnalogEQAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName(parameters.state.getType()))
        parameters.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessorEditor* AnalogEQAudioProcessor::createEditor()
{
    return new AnalogEQAudioProcessorEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AnalogEQAudioProcessor();
}
