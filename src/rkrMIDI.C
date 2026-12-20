/*
  rakarrack-plus - a guitar effects software

  rkrMIDI.C  -  MIDI functions
  Copyright (C) 2008-2010 Josep Andreu
  Author: Josep Andreu
  Copyright (C) 2017- Stazed

 This program is free software; you can redistribute it and/or modify
 it under the terms of version 2 of the GNU General Public License
 as published by the Free Software Foundation.

 This program is distributed in the hope that it will be useful,
 but WITHOUT ANY WARRANTY; without even the implied warranty of
 MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 GNU General Public License (version 2) for more details.

 You should have received a copy of the GNU General Public License
 (version2)  along with this program; if not, write to the Free Software
 Foundation,
 Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307 USA

 */


#include "process.h"
#include "strlcpy.h"
#include <FL/fl_ask.H>  // for error pop up
#include <FL/Fl_Preferences.H>
#include <sys/wait.h>   // waitpid()
#include <unistd.h>     // fork(), _exit(), execvp()

#ifdef RKR_PLUS_LV2
#include <lv2/lv2plug.in/ns/ext/midi/midi.h>
#include <unistd.h>		// usleep()
#endif

/* MIDI control defines (Max - Min) / 127 - parameter ranges  */

const float C_MC_LFO_RNGE       =  float(LFO_NUM_TYPES - 1) / 127.0;

const float C_MC_7_RANGE        = 0.05511811f;      /* 7 / 127 = 0.055118110236 */
const float C_MC_8_RANGE        = 0.06299f;         /* 8 / 127 = 0.062992125984252 */
const float C_MC_12_RANGE       = 0.094488189f;     /* 12 / 127 = 0.094488188976 */
const float C_MC_23_RANGE       = 0.18110236f;      /* 23 / 127 = 0.1811023622047 */
const float C_MC_24_RANGE       = 0.18897638f;      /* 24 / 127 = 0.188976377953  */
const float C_MC_30_RANGE       = 0.236220472441f;  /* 30 / 127 = 0.2362204724409449 */
const float C_MC_32_RANGE       = 0.25196850393701f;  /* 32 / 127 = 0.2519685039370079 */
const float C_MC_33_RANGE       = 0.25984252f;      /* 33 / 127 = 0.2598425196850 */
const float C_MC_40_RANGE       = 0.31496063f;      /* (42 - 2) / 127 = 0.314960629921 */
const float C_MC_49_RANGE       = 0.385827f;        /* (50 - 1) / 127 = 0.385826771654 */
const float C_MC_55_RANGE       = 0.43307087f;      /* (65 - 10) / 127 = 0.433070866142 */
const float C_MC_57_RANGE       = 0.448818898f;     /* (-60 - -3) / 127 = 0.448818897638 */
const float C_MC_63_RANGE       = 0.49606299f;      /* (127 - 64) / 127 = 0.4960629921259843 */
const float C_MC_80_RANGE       = 0.62992126f;      /* 80 / 127 = 0.629921259843 */
const float C_MC_90_RANGE       = 0.708661417f;     /* 90 / 127 = 0.7086614173228 */
const float C_MC_94_RANGE       = 0.74015748f;      /* (-70 + 24) / 127 = 0.740157480315 */
const float C_MC_100_RANGE      = 0.7874016f;       /* 100 / 127 = 0.787401574803 */
const float C_MC_126_RANGE      = 0.99212598f;      /* (127 - 1) / 127 = 0.992125984252 */
const float C_MC_128_RANGE      = 1.007874015748f;  /* 128 / 127 = 1.007874015748 */
const float C_MC_130_RANGE      = 1.023622f;        /* (170 - 40) / 127 = 1.0236220472441 */
const float C_MC_240_RANGE      = 1.890f;           /* (250 - 10) / 127 = 1.889763779528 */
const float C_MC_245_RANGE      = 1.9291339f;       /* (250 - 5) / 127 = 1.929133858268 */
const float C_MC_248_RANGE      = 1.9527559055f;    /* (250 - 2) / 127 = 1.9527559055118 */
const float C_MC_249_RANGE      = 1.9606299212598f; /* (250 - 1) / 127 = 1.9606299212598 */
const float C_MC_360_RANGE      = 2.83464567f;      /* (380 - 20) / 127 = 2.8346456692913 */
const float C_MC_470_RANGE      = 3.7007874f;       /* (480 - 10) / 127 = 3.7007874015748 */
const float C_MC_490_RANGE      = 3.85826772f;      /* (500 - 10) / 127 = 3.858267716535 */
const float C_MC_495_RANGE      = 3.8976378f;       /* (500 - 5) / 127 = 3.8976377952756 */
const float C_MC_498_RANGE      = 3.92125984f;      /* (500 - 2) / 127 = 3.921259842519685 */
const float C_MC_500_RANGE      = 3.9370079f;       /* 500 / 127 = 3.937007874 */
const float C_MC_600_RANGE      = 4.724f;           /* 600  / 127 = 4.724409448819 */
const float C_MC_770_RANGE      = 6.062992126f;     /* (800 - 30) / 127 = 6.062992125984 */
const float C_MC_980_RANGE      = 7.716535433f;     /* (1000 - 20) / 127 = 7.716535433071 */
const float C_MC_990_RANGE      = 7.7952756f;       /* (1000 - 10) / 127 = 7.795275590551 */
const float C_MC_995_RANGE      = 7.8346457f;       /* (1000 - 5) / 127 = 7.8346456692913 */
const float C_MC_1480_RANGE     = 11.653543f;       /* (1500 - 20) / 127 = 11.6535433071 */
const float C_MC_1900_RANGE     = 14.96063f;        /* (4500 - 2600) / 127 = 14.96062992126 */
const float C_MC_1980_RANGE     = 15.59055118f;     /* (2000 - 20) / 127 = 15.5905511811 */
const float C_MC_1999_RANGE     = 15.748031f;       /* (2000 - 1) / 127 = 15.740157480315 */
const float C_MC_2000_RANGE     = 15.7480315f;      /* 2000 / 127 = 15.748031496063 */
const float C_MC_2480_RANGE     = 19.52756f;        /* (2500 - 20) / 127 =  19.527559055118 */
const float C_MC_3600_RANGE     = 28.34645669f;     /* (4000 - 400) / 127 = 28.3464566929134 */
const float C_MC_4000_RANGE     = 31.496063f;       /* 4000 / 127 = 31.496062992126 */
const float C_MC_4380_RANGE     = 34.488189f;       /* (4400 - 20) / 127 = 34.488188976378 */
const float C_MC_4999_RANGE     = 39.362205f;       /* (5000 - 1) / 127 = 39.362204724409 */
const float C_MC_5990_RANGE     = 47.165354f;       /* (6000 - 10) / 127 = 47.1653543307087 */
const float C_MC_6000_RANGE     = 47.2441f;         /* 6000 / 127 = 47.244094488189 */
const float C_MC_6800_RANGE     = 53.54330709f;     /* (8000 - 1200) / 127 = 53.5433070866142 */
const float C_MC_7000_RANGE     = 55.11811f;        /* (8000 - 1000) / 127 = 55.11811023622 */
const float C_MC_7200_RANGE     = 56.6929134f;      /* (8000 - 800) / 127 = 56.6929133858 */
const float C_MC_11200_RANGE    = 88.18898f;        /* (12000 - 800) / 127 = 88.188976377953 */
const float C_MC_15780_RANGE    = 124.25197f;       /* (16000 - 220) / 127 = 124.251968503937 */
const float C_MC_19980_RANGE    = 157.322835f;      /* (20000 - 20) / 127 = 157.322834645669 */
const float C_MC_19999_RANGE    = 157.472441f;      /* (20000 - 1) / 127 = 157.4724409448819 */
const float C_MC_20000_RANGE    = 157.480315f;      /* (26000 - 6000) / 127 = 157.480314961 */
const float C_MC_24000_RANGE    = 188.97638f;       /* (26000 - 2000) / 127 = 188.976377952756 */
const float C_MC_25980_RANGE    = 204.566929f;      /* (26000 - 20) / 127 = 204.5669291338583 */


/**
 *  The MIDI control parameters. This includes the default MIDI control
 *  parameters (1 - 127) as well as MIDI learn.
 *
 *  The los_params[] array is the order used by the MIDI learn window.
 * 
 *  The items are copied to Effects_Params struct:
 * 
 *      char Description[32]    = MC Parameter Description - MIDI Learn Window
 *      int MC_params_index     = Parameter MIDI control number
 *      int Effect_index        = Rack Effect number
 *      int Efx_param_index     = Effect parameter number
 *      int MC_offset           = MIDI control parameter offset
 *      double MC_range         = MIDI control parameter range multiplier
 * 
 * If any additional parameters are added, then the constant
 * C_MC_PARAMETER_SIZE must be adjusted.
 */
