#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    using NRange = juce::NormalisableRange<float>;

    NRange hzRange (float lo, float hi, float centre)
    {
        NRange r (lo, hi);
        r.setSkewForCentre (centre);
        return r;
    }

    struct Preset
    {
        const char* name;
        std::vector<std::pair<const char*, float>> values;
    };

    const std::vector<Preset>& presets()
    {
        // Presets inspirerade av klassiska black metal-skivor – egna tolkningar av soundet,
        // ingen koppling till banden. Se README för vilka skivor som inspirerat vilket preset.
        static const std::vector<Preset> p {
            // Standard: rått, kallt och fräsigt
            { "Grym och rå",
              { { "mode", 0 }, { "input", 2 }, { "gate", -60 }, { "gateRelease", 60 }, { "tight", 160 },
                { "boost", 7 }, { "drive", 8.5f }, { "raw", 6 }, { "bass", -2 }, { "mid", -6 }, { "midFreq", 700 },
                { "treble", 5 }, { "presence", 6 }, { "amp", 0 }, { "cabinet", 2 },
                { "delayTime", 380 }, { "delayFeedback", 30 }, { "delayMix", 0 }, { "reverbSize", 60 }, { "reverbDark", 60 }, { "reverbMix", 10 }, { "output", -10.4f }, { "mix", 100 } } },
            // Burzum – Filosofem: ullig, mörk, söndrig fuzz, inget gate
            { "Philosophy",
              { { "mode", 0 }, { "input", 6 }, { "gate", -96 }, { "gateRelease", 200 }, { "tight", 90 },
                { "boost", 2 }, { "drive", 10.0f }, { "raw", 2 }, { "bass", 2 }, { "mid", 3 }, { "midFreq", 1000 },
                { "treble", -3 }, { "presence", -2 }, { "amp", 3 }, { "cabinet", 5 },
                { "delayTime", 420 }, { "delayFeedback", 25 }, { "delayMix", 0 }, { "reverbSize", 70 }, { "reverbDark", 75 }, { "reverbMix", 15 }, { "output", -4.3f }, { "mix", 100 } } },
            // Burzum – Hvis lyset tar oss: tunnare surr, hypnotiskt
            { "Lyset",
              { { "mode", 0 }, { "input", 3 }, { "gate", -80 }, { "gateRelease", 150 }, { "tight", 130 },
                { "boost", 5 }, { "drive", 9.0f }, { "raw", 7 }, { "bass", -1 }, { "mid", -1 }, { "midFreq", 900 },
                { "treble", 3 }, { "presence", 2 }, { "amp", 2 }, { "cabinet", 6 },
                { "delayTime", 450 }, { "delayFeedback", 30 }, { "delayMix", 8 }, { "reverbSize", 70 }, { "reverbDark", 70 }, { "reverbMix", 20 }, { "output", -6.8f }, { "mix", 100 } } },
            // Darkthrone – Transilvanian Hunger: tunt rakbladssurr utan botten
            { "Transylvania",
              { { "mode", 0 }, { "input", 2 }, { "gate", -96 }, { "gateRelease", 100 }, { "tight", 280 },
                { "boost", 3 }, { "drive", 8.0f }, { "raw", 10 }, { "bass", -9 }, { "mid", 2 }, { "midFreq", 1500 },
                { "treble", 7 }, { "presence", 8 }, { "amp", 5 }, { "cabinet", 4 },
                { "delayTime", 380 }, { "delayFeedback", 20 }, { "delayMix", 0 }, { "reverbSize", 50 }, { "reverbDark", 50 }, { "reverbMix", 5 }, { "output", -14.0f }, { "mix", 100 } } },
            // Darkthrone – A Blaze in the Northern Sky: rått men med crust och kropp
            { "Northern Blaze",
              { { "mode", 0 }, { "input", 2 }, { "gate", -72 }, { "gateRelease", 120 }, { "tight", 180 },
                { "boost", 5 }, { "drive", 8.5f }, { "raw", 8 }, { "bass", -3 }, { "mid", -2 }, { "midFreq", 800 },
                { "treble", 5 }, { "presence", 5 }, { "amp", 2 }, { "cabinet", 4 },
                { "delayTime", 380 }, { "delayFeedback", 25 }, { "delayMix", 0 }, { "reverbSize", 60 }, { "reverbDark", 60 }, { "reverbMix", 10 }, { "output", -10.3f }, { "mix", 100 } } },
            // Darkthrone – Under a Funeral Moon: grumligt, kallt, mellanregister i fokus
            { "Funeral Moon",
              { { "mode", 0 }, { "input", 2 }, { "gate", -96 }, { "gateRelease", 150 }, { "tight", 160 },
                { "boost", 4 }, { "drive", 9.0f }, { "raw", 6 }, { "bass", -4 }, { "mid", 2 }, { "midFreq", 1100 },
                { "treble", 3 }, { "presence", 3 }, { "amp", 5 }, { "cabinet", 7 },
                { "delayTime", 500 }, { "delayFeedback", 35 }, { "delayMix", 10 }, { "reverbSize", 85 }, { "reverbDark", 80 }, { "reverbMix", 25 }, { "output", -8.4f }, { "mix", 100 } } },
            // Mayhem – De Mysteriis Dom Sathanas: kallt, tydligt, ondskefullt mellanregister
            { "Mysteriis",
              { { "mode", 0 }, { "input", 2 }, { "gate", -62 }, { "gateRelease", 60 }, { "tight", 150 },
                { "boost", 6 }, { "drive", 8.0f }, { "raw", 5 }, { "bass", -1 }, { "mid", -1 }, { "midFreq", 900 },
                { "treble", 4 }, { "presence", 4 }, { "amp", 1 }, { "cabinet", 2 },
                { "delayTime", 380 }, { "delayFeedback", 25 }, { "delayMix", 0 }, { "reverbSize", 65 }, { "reverbDark", 65 }, { "reverbMix", 18 }, { "output", -9.5f }, { "mix", 100 } } },
            // Mayhem – Live in Leipzig: kaotiskt livesound, fullt ös, inget gate
            { "Leipzig",
              { { "mode", 0 }, { "input", 4 }, { "gate", -96 }, { "gateRelease", 100 }, { "tight", 140 },
                { "boost", 6 }, { "drive", 9.0f }, { "raw", 9 }, { "bass", -2 }, { "mid", 0 }, { "midFreq", 1000 },
                { "treble", 5 }, { "presence", 4 }, { "amp", 2 }, { "cabinet", 3 },
                { "delayTime", 300 }, { "delayFeedback", 20 }, { "delayMix", 0 }, { "reverbSize", 90 }, { "reverbDark", 55 }, { "reverbMix", 30 }, { "output", -10.7f }, { "mix", 100 } } },
            // Emperor – In the Nightside Eclipse: tät surrande vägg, urgröpt mellanregister
            { "Nightside",
              { { "mode", 0 }, { "input", 2 }, { "gate", -70 }, { "gateRelease", 140 }, { "tight", 120 },
                { "boost", 4 }, { "drive", 9.0f }, { "raw", 7 }, { "bass", 0 }, { "mid", -4 }, { "midFreq", 700 },
                { "treble", 5 }, { "presence", 5 }, { "amp", 0 }, { "cabinet", 2 },
                { "delayTime", 420 }, { "delayFeedback", 35 }, { "delayMix", 10 }, { "reverbSize", 88 }, { "reverbDark", 70 }, { "reverbMix", 35 }, { "output", -11.5f }, { "mix", 100 } } },
            // Gorgoroth – Pentagram: tunt, råt och arrogant
            { "Pentagram",
              { { "mode", 0 }, { "input", 2 }, { "gate", -80 }, { "gateRelease", 90 }, { "tight", 220 },
                { "boost", 5 }, { "drive", 8.5f }, { "raw", 9 }, { "bass", -5 }, { "mid", 1 }, { "midFreq", 1100 },
                { "treble", 6 }, { "presence", 5 }, { "amp", 5 }, { "cabinet", 4 },
                { "delayTime", 380 }, { "delayFeedback", 25 }, { "delayMix", 0 }, { "reverbSize", 55 }, { "reverbDark", 60 }, { "reverbMix", 8 }, { "output", -10.3f }, { "mix", 100 } } },
            // Bathory – Under the Sign of the Black Mark: proto, ullig och dov
            { "Black Mark",
              { { "mode", 0 }, { "input", 4 }, { "gate", -96 }, { "gateRelease", 160 }, { "tight", 100 },
                { "boost", 2 }, { "drive", 9.0f }, { "raw", 3 }, { "bass", 1 }, { "mid", 3 }, { "midFreq", 900 },
                { "treble", -1 }, { "presence", 0 }, { "amp", 3 }, { "cabinet", 3 },
                { "delayTime", 120 }, { "delayFeedback", 15 }, { "delayMix", 15 }, { "reverbSize", 92 }, { "reverbDark", 75 }, { "reverbMix", 30 }, { "output", -8.9f }, { "mix", 100 } } },
            // Immortal – Battles in the North: snöstorm, tunt och iskallt
            { "Northern Battles",
              { { "mode", 0 }, { "input", 2 }, { "gate", -75 }, { "gateRelease", 80 }, { "tight", 200 },
                { "boost", 5 }, { "drive", 9.0f }, { "raw", 9 }, { "bass", -4 }, { "mid", -3 }, { "midFreq", 800 },
                { "treble", 6 }, { "presence", 6 }, { "amp", 2 }, { "cabinet", 2 },
                { "delayTime", 400 }, { "delayFeedback", 30 }, { "delayMix", 0 }, { "reverbSize", 75 }, { "reverbDark", 65 }, { "reverbMix", 25 }, { "output", -11.5f }, { "mix", 100 } } },
            // Marduk – Panzer Division Marduk: tajt, komprimerat maskingevär
            { "Panzer",
              { { "mode", 0 }, { "input", 2 }, { "gate", -56 }, { "gateRelease", 35 }, { "tight", 200 },
                { "boost", 9 }, { "drive", 9.0f }, { "raw", 5 }, { "bass", -1 }, { "mid", -2 }, { "midFreq", 750 },
                { "treble", 4 }, { "presence", 5 }, { "amp", 0 }, { "cabinet", 2 },
                { "delayTime", 380 }, { "delayFeedback", 20 }, { "delayMix", 0 }, { "reverbSize", 40 }, { "reverbDark", 60 }, { "reverbMix", 0 }, { "output", -9.5f }, { "mix", 100 } } },
            // Funeral Mist – Maranatha: tät, kaotisk, söndermättad vägg
            { "Funeral",
              { { "mode", 0 }, { "input", 3 }, { "gate", -62 }, { "gateRelease", 45 }, { "tight", 140 },
                { "boost", 7 }, { "drive", 9.5f }, { "raw", 5 }, { "bass", 1 }, { "mid", -3 }, { "midFreq", 650 },
                { "treble", 3 }, { "presence", 4 }, { "amp", 0 }, { "cabinet", 3 },
                { "delayTime", 450 }, { "delayFeedback", 40 }, { "delayMix", 12 }, { "reverbSize", 80 }, { "reverbDark", 75 }, { "reverbMix", 20 }, { "output", -8.4f }, { "mix", 100 } } },
            // Funeral Mist – Salvation: skärande och ondskefullt mellanregister
            { "Salvation",
              { { "mode", 0 }, { "input", 4 }, { "gate", -60 }, { "gateRelease", 40 }, { "tight", 170 },
                { "boost", 9 }, { "drive", 9.5f }, { "raw", 7 }, { "bass", -1 }, { "mid", 2 }, { "midFreq", 1300 },
                { "treble", 4 }, { "presence", 6 }, { "amp", 0 }, { "cabinet", 2 },
                { "delayTime", 380 }, { "delayFeedback", 30 }, { "delayMix", 0 }, { "reverbSize", 70 }, { "reverbDark", 70 }, { "reverbMix", 15 }, { "output", -11.2f }, { "mix", 100 } } },
            // Dissection – Storm of the Light's Bane: svenskt, tajt, mättat, mindre fräs
            { "Chaos Magic",
              { { "mode", 0 }, { "input", 1 }, { "gate", -58 }, { "gateRelease", 50 }, { "tight", 150 },
                { "boost", 6 }, { "drive", 8.0f }, { "raw", 3 }, { "bass", 0 }, { "mid", -2 }, { "midFreq", 800 },
                { "treble", 3 }, { "presence", 4 }, { "amp", 1 }, { "cabinet", 2 },
                { "delayTime", 380 }, { "delayFeedback", 30 }, { "delayMix", 15 }, { "reverbSize", 75 }, { "reverbDark", 65 }, { "reverbMix", 20 }, { "output", -9.2f }, { "mix", 100 } } },
            // Ulver – Bergtatt: varmare, folkligt, mindre gain
            { "Bergtatt",
              { { "mode", 0 }, { "input", 0 }, { "gate", -70 }, { "gateRelease", 120 }, { "tight", 110 },
                { "boost", 3 }, { "drive", 6.5f }, { "raw", 4 }, { "bass", 1 }, { "mid", 0 }, { "midFreq", 850 },
                { "treble", 2 }, { "presence", 2 }, { "amp", 1 }, { "cabinet", 5 },
                { "delayTime", 480 }, { "delayFeedback", 35 }, { "delayMix", 15 }, { "reverbSize", 90 }, { "reverbDark", 60 }, { "reverbMix", 40 }, { "output", -9.8f }, { "mix", 100 } } },

            // Watain – Lawless Darkness: tjock, mättad och mörk svensk vägg, ritualeko
            { "Lawless",
              { { "mode", 0 }, { "input", 2 }, { "gate", -60 }, { "gateRelease", 50 }, { "tight", 140 },
                { "boost", 7 }, { "drive", 9.0f }, { "raw", 4 }, { "bass", 1 }, { "mid", -2 }, { "midFreq", 750 },
                { "treble", 3 }, { "presence", 4 }, { "amp", 0 }, { "cabinet", 3 },
                { "delayTime", 420 }, { "delayFeedback", 30 }, { "delayMix", 10 }, { "reverbSize", 75 }, { "reverbDark", 70 }, { "reverbMix", 22 }, { "output", -8.7f }, { "mix", 100 } } },
            // Taake – Nattestid ser porten vid: rå norsk crunch med rock'n'roll-attack
            { "Nattestid",
              { { "mode", 0 }, { "input", 2 }, { "gate", -66 }, { "gateRelease", 70 }, { "tight", 150 },
                { "boost", 5 }, { "drive", 8.0f }, { "raw", 7 }, { "bass", -2 }, { "mid", 1 }, { "midFreq", 1000 },
                { "treble", 5 }, { "presence", 5 }, { "amp", 2 }, { "cabinet", 4 },
                { "delayTime", 380 }, { "delayFeedback", 25 }, { "delayMix", 0 }, { "reverbSize", 55 }, { "reverbDark", 60 }, { "reverbMix", 12 }, { "output", -10.8f }, { "mix", 100 } } },
            // Mgła – Exercises in Futility: varm, organisk och tydlig, mindre fräs, ackorden hörs
            { "Exercises",
              { { "mode", 0 }, { "input", 1 }, { "gate", -62 }, { "gateRelease", 80 }, { "tight", 120 },
                { "boost", 5 }, { "drive", 7.0f }, { "raw", 3 }, { "bass", 0 }, { "mid", 1 }, { "midFreq", 900 },
                { "treble", 2 }, { "presence", 3 }, { "amp", 1 }, { "cabinet", 2 },
                { "delayTime", 380 }, { "delayFeedback", 25 }, { "delayMix", 0 }, { "reverbSize", 70 }, { "reverbDark", 65 }, { "reverbMix", 18 }, { "output", -8.5f }, { "mix", 100 } } },
            // Craft – Void: torr, punkig och smutsig svensk crust i mellanregistret
            { "Void",
              { { "mode", 0 }, { "input", 2 }, { "gate", -60 }, { "gateRelease", 50 }, { "tight", 160 },
                { "boost", 6 }, { "drive", 8.5f }, { "raw", 6 }, { "bass", -1 }, { "mid", 2 }, { "midFreq", 1100 },
                { "treble", 4 }, { "presence", 4 }, { "amp", 2 }, { "cabinet", 3 },
                { "delayTime", 380 }, { "delayFeedback", 25 }, { "delayMix", 0 }, { "reverbSize", 30 }, { "reverbDark", 60 }, { "reverbMix", 5 }, { "output", -9.6f }, { "mix", 100 } } },

            // Ondskapt – Draco Sit Mihi Dux: långsamt, tjockt och ondskefullt, grottlik rymd
            { "Draco",
              { { "mode", 0 }, { "input", 2 }, { "gate", -64 }, { "gateRelease", 90 }, { "tight", 110 },
                { "boost", 6 }, { "drive", 9.0f }, { "raw", 4 }, { "bass", 2 }, { "mid", -3 }, { "midFreq", 650 },
                { "treble", 2 }, { "presence", 3 }, { "amp", 0 }, { "cabinet", 3 },
                { "delayTime", 520 }, { "delayFeedback", 35 }, { "delayMix", 10 }, { "reverbSize", 90 }, { "reverbDark", 80 }, { "reverbMix", 35 }, { "output", -8.9f }, { "mix", 100 } } },
            // Marduk – Nightwing: kallt och tajt, skärande topp i blastbeat-tempo
            { "Nightwing",
              { { "mode", 0 }, { "input", 2 }, { "gate", -58 }, { "gateRelease", 40 }, { "tight", 180 },
                { "boost", 8 }, { "drive", 9.0f }, { "raw", 6 }, { "bass", -1 }, { "mid", -3 }, { "midFreq", 750 },
                { "treble", 5 }, { "presence", 5 }, { "amp", 0 }, { "cabinet", 2 },
                { "delayTime", 380 }, { "delayFeedback", 25 }, { "delayMix", 0 }, { "reverbSize", 60 }, { "reverbDark", 65 }, { "reverbMix", 12 }, { "output", -9.9f }, { "mix", 100 } } },
            // Dark Funeral – The Secrets of the Black Arts: snabbt, surrande och tätt svenskt fräs
            { "Black Arts",
              { { "mode", 0 }, { "input", 2 }, { "gate", -58 }, { "gateRelease", 40 }, { "tight", 170 },
                { "boost", 7 }, { "drive", 9.5f }, { "raw", 7 }, { "bass", -2 }, { "mid", -4 }, { "midFreq", 700 },
                { "treble", 6 }, { "presence", 6 }, { "amp", 0 }, { "cabinet", 2 },
                { "delayTime", 380 }, { "delayFeedback", 25 }, { "delayMix", 0 }, { "reverbSize", 65 }, { "reverbDark", 60 }, { "reverbMix", 15 }, { "output", -11.3f }, { "mix", 100 } } },

            // --- REN / UTAN DIST ---
            // Ambient clean: lång mörk delay och stor kall rymd, för intron och mellanspel
            { "Ren: Kall natt",
              { { "mode", 0 }, { "input", 0 }, { "gate", -75 }, { "gateRelease", 200 }, { "tight", 70 }, 
                { "boost", 0 }, { "drive", 3.0f }, { "raw", 3 }, { "bass", 0 }, { "mid", 0 }, { "midFreq", 800 },
                { "treble", 2 }, { "presence", 2 }, { "amp", 6 }, { "cabinet", 5 },
                { "delayTime", 450 }, { "delayFeedback", 45 }, { "delayMix", 30 }, { "reverbSize", 90 }, { "reverbDark", 70 }, { "reverbMix", 45 }, { "output", -8.4f }, { "mix", 100 } } },
            // Ulver – Kveldssanger-inspirerat: varm, nästan akustisk, lite rumsklang
            { "Ren: Kveldssanger",
              { { "mode", 0 }, { "input", 0 }, { "gate", -80 }, { "gateRelease", 200 }, { "tight", 80 }, 
                { "boost", 0 }, { "drive", 2.0f }, { "raw", 2 }, { "bass", -1 }, { "mid", 1 }, { "midFreq", 1000 },
                { "treble", 3 }, { "presence", 2 }, { "amp", 6 }, { "cabinet", 5 },
                { "delayTime", 380 }, { "delayFeedback", 25 }, { "delayMix", 0 }, { "reverbSize", 65 }, { "reverbDark", 50 }, { "reverbMix", 28 }, { "output", -4.1f }, { "mix", 100 } } },
            // Mörka clean-arpeggion som i Dissection- och Mgła-intron: tydligt med eko
            { "Ren: Dyster arpeggio",
              { { "mode", 0 }, { "input", 0 }, { "gate", -72 }, { "gateRelease", 150 }, { "tight", 90 }, 
                { "boost", 0 }, { "drive", 3.0f }, { "raw", 4 }, { "bass", 0 }, { "mid", -2 }, { "midFreq", 700 },
                { "treble", 3 }, { "presence", 3 }, { "amp", 6 }, { "cabinet", 2 },
                { "delayTime", 380 }, { "delayFeedback", 35 }, { "delayMix", 20 }, { "reverbSize", 80 }, { "reverbDark", 65 }, { "reverbMix", 30 }, { "output", -10.7f }, { "mix", 100 } } },
            // Burzum – Rundgang um die transzendentale Säule der Singularität-inspirerat: dovt, drömskt, hypnotiskt
            { "Ren: Rundgang",
              { { "mode", 0 }, { "input", 0 }, { "gate", -80 }, { "gateRelease", 200 }, { "tight", 60 }, 
                { "boost", 0 }, { "drive", 4.0f }, { "raw", 1 }, { "bass", 2 }, { "mid", 2 }, { "midFreq", 900 },
                { "treble", -3 }, { "presence", -2 }, { "amp", 6 }, { "cabinet", 7 },
                { "delayTime", 520 }, { "delayFeedback", 50 }, { "delayMix", 28 }, { "reverbSize", 95 }, { "reverbDark", 85 }, { "reverbMix", 50 }, { "output", -9.8f }, { "mix", 100 } } },
            // Nästan ren med lite rörknaster, för atmosfäriska partier
            { "Lätt knaster",
              { { "mode", 0 }, { "input", 0 }, { "gate", -70 }, { "gateRelease", 120 }, { "tight", 90 }, 
                { "boost", 2 }, { "drive", 3.0f }, { "raw", 4 }, { "bass", 0 }, { "mid", 0 }, { "midFreq", 900 },
                { "treble", 3 }, { "presence", 3 }, { "amp", 1 }, { "cabinet", 5 },
                { "delayTime", 420 }, { "delayFeedback", 30 }, { "delayMix", 12 }, { "reverbSize", 75 }, { "reverbDark", 65 }, { "reverbMix", 25 }, { "output", -3.8f }, { "mix", 100 } } },

            // --- BAS ---
            // Allround black metal-bas: ren botten + grym topp
            { "Bas: Kall",
              { { "mode", 1 }, { "input", 1 }, { "gate", -64 }, { "gateRelease", 70 }, { "tight", 60 },
                { "boost", 6 }, { "drive", 7.0f }, { "raw", 4 }, { "xover", 170 }, { "lowLevel", 0 }, { "bass", 2 },
                { "mid", 0 }, { "midFreq", 900 }, { "treble", 2 }, { "presence", 3 }, { "amp", 0 }, { "cabinet", 8 },
                { "delayTime", 380 }, { "delayFeedback", 25 }, { "delayMix", 0 }, { "reverbSize", 50 }, { "reverbDark", 70 }, { "reverbMix", 5 },
                { "output", -4.1f }, { "mix", 100 } } },
            // Burzum-inspirerad: ullig fuzzbas
            { "Bas: Philosophy",
              { { "mode", 1 }, { "input", 4 }, { "gate", -96 }, { "gateRelease", 150 }, { "tight", 40 },
                { "boost", 3 }, { "drive", 9.5f }, { "raw", 2 }, { "xover", 120 }, { "lowLevel", 1 }, { "bass", 3 },
                { "mid", 3 }, { "midFreq", 800 }, { "treble", -3 }, { "presence", -2 }, { "amp", 3 }, { "cabinet", 9 },
                { "delayTime", 380 }, { "delayFeedback", 25 }, { "delayMix", 0 }, { "reverbSize", 60 }, { "reverbDark", 80 }, { "reverbMix", 10 },
                { "output", -2.2f }, { "mix", 100 } } },
            // Darkthrone-inspirerad: tunt skrammel
            { "Bas: Transylvania",
              { { "mode", 1 }, { "input", 2 }, { "gate", -96 }, { "gateRelease", 100 }, { "tight", 70 },
                { "boost", 5 }, { "drive", 6.0f }, { "raw", 9 }, { "xover", 220 }, { "lowLevel", -6 }, { "bass", -3 },
                { "mid", 3 }, { "midFreq", 1200 }, { "treble", 5 }, { "presence", 5 }, { "amp", 2 }, { "cabinet", 8 },
                { "delayTime", 380 }, { "delayFeedback", 25 }, { "delayMix", 0 }, { "reverbSize", 50 }, { "reverbDark", 60 }, { "reverbMix", 5 },
                { "output", -7.5f }, { "mix", 100 } } },
            // Mayhem-inspirerad: klangig, framträdande bas med attack
            { "Bas: Mysteriis",
              { { "mode", 1 }, { "input", 1 }, { "gate", -66 }, { "gateRelease", 60 }, { "tight", 60 },
                { "boost", 6 }, { "drive", 6.0f }, { "raw", 6 }, { "xover", 200 }, { "lowLevel", 0 }, { "bass", 1 },
                { "mid", 3 }, { "midFreq", 1000 }, { "treble", 4 }, { "presence", 4 }, { "amp", 1 }, { "cabinet", 8 },
                { "delayTime", 380 }, { "delayFeedback", 25 }, { "delayMix", 0 }, { "reverbSize", 55 }, { "reverbDark", 70 }, { "reverbMix", 8 },
                { "output", -7.3f }, { "mix", 100 } } },
            // Funeral Mist-inspirerad: grus och djup
            { "Bas: Funeral",
              { { "mode", 1 }, { "input", 2 }, { "gate", -66 }, { "gateRelease", 60 }, { "tight", 80 },
                { "boost", 9 }, { "drive", 8.5f }, { "raw", 7 }, { "xover", 240 }, { "lowLevel", 2 }, { "bass", 0 },
                { "mid", 3 }, { "midFreq", 1200 }, { "treble", 3 }, { "presence", 4 }, { "amp", 0 }, { "cabinet", 9 },
                { "delayTime", 380 }, { "delayFeedback", 25 }, { "delayMix", 0 }, { "reverbSize", 60 }, { "reverbDark", 75 }, { "reverbMix", 10 },
                { "output", -6.1f }, { "mix", 100 } } },
            // Ren bas med lite värme, för lugna partier
            { "Bas: Ren",
              { { "mode", 1 }, { "input", 0 }, { "gate", -75 }, { "gateRelease", 150 }, { "tight", 35 }, { "xover", 150 }, { "lowLevel", 0 }, 
                { "boost", 0 }, { "drive", 3.0f }, { "raw", 2 }, { "bass", 2 }, { "mid", 1 }, { "midFreq", 800 },
                { "treble", 1 }, { "presence", 1 }, { "amp", 6 }, { "cabinet", 8 },
                { "delayTime", 380 }, { "delayFeedback", 25 }, { "delayMix", 0 }, { "reverbSize", 50 }, { "reverbDark", 70 }, { "reverbMix", 8 }, { "output", -6.5f }, { "mix", 100 } } },
        };
        return p;
    }
}

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout DodProcessor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> ps;

    auto db = [] (float v, int) { return String (v, 1) + " dB"; };
    auto hz = [] (float v, int) { return v >= 1000.0f ? String (v / 1000.0f, 2) + " kHz" : String ((int) v) + " Hz"; };
    auto ms = [] (float v, int) { return String ((int) v) + " ms"; };
    auto pct = [] (float v, int) { return String ((int) v) + " %"; };

    auto add = [&] (const char* id, const char* name, NRange r, float def, std::function<String (float, int)> fmt)
    {
        ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, String::fromUTF8 (name), r, def,
                                                             AudioParameterFloatAttributes().withStringFromValueFunction (fmt)));
    };

    ps.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "mode", 1 }, String::fromUTF8 ("Läge"),
                                                          StringArray { "Gitarr", "Bas" }, 0));
    {
        StringArray amps;
        for (auto& a : dod::ampModels()) amps.add (String::fromUTF8 (a.name));
        ps.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "amp", 1 }, String::fromUTF8 ("Förstärkare"), amps, 0));
    }
    add ("input",       "Input",        NRange (-24.0f, 24.0f, 0.1f), 0.0f, db);
    add ("gate",        "Gate",         NRange (-96.0f, -20.0f, 0.1f), -60.0f,
         [] (float v, int) { return v <= -90.0f ? String ("Av") : String (v, 1) + " dB"; });
    add ("gateRelease", "Gate Release", hzRange (5.0f, 500.0f, 80.0f), 60.0f, ms);
    add ("tight",       "Tight",        hzRange (20.0f, 400.0f, 120.0f), 120.0f, hz);
    add ("boost",       "Boost",        NRange (0.0f, 12.0f, 0.1f), 6.0f, db);
    add ("drive",       "Drive",        NRange (0.0f, 10.0f, 0.01f), 8.5f,
         [] (float v, int) { return String (v, 1); });
    add ("raw",         "Rå",           NRange (0.0f, 10.0f, 0.01f), 6.0f,
         [] (float v, int) { return String (v, 1); });
    add ("xover",       "Crossover",    hzRange (60.0f, 400.0f, 170.0f), 180.0f, hz);
    add ("lowLevel",    "Ren botten",   NRange (-24.0f, 6.0f, 0.1f), 0.0f, db);
    add ("bass",        "Bas",          NRange (-12.0f, 12.0f, 0.1f), 0.0f, db);
    add ("mid",         "Mellan",       NRange (-12.0f, 12.0f, 0.1f), -6.0f, db);
    add ("midFreq",     "Mellan Frekv", hzRange (250.0f, 3000.0f, 800.0f), 700.0f, hz);
    add ("treble",      "Diskant",      NRange (-12.0f, 12.0f, 0.1f), 5.0f, db);
    add ("presence",    "Presence",     NRange (-12.0f, 12.0f, 0.1f), 6.0f, db);
    {
        StringArray cabs { "Av", "Filtermodell" };
        for (auto& c : dod::cabSpecs()) cabs.add (String::fromUTF8 (c.name));
        cabs.add ("Egen IR (fil)");
        ps.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "cabinet", 1 }, "Kabinett", cabs, dod::cabFirstIR));
    }
    add ("delayTime",     "Delay Tid",      hzRange (20.0f, 1500.0f, 350.0f), 380.0f, ms);
    add ("delayFeedback", "Delay Feedback", NRange (0.0f, 95.0f, 0.1f), 30.0f, pct);
    add ("delayMix",      "Delay Mix",      NRange (0.0f, 100.0f, 0.1f), 0.0f, pct);
    add ("reverbSize",    "Reverb Storlek", NRange (0.0f, 100.0f, 0.1f), 60.0f, pct);
    add ("reverbDark",    "Reverb Mörker",  NRange (0.0f, 100.0f, 0.1f), 60.0f, pct);
    add ("reverbMix",     "Reverb Mix",     NRange (0.0f, 100.0f, 0.1f), 10.0f, pct);
    add ("output",      "Output",       NRange (-36.0f, 12.0f, 0.1f), -10.0f, db);
    add ("mix",         "Mix",          NRange (0.0f, 100.0f, 0.1f), 100.0f,
         [] (float v, int) { return String ((int) v) + " %"; });

    return { ps.begin(), ps.end() };
}

