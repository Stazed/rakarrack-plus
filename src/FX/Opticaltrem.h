/*
  rakarrack-plus - a guitar effects software

 Opticaltrem.h  -  Opticaltrem Effect definitions

  Copyright (C) 2008-2010 Ryan Billing
  Author: Josep Andreu & Ryan Billing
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


#ifndef Opticaltrem_H
#define Opticaltrem_H

#include "Effect.h"
#include "../EFX_common/EffectLFO.h"

#define OPTTREMLV2_URI "https://github.com/Stazed/rakarrack-plus#Otrem"
#define OPTTREM_NAME "RakarrackPlus OpticalTrem"

const int C_OPTICAL_PARAMETERS = 7;

enum Optical_Index
{
    Optical_Depth = 0,
    Optical_LFO_Tempo,
    Optical_LFO_Random,
    Optical_LFO_Type,
    Optical_LFO_Stereo,
    Optical_Pan,
    Optical_Invert
};

static const std::string optical_parameters[] = 
{
    NTS(Optical_Depth), "Depth",  "DEPTH", 
    NTS(Optical_LFO_Tempo), "Tempo",  "TEMPO", 
    NTS(Optical_LFO_Random), "Randomness",  "RND", 
    NTS(Optical_LFO_Type), "LFO Type",  "TYPE", 
    NTS(Optical_LFO_Stereo), "LFO L/R Delay",  "STDF", 
    NTS(Optical_Pan), "Panning",  "PAN", 
    NTS(Optical_Invert), "Invert",  "INV"
};

class Opticaltrem : public Effect
{

public:

    Opticaltrem (double sample_rate, uint32_t intermediate_bufsize);
    ~Opticaltrem ();

    void out (float * efxoutl, float * efxoutr);
    void Dry_Wet_Mix(int NumEffect, float volume,
        float *efxoutl, float *efxoutr, float *smpl, float *smpr);
    void setpanning(int value);
    void setpreset (int npreset);
    void changepar (int npar, int value);
    int getpar (int npar);
    void cleanup ();
    int get_number_efx_parameters () {return C_OPTICAL_PARAMETERS;};
    void set_random_parameters();
    
#if defined LV2_SUPPORT || defined RKR_PLUS_LV2
    void lv2_update_params(uint32_t period);
#endif // LV2
    virtual void LV2_parameters(std::string &s_buf, int type);
    virtual std::string get_URI(int) { return OPTTREMLV2_URI; };
    virtual std::string get_name(int) {return OPTTREM_NAME; };
    
private:
    float cSAMPLE_RATE;
    uint32_t PERIOD;
    int Pdepth;
    int Ppanning;
    int Pinvert;  //Invert the opto and resistor relationship
 
    float Ra, Rb, R1, Rp, b, dTC, dRCl, dRCr, minTC, alphal, alphar, stepl, stepr, oldstepl, oldstepr, fdepth;
    float lstep,rstep;
    float cperiod;
    float gl, oldgl;
    float gr, oldgr;
    float rpanning, lpanning;

    EffectLFO* lfo;

};

#endif
