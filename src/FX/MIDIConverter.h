/* tuneit.c -- Detect fundamental frequency of a sound
* Copyright (C) 2004, 2005  Mario Lang <mlang@delysid.org>
* Copyright (C) 2017- Stazed
* Modified for rakarrack by Josep Andreu
* MIDIConverter.h  MIDIConverter definitions
*
* This is free software, placed under the terms of the
* GNU General Public License, as published by the Free Software Foundation.
* Please see the file COPYING for details.
*/


#ifndef MIDICONVERTER_H_
#define MIDICONVERTER_H_

#include <math.h>
#include <stdlib.h>
#include <complex.h>

#ifdef PFFFT_SUPPORT
    #include "../EFX_common/pffft.h"
#else
    #include <fftw3.h>
#endif

#define MIDICLV2_URI "https://github.com/Stazed/rakarrack-plus#midi_converter"

const unsigned char  EVENT_NOTE_OFF         = 0x80;
const unsigned char  EVENT_NOTE_ON          = 0x90;
const unsigned char  NOTE_OFF_VELOCITY      = 64;

#ifdef RKR_PLUS_LV2
    #include "lv2/lv2plug.in/ns/ext/midi/midi.h"
    #include "../LV2_Plugin/RakarrackPlusLV2.h"
    struct _RKRPLUSLV2; // Forward declaration
#else
#ifdef LV2_SUPPORT
    #include "lv2/lv2plug.in/ns/ext/midi/midi.h"
    #include"../LV2_Effects/rkrlv2.h"
    struct _RKRLV2;     // Forward declaration
#else
    #include <jack/midiport.h>
    #include <jack/ringbuffer.h>
    #include <alsa/asoundlib.h>
#endif  // LV2_SUPPORT
#endif  // RKR_PLUS_LV2

const int C_MIDICONV_PARAMETERS = 7;

enum MIDIConv_Index
{
    MIDIConv_Gain = 0,  // LV2 only
    MIDIConv_Trigger,
    MIDIConv_Velocity,
    MIDIConv_Midi,
    MIDIConv_Octave,
    MIDIConv_FFT,
    MIDIConv_Panic
};

class MIDIConverter
{
public:
    MIDIConverter (char *jname, double sample_rate, uint32_t intermediate_bufsize);
    ~MIDIConverter ();

    void out (float * efxoutl, float * efxoutr);

    signed short int *schmittBuffer;
    signed short int *schmittPointer;
    const char **notes;
    int note;
    float nfreq, afreq, freq;
    float TrigVal;
    int cents;
    void schmittFloat (float * efxoutl, float * efxoutr, float val_sum, float *freqs, float *lfreqs);
    void fftFloat (float * efxoutl, float * efxoutr, float val_sum, float *freqs, float *lfreqs);
    void setmidichannel (int channel);
    void panic ();
    void setTriggerAdjust (int val);
    void setVelAdjust (int val);
    void setOctAdjust(int val);
    void changepar (int npar, int value);
    int getpar (int npar);
    void cleanup ();

    int channel;
    int lanota;
    int nota_actual;
    int hay;
    int preparada;
    int ponla;
    int velocity;
    int Moctave;
    uint32_t PERIOD;

    float VelVal;
    unsigned char  midi_Note_Message[3];

private:

    void displayFrequency (float freq, float val_sum, float *freqs, float *lfreqs);
    void schmittInit (int size);
    void schmittS16LE (signed short int *indata, float val_sum, float *freqs, float *lfreqs);
    void schmittFree ();

    //FFT
    void fftInit (int size);
    void fftMeasure (int overlap, float *indata, float val_sum, float *freqs, float *lfreqs);
    void fftS16LE (signed short int *indata, float val_sum, float *freqs, float *lfreqs);
    void fftFree ();
    void send_Midi_Note (uint nota, float val_sum, bool is_On);

    unsigned int blockSize;

    unsigned int SAMPLE_RATE;
    float fSAMPLE_RATE;

#if defined LV2_SUPPORT || defined RKR_PLUS_LV2
public:
    void lv2_update_params(uint32_t period);
#endif

#ifdef LV2_SUPPORT
    void setGain(int val);
    void update_freqs(float val);
    _RKRLV2* plug; // for access to forge_midimessage()
private:
    float Input_Gain;
    float FREQS[12];
    float LFREQS[12];
    float VAL_SUM;
    float old_il_sum; // -50.0
    float old_ir_sum; // -50.0
    float val_il_sum;
    float val_ir_sum;
    int Pgain;
#else // LV2_SUPPORT
public:
#ifdef RKR_PLUS_LV2
    _RKRPLUSLV2* plug; // for access to forge_midimessage()
#else
    jack_ringbuffer_t   *m_buffSize;
    jack_ringbuffer_t   *m_buffMessage;
#ifdef ALSA_SUPPORT
    snd_seq_t *port;
#endif
#endif
private:
#endif
    //Parametrii
    int Pmidi;
    int Poctave;
    int Ppanic;
    int Pvelocity;
    int Ptrigger;
    int Pfft;

    float *fftSampleBuffer;
    float *fftSample;
    float *fftLastPhase;
    int fftSize;
    int fftFrameCount;
    float *fftIn;
#ifdef PFFFT_SUPPORT
    float *fftOut;
    PFFFT_Setup *fftSetup;
    float *fftScratch;
    int pffftSize;
#else
    fftwf_complex *fftOut;
    fftwf_plan fftPlan;
#endif

    typedef struct Peak {
        double freq;
        double db;
        
        Peak ():
            freq(),
            db() {}
    } Peak;

};

#endif /*MIDICONVERTER_H_ */