DodProcessor::DodProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "DOD", createLayout())
{
    startTimerHz (10);
}

bool DodProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto in = layouts.getMainInputChannelSet();
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return in == out || (in == juce::AudioChannelSet::mono() && out == juce::AudioChannelSet::stereo());
}

void DodProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    engine.prepare (sampleRate, samplesPerBlock, 2);
    setLatencySamples (juce::roundToInt (engine.getLatencySamples()));
    loadedCabinet = -1;
    syncCabinet();
}

//==============================================================================
// Impulssvar laddas utanför ljudtråden: timern kollar om kabinettvalet ändrats.
void DodProcessor::timerCallback() { syncCabinet(); }

void DodProcessor::syncCabinet()
{
    const int cab = (int) apvts.getRawParameterValue ("cabinet")->load();
    const auto userPath = userIRFile.getFullPathName();
    if (cab == loadedCabinet && (cab != dod::cabUser || userPath == loadedUserPath))
        return;

    if (cab >= dod::cabFirstIR && cab < dod::cabUser)
    {
        engine.loadImpulse (dod::makeCabIR (dod::cabSpecs()[(size_t) (cab - dod::cabFirstIR)]), 48000.0);
    }
    else if (cab == dod::cabUser)
    {
        if (userIRFile.existsAsFile())
            engine.loadImpulse (userIRFile);
        loadedUserPath = userPath;
    }
    loadedCabinet = cab;
}