void
RKR::MIDI_control()
{
    static const std::string los_params[] =
    {
        "Alienwah Dry/Wet",         NTS(MC_Alien_DryWet),           NTS(EFX_ALIENWAH),      NTS(Alien_DryWet),         "127",     "-1.0",
        "Alienwah Pan",             NTS(MC_Alien_Pan),              NTS(EFX_ALIENWAH),      NTS(Alien_Pan),              "0",     "1.0",
        "Alienwah Tempo",           NTS(MC_Alien_LFO_Tempo),        NTS(EFX_ALIENWAH),      NTS(Alien_LFO_Tempo),        "1",     NTS(C_MC_600_RANGE),
        "Alienwah Random",          NTS(MC_Alien_LFO_Random),       NTS(EFX_ALIENWAH),      NTS(Alien_LFO_Random),       "0",     "1.0",
        "Alienwah LFO Type",        NTS(MC_Alien_LFO_Type),         NTS(EFX_ALIENWAH),      NTS(Alien_LFO_Type),         "0",     NTS(C_MC_LFO_RNGE),
        "Alienwah Phase",           NTS(MC_Alien_Phase),            NTS(EFX_ALIENWAH),      NTS(Alien_Phase),            "0",     "1.0",
        "Alienwah Stereo Df.",      NTS(MC_Alien_LFO_Stereo),       NTS(EFX_ALIENWAH),      NTS(Alien_LFO_Stereo),       "0",     "1.0",
        "Alienwah Depth",           NTS(MC_Alien_Depth),            NTS(EFX_ALIENWAH),      NTS(Alien_Depth),            "0",     "1.0",
        "Alienwah Delay",           NTS(MC_Alien_Delay),            NTS(EFX_ALIENWAH),      NTS(Alien_Delay),            "0",     NTS(C_MC_100_RANGE),
        "Alienwah Feedback",        NTS(MC_Alien_Feedback),         NTS(EFX_ALIENWAH),      NTS(Alien_Feedback),         "0",     "1.0",
        "Alienwah L/R Cross",       NTS(MC_Alien_LR_Cross),         NTS(EFX_ALIENWAH),      NTS(Alien_LR_Cross),         "0",     "1.0",

        "Analog Phaser Dry/Wet",    NTS(MC_APhase_DryWet),          NTS(EFX_ANALOG_PHASER), NTS(APhase_DryWet),        "127",     "-1.0",
        "Analog Phaser LFO Type",   NTS(MC_APhase_LFO_Type),        NTS(EFX_ANALOG_PHASER), NTS(APhase_LFO_Type),        "0",     NTS(C_MC_LFO_RNGE),
        "Analog Phaser Tempo",      NTS(MC_APhase_LFO_Tempo),       NTS(EFX_ANALOG_PHASER), NTS(APhase_LFO_Tempo),       "1",     NTS(C_MC_600_RANGE),
        "Analog Phaser P. Depth",   NTS(MC_APhase_Depth),           NTS(EFX_ANALOG_PHASER), NTS(APhase_Depth),           "0",     "1.0",
        "Analog Phaser Width",      NTS(MC_APhase_Width),           NTS(EFX_ANALOG_PHASER), NTS(APhase_Width),           "0",     "1.0",
        "Analog Phaser Feedback",   NTS(MC_APhase_Feedback),        NTS(EFX_ANALOG_PHASER), NTS(APhase_Feedback),        "0",     NTS(C_MC_128_RANGE),
        "Analog Phaser Mismatch",   NTS(MC_APhase_Mismatch),        NTS(EFX_ANALOG_PHASER), NTS(APhase_Mismatch),        "0",     "1.0",
        "Analog Phaser Distortion", NTS(MC_APhase_Distortion),      NTS(EFX_ANALOG_PHASER), NTS(APhase_Distortion),      "0",     "1.0",
        "Analog Phaser Random",     NTS(MC_APhase_LFO_Random),      NTS(EFX_ANALOG_PHASER), NTS(APhase_LFO_Random),      "0",     "1.0",
        "Analog Phaser Stereo Df.", NTS(MC_APhase_LFO_Stereo),      NTS(EFX_ANALOG_PHASER), NTS(APhase_LFO_Stereo),      "0",     "1.0",

        "Arpie Dry/Wet",            NTS(MC_Arpie_DryWet),           NTS(EFX_ARPIE),         NTS(Arpie_DryWet),         "127",     "-1.0",
        "Arpie Arpe's",             NTS(MC_Arpie_ArpeWD),           NTS(EFX_ARPIE),         NTS(Arpie_ArpeWD),           "0",     "1.0",
        "Arpie Pan",                NTS(MC_Arpie_Pan),              NTS(EFX_ARPIE),         NTS(Arpie_Pan),              "0",     "1.0",
        "Arpie Tempo",              NTS(MC_Arpie_Tempo),            NTS(EFX_ARPIE),         NTS(Arpie_Tempo),            "1",     NTS(C_MC_600_RANGE),
        "Arpie L/R Delay",          NTS(MC_Arpie_LR_Delay),         NTS(EFX_ARPIE),         NTS(Arpie_LR_Delay),         "0",     "1.0",
        "Arpie L/R Cross",          NTS(MC_Arpie_LR_Cross),         NTS(EFX_ARPIE),         NTS(Arpie_LR_Cross),         "0",     "1.0",
        "Arpie Feedback",           NTS(MC_Arpie_Feedback),         NTS(EFX_ARPIE),         NTS(Arpie_Feedback),         "0",     "1.0",
        "Arpie Damp",               NTS(MC_Arpie_Damp),             NTS(EFX_ARPIE),         NTS(Arpie_Damp),             "0",     "1.0",

        "Balance FX%",              NTS(MC_Balance_FX),             NTS(EFX_MASTER),        "0",                                 "0",     "1.0",

        "Cabinet Gain",             NTS(MC_Cabinet_Gain),           NTS(EFX_CABINET),       NTS(Cabinet_Gain),           "0",     "1.0",

        "Chorus Dry/Wet",           NTS(MC_Chorus_DryWet),          NTS(EFX_CHORUS),        NTS(Chorus_DryWet),        "127",     "-1.0",
        "Chorus Pan",               NTS(MC_Chorus_Pan),             NTS(EFX_CHORUS),        NTS(Chorus_Pan),             "0",     "1.0",
        "Chorus Tempo",             NTS(MC_Chorus_LFO_Tempo),       NTS(EFX_CHORUS),        NTS(Chorus_LFO_Tempo),       "1",     NTS(C_MC_600_RANGE),
        "Chorus Random",            NTS(MC_Chorus_LFO_Random),      NTS(EFX_CHORUS),        NTS(Chorus_LFO_Random),      "0",     "1.0",
        "Chorus LFO Type",          NTS(MC_Chorus_LFO_Type),        NTS(EFX_CHORUS),        NTS(Chorus_LFO_Type),        "0",     NTS(C_MC_LFO_RNGE),
        "Chorus Stereo Df",         NTS(MC_Chorus_LFO_Stereo),      NTS(EFX_CHORUS),        NTS(Chorus_LFO_Stereo),      "0",     "1.0",
        "Chorus Depth",             NTS(MC_Chorus_Depth),           NTS(EFX_CHORUS),        NTS(Chorus_Depth),           "0",     "1.0",
        "Chorus Delay",             NTS(MC_Chorus_Delay),           NTS(EFX_CHORUS),        NTS(Chorus_Delay),           "0",     "1.0",
        "Chorus Feedback",          NTS(MC_Chorus_Feedback),        NTS(EFX_CHORUS),        NTS(Chorus_Feedback),        "0",     "1.0",
        "Chorus L/R Cross",         NTS(MC_Chorus_LR_Cross),        NTS(EFX_CHORUS),        NTS(Chorus_LR_Cross),        "0",     "1.0",

        "CoilCrafter Gain",         NTS(MC_Coil_Gain),              NTS(EFX_COILCRAFTER),   NTS(Coil_Gain),              "0",     "1.0",
        "CoilCrafter Tone",         NTS(MC_Coil_Tone),              NTS(EFX_COILCRAFTER),   NTS(Coil_Tone),             "20",     NTS(C_MC_4380_RANGE),
        "CoilCrafter Freq 1",       NTS(MC_Coil_Freq_1),            NTS(EFX_COILCRAFTER),   NTS(Coil_Freq_1),         "2600",     NTS(C_MC_1900_RANGE),
        "CoilCrafter Q 1",          NTS(MC_Coil_Q_1),               NTS(EFX_COILCRAFTER),   NTS(Coil_Q_1),              "10",     NTS(C_MC_55_RANGE),
        "CoilCrafter Freq 2",       NTS(MC_Coil_Freq_2),            NTS(EFX_COILCRAFTER),   NTS(Coil_Freq_2),         "2600",     NTS(C_MC_1900_RANGE),
        "CoilCrafter Q 2",          NTS(MC_Coil_Q_2),               NTS(EFX_COILCRAFTER),   NTS(Coil_Q_2),              "10",     NTS(C_MC_55_RANGE),

        "CompBand Dry/Wet",         NTS(MC_CompBand_DryWet),        NTS(EFX_COMPBAND),      NTS(CompBand_DryWet),      "127",     "-1.0",
        "CompBand Gain",            NTS(MC_CompBand_Gain),          NTS(EFX_COMPBAND),      NTS(CompBand_Gain),          "0",     "1.0",
        "CompBand L Ratio",         NTS(MC_CompBand_Low_Ratio),     NTS(EFX_COMPBAND),      NTS(CompBand_Low_Ratio),     "2",     NTS(C_MC_40_RANGE),
        "CompBand ML Ratio",        NTS(MC_CompBand_Mid_1_Ratio),   NTS(EFX_COMPBAND),      NTS(CompBand_Mid_1_Ratio),   "2",     NTS(C_MC_40_RANGE),
        "CompBand MH Ratio",        NTS(MC_CompBand_Mid_2_Ratio),   NTS(EFX_COMPBAND),      NTS(CompBand_Mid_2_Ratio),   "2",     NTS(C_MC_40_RANGE),
        "CompBand H Ratio",         NTS(MC_CompBand_High_Ratio),    NTS(EFX_COMPBAND),      NTS(CompBand_High_Ratio),    "2",     NTS(C_MC_40_RANGE),
        "CompBand L Thres",         NTS(MC_CompBand_Low_Thresh),    NTS(EFX_COMPBAND),      NTS(CompBand_Low_Thresh),  "-70",     NTS(C_MC_94_RANGE),
        "CompBand ML Thres",        NTS(MC_CompBand_Mid_1_Thresh),  NTS(EFX_COMPBAND),      NTS(CompBand_Mid_1_Thresh),"-70",     NTS(C_MC_94_RANGE),
        "CompBand MH Thres",        NTS(MC_CompBand_Mid_2_Thresh),  NTS(EFX_COMPBAND),      NTS(CompBand_Mid_2_Thresh),"-70",     NTS(C_MC_94_RANGE),
        "CompBand H Thres",         NTS(MC_CompBand_High_Thresh),   NTS(EFX_COMPBAND),      NTS(CompBand_High_Thresh), "-70",     NTS(C_MC_94_RANGE),
        "CompBand Cross 1",         NTS(MC_CompBand_Cross_1),       NTS(EFX_COMPBAND),      NTS(CompBand_Cross_1),      "20",     NTS(C_MC_980_RANGE),
        "CompBand Cross 2",         NTS(MC_CompBand_Cross_2),       NTS(EFX_COMPBAND),      NTS(CompBand_Cross_2),    "1000",     NTS(C_MC_7000_RANGE),
        "CompBand Cross 3",         NTS(MC_CompBand_Cross_3),       NTS(EFX_COMPBAND),      NTS(CompBand_Cross_3),    "2000",     NTS(C_MC_24000_RANGE),

        "Compressor A.Time",        NTS(MC_Compress_Attack),        NTS(EFX_COMPRESSOR),    NTS(Compress_Attack),       "10",     NTS(C_MC_240_RANGE),
        "Compressor Knee",          NTS(MC_Compress_Knee),          NTS(EFX_COMPRESSOR),    NTS(Compress_Knee),          "0",     NTS(C_MC_100_RANGE),
        "Compressor Output",        NTS(MC_Compress_Output),        NTS(EFX_COMPRESSOR),    NTS(Compress_Output),      "-40",     NTS(C_MC_40_RANGE),
        "Compressor Ratio",         NTS(MC_Compress_Ratio),         NTS(EFX_COMPRESSOR),    NTS(Compress_Ratio),         "2",     NTS(C_MC_40_RANGE),
        "Compressor R.Time",        NTS(MC_Compress_Release),       NTS(EFX_COMPRESSOR),    NTS(Compress_Release),      "10",     NTS(C_MC_490_RANGE),
        "Compressor Threshold",     NTS(MC_Compress_Threshold),     NTS(EFX_COMPRESSOR),    NTS(Compress_Threshold),   "-60",     NTS(C_MC_57_RANGE),

        "Convolotron Dry/Wet",      NTS(MC_Convo_DryWet),           NTS(EFX_CONVOLOTRON),   NTS(Convo_DryWet),         "127",     "-1.0",
        "Convolotron Pan",          NTS(MC_Convo_Pan),              NTS(EFX_CONVOLOTRON),   NTS(Convo_Pan),              "0",     "1.0",
        "Convolotron Level",        NTS(MC_Convo_Level),            NTS(EFX_CONVOLOTRON),   NTS(Convo_Level),            "0",     "1.0",
        "Convolotron Damp",         NTS(MC_Convo_Damp),             NTS(EFX_CONVOLOTRON),   NTS(Convo_Damp),             "0",     "1.0",
        "Convolotron Feedback",     NTS(MC_Convo_Feedback),         NTS(EFX_CONVOLOTRON),   NTS(Convo_Feedback),       "-64",     NTS(C_MC_128_RANGE),
        "Convolotron Length",       NTS(MC_Convo_Length),           NTS(EFX_CONVOLOTRON),   NTS(Convo_Length),           "5",     NTS(C_MC_245_RANGE),

        "Derelict Dry/Wet",         NTS(MC_Dere_DryWet),            NTS(EFX_DERELICT),      NTS(Dere_DryWet),          "127",     "-1.0",
        "Derelict L/R Cross",       NTS(MC_Dere_LR_Cross),          NTS(EFX_DERELICT),      NTS(Dere_LR_Cross),          "0",     "1.0",
        "Derelict Drive",           NTS(MC_Dere_Drive),             NTS(EFX_DERELICT),      NTS(Dere_Drive),             "0",     "1.0",
        "Derelict Level",           NTS(MC_Dere_Level),             NTS(EFX_DERELICT),      NTS(Dere_Level),             "0",     "1.0",
        "Derelict Type",            NTS(MC_Dere_Type),              NTS(EFX_DERELICT),      NTS(Dere_Type),              "0",     NTS(C_MC_30_RANGE),
        "Derelict Color",           NTS(MC_Dere_Color),             NTS(EFX_DERELICT),      NTS(Dere_Color),             "0",     "1.0",
        "Derelict Sub Octave",      NTS(MC_Dere_Suboctave),         NTS(EFX_DERELICT),      NTS(Dere_Suboctave),         "0",     "1.0",
        "Derelict Pan",             NTS(MC_Dere_Pan),               NTS(EFX_DERELICT),      NTS(Dere_Pan),               "0",     "1.0",
        "Derelict LPF",             NTS(MC_Dere_LPF),               NTS(EFX_DERELICT),      NTS(Dere_LPF),              "20",     NTS(C_MC_25980_RANGE),
        "Derelict HPF",             NTS(MC_Dere_HPF),               NTS(EFX_DERELICT),      NTS(Dere_HPF),              "20",     NTS(C_MC_19980_RANGE),

        "DistBand Dry/Wet",         NTS(MC_DistBand_DryWet),        NTS(EFX_DISTBAND),      NTS(DistBand_DryWet),      "127",     "-1.0",
        "DistBand L/R Cross",       NTS(MC_DistBand_LR_Cross),      NTS(EFX_DISTBAND),      NTS(DistBand_LR_Cross),      "0",     "1.0",
        "DistBand Drive",           NTS(MC_DistBand_Drive),         NTS(EFX_DISTBAND),      NTS(DistBand_Drive),         "0",     "1.0",
        "DistBand Level",           NTS(MC_DistBand_Level),         NTS(EFX_DISTBAND),      NTS(DistBand_Level),         "0",     "1.0",
        "DistBand L. Gain",         NTS(MC_DistBand_Gain_Low),      NTS(EFX_DISTBAND),      NTS(DistBand_Gain_Low),      "0",     NTS(C_MC_100_RANGE),
        "DistBand M. Gain",         NTS(MC_DistBand_Gain_Mid),      NTS(EFX_DISTBAND),      NTS(DistBand_Gain_Mid),      "0",     NTS(C_MC_100_RANGE),
        "DistBand H. Gain",         NTS(MC_DistBand_Gain_Hi),       NTS(EFX_DISTBAND),      NTS(DistBand_Gain_Hi),       "0",     NTS(C_MC_100_RANGE),
        "DistBand Cross 1",         NTS(MC_DistBand_Cross_1),       NTS(EFX_DISTBAND),      NTS(DistBand_Cross_1),      "20",     NTS(C_MC_980_RANGE),
        "DistBand Cross 2",         NTS(MC_DistBand_Cross_2),       NTS(EFX_DISTBAND),      NTS(DistBand_Cross_2),     "800",     NTS(C_MC_11200_RANGE),
        "DistBand Type Low",        NTS(MC_DistBand_Type_Low),      NTS(EFX_DISTBAND),      NTS(DistBand_Type_Low),      "0",     NTS(C_MC_30_RANGE),
        "DistBand Type Mid",        NTS(MC_DistBand_Type_Mid),      NTS(EFX_DISTBAND),      NTS(DistBand_Type_Mid),      "0",     NTS(C_MC_30_RANGE),
        "DistBand Type High",       NTS(MC_DistBand_Type_Hi),       NTS(EFX_DISTBAND),      NTS(DistBand_Type_Hi),       "0",     NTS(C_MC_30_RANGE),
        "DistBand Pan",             NTS(MC_DistBand_Pan),           NTS(EFX_DISTBAND),      NTS(DistBand_Pan),           "0",     "1.0",

        "Distortion Dry/Wet",       NTS(MC_Dist_DryWet),            NTS(EFX_DISTORTION),    NTS(Dist_DryWet),          "127",     "-1.0",
        "Distortion L/R Cross",     NTS(MC_Dist_LR_Cross),          NTS(EFX_DISTORTION),    NTS(Dist_LR_Cross),          "0",     "1.0",
        "Distortion Drive",         NTS(MC_Dist_Drive),             NTS(EFX_DISTORTION),    NTS(Dist_Drive),             "0",     "1.0",
        "Distortion Level",         NTS(MC_Dist_Level),             NTS(EFX_DISTORTION),    NTS(Dist_Level),             "0",     "1.0",
        "Distortion Type",          NTS(MC_Dist_Type),              NTS(EFX_DISTORTION),    NTS(Dist_Type),              "0",     NTS(C_MC_30_RANGE),
        "Distortion Pan",           NTS(MC_Dist_Pan),               NTS(EFX_DISTORTION),    NTS(Dist_Pan),               "0",     "1.0",
        "Distortion Sub Octave",    NTS(MC_Dist_Suboctave),         NTS(EFX_DISTORTION),    NTS(Dist_Suboctave),         "0",     "1.0",
        "Distortion LPF",           NTS(MC_Dist_LPF),               NTS(EFX_DISTORTION),    NTS(Dist_LPF),              "20",     NTS(C_MC_25980_RANGE),
        "Distortion HPF",           NTS(MC_Dist_HPF),               NTS(EFX_DISTORTION),    NTS(Dist_HPF),              "20",     NTS(C_MC_19980_RANGE),

        "Dual Flange Dry/Wet",      NTS(MC_DFlange_DryWet),         NTS(EFX_DUAL_FLANGE),   NTS(DFlange_DryWet),       "127",     "-1.0",
        "Dual Flange Pan",          NTS(MC_DFlange_Pan),            NTS(EFX_DUAL_FLANGE),   NTS(DFlange_Pan),          "-64",     NTS(C_MC_128_RANGE),
        "Dual Flange L/R Cross",    NTS(MC_DFlange_LR_Cross),       NTS(EFX_DUAL_FLANGE),   NTS(DFlange_LR_Cross),       "0",     "1.0",
        "Dual Flange Depth",        NTS(MC_DFlange_Depth),          NTS(EFX_DUAL_FLANGE),   NTS(DFlange_Depth),         "20",     NTS(C_MC_2480_RANGE),
        "Dual Flange Width",        NTS(MC_DFlange_Width),          NTS(EFX_DUAL_FLANGE),   NTS(DFlange_Width),          "0",     NTS(C_MC_6000_RANGE),
        "Dual Flange Offset",       NTS(MC_DFlange_Offset),         NTS(EFX_DUAL_FLANGE),   NTS(DFlange_Offset),         "0",     NTS(C_MC_100_RANGE),
        "Dual Flange Feedback",     NTS(MC_DFlange_Feedback),       NTS(EFX_DUAL_FLANGE),   NTS(DFlange_Feedback),     "-64",     NTS(C_MC_128_RANGE),
        "Dual Flange LPF",          NTS(MC_DFlange_LPF),            NTS(EFX_DUAL_FLANGE),   NTS(DFlange_LPF),           "20",     NTS(C_MC_19980_RANGE),
        "Dual Flange Tempo",        NTS(MC_DFlange_LFO_Tempo),      NTS(EFX_DUAL_FLANGE),   NTS(DFlange_LFO_Tempo),      "1",     NTS(C_MC_600_RANGE),
        "Dual Flange Stereo Df",    NTS(MC_DFlange_LFO_Stereo),     NTS(EFX_DUAL_FLANGE),   NTS(DFlange_LFO_Stereo),     "0",     "1.0",
        "Dual Flange LFO Type",     NTS(MC_DFlange_LFO_Type),       NTS(EFX_DUAL_FLANGE),   NTS(DFlange_LFO_Type),       "0",     NTS(C_MC_LFO_RNGE),
        "Dual Flange Random",       NTS(MC_DFlange_LFO_Random),     NTS(EFX_DUAL_FLANGE),   NTS(DFlange_LFO_Random),     "0",     "1.0",

        "Echo Dry/Wet",             NTS(MC_Echo_DryWet),            NTS(EFX_ECHO),          NTS(Echo_DryWet),          "127",     "-1.0",
        "Echo Reverse",             NTS(MC_Echo_Reverse),           NTS(EFX_ECHO),          NTS(Echo_Reverse),           "0",     "1.0",
        "Echo Pan",                 NTS(MC_Echo_Pan),               NTS(EFX_ECHO),          NTS(Echo_Pan),               "0",     "1.0",
        "Echo Delay",               NTS(MC_Echo_Delay),             NTS(EFX_ECHO),          NTS(Echo_Delay),            "20",     NTS(C_MC_1980_RANGE),
        "Echo L/R Delay",           NTS(MC_Echo_LR_Delay),          NTS(EFX_ECHO),          NTS(Echo_LR_Delay),          "0",     "1.0",
        "Echo L/R Cross",           NTS(MC_Echo_LR_Cross),          NTS(EFX_ECHO),          NTS(Echo_LR_Cross),          "0",     "1.0",
        "Echo Feedback",            NTS(MC_Echo_Feedback),          NTS(EFX_ECHO),          NTS(Echo_Feedback),          "0",     "1.0",
        "Echo Damp",                NTS(MC_Echo_Damp),              NTS(EFX_ECHO),          NTS(Echo_Damp),              "0",     "1.0",

        "Echotron Dry/Wet",         NTS(MC_Echotron_DryWet),        NTS(EFX_ECHOTRON),      NTS(Echotron_DryWet),      "127",     "-1.0",
        "Echotron Pan",             NTS(MC_Echotron_Pan),           NTS(EFX_ECHOTRON),      NTS(Echotron_Pan),           "0",     "1.0",
        "Echotron Tempo",           NTS(MC_Echotron_Tempo),         NTS(EFX_ECHOTRON),      NTS(Echotron_Tempo),         "1",     NTS(C_MC_600_RANGE),
        "Echotron Damp",            NTS(MC_Echotron_Damp),          NTS(EFX_ECHOTRON),      NTS(Echotron_Damp),          "0",     "1.0",
        "Echotron Feedback",        NTS(MC_Echotron_Feedback),      NTS(EFX_ECHOTRON),      NTS(Echotron_Feedback),    "-64",     NTS(C_MC_128_RANGE),
        "Echotron L/R Cross",       NTS(MC_Echotron_LR_Cross),      NTS(EFX_ECHOTRON),      NTS(Echotron_LR_Cross),      "0",     NTS(C_MC_128_RANGE),
        "Echotron Width",           NTS(MC_Echotron_LFO_Width),     NTS(EFX_ECHOTRON),      NTS(Echotron_LFO_Width),     "0",     "1.0",
        "Echotron Depth",           NTS(MC_Echotron_Depth),         NTS(EFX_ECHOTRON),      NTS(Echotron_Depth),         "0",     NTS(C_MC_128_RANGE),
        "Echotron Stereo Df",       NTS(MC_Echotron_LFO_Stereo),    NTS(EFX_ECHOTRON),      NTS(Echotron_LFO_Stereo),    "0",     "1.0",
        "Echotron LFO Type",        NTS(MC_Echotron_LFO_Type),      NTS(EFX_ECHOTRON),      NTS(Echotron_LFO_Type),      "0",     NTS(C_MC_LFO_RNGE),
        "Echotron #",               NTS(MC_Echotron_Taps),          NTS(EFX_ECHOTRON),      NTS(Echotron_Taps),          "1",     NTS(C_MC_126_RANGE),

        "Echoverse Dry/Wet",        NTS(MC_Echoverse_DryWet),       NTS(EFX_ECHOVERSE),     NTS(Echoverse_DryWet),     "127",     "-1.0",
        "Echoverse Reverse",        NTS(MC_Echoverse_Reverse),      NTS(EFX_ECHOVERSE),     NTS(Echoverse_Reverse),      "0",     "1.0",
        "Echoverse Pan",            NTS(MC_Echoverse_Pan),          NTS(EFX_ECHOVERSE),     NTS(Echoverse_Pan),          "0",     "1.0",
        "Echoverse Tempo",          NTS(MC_Echoverse_Tempo),        NTS(EFX_ECHOVERSE),     NTS(Echoverse_Tempo),        "1",     NTS(C_MC_600_RANGE),
        "Echoverse L/R Delay",      NTS(MC_Echoverse_LR_Delay),     NTS(EFX_ECHOVERSE),     NTS(Echoverse_LR_Delay),     "0",     "1.0",
        "Echoverse Feedback",       NTS(MC_Echoverse_Feedback),     NTS(EFX_ECHOVERSE),     NTS(Echoverse_Feedback),     "0",     "1.0",
        "Echoverse Damp",           NTS(MC_Echoverse_Damp),         NTS(EFX_ECHOVERSE),     NTS(Echoverse_Damp),         "0",     "1.0",
        "Echoverse Ex Stereo",      NTS(MC_Echoverse_Ext_Stereo),   NTS(EFX_ECHOVERSE),     NTS(Echoverse_Ext_Stereo),   "0",     "1.0",
        "Echoverse Angle",          NTS(MC_Echoverse_Angle),        NTS(EFX_ECHOVERSE),     NTS(Echoverse_Angle),        "0",     NTS(C_MC_128_RANGE),

        "EQ Gain",                  NTS(MC_EQ_Gain),                NTS(EFX_EQ),            NTS(EQ_Gain),                "0",     "1.0",
        "EQ Q",                     NTS(MC_EQ_Q),                   NTS(EFX_EQ),            NTS(EQ_Q),                   "0",     "1.0",
        "EQ 31 Hz",                 NTS(MC_EQ_31_HZ),               NTS(EFX_EQ),            NTS(EQ_31_HZ),               "0",     "1.0",
        "EQ 63 Hz",                 NTS(MC_EQ_63_HZ),               NTS(EFX_EQ),            NTS(EQ_63_HZ),               "0",     "1.0",
        "EQ 125 Hz",                NTS(MC_EQ_125_HZ),              NTS(EFX_EQ),            NTS(EQ_125_HZ),              "0",     "1.0",
        "EQ 250 Hz",                NTS(MC_EQ_250_HZ),              NTS(EFX_EQ),            NTS(EQ_250_HZ),              "0",     "1.0",
        "EQ 500 Hz",                NTS(MC_EQ_500_HZ),              NTS(EFX_EQ),            NTS(EQ_500_HZ),              "0",     "1.0",
        "EQ 1 Khz",                 NTS(MC_EQ_1_KHZ),               NTS(EFX_EQ),            NTS(EQ_1_KHZ),               "0",     "1.0",
        "EQ 2 Khz",                 NTS(MC_EQ_2_KHZ),               NTS(EFX_EQ),            NTS(EQ_2_KHZ),               "0",     "1.0",
        "EQ 4 Khz",                 NTS(MC_EQ_4_KHZ),               NTS(EFX_EQ),            NTS(EQ_4_KHZ),               "0",     "1.0",
        "EQ 8 Khz",                 NTS(MC_EQ_8_KHZ),               NTS(EFX_EQ),            NTS(EQ_8_KHZ),               "0",     "1.0",
        "EQ 16 Khz",                NTS(MC_EQ_16_KHZ),              NTS(EFX_EQ),            NTS(EQ_16_KHZ),              "0",     "1.0",

        "Exciter Gain",             NTS(MC_Exciter_Gain),           NTS(EFX_EXCITER),       NTS(Exciter_Gain),           "0",     "1.0",
        "Exciter LPF",              NTS(MC_Exciter_LPF),            NTS(EFX_EXCITER),       NTS(Exciter_LPF),           "20",     NTS(C_MC_25980_RANGE),
        "Exciter HPF",              NTS(MC_Exciter_HPF),            NTS(EFX_EXCITER),       NTS(Exciter_HPF),           "20",     NTS(C_MC_19980_RANGE),
        "Exciter Har 1",            NTS(MC_Exciter_Harm_1),         NTS(EFX_EXCITER),       NTS(Exciter_Harm_1),       "-64",     NTS(C_MC_128_RANGE),
        "Exciter Har 2",            NTS(MC_Exciter_Harm_2),         NTS(EFX_EXCITER),       NTS(Exciter_Harm_2),       "-64",     NTS(C_MC_128_RANGE),
        "Exciter Har 3",            NTS(MC_Exciter_Harm_3),         NTS(EFX_EXCITER),       NTS(Exciter_Harm_3),       "-64",     NTS(C_MC_128_RANGE),
        "Exciter Har 4",            NTS(MC_Exciter_Harm_4),         NTS(EFX_EXCITER),       NTS(Exciter_Harm_4),       "-64",     NTS(C_MC_128_RANGE),
        "Exciter Har 5",            NTS(MC_Exciter_Harm_5),         NTS(EFX_EXCITER),       NTS(Exciter_Harm_5),       "-64",     NTS(C_MC_128_RANGE),
        "Exciter Har 6",            NTS(MC_Exciter_Harm_6),         NTS(EFX_EXCITER),       NTS(Exciter_Harm_6),       "-64",     NTS(C_MC_128_RANGE),
        "Exciter Har 7",            NTS(MC_Exciter_Harm_7),         NTS(EFX_EXCITER),       NTS(Exciter_Harm_7),       "-64",     NTS(C_MC_128_RANGE),
        "Exciter Har 8",            NTS(MC_Exciter_Harm_8),         NTS(EFX_EXCITER),       NTS(Exciter_Harm_8),       "-64",     NTS(C_MC_128_RANGE),
        "Exciter Har 9",            NTS(MC_Exciter_Harm_9),         NTS(EFX_EXCITER),       NTS(Exciter_Harm_9),       "-64",     NTS(C_MC_128_RANGE),
        "Exciter Har 10",           NTS(MC_Exciter_Harm_10),        NTS(EFX_EXCITER),       NTS(Exciter_Harm_10),      "-64",     NTS(C_MC_128_RANGE),

        "Expander A.Time",          NTS(MC_Expander_Attack),        NTS(EFX_EXPANDER),      NTS(Expander_Attack),        "1",     NTS(C_MC_4999_RANGE),
        "Expander R.Time",          NTS(MC_Expander_Release),       NTS(EFX_EXPANDER),      NTS(Expander_Release),      "10",     NTS(C_MC_990_RANGE),
        "Expander Shape",           NTS(MC_Expander_Shape),         NTS(EFX_EXPANDER),      NTS(Expander_Shape),         "1",     NTS(C_MC_49_RANGE),
        "Expander Threshold",       NTS(MC_Expander_Threshold),     NTS(EFX_EXPANDER),      NTS(Expander_Threshold),     "0",     NTS(-C_MC_80_RANGE),
        "Expander Out Gain",        NTS(MC_Expander_Gain),          NTS(EFX_EXPANDER),      NTS(Expander_Gain),          "1",     NTS(C_MC_126_RANGE),
        "Expander LPF",             NTS(MC_Expander_LPF),           NTS(EFX_EXPANDER),      NTS(Expander_LPF),          "20",     NTS(C_MC_25980_RANGE),
        "Expander HPF",             NTS(MC_Expander_HPF),           NTS(EFX_EXPANDER),      NTS(Expander_HPF),          "20",     NTS(C_MC_19980_RANGE),

        "Flanger Dry/Wet",          NTS(MC_Flanger_DryWet),         NTS(EFX_FLANGER),       NTS(Flanger_DryWet),       "127",     "-1.0",
        "Flanger Pan",              NTS(MC_Flanger_Pan),            NTS(EFX_FLANGER),       NTS(Flanger_Pan),            "0",     "1.0",
        "Flanger Tempo",            NTS(MC_Flanger_LFO_Tempo),      NTS(EFX_FLANGER),       NTS(Flanger_LFO_Tempo),      "1",     NTS(C_MC_600_RANGE),
        "Flanger Random",           NTS(MC_Flanger_LFO_Random),     NTS(EFX_FLANGER),       NTS(Flanger_LFO_Random),     "0",     "1.0",
        "Flanger LFO Type",         NTS(MC_Flanger_LFO_Type),       NTS(EFX_FLANGER),       NTS(Flanger_LFO_Type),       "0",     NTS(C_MC_LFO_RNGE),
        "Flanger Stereo Df",        NTS(MC_Flanger_LFO_Stereo),     NTS(EFX_FLANGER),       NTS(Flanger_LFO_Stereo),     "0",     "1.0",
        "Flanger Depth",            NTS(MC_Flanger_Depth),          NTS(EFX_FLANGER),       NTS(Flanger_Depth),          "0",     "1.0",
        "Flanger Delay",            NTS(MC_Flanger_Delay),          NTS(EFX_FLANGER),       NTS(Flanger_Delay),          "0",     "1.0",
        "Flanger Feedback",         NTS(MC_Flanger_Feedback),       NTS(EFX_FLANGER),       NTS(Flanger_Feedback),       "0",     "1.0",
        "Flanger L/R Cross",        NTS(MC_Flanger_LR_Cross),       NTS(EFX_FLANGER),       NTS(Flanger_LR_Cross),       "0",     "1.0",

        "Harmonizer Dry/Wet",       NTS(MC_Harm_DryWet),            NTS(EFX_HARMONIZER),    NTS(Harm_DryWet),          "127",     "-1.0",
        "Harmonizer Interval",      NTS(MC_Harm_Interval),          NTS(EFX_HARMONIZER),    NTS(Harm_Interval),          "0",     NTS(C_MC_24_RANGE),
        "Harmonizer Gain",          NTS(MC_Harm_Gain),              NTS(EFX_HARMONIZER),    NTS(Harm_Gain),              "0",     "1.0",
        "Harmonizer Pan",           NTS(MC_Harm_Pan),               NTS(EFX_HARMONIZER),    NTS(Harm_Pan),               "0",     "1.0",
        "Harmonizer Freq",          NTS(MC_Harm_Filter_Freq),       NTS(EFX_HARMONIZER),    NTS(Harm_Filter_Freq),      "20",     NTS(C_MC_25980_RANGE),
        "Harmonizer Filter Gain",   NTS(MC_Harm_Filter_Gain),       NTS(EFX_HARMONIZER),    NTS(Harm_Filter_Gain),       "0",     "1.0",
        "Harmonizer Filter Q",      NTS(MC_Harm_Filter_Q),          NTS(EFX_HARMONIZER),    NTS(Harm_Filter_Q),          "0",     "1.0",
        "Harmonizer SELECT",        NTS(MC_Harm_Select),            NTS(EFX_HARMONIZER),    NTS(Harm_Select),            "0",     "1.0",
        "Harmonizer Note",          NTS(MC_Harm_Note),              NTS(EFX_HARMONIZER),    NTS(Harm_Note),              "0",     NTS(C_MC_23_RANGE),
        "Harmonizer Chord",         NTS(MC_Harm_Chord),             NTS(EFX_HARMONIZER),    NTS(Harm_Chord),             "0",     NTS(C_MC_33_RANGE),

        "Infinity Dry/Wet",         NTS(MC_Infinity_DryWet),        NTS(EFX_INFINITY),      NTS(Infinity_DryWet),      "127",     "-1.0",
        "Infinity Res",             NTS(MC_Infinity_Resonance),     NTS(EFX_INFINITY),      NTS(Infinity_Resonance), "-1000",     NTS(C_MC_2000_RANGE),
        "Infinity Filter Band 1",   NTS(MC_Infinity_Band_1),        NTS(EFX_INFINITY),      NTS(Infinity_Band_1),      "-64",     NTS(C_MC_128_RANGE),
        "Infinity Filter Band 2",   NTS(MC_Infinity_Band_2),        NTS(EFX_INFINITY),      NTS(Infinity_Band_2),      "-64",     NTS(C_MC_128_RANGE),
        "Infinity Filter Band 3",   NTS(MC_Infinity_Band_3),        NTS(EFX_INFINITY),      NTS(Infinity_Band_3),      "-64",     NTS(C_MC_128_RANGE),
        "Infinity Filter Band 4",   NTS(MC_Infinity_Band_4),        NTS(EFX_INFINITY),      NTS(Infinity_Band_4),      "-64",     NTS(C_MC_128_RANGE),
        "Infinity Filter Band 5",   NTS(MC_Infinity_Band_5),        NTS(EFX_INFINITY),      NTS(Infinity_Band_5),      "-64",     NTS(C_MC_128_RANGE),
        "Infinity Filter Band 6",   NTS(MC_Infinity_Band_6),        NTS(EFX_INFINITY),      NTS(Infinity_Band_6),      "-64",     NTS(C_MC_128_RANGE),
        "Infinity Filter Band 7",   NTS(MC_Infinity_Band_7),        NTS(EFX_INFINITY),      NTS(Infinity_Band_7),      "-64",     NTS(C_MC_128_RANGE),
        "Infinity Filter Band 8",   NTS(MC_Infinity_Band_8),        NTS(EFX_INFINITY),      NTS(Infinity_Band_8),      "-64",     NTS(C_MC_128_RANGE),
        "Infinity AutoPan",         NTS(MC_Infinity_AutoPan),       NTS(EFX_INFINITY),      NTS(Infinity_AutoPan),       "0",     "1.0",
        "Infinity Stereo Df",       NTS(MC_Infinity_LR_Delay),      NTS(EFX_INFINITY),      NTS(Infinity_LR_Delay),    "-64",     NTS(C_MC_128_RANGE),
        "Infinity Start",           NTS(MC_Infinity_Start),         NTS(EFX_INFINITY),      NTS(Infinity_Start),         "0",     "1.0",
        "Infinity End",             NTS(MC_Infinity_End),           NTS(EFX_INFINITY),      NTS(Infinity_End),           "0",     "1.0",
        "Infinity Tempo",           NTS(MC_Infinity_Tempo),         NTS(EFX_INFINITY),      NTS(Infinity_Tempo),         "1",     NTS(C_MC_600_RANGE),
        "Infinity Subdiv",          NTS(MC_Infinity_Subdivision),   NTS(EFX_INFINITY),      NTS(Infinity_Subdivision), "-16",     NTS(C_MC_32_RANGE),

        "Input Volume",             NTS(MC_Input_Volume),           NTS(EFX_MASTER),        "0",                                 "0",     "1.0",

        "Looper Dry/Wet",           NTS(MC_Looper_DryWet),          NTS(EFX_LOOPER),        NTS(Looper_DryWet),        "127",     "-1.0",
        "Looper Level 1",           NTS(MC_Looper_Level_1),         NTS(EFX_LOOPER),        NTS(Looper_Level_1),         "0",     "1.0",
        "Looper Level 2",           NTS(MC_Looper_Level_2),         NTS(EFX_LOOPER),        NTS(Looper_Level_2),         "0",     "1.0",
        "Looper Tempo",             NTS(MC_Looper_Tempo),           NTS(EFX_LOOPER),        NTS(Looper_Tempo),          "20",     NTS(C_MC_360_RANGE),
        "Looper Reverse",           NTS(MC_Looper_Reverse),         NTS(EFX_LOOPER),        NTS(Looper_Reverse),         "0",     "1.0",
        "Looper Auto Play",         NTS(MC_Looper_AutoPlay),        NTS(EFX_LOOPER),        NTS(Looper_AutoPlay),        "0",     "1.0",
        "Looper Play",              NTS(MC_Looper_Play),            NTS(EFX_LOOPER),        NTS(Looper_Play),            "0",     "1.0",
        "Looper Pause",             NTS(MC_Looper_Stop),            NTS(EFX_LOOPER),        NTS(Looper_Stop),            "0",     "1.0",
        "Looper Record",            NTS(MC_Looper_Record),          NTS(EFX_LOOPER),        NTS(Looper_Record),          "0",     "1.0",
        "Looper R1",                NTS(MC_Looper_Rec_1),           NTS(EFX_LOOPER),        NTS(Looper_Rec_1),           "0",     "1.0",
        "Looper R2",                NTS(MC_Looper_Rec_2),           NTS(EFX_LOOPER),        NTS(Looper_Rec_2),           "0",     "1.0",
        "Looper Track 1",           NTS(MC_Looper_Track_1),         NTS(EFX_LOOPER),        NTS(Looper_Track_1),         "0",     "1.0",
        "Looper Track 2",           NTS(MC_Looper_Track_2),         NTS(EFX_LOOPER),        NTS(Looper_Track_2),         "0",     "1.0",
        "Looper Clear",             NTS(MC_Looper_Clear),           NTS(EFX_LOOPER),        NTS(Looper_Clear),           "0",     "1.0",

        "Multi On/Off",             NTS(MC_Multi_On_Off),           NTS(EFX_MASTER),        "0",                                 "0",     "1.0",

        "Musical Delay Dry/Wet",    NTS(MC_Music_DryWet),           NTS(EFX_MUSICAL_DELAY), NTS(Music_DryWet),         "127",     "-1.0",
        "Musical Delay L/R Cross",  NTS(MC_Music_LR_Cross),         NTS(EFX_MUSICAL_DELAY), NTS(Music_LR_Cross),         "0",     "1.0",
        "Musical Delay Pan 1",      NTS(MC_Music_Pan_1),            NTS(EFX_MUSICAL_DELAY), NTS(Music_Pan_1),            "0",     "1.0",
        "Musical Delay Pan 2",      NTS(MC_Music_Pan_2),            NTS(EFX_MUSICAL_DELAY), NTS(Music_Pan_2),            "0",     "1.0",
        "Musical Delay Tempo",      NTS(MC_Music_Tempo),            NTS(EFX_MUSICAL_DELAY), NTS(Music_Tempo),           "10",     NTS(C_MC_470_RANGE),
        "Musical Delay Gain 1",     NTS(MC_Music_Gain_1),           NTS(EFX_MUSICAL_DELAY), NTS(Music_Gain_1),           "0",     "1.0",
        "Musical Delay Gain 2",     NTS(MC_Music_Gain_2),           NTS(EFX_MUSICAL_DELAY), NTS(Music_Gain_2),           "0",     "1.0",
        "Musical Delay FB 1",       NTS(MC_Music_Feedback_1),       NTS(EFX_MUSICAL_DELAY), NTS(Music_Feedback_1),       "0",     "1.0",
        "Musical Delay FB 2",       NTS(MC_Music_Feedback_2),       NTS(EFX_MUSICAL_DELAY), NTS(Music_Feedback_2),       "0",     "1.0",
        "Musical Delay Damp",       NTS(MC_Music_Damp),             NTS(EFX_MUSICAL_DELAY), NTS(Music_Damp),             "0",     "1.0",

        "MuTroMojo Dry/Wet",        NTS(MC_MuTro_DryWet),           NTS(EFX_MUTROMOJO),     NTS(MuTro_DryWet),         "127",     "-1.0",
        "MuTroMojo LP",             NTS(MC_MuTro_LowPass),          NTS(EFX_MUTROMOJO),     NTS(MuTro_LowPass),        "-64",     "1.0",
        "MuTroMojo BP",             NTS(MC_MuTro_BandPass),         NTS(EFX_MUTROMOJO),     NTS(MuTro_BandPass),       "-64",     "1.0",
        "MuTroMojo HP",             NTS(MC_MuTro_HighPass),         NTS(EFX_MUTROMOJO),     NTS(MuTro_HighPass),       "-64",     "1.0",
        "MuTroMojo LFO Type",       NTS(MC_MuTro_LFO_Type),         NTS(EFX_MUTROMOJO),     NTS(MuTro_LFO_Type),         "0",     NTS(C_MC_LFO_RNGE),
        "MuTroMojo Depth",          NTS(MC_MuTro_Depth),            NTS(EFX_MUTROMOJO),     NTS(MuTro_Depth),            "0",     "1.0",
        "MuTroMojo Tempo",          NTS(MC_MuTro_LFO_Tempo),        NTS(EFX_MUTROMOJO),     NTS(MuTro_LFO_Tempo),        "1",     NTS(C_MC_600_RANGE),
        "MuTroMojo Res",            NTS(MC_MuTro_Resonance),        NTS(EFX_MUTROMOJO),     NTS(MuTro_Resonance),        "0",     "1.0",
        "MuTroMojo Range",          NTS(MC_MuTro_Range),            NTS(EFX_MUTROMOJO),     NTS(MuTro_Range),           "10",     NTS(C_MC_5990_RANGE),
        "MuTroMojo Wah",            NTS(MC_MuTro_Wah),              NTS(EFX_MUTROMOJO),     NTS(MuTro_Wah),              "0",     "1.0",
        "MuTroMojo E. Sens",        NTS(MC_MuTro_Env_Sens),         NTS(EFX_MUTROMOJO),     NTS(MuTro_Env_Sens),       "-64",     "1.0",
        "MuTroMojo Smooth",         NTS(MC_MuTro_Env_Smooth),       NTS(EFX_MUTROMOJO),     NTS(MuTro_Env_Smooth),       "0",     "1.0",
        "MuTroMojo Random",         NTS(MC_MuTro_LFO_Random),       NTS(EFX_MUTROMOJO),     NTS(MuTro_LFO_Random),       "0",     "1.0",
        "MuTroMojo Stereo Df",      NTS(MC_MuTro_LFO_Stereo),       NTS(EFX_MUTROMOJO),     NTS(MuTro_LFO_Stereo),       "0",     "1.0",
        "MuTroMojo St. Freq",       NTS(MC_MuTro_St_Freq),          NTS(EFX_MUTROMOJO),     NTS(MuTro_St_Freq),         "30",     NTS(C_MC_770_RANGE),

        "NoiseGate A. Time",        NTS(MC_Gate_Attack),            NTS(EFX_NOISEGATE),     NTS(Gate_Attack),            "1",     NTS(C_MC_249_RANGE),
        "NoiseGate R. Time",        NTS(MC_Gate_Release),           NTS(EFX_NOISEGATE),     NTS(Gate_Release),           "2",     NTS(C_MC_248_RANGE),
        "NoiseGate Range",          NTS(MC_Gate_Range),             NTS(EFX_NOISEGATE),     NTS(Gate_Range),           "-90",     NTS(C_MC_90_RANGE),
        "NoiseGate Threshold",      NTS(MC_Gate_Threshold),         NTS(EFX_NOISEGATE),     NTS(Gate_Threshold),       "-70",     NTS(C_MC_90_RANGE),
        "NoiseGate Hold",           NTS(MC_Gate_Hold),              NTS(EFX_NOISEGATE),     NTS(Gate_Hold),              "2",     NTS(C_MC_498_RANGE),
        "NoiseGate LPF",            NTS(MC_Gate_LPF),               NTS(EFX_NOISEGATE),     NTS(Gate_LPF),              "20",     NTS(C_MC_25980_RANGE),
        "NoiseGate HPF",            NTS(MC_Gate_HPF),               NTS(EFX_NOISEGATE),     NTS(Gate_HPF),              "20",     NTS(C_MC_19980_RANGE),

        "Opticaltrem Depth",        NTS(MC_Optical_Depth),          NTS(EFX_OPTICALTREM),   NTS(Optical_Depth),          "0",     "1.0",
        "Opticaltrem Tempo",        NTS(MC_Optical_LFO_Tempo),      NTS(EFX_OPTICALTREM),   NTS(Optical_LFO_Tempo),      "1",     NTS(C_MC_600_RANGE),
        "Opticaltrem Random",       NTS(MC_Optical_LFO_Random),     NTS(EFX_OPTICALTREM),   NTS(Optical_LFO_Random),     "0",     "1.0",
        "Opticaltrem LFO Type",     NTS(MC_Optical_LFO_Type),       NTS(EFX_OPTICALTREM),   NTS(Optical_LFO_Type),       "0",     NTS(C_MC_LFO_RNGE),
        "Opticaltrem Stereo Df",    NTS(MC_Optical_LFO_Stereo),     NTS(EFX_OPTICALTREM),   NTS(Optical_LFO_Stereo),     "0",     "1.0",
        "Opticaltrem Pan",          NTS(MC_Optical_Pan),            NTS(EFX_OPTICALTREM),   NTS(Optical_Pan),            "0",     "1.0",

        "Output Volume",            NTS(MC_Output_Volume),          NTS(EFX_MASTER),        "0",                                 "0",     "1.0",

        "Overdrive Dry/Wet",        NTS(MC_Overdrive_DryWet),       NTS(EFX_OVERDRIVE),     NTS(Overdrive_DryWet),     "127",     "-1.0",
        "Overdrive L/R Cross",      NTS(MC_Overdrive_LR_Cross),     NTS(EFX_OVERDRIVE),     NTS(Overdrive_LR_Cross),     "0",     "1.0",
        "Overdrive Drive",          NTS(MC_Overdrive_Drive),        NTS(EFX_OVERDRIVE),     NTS(Overdrive_Drive),        "0",     "1.0",
        "Overdrive Level",          NTS(MC_Overdrive_Level),        NTS(EFX_OVERDRIVE),     NTS(Overdrive_Level),        "0",     "1.0",
        "Overdrive Type",           NTS(MC_Overdrive_Type),         NTS(EFX_OVERDRIVE),     NTS(Overdrive_Type),         "0",     NTS(C_MC_30_RANGE),
        "Overdrive Pan",            NTS(MC_Overdrive_Pan),          NTS(EFX_OVERDRIVE),     NTS(Overdrive_Pan),          "0",     "1.0",
        "Overdrive LPF",            NTS(MC_Overdrive_LPF),          NTS(EFX_OVERDRIVE),     NTS(Overdrive_LPF),         "20",     NTS(C_MC_25980_RANGE),
        "Overdrive HPF",            NTS(MC_Overdrive_HPF),          NTS(EFX_OVERDRIVE),     NTS(Overdrive_HPF),         "20",     NTS(C_MC_19980_RANGE),

        "Pan Dry/Wet",              NTS(MC_Pan_DryWet),             NTS(EFX_PAN),           NTS(Pan_DryWet),           "127",     "-1.0",
        "Pan Pan",                  NTS(MC_Pan_Pan),                NTS(EFX_PAN),           NTS(Pan_Pan),                "0",     "1.0",
        "Pan Tempo",                NTS(MC_Pan_LFO_Tempo),          NTS(EFX_PAN),           NTS(Pan_LFO_Tempo),          "1",     NTS(C_MC_600_RANGE),
        "Pan Random",               NTS(MC_Pan_LFO_Random),         NTS(EFX_PAN),           NTS(Pan_LFO_Random),         "0",     "1.0",
        "Pan LFO Type",             NTS(MC_Pan_LFO_Type),           NTS(EFX_PAN),           NTS(Pan_LFO_Type),           "0",     NTS(C_MC_LFO_RNGE),
        "Pan Stereo Df",            NTS(MC_Pan_LFO_Stereo),         NTS(EFX_PAN),           NTS(Pan_LFO_Stereo),         "0",     "1.0",
        "Pan E. Stereo",            NTS(MC_Pan_Ex_St_Amt),          NTS(EFX_PAN),           NTS(Pan_Ex_St_Amt),          "0",     "1.0",

        "Parametric EQ Gain",       NTS(MC_Parametric_Gain),        NTS(EFX_PARAMETRIC),    NTS(Parametric_Gain),        "0",     "1.0",
        "Parametric EQ Low Freq",   NTS(MC_Parametric_Low_Freq),    NTS(EFX_PARAMETRIC),    NTS(Parametric_Low_Freq),   "20",     NTS(C_MC_980_RANGE),
        "Parametric EQ Low Gain",   NTS(MC_Parametric_Low_Gain),    NTS(EFX_PARAMETRIC),    NTS(Parametric_Low_Gain),    "0",     "1.0",
        "Parametric EQ Low Q",      NTS(MC_Parametric_Low_Q),       NTS(EFX_PARAMETRIC),    NTS(Parametric_Low_Q),       "0",     "1.0",
        "Parametric EQ Mid Freq",   NTS(MC_Parametric_Mid_Freq),    NTS(EFX_PARAMETRIC),    NTS(Parametric_Mid_Freq),  "800",     NTS(C_MC_7200_RANGE),
        "Parametric EQ Mid Gain",   NTS(MC_Parametric_Mid_Gain),    NTS(EFX_PARAMETRIC),    NTS(Parametric_Mid_Gain),    "0",     "1.0",
        "Parametric EQ Mid Q",      NTS(MC_Parametric_Mid_Q),       NTS(EFX_PARAMETRIC),    NTS(Parametric_Mid_Q),       "0",     "1.0",
        "Parametric EQ High Freq",  NTS(MC_Parametric_High_Freq),   NTS(EFX_PARAMETRIC),    NTS(Parametric_High_Freq),"6000",     NTS(C_MC_20000_RANGE),
        "Parametric EQ High Gain",  NTS(MC_Parametric_High_Gain),   NTS(EFX_PARAMETRIC),    NTS(Parametric_High_Gain),   "0",     "1.0",
        "Parametric EQ High Q",     NTS(MC_Parametric_High_Q),      NTS(EFX_PARAMETRIC),    NTS(Parametric_High_Q),      "0",     "1.0",

        "Phaser Dry/Wet",           NTS(MC_Phaser_DryWet),          NTS(EFX_PHASER),        NTS(Phaser_DryWet),        "127",     "-1.0",
        "Phaser Pan",               NTS(MC_Phaser_Pan),             NTS(EFX_PHASER),        NTS(Phaser_Pan),             "0",     "1.0",
        "Phaser Tempo",             NTS(MC_Phaser_LFO_Tempo),       NTS(EFX_PHASER),        NTS(Phaser_LFO_Tempo),       "1",     NTS(C_MC_600_RANGE),
        "Phaser Random",            NTS(MC_Phaser_LFO_Random),      NTS(EFX_PHASER),        NTS(Phaser_LFO_Random),      "0",     "1.0",
        "Phaser LFO Type",          NTS(MC_Phaser_LFO_Type),        NTS(EFX_PHASER),        NTS(Phaser_LFO_Type),        "0",     NTS(C_MC_LFO_RNGE),
        "Phaser Phase",             NTS(MC_Phaser_Phase),           NTS(EFX_PHASER),        NTS(Phaser_Phase),           "0",     "1.0",
        "Phaser Stereo Df",         NTS(MC_Phaser_LFO_Stereo),      NTS(EFX_PHASER),        NTS(Phaser_LFO_Stereo),      "0",     "1.0",
        "Phaser Depth",             NTS(MC_Phaser_Depth),           NTS(EFX_PHASER),        NTS(Phaser_Depth),           "0",     "1.0",
        "Phaser Feedback",          NTS(MC_Phaser_Feedback),        NTS(EFX_PHASER),        NTS(Phaser_Feedback),        "0",     "1.0",
        "Phaser L/R Cross",         NTS(MC_Phaser_LR_Cross),        NTS(EFX_PHASER),        NTS(Phaser_LR_Cross),        "0",     "1.0",

        "Program Change Table",     NTS(MC_Program_Table),          NTS(EFX_MASTER),        "0",                                 "0",     "1.0",

        "ResSolution Dry/Wet",      NTS(MC_Ressol_DryWet),          NTS(EFX_RESSOLUTION),   NTS(Ressol_DryWet),        "127",     "-1.0",
        "ResSolution Tempo",        NTS(MC_Ressol_LFO_Tempo),       NTS(EFX_RESSOLUTION),   NTS(Ressol_LFO_Tempo),       "1",     NTS(C_MC_600_RANGE),
        "ResSolution P. Depth",     NTS(MC_Ressol_Depth),           NTS(EFX_RESSOLUTION),   NTS(Ressol_Depth),           "0",     "1.0",
        "ResSolution Width",        NTS(MC_Ressol_Width),           NTS(EFX_RESSOLUTION),   NTS(Ressol_Width),           "0",     "1.0",
        "ResSolution Feedback",     NTS(MC_Ressol_Feedback),        NTS(EFX_RESSOLUTION),   NTS(Ressol_Feedback),        "0",     NTS(C_MC_128_RANGE),
        "ResSolution Mismatch",     NTS(MC_Ressol_Mismatch),        NTS(EFX_RESSOLUTION),   NTS(Ressol_Mismatch),        "0",     "1.0",
        "ResSolution Distortion",   NTS(MC_Ressol_Distortion),      NTS(EFX_RESSOLUTION),   NTS(Ressol_Distortion),      "0",     "1.0",
        "ResSolution Stereo Df.",   NTS(MC_Ressol_LFO_Stereo),      NTS(EFX_RESSOLUTION),   NTS(Ressol_LFO_Stereo),      "0",     "1.0",
        
        "Reverb Dry/Wet",           NTS(MC_Reverb_DryWet),          NTS(EFX_REVERB),        NTS(Reverb_DryWet),        "127",     "-1.0",
        "Reverb Pan",               NTS(MC_Reverb_Pan),             NTS(EFX_REVERB),        NTS(Reverb_Pan),             "0",     "1.0",
        "Reverb Time",              NTS(MC_Reverb_Time),            NTS(EFX_REVERB),        NTS(Reverb_Time),            "0",     "1.0",
        "Reverb Initial Delay",     NTS(MC_Reverb_I_Delay),         NTS(EFX_REVERB),        NTS(Reverb_I_Delay),         "0",     "1.0",
        "Reverb Del. E/R",          NTS(MC_Reverb_Delay_FB),        NTS(EFX_REVERB),        NTS(Reverb_Delay_FB),        "0",     "1.0",
        "Reverb Room Size",         NTS(MC_Reverb_Room),            NTS(EFX_REVERB),        NTS(Reverb_Room),            "1",     NTS(C_MC_126_RANGE),
        "Reverb LPF",               NTS(MC_Reverb_LPF),             NTS(EFX_REVERB),        NTS(Reverb_LPF),            "20",     NTS(C_MC_25980_RANGE),
        "Reverb HPF",               NTS(MC_Reverb_HPF),             NTS(EFX_REVERB),        NTS(Reverb_HPF),            "20",     NTS(C_MC_19980_RANGE),
        "Reverb Damping",           NTS(MC_Reverb_Damp),            NTS(EFX_REVERB),        NTS(Reverb_Damp),           "64",     NTS(C_MC_63_RANGE),

        "Reverbtron Dry/Wet",       NTS(MC_Revtron_DryWet),         NTS(EFX_REVERBTRON),    NTS(Revtron_DryWet),       "127",     "-1.0",
        "Reverbtron Pan",           NTS(MC_Revtron_Pan),            NTS(EFX_REVERBTRON),    NTS(Revtron_Pan),            "0",     "1.0",
        "Reverbtron Level",         NTS(MC_Revtron_Level),          NTS(EFX_REVERBTRON),    NTS(Revtron_Level),          "0",     "1.0",
        "Reverbtron Damp",          NTS(MC_Revtron_Damp),           NTS(EFX_REVERBTRON),    NTS(Revtron_Damp),           "0",     "1.0",
        "Reverbtron Feedback",      NTS(MC_Revtron_Feedback),       NTS(EFX_REVERBTRON),    NTS(Revtron_Feedback),     "-64",     NTS(C_MC_128_RANGE),
        "Reverbtron Length",        NTS(MC_Revtron_Length),         NTS(EFX_REVERBTRON),    NTS(Revtron_Length),        "20",     NTS(C_MC_1480_RANGE),
        "Reverbtron Stretch",       NTS(MC_Revtron_Stretch),        NTS(EFX_REVERBTRON),    NTS(Revtron_Stretch),      "-64",     NTS(C_MC_128_RANGE),
        "Reverbtron Initial Delay", NTS(MC_Revtron_I_Delay),        NTS(EFX_REVERBTRON),    NTS(Revtron_I_Delay),        "0",     NTS(C_MC_500_RANGE),
        "Reverbtron Fade",          NTS(MC_Revtron_Fade),           NTS(EFX_REVERBTRON),    NTS(Revtron_Fade),           "0",     "1.0",
        "Reverbtron Diffusion",     NTS(MC_Revtron_Diffusion),      NTS(EFX_REVERBTRON),    NTS(Revtron_Diffusion),      "0",     "1.0",
        "Reverbtron LPF",           NTS(MC_Revtron_LPF),            NTS(EFX_REVERBTRON),    NTS(Revtron_LPF),           "20",     NTS(C_MC_25980_RANGE),

        "Ring Dry/Wet",             NTS(MC_Ring_DryWet),            NTS(EFX_RING),          NTS(Ring_DryWet),          "127",     "-1.0",
        "Ring L/R Cross",           NTS(MC_Ring_LR_Cross),          NTS(EFX_RING),          NTS(Ring_LR_Cross),        "-64",     NTS(C_MC_128_RANGE),
        "Ring Input",               NTS(MC_Ring_Input),             NTS(EFX_RING),          NTS(Ring_Input),             "1",     NTS(C_MC_126_RANGE),
        "Ring Level",               NTS(MC_Ring_Level),             NTS(EFX_RING),          NTS(Ring_Level),             "0",     "1.0",
        "Ring Pan",                 NTS(MC_Ring_Pan),               NTS(EFX_RING),          NTS(Ring_Pan),             "-64",     NTS(C_MC_128_RANGE),
        "Ring Depth",               NTS(MC_Ring_Depth),             NTS(EFX_RING),          NTS(Ring_Depth),             "0",     NTS(C_MC_100_RANGE),
        "Ring Freq",                NTS(MC_Ring_Freq),              NTS(EFX_RING),          NTS(Ring_Freq),              "1",     NTS(C_MC_19999_RANGE),
        "Ring Sine",                NTS(MC_Ring_Sine),              NTS(EFX_RING),          NTS(Ring_Sine),              "0",     NTS(C_MC_100_RANGE),
        "Ring Triangle",            NTS(MC_Ring_Triangle),          NTS(EFX_RING),          NTS(Ring_Triangle),          "0",     NTS(C_MC_100_RANGE),
        "Ring Sawtooth",            NTS(MC_Ring_Saw),               NTS(EFX_RING),          NTS(Ring_Saw),               "0",     NTS(C_MC_100_RANGE),
        "Ring Square",              NTS(MC_Ring_Square),            NTS(EFX_RING),          NTS(Ring_Square),            "0",     NTS(C_MC_100_RANGE),

        "Sequence Dry/Wet",         NTS(MC_Sequence_DryWet),        NTS(EFX_SEQUENCE),      NTS(Sequence_DryWet),      "127",     "-1.0",
        "Sequence 1",               NTS(MC_Sequence_Step_1),        NTS(EFX_SEQUENCE),      NTS(Sequence_Step_1),        "0",     "1.0",
        "Sequence 2",               NTS(MC_Sequence_Step_2),        NTS(EFX_SEQUENCE),      NTS(Sequence_Step_2),        "0",     "1.0",
        "Sequence 3",               NTS(MC_Sequence_Step_3),        NTS(EFX_SEQUENCE),      NTS(Sequence_Step_3),        "0",     "1.0",
        "Sequence 4",               NTS(MC_Sequence_Step_4),        NTS(EFX_SEQUENCE),      NTS(Sequence_Step_4),        "0",     "1.0",
        "Sequence 5",               NTS(MC_Sequence_Step_5),        NTS(EFX_SEQUENCE),      NTS(Sequence_Step_5),        "0",     "1.0",
        "Sequence 6",               NTS(MC_Sequence_Step_6),        NTS(EFX_SEQUENCE),      NTS(Sequence_Step_6),        "0",     "1.0",
        "Sequence 7",               NTS(MC_Sequence_Step_7),        NTS(EFX_SEQUENCE),      NTS(Sequence_Step_7),        "0",     "1.0",
        "Sequence 8",               NTS(MC_Sequence_Step_8),        NTS(EFX_SEQUENCE),      NTS(Sequence_Step_8),        "0",     "1.0",
        "Sequence Tempo",           NTS(MC_Sequence_Tempo),         NTS(EFX_SEQUENCE),      NTS(Sequence_Tempo),         "1",     NTS(C_MC_600_RANGE),
        "Sequence Q",               NTS(MC_Sequence_Resonance),     NTS(EFX_SEQUENCE),      NTS(Sequence_Resonance),     "0",     NTS(C_MC_128_RANGE),
        "Sequence Stereo Df",       NTS(MC_Sequence_Stdf),          NTS(EFX_SEQUENCE),      NTS(Sequence_Stdf),          "0",     NTS(C_MC_7_RANGE),

        "ShelfBoost Gain",          NTS(MC_Shelf_Gain),             NTS(EFX_SHELFBOOST),    NTS(Shelf_Gain),             "0",     "1.0",
        "ShelfBoost Level",         NTS(MC_Shelf_Level),            NTS(EFX_SHELFBOOST),    NTS(Shelf_Level),            "1",     NTS(C_MC_126_RANGE),
        "ShelfBoost Tone",          NTS(MC_Shelf_Tone),             NTS(EFX_SHELFBOOST),    NTS(Shelf_Tone),           "220",     NTS(C_MC_15780_RANGE),
        "ShelfBoost Presence",      NTS(MC_Shelf_Presence),         NTS(EFX_SHELFBOOST),    NTS(Shelf_Presence),       "-64",     NTS(C_MC_128_RANGE),

        "Shifter Dry/Wet",          NTS(MC_Shifter_DryWet),         NTS(EFX_SHIFTER),       NTS(Shifter_DryWet),       "127",     "-1.0",
        "Shifter Interval",         NTS(MC_Shifter_Interval),       NTS(EFX_SHIFTER),       NTS(Shifter_Interval),       "0",     NTS(C_MC_12_RANGE),
        "Shifter Gain",             NTS(MC_Shifter_Gain),           NTS(EFX_SHIFTER),       NTS(Shifter_Gain),           "0",     "1.0",
        "Shifter Pan",              NTS(MC_Shifter_Pan),            NTS(EFX_SHIFTER),       NTS(Shifter_Pan),            "0",     "1.0",
        "Shifter Attack",           NTS(MC_Shifter_Attack),         NTS(EFX_SHIFTER),       NTS(Shifter_Attack),         "1",     NTS(C_MC_1999_RANGE),
        "Shifter Decay",            NTS(MC_Shifter_Decay),          NTS(EFX_SHIFTER),       NTS(Shifter_Decay),          "1",     NTS(C_MC_1999_RANGE),
        "Shifter Threshold",        NTS(MC_Shifter_Threshold),      NTS(EFX_SHIFTER),       NTS(Shifter_Threshold),    "-70",     NTS(C_MC_90_RANGE),
        "Shifter Whammy",           NTS(MC_Shifter_Whammy),         NTS(EFX_SHIFTER),       NTS(Shifter_Whammy),         "0",     "1.0",

        "Shuffle Dry/Wet",          NTS(MC_Shuffle_DryWet),         NTS(EFX_SHUFFLE),       NTS(Shuffle_DryWet),       "127",     "-1.0",
        "Shuffle Low Freq",         NTS(MC_Shuffle_Freq_L),         NTS(EFX_SHUFFLE),       NTS(Shuffle_Freq_L),        "20",     NTS(C_MC_980_RANGE),
        "Shuffle Low Gain",         NTS(MC_Shuffle_Gain_L),         NTS(EFX_SHUFFLE),       NTS(Shuffle_Gain_L),       "-64",     NTS(C_MC_128_RANGE),
        "Shuffle M.L. Freq",        NTS(MC_Shuffle_Freq_ML),        NTS(EFX_SHUFFLE),       NTS(Shuffle_Freq_ML),      "400",     NTS(C_MC_3600_RANGE),
        "Shuffle M.L. Gain",        NTS(MC_Shuffle_Gain_ML),        NTS(EFX_SHUFFLE),       NTS(Shuffle_Gain_ML),      "-64",     NTS(C_MC_128_RANGE),
        "Shuffle M.H. Freq",        NTS(MC_Shuffle_Freq_MH),        NTS(EFX_SHUFFLE),       NTS(Shuffle_Freq_MH),     "1200",     NTS(C_MC_6800_RANGE),
        "Shuffle M.H. Gain",        NTS(MC_Shuffle_Gain_MH),        NTS(EFX_SHUFFLE),       NTS(Shuffle_Gain_MH),      "-64",     NTS(C_MC_128_RANGE),
        "Shuffle High Freq",        NTS(MC_Shuffle_Freq_H),         NTS(EFX_SHUFFLE),       NTS(Shuffle_Freq_H),      "6000",     NTS(C_MC_20000_RANGE),
        "Shuffle High Gain",        NTS(MC_Shuffle_Gain_H),         NTS(EFX_SHUFFLE),       NTS(Shuffle_Gain_H),       "-64",     NTS(C_MC_128_RANGE),
        "Shuffle Q",                NTS(MC_Shuffle_Width),          NTS(EFX_SHUFFLE),       NTS(Shuffle_Width),        "-64",     NTS(C_MC_128_RANGE),

        "StereoHarm Dry/Wet",       NTS(MC_Sharm_DryWet),           NTS(EFX_STEREOHARM),    NTS(Sharm_DryWet),         "127",     "-1.0",
        "StereoHarm Int L",         NTS(MC_Sharm_L_Interval),       NTS(EFX_STEREOHARM),    NTS(Sharm_L_Interval),       "0",     NTS(C_MC_24_RANGE),
        "StereoHarm Chrm L",        NTS(MC_Sharm_L_Chroma),         NTS(EFX_STEREOHARM),    NTS(Sharm_L_Chroma),     "-2000",     NTS(C_MC_4000_RANGE),
        "StereoHarm Gain L",        NTS(MC_Sharm_L_Gain),           NTS(EFX_STEREOHARM),    NTS(Sharm_L_Gain),           "0",     NTS(C_MC_128_RANGE),
        "StereoHarm Int R",         NTS(MC_Sharm_R_Interval),       NTS(EFX_STEREOHARM),    NTS(Sharm_R_Interval),       "0",     NTS(C_MC_24_RANGE),
        "StereoHarm Chrm R",        NTS(MC_Sharm_R_Chroma),         NTS(EFX_STEREOHARM),    NTS(Sharm_R_Chroma),     "-2000",     NTS(C_MC_4000_RANGE),
        "StereoHarm Gain R",        NTS(MC_Sharm_R_Gain),           NTS(EFX_STEREOHARM),    NTS(Sharm_R_Gain),           "0",     NTS(C_MC_128_RANGE),
        "StereoHarm L/R Cross",     NTS(MC_Sharm_LR_Cross),         NTS(EFX_STEREOHARM),    NTS(Sharm_LR_Cross),         "0",     "1.0",
        "StereoHarm SELECT",        NTS(MC_Sharm_Select),           NTS(EFX_STEREOHARM),    NTS(Sharm_Select),           "0",     "1.0",
        "StereoHarm Note",          NTS(MC_Sharm_Note),             NTS(EFX_STEREOHARM),    NTS(Sharm_Note),             "0",     NTS(C_MC_23_RANGE),
        "StereoHarm Chord",         NTS(MC_Sharm_Chord),            NTS(EFX_STEREOHARM),    NTS(Sharm_Chord),            "0",     NTS(C_MC_33_RANGE),

        "StompBox Level",           NTS(MC_Stomp_Level),            NTS(EFX_STOMPBOX),      NTS(Stomp_Level),            "0",     "1.0",
        "StompBox Gain",            NTS(MC_Stomp_Gain),             NTS(EFX_STOMPBOX),      NTS(Stomp_Gain),             "0",     "1.0",
        "StompBox Bias",            NTS(MC_Stomp_Bias),             NTS(EFX_STOMPBOX),      NTS(Stomp_Bias),           "-64",     NTS(C_MC_128_RANGE),
        "StompBox Mid",             NTS(MC_Stomp_Mid),              NTS(EFX_STOMPBOX),      NTS(Stomp_Mid),            "-64",     NTS(C_MC_128_RANGE),
        "StompBox Tone",            NTS(MC_Stomp_Tone),             NTS(EFX_STOMPBOX),      NTS(Stomp_Tone),           "-64",     NTS(C_MC_128_RANGE),
        "StompBox Mode",            NTS(MC_Stomp_Mode),             NTS(EFX_STOMPBOX),      NTS(Stomp_Mode),             "0",     NTS(C_MC_8_RANGE),

        "Sustainer Gain",           NTS(MC_Sustain_Gain),           NTS(EFX_SUSTAINER),     NTS(Sustain_Gain),           "0",     "1.0",
        "Sustainer Sustain",        NTS(MC_Sustain_Sustain),        NTS(EFX_SUSTAINER),     NTS(Sustain_Sustain),        "1",     NTS(C_MC_126_RANGE),

        "Synthfilter Dry/Wet",      NTS(MC_Synthfilter_DryWet),     NTS(EFX_SYNTHFILTER),   NTS(Synthfilter_DryWet),   "127",     "-1.0",
        "Synthfilter Distort",      NTS(MC_Synthfilter_Distort),    NTS(EFX_SYNTHFILTER),   NTS(Synthfilter_Distort),    "0",     "1.0",
        "Synthfilter Tempo",        NTS(MC_Synthfilter_LFO_Tempo),  NTS(EFX_SYNTHFILTER),   NTS(Synthfilter_LFO_Tempo),  "1",     NTS(C_MC_600_RANGE),
        "Synthfilter Random",       NTS(MC_Synthfilter_LFO_Random), NTS(EFX_SYNTHFILTER),   NTS(Synthfilter_LFO_Random), "0",     "1.0",
        "Synthfilter LFO Type",     NTS(MC_Synthfilter_LFO_Type),   NTS(EFX_SYNTHFILTER),   NTS(Synthfilter_LFO_Type),   "0",     NTS(C_MC_LFO_RNGE),
        "Synthfilter Stereo Df",    NTS(MC_Synthfilter_LFO_Stereo), NTS(EFX_SYNTHFILTER),   NTS(Synthfilter_LFO_Stereo), "0",     "1.0",
        "Synthfilter Width",        NTS(MC_Synthfilter_Width),      NTS(EFX_SYNTHFILTER),   NTS(Synthfilter_Width),      "0",     "1.0",
        "Synthfilter Feedback",     NTS(MC_Synthfilter_Feedback),   NTS(EFX_SYNTHFILTER),   NTS(Synthfilter_Feedback), "-64",     NTS(C_MC_128_RANGE),
        "Synthfilter Depth",        NTS(MC_Synthfilter_Depth),      NTS(EFX_SYNTHFILTER),   NTS(Synthfilter_Depth),      "0",     "1.0",
        "Synthfilter E.Sens",       NTS(MC_Synthfilter_Env_Sens),   NTS(EFX_SYNTHFILTER),   NTS(Synthfilter_Env_Sens), "-64",     NTS(C_MC_128_RANGE),
        "Synthfilter A.Time",       NTS(MC_Synthfilter_Attack),     NTS(EFX_SYNTHFILTER),   NTS(Synthfilter_Attack),     "5",     NTS(C_MC_995_RANGE),
        "Synthfilter R.Time",       NTS(MC_Synthfilter_Release),    NTS(EFX_SYNTHFILTER),   NTS(Synthfilter_Release),    "5",     NTS(C_MC_495_RANGE),
        "Synthfilter Offset",       NTS(MC_Synthfilter_Offset),     NTS(EFX_SYNTHFILTER),   NTS(Synthfilter_Offset),     "0",     "1.0",

        "Valve Dry/Wet",            NTS(MC_Valve_DryWet),           NTS(EFX_VALVE),         NTS(Valve_DryWet),         "127",     "-1.0",
        "Valve L/R Cross",          NTS(MC_Valve_LR_Cross),         NTS(EFX_VALVE),         NTS(Valve_LR_Cross),         "0",     "1.0",
        "Valve Pan",                NTS(MC_Valve_Pan),              NTS(EFX_VALVE),         NTS(Valve_Pan),              "0",     "1.0",
        "Valve Level",              NTS(MC_Valve_Level),            NTS(EFX_VALVE),         NTS(Valve_Level),            "0",     "1.0",
        "Valve Drive",              NTS(MC_Valve_Drive),            NTS(EFX_VALVE),         NTS(Valve_Drive),            "0",     "1.0",
        "Valve Dist",               NTS(MC_Valve_Distortion),       NTS(EFX_VALVE),         NTS(Valve_Distortion),       "0",     "1.0",
        "Valve Presence",           NTS(MC_Valve_Presence),         NTS(EFX_VALVE),         NTS(Valve_Presence),         "0",     NTS(C_MC_100_RANGE),
        "Valve LPF",                NTS(MC_Valve_LPF),              NTS(EFX_VALVE),         NTS(Valve_LPF),             "20",     NTS(C_MC_25980_RANGE),
        "Valve HPF",                NTS(MC_Valve_HPF),              NTS(EFX_VALVE),         NTS(Valve_HPF),             "20",     NTS(C_MC_19980_RANGE),

        "VaryBand Dry/Wet",         NTS(MC_VaryBand_DryWet),        NTS(EFX_VARYBAND),      NTS(VaryBand_DryWet),      "127",     "-1.0",
        "VaryBand Tempo 1",         NTS(MC_VaryBand_LFO_Tempo_1),   NTS(EFX_VARYBAND),      NTS(VaryBand_LFO_Tempo_1),   "1",     NTS(C_MC_600_RANGE),
        "VaryBand LFO 1 Type",      NTS(MC_VaryBand_LFO_Type_1),    NTS(EFX_VARYBAND),      NTS(VaryBand_LFO_Type_1),    "0",     NTS(C_MC_LFO_RNGE),
        "VaryBand St.df 1",         NTS(MC_VaryBand_LFO_Stereo_1),  NTS(EFX_VARYBAND),      NTS(VaryBand_LFO_Stereo_1),  "0",     "1.0",
        "VaryBand Tempo 2",         NTS(MC_VaryBand_LFO_Tempo_2),   NTS(EFX_VARYBAND),      NTS(VaryBand_LFO_Tempo_2),   "1",     NTS(C_MC_600_RANGE),
        "VaryBand LFO 2 Type",      NTS(MC_VaryBand_LFO_Type_2),    NTS(EFX_VARYBAND),      NTS(VaryBand_LFO_Type_2),    "0",     NTS(C_MC_LFO_RNGE),
        "VaryBand St.df 2",         NTS(MC_VaryBand_LFO_Stereo_2),  NTS(EFX_VARYBAND),      NTS(VaryBand_LFO_Stereo_2),  "0",     "1.0",
        "VaryBand Cross 1",         NTS(MC_VaryBand_Cross_1),       NTS(EFX_VARYBAND),      NTS(VaryBand_Cross_1),      "20",     NTS(C_MC_980_RANGE),
        "VaryBand Cross 2",         NTS(MC_VaryBand_Cross_2),       NTS(EFX_VARYBAND),      NTS(VaryBand_Cross_2),    "1000",     NTS(C_MC_7000_RANGE),
        "VaryBand Cross 3",         NTS(MC_VaryBand_Cross_3),       NTS(EFX_VARYBAND),      NTS(VaryBand_Cross_3),    "2000",     NTS(C_MC_24000_RANGE),

        "Vibe Dry/Wet",             NTS(MC_Vibe_DryWet),            NTS(EFX_VIBE),          NTS(Vibe_DryWet),          "127",     "-1.0",
        "Vibe Width",               NTS(MC_Vibe_Width),             NTS(EFX_VIBE),          NTS(Vibe_Width),             "0",     "1.0",
        "Vibe Depth",               NTS(MC_Vibe_Depth),             NTS(EFX_VIBE),          NTS(Vibe_Depth),             "0",     "1.0",
        "Vibe Tempo",               NTS(MC_Vibe_LFO_Tempo),         NTS(EFX_VIBE),          NTS(Vibe_LFO_Tempo),         "1",     NTS(C_MC_600_RANGE),
        "Vibe Random",              NTS(MC_Vibe_LFO_Random),        NTS(EFX_VIBE),          NTS(Vibe_LFO_Random),        "0",     "1.0",
        "Vibe LFO Type",            NTS(MC_Vibe_LFO_Type),          NTS(EFX_VIBE),          NTS(Vibe_LFO_Type),          "0",     NTS(C_MC_LFO_RNGE),
        "Vibe Stereo Df",           NTS(MC_Vibe_LFO_Stereo),        NTS(EFX_VIBE),          NTS(Vibe_LFO_Stereo),        "0",     "1.0",
        "Vibe Feedback",            NTS(MC_Vibe_Feedback),          NTS(EFX_VIBE),          NTS(Vibe_Feedback),          "0",     NTS(C_MC_128_RANGE),
        "Vibe L/R Cross",           NTS(MC_Vibe_LR_Cross),          NTS(EFX_VIBE),          NTS(Vibe_LR_Cross),          "0",     NTS(C_MC_128_RANGE),
        "Vibe Pan",                 NTS(MC_Vibe_Pan),               NTS(EFX_VIBE),          NTS(Vibe_Pan),               "0",     NTS(C_MC_128_RANGE),

        "Vocoder Dry/Wet",          NTS(MC_Vocoder_DryWet),         NTS(EFX_VOCODER),       NTS(Vocoder_DryWet),       "127",     "-1.0",
        "Vocoder Pan",              NTS(MC_Vocoder_Pan),            NTS(EFX_VOCODER),       NTS(Vocoder_Pan),            "0",     NTS(C_MC_128_RANGE),
        "Vocoder Input",            NTS(MC_Vocoder_Input),          NTS(EFX_VOCODER),       NTS(Vocoder_Input),          "0",     "1.0",
        "Vocoder Smear",            NTS(MC_Vocoder_Smear),          NTS(EFX_VOCODER),       NTS(Vocoder_Smear),          "1",     NTS(C_MC_126_RANGE),
        "Vocoder Q",                NTS(MC_Vocoder_Q),              NTS(EFX_VOCODER),       NTS(Vocoder_Q),             "40",     NTS(C_MC_130_RANGE),
        "Vocoder Ring",             NTS(MC_Vocoder_Ring),           NTS(EFX_VOCODER),       NTS(Vocoder_Ring),           "0",     "1.0",
        "Vocoder Level",            NTS(MC_Vocoder_Level),          NTS(EFX_VOCODER),       NTS(Vocoder_Level),          "0",     "1.0",

        "WahWah Dry/Wet",           NTS(MC_WahWah_DryWet),          NTS(EFX_WAHWAH),        NTS(WahWah_DryWet),        "127",     "-1.0",
        "WahWah Pan",               NTS(MC_WahWah_Pan),             NTS(EFX_WAHWAH),        NTS(WahWah_Pan),             "0",     "1.0",
        "WahWah Tempo",             NTS(MC_WahWah_LFO_Tempo),       NTS(EFX_WAHWAH),        NTS(WahWah_LFO_Tempo),       "1",     NTS(C_MC_600_RANGE),
        "WahWah Random",            NTS(MC_WahWah_LFO_Random),      NTS(EFX_WAHWAH),        NTS(WahWah_LFO_Random),      "0",     "1.0",
        "WahWah LFO Type",          NTS(MC_WahWah_LFO_Type),        NTS(EFX_WAHWAH),        NTS(WahWah_LFO_Type),        "0",     NTS(C_MC_LFO_RNGE),
        "WahWah Stereo Df",         NTS(MC_WahWah_LFO_Stereo),      NTS(EFX_WAHWAH),        NTS(WahWah_LFO_Stereo),      "0",     "1.0",
        "WahWah Depth",             NTS(MC_WahWah_Depth),           NTS(EFX_WAHWAH),        NTS(WahWah_Depth),           "0",     "1.0",
        "WahWah Amp S.",            NTS(MC_WahWah_Sense),           NTS(EFX_WAHWAH),        NTS(WahWah_Sense),           "0",     "1.0",
        "WahWah Amp S.I.",          NTS(MC_WahWah_ASI),             NTS(EFX_WAHWAH),        NTS(WahWah_ASI),             "0",     "1.0",
        "WahWah Smooth",            NTS(MC_WahWah_Smooth),          NTS(EFX_WAHWAH),        NTS(WahWah_Smooth),          "0",     "1.0"
    };

    // If parameters are added, adjust C_MC_PARAMETER_SIZE accordingly.
    for (int i = 0; i < C_MC_PARAMETER_SIZE; ++i)
    {
        RKRP::strlcpy(mc_efx_params[i].Description,
                      los_params[i * 6].c_str(),
                      sizeof(mc_efx_params[i].Description));

        sscanf(los_params[i * 6 + 1].c_str(), "%d",
               &mc_efx_params[i].MC_params_index);
        sscanf(los_params[i * 6 + 2].c_str(), "%d",
               &mc_efx_params[i].Effect_index);
        sscanf(los_params[i * 6 + 3].c_str(), "%d",
               &mc_efx_params[i].Efx_param_index);
        sscanf(los_params[i * 6 + 4].c_str(), "%d",
               &mc_efx_params[i].MC_offset);
        sscanf(los_params[i * 6 + 5].c_str(), "%lf",
               &mc_efx_params[i].MC_range);
    }
}

