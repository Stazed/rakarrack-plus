/*
  rakarrack-plus - Audio effects software
  Copyright (C) 2024- Stazed

  This program is free software; you can redistribute it and/or modify
  it under the terms of version 2 of the GNU General Public License
  as published by the Free Software Foundation.

  This program is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
  GNU General Public License (version 2) for more details.

  You should have received a copy of the GNU General Public License (version 2)
  along with this program; if not, write to the Free Software Foundation,
  Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307 USA

*/

/* 
 * File:   ResSolution.h
 * Author: sspresto
 *
 * Created on June 24, 2024, 4:26 PM
 */

#ifndef RESSOLUTION_H
#define RESSOLUTION_H

#include "APhaser.h"

#define RESSOLLV2_URI "https://github.com/Stazed/rakarrack-plus#ressol"
#define RESSOL_NAME "RakarrackPlus ResSolution"

const int C_RESSOL_PARAMETERS = 13;

enum Ressol_Index
{
    Ressol_DryWet = 0,
    Ressol_Distortion,
    Ressol_LFO_Tempo,       // Label is 'Shift' for ResSolution
    Ressol_LFO_Random,      // Not used here
    Ressol_LFO_Type,        // Fixed to static
    Ressol_LFO_Stereo,
    Ressol_Width,
    Ressol_Feedback,
    Ressol_Stages,
    Ressol_Mismatch,
    Ressol_Subtract,
    Ressol_Depth,
    Ressol_Hyper
};

static const std::string ressol_parameters[] = 
{
    NTS(Ressol_DryWet), "Dry/Wet",  "DRYWET", 
    NTS(Ressol_Distortion), "Distort",  "DISTORT", 
    NTS(Ressol_LFO_Tempo), "Shift",  "SHIFT", 
    NTS(Ressol_LFO_Stereo), "LFO L/R Delay",  "STDL", 
    NTS(Ressol_Width), "Width",  "WIDTH", 
    NTS(Ressol_Feedback), "Feedback",  "FB", 
    NTS(Ressol_Stages), "Stages",  "STAGES", 
    NTS(Ressol_Mismatch), "Mismatch",  "MISMATCH", 
    NTS(Ressol_Subtract), "Subtract",  "SUB", 
    NTS(Ressol_Depth), "Phase Depth",  "DEPTH", 
    NTS(Ressol_Hyper), "Hyper",  "HYPER"
};

class ResSolution :public Analog_Phaser
{
public:
    ResSolution (double sample_rate, uint32_t intermediate_bufsize);

    void setpreset (int npreset);
    void changepar (int npar, int value);
    int get_number_efx_parameters () {return C_RESSOL_PARAMETERS;};

    virtual void LV2_parameters(std::string &s_buf, int type);
    virtual std::string get_URI(int) { return RESSOLLV2_URI; };
    virtual std::string get_name(int) {return RESSOL_NAME; };

private:

};

#endif /* RESSOLUTION_H */