void DodProcessor::loadUserIR (const juce::File& file)
{
    userIRFile = file;
    apvts.state.setProperty ("userIR", file.getFullPathName(), nullptr);
    if (auto* param = apvts.getParameter ("cabinet"))
        param->setValueNotifyingHost (param->convertTo0to1 ((float) dod::cabUser));
    loadedUserPath = {};
    syncCabinet();
}

dod::Params DodProcessor::readParams() const
{
    auto v = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };
    dod::Params p;
    p.bassMode      = v ("mode") > 0.5f;
    p.inputDb       = v ("input");
    p.gateDb        = v ("gate");
    p.gateReleaseMs = v ("gateRelease");
    p.tightHz       = v ("tight");
    p.boostDb       = v ("boost");
    p.drive         = v ("drive");
    p.raw           = v ("raw");
    p.crossoverHz   = v ("xover");
    p.lowLevelDb    = v ("lowLevel");
    p.bassDb        = v ("bass");
    p.midDb         = v ("mid");
    p.midHz         = v ("midFreq");
    p.trebleDb      = v ("treble");
    p.presenceDb    = v ("presence");
    p.amp           = (int) v ("amp");
    p.cabinet       = (int) v ("cabinet");
    p.delayMs       = v ("delayTime");
    p.delayFeedback = v ("delayFeedback") / 100.0f;
    p.delayMix      = v ("delayMix") / 100.0f;
    p.reverbSize    = v ("reverbSize") / 100.0f;
    p.reverbDark    = v ("reverbDark") / 100.0f;
    p.reverbMix     = v ("reverbMix") / 100.0f;
    p.outputDb      = v ("output");
    p.mix           = v ("mix") / 100.0f;
    return p;
}

void DodProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numIn = getTotalNumInputChannels();
    const int numOut = getTotalNumOutputChannels();
    for (int ch = numIn; ch < numOut; ++ch)
        buffer.clear (ch, 0, buffer.getNumSamples());

    // Mono in -> stereo ut: duplicera först så att reverb/delay blir äkta stereo
    if (numIn == 1 && numOut == 2)
        buffer.copyFrom (1, 0, buffer, 0, 0, buffer.getNumSamples());

    engine.process (buffer, juce::jmax (1, numOut), readParams());
}

//==============================================================================
int DodProcessor::getNumPrograms() { return (int) presets().size(); }

const juce::String DodProcessor::getProgramName (int index)
{
    if (juce::isPositiveAndBelow (index, (int) presets().size()))
        return juce::String::fromUTF8 (presets()[(size_t) index].name);
    return {};
}

void DodProcessor::setCurrentProgram (int index)
{
    if (! juce::isPositiveAndBelow (index, (int) presets().size()))
        return;

    currentProgram = index;
    for (auto& [id, value] : presets()[(size_t) index].values)
        if (auto* param = apvts.getParameter (id))
            param->setValueNotifyingHost (param->convertTo0to1 (value));
}

void DodProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("program", currentProgram, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void DodProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto state = juce::ValueTree::fromXml (*xml);
            currentProgram = state.getProperty ("program", 0);
            userIRFile = juce::File (state.getProperty ("userIR", "").toString());
            apvts.replaceState (state);
            loadedCabinet = -1;
        }
}

juce::AudioProcessorEditor* DodProcessor::createEditor() { return new DodEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new DodProcessor(); }