/**
 *  Alsa MIDI connection.
 *  If auto connect is requested, then make the connections.
 */
void
RKR::ConnectMIDI()
{
    if (Config.aconnect_MI)
        Conecta();
}

void
RKR::InitMIDI()
{
#ifndef RKR_PLUS_LV2
#ifdef ALSA_SUPPORT
    // Open Alsa Seq
    int err = snd_seq_open(&midi_in, "default", SND_SEQ_OPEN_INPUT, 0);
    if (err < 0)
        printf("Cannot activate ALSA seq client\n");
    snd_seq_set_client_name(midi_in, jackcliname);
    snd_config_update_free_global();

    char portname[70];

    // Create Alsa Seq Client
    snprintf(portname, sizeof(portname), "%s IN", jackcliname);
    snd_seq_create_simple_port(midi_in, portname,
                               SND_SEQ_PORT_CAP_WRITE |
                               SND_SEQ_PORT_CAP_SUBS_WRITE,
                               SND_SEQ_PORT_TYPE_SYNTH);
#endif
#endif
}

void
RKR::miramidi()
{
#ifndef RKR_PLUS_LV2
#ifdef ALSA_SUPPORT
    if (snd_seq_event_input_pending(midi_in, 1))
    {
        do
        {
            midievents();
        }
        while (snd_seq_event_input_pending(midi_in, 0));
    }
#endif
#endif
}

void
RKR::midievents()
{
#ifndef RKR_PLUS_LV2
#ifdef ALSA_SUPPORT
    int i;
    snd_seq_event_t *midievent;
    midievent = NULL;
    snd_seq_event_input(midi_in, &midievent);
    
    if (midievent == NULL)
        return;
    
    if (midievent->type == 42)
        return;

    if ((Tap_Active) && (Tap_Selection == 3) && (midievent->type == SND_SEQ_EVENT_CLOCK))
    {
        mtc_counter++;
        if (mtc_counter >= 24)
        {
            Tap_TempoSet = TapTempo();
            mtc_counter = 0;
        }
    }

    if ((EFX_Active[EFX_LOOPER]) && (Tap_Selection == 3))
    {
        if (midievent->type == SND_SEQ_EVENT_START)
        {
            Rack_Effects[EFX_LOOPER]->changepar(Looper_Play, 1);
            Gui_Refresh = GUI_Refresh_Looper;
        }

        if (midievent->type == SND_SEQ_EVENT_STOP)
        {
            Rack_Effects[EFX_LOOPER]->changepar(Looper_Stop, 1);
            Gui_Refresh = GUI_Refresh_Looper;
        }
    }

    if ((midievent->type == SND_SEQ_EVENT_NOTEON)
        || (midievent->type == SND_SEQ_EVENT_NOTEOFF))
    {
        int cmdnote = midievent->data.note.note;
        int cmdvelo = midievent->data.note.velocity;

        if ((Tap_Active) && (Tap_Selection == 1) && (midievent->type == SND_SEQ_EVENT_NOTEON) && (cmdvelo != 0))
            Tap_TempoSet = TapTempo();

        if (midievent->data.note.channel == Config.Harmonizer_MIDI_Channel)
        {
            for (i = 0; i < POLY; i++)
            {
                if ((midievent->type == SND_SEQ_EVENT_NOTEON) && (cmdvelo != 0))
                {
                    if (RC_Harm->note_active[i] == 0)
                    {
                        RC_Harm->note_active[i] = 1;
                        RC_Harm->rnote[i] = cmdnote;
                        RC_Harm->gate[i] = 1;
                        RC_Harm->MiraChord();
                        break;
                    }
                }

                if ((midievent->type == SND_SEQ_EVENT_NOTEON) && (cmdvelo == 0))
                {
                    if ((RC_Harm->note_active[i]) && (RC_Harm->rnote[i] == cmdnote))
                    {
                        RC_Harm->note_active[i] = 0;
                        RC_Harm->gate[i] = 0;
                        break;
                    }
                }

                if (midievent->type == SND_SEQ_EVENT_NOTEOFF)
                {
                    if ((RC_Harm->note_active[i]) && (RC_Harm->rnote[i] == cmdnote))
                    {
                        RC_Harm->note_active[i] = 0;
                        RC_Harm->gate[i] = 0;
                        break;
                    }
                }
            }
        }

        if (midievent->data.note.channel == Config.StereoHarm_MIDI_Channel)
        {
            for (i = 0; i < POLY; i++)
            {
                if ((midievent->type == SND_SEQ_EVENT_NOTEON) && (cmdvelo != 0))
                {
                    if (RC_Stereo_Harm->note_active[i] == 0)
                    {
                        RC_Stereo_Harm->note_active[i] = 1;
                        RC_Stereo_Harm->rnote[i] = cmdnote;
                        RC_Stereo_Harm->gate[i] = 1;
                        RC_Stereo_Harm->MiraChord();
                        break;
                    }
                }

                if ((midievent->type == SND_SEQ_EVENT_NOTEON) && (cmdvelo == 0))
                {
                    if ((RC_Stereo_Harm->note_active[i]) && (RC_Stereo_Harm->rnote[i] == cmdnote))
                    {
                        RC_Stereo_Harm->note_active[i] = 0;
                        RC_Stereo_Harm->gate[i] = 0;
                        break;
                    }
                }

                if (midievent->type == SND_SEQ_EVENT_NOTEOFF)
                {
                    if ((RC_Stereo_Harm->note_active[i]) && (RC_Stereo_Harm->rnote[i] == cmdnote))
                    {
                        RC_Stereo_Harm->note_active[i] = 0;
                        RC_Stereo_Harm->gate[i] = 0;
                        break;
                    }
                }
            }
        }
    }


    if (midievent->type == SND_SEQ_EVENT_PGMCHANGE)
    {
        if (midievent->data.control.channel == Config.MIDI_In_Channel)
        {
            if (!Config.custom_midi_table)
            {
                if ((midievent->data.control.value > 0)
                    && (midievent->data.control.value < 61))
                    Change_Preset = midievent->data.control.value;

                if (midievent->data.control.value == 81)
                    if (Selected_Preset > 1) Change_Preset = Selected_Preset - 1;

                if (midievent->data.control.value == 82)
                    if (Selected_Preset < 60) Change_Preset = Selected_Preset + 1;
            }
            else
            {
                int bank = MIDI_Table[midievent->data.control.value].bank;
                int preset = MIDI_Table[midievent->data.control.value].preset + 1;
                process_midi_controller_events(0, bank, preset);  // 0 is CC 0 Bank Select
            }
        }
    }

    if (midievent->type == SND_SEQ_EVENT_CONTROLLER)
    {
        if (midievent->data.control.channel == Config.MIDI_In_Channel)
        {
            if (RControl)
            {
                ControlGet = (int) midievent->data.control.param;
                return;
            }
            
            // Bank_Select = CC 0
            if(midievent->data.control.param == 0)
            {
                process_midi_controller_events((int) midievent->data.control.param,
                                               (int) midievent->data.control.value);
            }
            else if (Config.MIDIway)
            {
                for (i = 0; i < 20; i++)
                {
                    if (Active_Preset.XUserMIDI[(int) midievent->data.control.param][i])
                        process_midi_controller_events(Active_Preset.XUserMIDI[(int) midievent->data.control.param][i],
                                                       (int) midievent->data.control.value);
                    else break;
                }
            }
            else
                process_midi_controller_events((int) midievent->data.control.param,
                                               (int) midievent->data.control.value);
        }
    }
#ifdef SYSEX_SUPPORT
    if (midievent->type == SND_SEQ_EVENT_SYSEX)
    {
        /* temp for midi data */
        unsigned char buffer[0x1000];
        bool sysex = false;
        
        snd_midi_event_t *midi_ev;
        snd_midi_event_new(sizeof(buffer), &midi_ev);
        long bytes = snd_midi_event_decode(midi_ev, buffer, sizeof(buffer), midievent);

        if (bytes <= 0)
        {
            snd_midi_event_free( midi_ev );
            return;
        }

        start_sysex( );
        sysex = append_sysex( buffer, bytes );

        /* sysex messages might be more than one message */
        while (sysex)
        {
            snd_seq_event_input(midi_in, &midievent);

            bytes = snd_midi_event_decode(midi_ev, buffer, sizeof(buffer), midievent);

            if (bytes > 0)
                sysex = append_sysex( buffer, bytes );
            else
                sysex = false;
        }

        snd_midi_event_free( midi_ev );

        parse_sysex();
    }
#endif // SYSEX_SUPPORT
#endif
#endif // #ifndef RKR_PLUS_LV2
}

void
RKR::ActOnOff()
{
    if (OnOffC < 63) OnOffC++;
}

void
RKR::ActiveUn(int value)
{
    int numef;
    int inoff = 0;
    int miraque = 0;

    if (value < 20)
    {
        numef = value / 2;
        inoff = checkonoff(efx_order[numef]); // value % 2;
        miraque = efx_order[numef];
        ActOnOff();
        Mnumeff[OnOffC] = numef;
    }
    else if (value < 121)
    {
        numef = value - 20;
        inoff = checkonoff(numef);
        miraque = numef;
        ActOnOff();
        Mnumeff[OnOffC] = 1000 + numef;
    }
    else
    {
        numef = value;
        inoff = checkonoff(numef);
        miraque = numef;
        ActOnOff();
        Mnumeff[OnOffC] = 2000 + numef;
    }
    
    if(miraque < EFX_NUMBER_EFFECTS)
    {
        for(int i = 0; i < EFX_NUMBER_EFFECTS; i++)
        {
            if(miraque == i)
            {
                if (inoff) EFX_Active[i] = 1;
                else EFX_Active[i] = 0;
                return;
            }
        }
    }
    else
    {
        switch (miraque)
        {
            case EFX_TAP_TEMPO_ON_OFF:
                if (inoff) Tap_Active = 1;
                else Tap_Active = 0;
                break;
            case EFX_MIDI_CONVERTER_ON_OFF:
                if (inoff) MIDIConverter_Active = 1;
                else MIDIConverter_Active = 0;
                break;
            case EFX_TUNER_ON_OFF:
                if (inoff) Tuner_Active = 1;
                else Tuner_Active = 0;
                break;
            case EFX_MASTER_ON_OFF:
                if (inoff) Active_Preset.FX_Master_Active = 1;
                else Active_Preset.FX_Master_Active = 0;
            break;
        }
    }
}

int
RKR::checkonoff(int miraque)
{
    if(miraque < EFX_NUMBER_EFFECTS)
    {
        for(int i = 0; i < EFX_NUMBER_EFFECTS; i++)
        {
            if(miraque == i)
            {
                if (EFX_Active[i])
                {
                    return (0);
                }
                else
                    return (1);
            }
        }
    }
    else
    {
        switch (miraque)
        {
            case EFX_TAP_TEMPO_ON_OFF:
                if (Tap_Active) return 0;
                break;
            case EFX_MIDI_CONVERTER_ON_OFF:
                if (MIDIConverter_Active) return 0;
                break;
            case EFX_TUNER_ON_OFF:
                if (Tuner_Active) return 0;
                break;
            case EFX_MASTER_ON_OFF:
                if (Active_Preset.FX_Master_Active) return 0;
            break;
        }
    }

    return (1);
}

void
RKR::Conecta()
{
    FILE *fp;

    int client = 0;
    int puerto = 0;

    if (IsCoIn)
        disconectaaconnect();

    if ((fp = fopen("/proc/asound/seq/clients", "r")) != NULL)
    {
        char temp[128];
        char temp1[128];
        char temp2[128];
        char *nume;
        memset(temp, 0, sizeof (temp));

        while (fgets(temp, sizeof temp, fp) != NULL)
        {
            if (strstr(temp, "Client") != NULL)
            {
                RKRP::strlcpy(temp1, temp, sizeof(temp1));
                strtok(temp1, " ");
                nume = strtok(NULL, "\"");
                sscanf(nume, "%d", &client);
            }

            if (strstr(temp, "Port") != NULL)
            {
                RKRP::strlcpy(temp2, temp, sizeof(temp2));
                strtok(temp2, " ");
                nume = strtok(NULL, "  ");
                sscanf(nume, "%d", &puerto);
                
                std::string s_name = jackcliname;
                s_name += " IN";
                
                if (strstr(temp, s_name.c_str()) != 0)
                {
                    Cyoin = client;
                    Pyoin = puerto;
                }
                
                if (strstr(temp, Config.MID) != 0)
                {
                    Ccin = client;
                    Pcin = puerto;
                }
            }
        }

        fclose(fp);
    }

    conectaaconnect();
};

void
RKR::conectaaconnect()
{
    if (strlen(Config.MID) != 0)
    {
        char src[32], snk[32];
        snprintf(src, sizeof(src), "%d:%d", Ccin, Pcin);
        snprintf(snk, sizeof(snk), "%d:%d", Cyoin, Pyoin);

        pid_t pid = fork();

        if (pid == -1) {
            Handle_Message(29);
            return;
        }

        if (pid == 0) {
            // Child process
            char *args[] = {
                (char*)"aconnect", 
                src, 
                snk, 
                NULL
            };
            execvp(args[0], args);
            _exit(127);
        } else {
            // Parent process
            int status;
            if (waitpid(pid, &status, 0) == -1 || !WIFEXITED(status) || WEXITSTATUS(status) != 0) {
                Handle_Message(29);
            } else {
                IsCoIn = 1;
            }
        }
     }
}

void
RKR::disconectaaconnect()
{
    if (strlen(Config.MID) != 0)
    {
        char src[32], snk[32];
        snprintf(src, sizeof(src), "%d:%d", Ccin, Pcin);
        snprintf(snk, sizeof(snk), "%d:%d", Cyoin, Pyoin);

        int pipefd[2];
        if (pipe(pipefd) == -1) {
            Handle_Message(29);
            return;
        }

        pid_t pid = fork();
        if (pid == -1) {
            close(pipefd[0]);
            close(pipefd[1]);
            Handle_Message(29);
            return;
        }

        if (pid == 0) {
            // Child process: Redirect stdout and stderr to the pipe
            close(pipefd[0]); // Close unused read end
            dup2(pipefd[1], STDOUT_FILENO);
            dup2(pipefd[1], STDERR_FILENO);
            close(pipefd[1]); // Close original write end

            char *args[] = { (char*)"aconnect", (char*)"-d", src, snk, NULL };
            execvp(args[0], args);
            _exit(127);
        } else {
            // Parent process
            close(pipefd[1]); // Close unused write end

            char output[256];
            memset(output, 0, sizeof(output));
            ssize_t bytesRead = read(pipefd[0], output, sizeof(output) - 1);
            close(pipefd[0]);

            int status;
            waitpid(pid, &status, 0);

            if (bytesRead > 0 && strstr(output, "No subscription is found")) {
                // Specific case: nothing to disconnect is effectively a success
                IsCoIn = 0;
            } else if (WIFEXITED(status) && WEXITSTATUS(status) == 0) {
                // Normal success
                IsCoIn = 0;
            } else {
                // Real error
                Handle_Message(29);
            }
        }
     }
}

#ifndef RKR_PLUS_LV2
void
RKR::jack_process_midievents(jack_midi_event_t *midievent)
{
    int i;
    int type = midievent->buffer[0] >> 4;

    // 0xf8 is MIDI message clock
    if ((Tap_Active) && (Tap_Selection == 3) && (midievent->buffer[0] == 0xf8))
    {
        mtc_counter++;
        
        if (mtc_counter >= 24)
        {
            Tap_TempoSet = TapTempo();
            mtc_counter = 0;
        }
    }

    // Note ON and Note OFF
    if ((type == 8) || (type == 9))
    {
        int cmdnote = midievent->buffer[1];
        int cmdvelo = midievent->buffer[2];
        int cmdchan = midievent->buffer[0]&15;

        if ((Tap_Active) && (Tap_Selection == 1) && (type == 9) && (cmdvelo != 0)) Tap_TempoSet = TapTempo();

        if (cmdchan == Config.Harmonizer_MIDI_Channel)
        {
            for (i = 0; i < POLY; i++)
            {
                // Note ON with > 0 velocity
                if ((type == 9) && (cmdvelo != 0))
                {
                    if (RC_Harm->note_active[i] == 0)
                    {
                        RC_Harm->note_active[i] = 1;
                        RC_Harm->rnote[i] = cmdnote;
                        RC_Harm->gate[i] = 1;
                        RC_Harm->MiraChord();
                        break;
                    }
                }

                // Note ON with zero velocity, treat as note OFF
                if ((type == 9) && (cmdvelo == 0))
                {
                    if ((RC_Harm->note_active[i]) && (RC_Harm->rnote[i] == cmdnote))
                    {
                        RC_Harm->note_active[i] = 0;
                        RC_Harm->gate[i] = 0;
                        break;
                    }
                }

                // Note OFF
                if (type == 8)
                {
                    if ((RC_Harm->note_active[i]) && (RC_Harm->rnote[i] == cmdnote))
                    {
                        RC_Harm->note_active[i] = 0;
                        RC_Harm->gate[i] = 0;
                        break;
                    }
                }
            }
        }

        if (cmdchan == Config.StereoHarm_MIDI_Channel)
        {
            for (i = 0; i < POLY; i++)
            {
                // Note ON with > 0 velocity
                if ((type == 9) && (cmdvelo != 0))
                {
                    if (RC_Stereo_Harm->note_active[i] == 0)
                    {
                        RC_Stereo_Harm->note_active[i] = 1;
                        RC_Stereo_Harm->rnote[i] = cmdnote;
                        RC_Stereo_Harm->gate[i] = 1;
                        RC_Stereo_Harm->MiraChord();
                        break;
                    }
                }

                // Note ON with zero velocity, treat as note OFF
                if ((type == 9) && (cmdvelo == 0))
                {
                    if ((RC_Stereo_Harm->note_active[i]) && (RC_Stereo_Harm->rnote[i] == cmdnote))
                    {
                        RC_Stereo_Harm->note_active[i] = 0;
                        RC_Stereo_Harm->gate[i] = 0;
                        break;
                    }
                }

                // Note OFF
                if (type == 8)
                {
                    if ((RC_Stereo_Harm->note_active[i]) && (RC_Stereo_Harm->rnote[i] == cmdnote))
                    {
                        RC_Stereo_Harm->note_active[i] = 0;
                        RC_Stereo_Harm->gate[i] = 0;
                        break;
                    }
                }
            }
        }
    }

    // Program Change
    if (type == 12)
    {
        int cmdvalue = midievent->buffer[1];
        int cmdchan = midievent->buffer[0]&15;

        if (cmdchan == Config.MIDI_In_Channel)
        {
            if (!Config.custom_midi_table)
            {
                if ((cmdvalue > 0)
                    && (cmdvalue < 61))
                    Change_Preset = cmdvalue;

                if (cmdvalue == 81) if (Selected_Preset > 1) Change_Preset = Selected_Preset - 1;
                
                if (cmdvalue == 82) if (Selected_Preset < 60) Change_Preset = Selected_Preset + 1;
            }
            else
            {
                int bank = MIDI_Table[cmdvalue].bank;
                int preset = MIDI_Table[cmdvalue].preset + 1;
                process_midi_controller_events(0, bank, preset);    // 0 is CC 0 Bank Select
            }
        }
    }

    // Control Change
    if (type == 11)
    {
        int cmdcontrol = midievent->buffer[1];
        int cmdvalue = midievent->buffer[2];
        int cmdchan = midievent->buffer[0]&15;

        if (cmdchan == Config.MIDI_In_Channel)
        {
            if (RControl)
            {
                ControlGet = cmdcontrol;
                return;
            }
            
            // Bank_Select = CC 0
            if(cmdcontrol == 0)
            {
                process_midi_controller_events(cmdcontrol, cmdvalue);
            }
            else if (Config.MIDIway)
            {
                for (i = 0; i < 20; i++)
                {
                    if (Active_Preset.XUserMIDI[cmdcontrol][i])
                        process_midi_controller_events(Active_Preset.XUserMIDI[cmdcontrol][i], cmdvalue);
                    else break;
                }
            }
            else
                process_midi_controller_events(cmdcontrol, cmdvalue);
        }
    }
#ifdef SYSEX_SUPPORT
    if(type == 15)
    {
        start_sysex();
        append_sysex(midievent->buffer, midievent->size);
        parse_sysex();
    }
#endif
}
#endif  // #ifndef RKR_PLUS_LV2

#ifdef RKR_PLUS_LV2
static void* check_program_change(void * _RKR)
{
    RKR * rkr = (RKR *) _RKR;

    while (rkr->Exit_Program)
    {
        if (rkr->Change_Preset != C_CHANGE_PRESET_OFF)
        {
            if ((rkr->Change_Preset > 0) && (rkr->Change_Preset < 61))
            {
                rkr->active_bank_preset_to_main_window(rkr->Change_Preset);

                // reset these if volume changed from preset
                rkr->calculavol(1);
                rkr->calculavol(2);
                rkr->booster = 1.0f;
            }

            // hold the preset number so we can update the bank window highlight TODO
            rkr->hold_preset = rkr->Change_Preset;
            rkr->Change_Preset = C_CHANGE_PRESET_OFF;
        }
        usleep(1500);
    }

    return 0;
}

void
RKR::lv2_process_midi_program_changes()
{
    Exit_Program = 1;
    int result = pthread_create(&t_pgm, nullptr, check_program_change, this);
    if(result != 0)
    {
        Handle_Message (52, "pthread_create - at lv2_process_midi_program_changes().");
    }
}

void
RKR::lv2_join_thread()
{
    Exit_Program = 0;
    if(t_pgm)
    {
        int result = pthread_join(t_pgm, nullptr);
        if(result != 0)
        {
            Handle_Message (52, "pthread_join - at lv2_join_thread().");
        }
    }
}
#endif

void
RKR::lv2_process_midievents(const uint8_t* const msg)
{
#ifdef RKR_PLUS_LV2

    if ((Tap_Active) && (Tap_Selection == 3) && (msg[0] == LV2_MIDI_MSG_CLOCK))
    {
        mtc_counter++;

        if (mtc_counter >= 24)
        {
            Tap_TempoSet = TapTempo();
            mtc_counter = 0;
        }
    }

    int i;
    uint8_t statusByte = msg[0];
    int channel = 0;
    if ((statusByte & 0xF0) >= 0x80 && (statusByte & 0xF0) <= 0xEF)
    {
        channel = statusByte & 0x0F; // Extract channel from the status byte
       // printf("Channel = %d\n", channel);
    }

    switch (lv2_midi_message_type(msg))
    {
        case LV2_MIDI_MSG_NOTE_ON:
        {
            //printf("NOTE ON - msg[0] %hhu: NOTE-msg[1] %hhu: VELOCITY-msg[2] %hhu\n", msg[0], msg[1], msg[2]);
            // Set tap tempo based on any note on
            if ((Tap_Active) && (Tap_Selection == 1) &&  (msg[2] != 0))
                Tap_TempoSet = TapTempo();

            if (channel == Config.Harmonizer_MIDI_Channel)
            {
                for (i = 0; i < POLY; i++)
                {
                    // Note ON with > 0 velocity
                    if (msg[2] != 0)
                    {
                        if (RC_Harm->note_active[i] == 0)
                        {
                            RC_Harm->note_active[i] = 1;
                            RC_Harm->rnote[i] = msg[1];
                            RC_Harm->gate[i] = 1;
                            RC_Harm->MiraChord();
                            break;
                        }
                    }

                    // Note ON with zero velocity, treat as note OFF
                    if (msg[2] == 0)
                    {
                        if ((RC_Harm->note_active[i]) && (RC_Harm->rnote[i] == msg[1]))
                        {
                            RC_Harm->note_active[i] = 0;
                            RC_Harm->gate[i] = 0;
                            break;
                        }
                    }
                }
            }

            if (channel == Config.StereoHarm_MIDI_Channel)
            {
                for (i = 0; i < POLY; i++)
                {
                    // Note ON with > 0 velocity
                    if (msg[2] != 0)
                    {
                        if (RC_Stereo_Harm->note_active[i] == 0)
                        {
                            RC_Stereo_Harm->note_active[i] = 1;
                            RC_Stereo_Harm->rnote[i] = msg[1];
                            RC_Stereo_Harm->gate[i] = 1;
                            RC_Stereo_Harm->MiraChord();
                            break;
                        }
                    }

                    // Note ON with zero velocity, treat as note OFF
                    if (msg[2] == 0)
                    {
                        if ((RC_Stereo_Harm->note_active[i]) && (RC_Stereo_Harm->rnote[i] == msg[1]))
                        {
                            RC_Stereo_Harm->note_active[i] = 0;
                            RC_Stereo_Harm->gate[i] = 0;
                            break;
                        }
                    }
                }
            }
            break;
        }
        case LV2_MIDI_MSG_NOTE_OFF:
        {
           // printf("NOTE OFF - msg[0] %hhu: msg[1] %hhu: msg[2] %hhu\n", msg[0], msg[1], msg[2]);
            if (channel == Config.Harmonizer_MIDI_Channel)
            {
                for (i = 0; i < POLY; i++)
                {
                    if ((RC_Harm->note_active[i]) && (RC_Harm->rnote[i] == msg[1]))
                    {
                        RC_Harm->note_active[i] = 0;
                        RC_Harm->gate[i] = 0;
                        break;
                    }
                }
            }
            if (channel == Config.StereoHarm_MIDI_Channel)
            {
                for (i = 0; i < POLY; i++)
                {
                    if ((RC_Stereo_Harm->note_active[i]) && (RC_Stereo_Harm->rnote[i] == msg[1]))
                    {
                        RC_Stereo_Harm->note_active[i] = 0;
                        RC_Stereo_Harm->gate[i] = 0;
                        break;
                    }
                }
            }
            break;
        }
        case LV2_MIDI_MSG_PGM_CHANGE:
        {
//            printf("Program change %hhu\n", msg[1]);
            int cmdvalue = msg[1];

            if (channel == Config.MIDI_In_Channel)
            {
                if (!Config.custom_midi_table)
                {
                    if ((cmdvalue > 0)
                        && (cmdvalue < 61))
                        Change_Preset = cmdvalue;

                    if (cmdvalue == 81) if (Selected_Preset > 1) Change_Preset = Selected_Preset - 1;

                    if (cmdvalue == 82) if (Selected_Preset < 60) Change_Preset = Selected_Preset + 1;
                }
                else
                {
                    int bank = MIDI_Table[cmdvalue].bank;
                    int preset = MIDI_Table[cmdvalue].preset + 1;
                    process_midi_controller_events(0, bank, preset);    // 0 is CC 0 Bank Select
                }
            }

            break;
        }
        case LV2_MIDI_MSG_CONTROLLER:
        {
 //           printf("Got CC %hhu: Control Change %hhu: Value %hhu\n", msg[0], msg[1], msg[2]);

            int cmdcontrol = msg[1];
            int cmdvalue = msg[2];

            if (channel == Config.MIDI_In_Channel)
            {
                if (RControl)
                {
                    ControlGet = cmdcontrol;
                    return;
                }

                // Bank_Select = CC 0
                if(cmdcontrol == 0)
                {
                    process_midi_controller_events(cmdcontrol, cmdvalue);
                }
                else if (Config.MIDIway)
                {
                    for (i = 0; i < 20; i++)
                    {
                        if (Active_Preset.XUserMIDI[cmdcontrol][i])
                            process_midi_controller_events(Active_Preset.XUserMIDI[cmdcontrol][i], cmdvalue);
                        else break;
                    }
                }
                else
                    process_midi_controller_events(cmdcontrol, cmdvalue);
            }
            break;
        }

        default: break;
    }

#endif  // #ifdef RKR_PLUS_LV2
}

void
RKR::lv2_set_bpm(float a_bpm)
{
#ifdef RKR_PLUS_LV2
    // no need to check active and selection here since it is done already before
    // it is sent.
//    if ((Tap_Active) && (Tap_Selection == 2))
//    {
        if ((a_bpm > 19) && (a_bpm < 360) && (a_bpm != Tap_TempoSet))
        {
            Tap_TempoSet = a_bpm;
            Update_tempo();
            Tap_Display = 1;
        }
//    }
#endif
}

/*
 * process MIDI controller events
 */
void
RKR::process_midi_controller_events(int parameter, int value, int preset)
{
    // Don't process MIDI control when updating quality since
    // the efx may be deleted
    if(quality_update)
        return;
    
    // Flags used for Gui update from MIDI control - used by RKRGUI::MIDI_control_gui_refresh()
    if (parameter > 0)
    {
        Mcontrol[parameter] = 1;    // The parameter number that needs updating
        Mvalue = 1;                 // Flag to indicate at least one parameter needs update
    }

    // Special cases
    switch (parameter)
    {
        // Bank Select is Hard coded to CC 0
        case MC_Bank_Select:    // CC 0
        {
            if(value < (int) Bank_Vector.size())
            {
                if(active_bank != value)
                {
                    copy_bank(Bank, Bank_Vector[value].Bank);
                    active_bank = Change_Bank = value;      // Change_Bank is for GUI update
                }
            }
            
            // From custom program change table.
            // We must set the preset after the bank change.
            if(preset != C_CHANGE_PRESET_OFF)
            {
                Change_Preset = preset;
            }
            return;
        }

        case MC_Unused_10:
        case MC_Unused_11:
        case MC_Unused_13:
        case MC_Unused_15:
        case MC_Unused_16:
        case MC_Unused_17:
        case MC_Unused_18:
        case MC_Unused_19:

        case MC_Unused_33:
        case MC_Unused_34:
        case MC_Unused_35:
        case MC_Unused_36:
        case MC_Unused_37:
        case MC_Unused_38:
        case MC_Unused_39:
        case MC_Unused_40:
        case MC_Unused_41:
        case MC_Unused_42:
        case MC_Unused_43:
        case MC_Unused_44:
        case MC_Unused_45:

        case MC_Unused_64:

        case MC_Unused_128:
        case MC_Unused_129:
            return;

        case MC_Program_Table:
        {
            if(set_midi_table (value))
                Change_MIDI_Table = value;  // GUI update

            return;
        }

        case MC_Output_Volume:
            Active_Preset.Master_Volume = (float) value / 127.0f;
            calculavol(2);
            return;

        case MC_Balance_FX:
            Active_Preset.Fraction_Bypass = (float) value / 127.0f;
            return;

        case MC_Input_Volume:
            Active_Preset.Input_Gain = (float) value / 127.0f;
            calculavol(1);
            return;

        case MC_Multi_On_Off:
            ActiveUn(value);
            return;
    }

    // Normal MIDI processing of rack effects
    for (int param_index = 0; param_index < C_MC_PARAMETER_SIZE; param_index++)
    {
        if(mc_efx_params[param_index].MC_params_index == parameter)
        {
            // Get the MIDI control item to change
            int effect_index = mc_efx_params[param_index].Effect_index;
            int efx_param_index = mc_efx_params[param_index].Efx_param_index;
            int mc_offset = mc_efx_params[param_index].MC_offset;
            double range = mc_efx_params[param_index].MC_range;
            
            // Apply the change to the effect
            Rack_Effects[effect_index]->changepar(efx_param_index, mc_offset + ( (int) ((float) value * range)));
            return;
        }
    }
}

#ifdef SYSEX_SUPPORT
void
RKR::start_sysex( void  )
{
    m_sysex.clear();
}

bool 
RKR::append_sysex( unsigned char *a_data, long a_size )
{
    bool ret = true;

    for ( int i=0; i<a_size; i++ )
    {

        m_sysex.push_back( a_data[i] );
        if ( a_data[i] == EVENT_SYSEX_END )
            ret = false;
    }

    return ret;
}

/**
 * http://www.indiana.edu/~emusic/etext/MIDI/chapter3_MIDI9.shtml
 * A System Exclusive code set begins with 11110000 (240 decimal or F0 hex),
 * followed by the manufacturer ID#, then by an unspecified number of
 * data bytes of any ranges from 0-127) and ends with 11110111
 * (decimal 247 or F7 hex), meaning End of SysEx message. No other coded
 * are to be transmitted during a SysEx message (except a system real time
 * message). Normally, after the manufacturer ID, each maker will have its
 * own instrument model subcode, so a Yamaha DX7 will ignore a Yamaha SY77's
 * patch dump. In addition, most instruments have a SysEx ID # setting so
 * more than one of the same instruments can be on a network but not
 * necessarily respond to a patch dump not intended for it.
 * 
 * Dec 125 = hex 7D is the Universal Non-Commercial identification byte,
 * designed for use by Universities, researchers, etc.
 *
 * 
 * * * * * *  Format of Rakarrack-plus sysex save message * * * * * *
    EVENT_SYSEX                                             // byte 0 0xF0
    const unsigned char c_non_commercial_ID = 0x7D;         // byte 1
    const unsigned long c_RKRP_subcode      = 0x524B5250;   // bytes 2 - 5
    const unsigned char c_sysex_type        = 0x01;         // byte 6 - (For sysex type - 0x01)
    Bank save location (Dec 3 - 127)                        // byte 7
    Preset location (Dec 1 - 60)                            // byte 8
    Preset name (ascii hex max 22 characters)               // bytes 9 to ??? max 31 variable size
    end sysex 0xF7                                          // byte ??  (End message)
 */
void RKR::parse_sysex()
{
    unsigned char *data = m_sysex.data();

    // Check the manufacturer ID
    const unsigned char c_non_commercial_ID = 0x7D;         // byte 1
    if(data[1] != c_non_commercial_ID)
        return;

    // Check the subcode
    const unsigned long c_RKRP_subcode      = 0x524B5250;   // bytes 2 - 5
    unsigned long subcode = 0;

    subcode += (data[2] << 24);
    subcode += (data[3] << 16);
    subcode += (data[4] << 8);
    subcode += (data[5]);

    if(subcode != c_RKRP_subcode)
        return;

    // We are good to go 
    std::string preset_name = "";
    unsigned bank_number = data[7];
    unsigned preset_number = data[8];

    for(unsigned i = 9; i < (m_sysex.size() - 1); i++)
    {
        preset_name += (char) m_sysex[i];
    }

    //printf("Preset name = %s: bank = %d: p_num = %d\n", preset_name.c_str(), bank_number, preset_number);

    m_preset_name = preset_name;
    m_bank_number = bank_number;
    m_preset_number = preset_number;
    m_have_sysex_message = data[6];
}

void RKR::sysex_save_preset()
{
    if((m_bank_number >= Bank_Vector.size()) || (m_bank_number < 3))
    {
        fprintf(stderr, "Invalid Bank save request!\n");
        return;
    }

    if((m_preset_number < 1) || (m_preset_number > 60))
    {
        fprintf(stderr, "Invalid preset number save request!\n");
        return;
    }
    
    if(m_preset_name.size() > 22 || m_preset_name.empty())
    {
        fprintf(stderr, "Invalid preset name size!\n");
        return;
    }

    PresetBankStruct Save_Bank[62];
    
    // Copy the requested bank to be saved
    copy_bank(Save_Bank, Bank_Vector[m_bank_number].Bank);
    
    // Update active preset for any user changes
    refresh_active_preset();
    
    // Set the preset name for the active preset
    memset(Active_Preset.Preset_Name, 0, sizeof (char) * 64);
    RKRP::strlcpy(Active_Preset.Preset_Name, m_preset_name.c_str(), sizeof(Active_Preset.Preset_Name));
    
    // Copy the active preset to the save bank
    Save_Bank[m_preset_number] = Active_Preset;
    
    // Get the filename for the requested bank
    std::string filename = Bank_Vector[m_bank_number].Bank_File_Name;
    
    // Save the bank
    save_bank(filename, Save_Bank);
    
    // Update the Bank Vector
    load_bank_vector();
}
#endif  // SYSEX_SUPPORT
