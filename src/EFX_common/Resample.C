/*

  Resample.C  -  Class
  Using Erik de Castro Lopo libsamplerate
  Copyright (C) 2008-2009 Josep Andreu (Holborn)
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
(version2)
  along with this program; if not, write to the Free Software Foundation,
  Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307 USA

 */

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <cmath>
#include <assert.h>
#include <algorithm>
#include "Resample.h"

#ifdef ZITA_SUPPORT
static inline double dabs(double x) { return x < 0.0 ? -x : x; }

// “Hard” epsilon to handle tiny FP noise; real tolerance is frame-size based.
static const double kHardEps = 1e-9;

// Valid range of VResampler::set_rratio().
static const double kRRatioMin = 0.95;
static const double kRRatioMax = 16.0;

// Legacy path (prepare_ratio() never called): reuse an existing pair if
// the block ratio is within +/-5% of it, and only forbid further setup()
// calls once a block at least kMinTrustFrames long has been seen, since
// very short blocks give a badly quantized ratio.
static const double kLegacyRRWindow = 0.05;
static const int    kMinTrustFrames = 64;

static inline double
clamp_rratio(double r)
{
    if (r < kRRatioMin) return kRRatioMin;
    if (r > kRRatioMax) return kRRatioMax;
    return r;
}

// Map libsamplerate "type" to zita-resampler filter half-length (hlen).
static unsigned int
zita_hlen_from_type(int type)
{
    switch (type)
    {
        case SRC_SINC_BEST_QUALITY:   return 96;
        case SRC_SINC_MEDIUM_QUALITY: return 48;
        case SRC_SINC_FASTEST:        return 32;
        case SRC_ZERO_ORDER_HOLD:     return 16;
        case SRC_LINEAR:              return 24;
        default:                      return 48;
    }
}

// Standard sample rates to include for “snap-to-SR-ratio”.
static const double kRates[] =
{
    4000.0,
    8000.0,
    12000.0,
    16000.0,
    22050.0,
    32000.0,
    44100.0,
    48000.0,
    88200.0,
    96000.0,
    176400.0,
    192000.0
};
static const int kNumRates = (int)(sizeof(kRates) / sizeof(kRates[0]));

std::vector<double>
Resample::_build_std_ratios()
{
    // Build all directional ratios from the supported SR list.
    // This is only used to *snap* “period-quantized” ratios to their intended SR ratios.
    std::vector<double> r;
    r.reserve((size_t)kNumRates * (size_t)(kNumRates - 1));
    for (int i = 0; i < kNumRates; ++i)
    {
        for (int j = 0; j < kNumRates; ++j)
        {
            if (i == j) continue;
            r.push_back(kRates[j] / kRates[i]);
        }
    }

    std::sort(r.begin(), r.end());
    std::vector<double> u;
    u.reserve(r.size());
    for (size_t i = 0; i < r.size(); ++i)
    {
        if (u.empty() || dabs(u.back() - r[i]) > kHardEps)
            u.push_back(r[i]);
    }
    return u;
}

double
Resample::_snap_to_std_ratio(double ratio, int frames) const
{
    // frames > 0 : tolerance of a period-quantized ratio (0.5/frames).
    // frames <= 0: float-precision tolerance, for nominal ratios that
    //              callers computed in float (e.g. 44100.0f/48000.0f).
    const double tol = (frames > 0) ? (0.5 / (double) frames)
                                    : (1e-6 * dabs(ratio));
    double best = ratio;
    double best_d = tol + kHardEps;

    for (size_t i = 0; i < _std_ratios.size(); ++i)
    {
        const double d = dabs(_std_ratios[i] - ratio);
        if (d <= best_d)
        {
            best = _std_ratios[i];
            best_d = d;
        }
    }
    return best;
}

Resample::ZitaPair*
Resample::_find_existing(double ratio, double tol) const
{
    for (size_t i = 0; i < _pairs.size(); ++i)
    {
        ZitaPair* p = _pairs[i];
        if (!p || !p->ok) continue;
        if (dabs(p->ratio - ratio) <= tol)
            return p;
    }
    return NULL;
}

// RT-safe (no lock, no allocation): nearest pair in log distance.
Resample::ZitaPair*
Resample::_find_nearest(double ratio) const
{
    ZitaPair* best = NULL;
    double best_d = 0.0;

    for (size_t i = 0; i < _pairs.size(); ++i)
    {
        ZitaPair* p = _pairs[i];
        if (!p || !p->ok) continue;
        const double d = dabs(log(ratio / p->ratio));
        if (!best || d < best_d)
        {
            best = p;
            best_d = d;
        }
    }
    return best;
}

void
Resample::_reset_pair(ZitaPair* p)
{
    if (!p) return;
    p->l.reset();
    p->r.reset();
}

Resample::ZitaPair*
Resample::_get_or_create(double ratio)
{
    // We only create pairs before RT starts.
    // After _rt_started is true, we will only return an existing pair.

    std::lock_guard<std::mutex> g(_pool_mtx);

    // Return existing if already created (within hard eps).
    if (ZitaPair* e = _find_existing(ratio, kHardEps))
        return e;

    if (_rt_started)
        return NULL; // no setup allowed once RT started

    return _create_pair_locked(ratio);
}

// Caller must hold _pool_mtx. Allocates, so not RT-safe.
Resample::ZitaPair*
Resample::_create_pair_locked(double ratio)
{
    ZitaPair* np = new ZitaPair(ratio);

    const int el = np->l.setup(ratio, 1, _z_hlen);
    const int er = np->r.setup(ratio, 1, _z_hlen);
    np->ok = (el == 0 && er == 0);
    if (!np->ok)
    {
        delete np;
        return NULL;
    }
    _pairs.push_back(np);
    return np;
}

// Select the pair for one block. Called from the audio thread.
//
// Prepared mode: never allocates or locks. Always returns the nearest
// prepared pair; out()/mono_out() absorb the difference with set_rratio().
//
// Legacy mode (prepare_ratio() never called): reuse a pair within
// +/-kLegacyRRWindow, otherwise create one (setup() allocates, as the old
// code already did on the first block). Creation is only locked out after a
// block of at least kMinTrustFrames, so a tiny first block can't fix the
// ratio for good. If creation is refused, fall back to the nearest pair.
Resample::ZitaPair*
Resample::_acquire_pair(double use_ratio, int frames)
{
    ZitaPair* nearest = _find_nearest(use_ratio);

    if (_prepared)
        return nearest;

    if (nearest)
    {
        const double rr = use_ratio / nearest->ratio;
        if (rr >= 1.0 - kLegacyRRWindow && rr <= 1.0 + kLegacyRRWindow)
        {
            if (frames >= kMinTrustFrames)
                _rt_started = true;
            return nearest;
        }
    }

    ZitaPair* p = _get_or_create(use_ratio);
    if (p)
    {
        if (frames >= kMinTrustFrames)
            _rt_started = true;
        return p;
    }

    return nearest;   // may be NULL if nothing could ever be created
}
#endif


Resample::Resample(int type) :
    srcinfor(),
    srcinfol(),
    errorl(),
    errorr(),
#ifdef ZITA_SUPPORT
    _z_hlen(zita_hlen_from_type(type)),
    _std_ratios(_build_std_ratios()),
    _pairs(),
    _cur(NULL),
    _rt_started(false),
    _prepared(false),
    _pool_mtx()
#else
    statel(NULL),
    stater(NULL)
#endif
{
#ifdef ZITA_SUPPORT
    // No setup() here: callers create pairs with prepare_ratio()
    // (non-RT) right after construction. See prepare_ratio().
#else
    statel = src_new(type, 1, &errorl);
    stater = src_new(type, 1, &errorr);
#endif
}

Resample::~Resample()
{
#ifdef ZITA_SUPPORT
    std::lock_guard<std::mutex> g(_pool_mtx);
    for (size_t i = 0; i < _pairs.size(); ++i)
    {
        if (_pairs[i])
        {
            _pairs[i]->l.clear();
            _pairs[i]->r.clear();
            delete _pairs[i];
        }
    }
    _pairs.clear();
    _cur = NULL;
#else
    if(statel)
    {
        src_delete(statel);
    }
    
    if(stater)
    {
        src_delete(stater);
    }
#endif
}

void
Resample::cleanup()
{
#ifdef ZITA_SUPPORT
    if (_cur)
        _reset_pair(_cur);
#else
    if(statel)
    {
        src_reset(statel);
    }
    
    if(stater)
    {
        src_reset(stater);
    }
#endif
}

bool
Resample::prepare_ratio(double ratio)
{
#ifdef ZITA_SUPPORT
    // NON-RT. Must be called before the audio thread starts using this
    // object (out()/mono_out() read _pairs without locking).
    if (!std::isfinite(ratio) || ratio <= 0.0)
        return false;

    // Snap float-computed ratios (e.g. 44100.0f/48000.0f) to the exact one.
    const double r = _snap_to_std_ratio(ratio, 0);

    std::lock_guard<std::mutex> g(_pool_mtx);

    // Create directly: this is non-RT, so it is allowed even if the
    // legacy _rt_started latch is already set.
    ZitaPair* p = _find_existing(r, kHardEps);
    if (!p)
        p = _create_pair_locked(r);
    if (!p)
        return false;

    _prepared = true;

    if (!_cur)
    {
        _cur = p;
        _reset_pair(_cur);
    }
    return true;
#else
    (void)ratio;
    return true;
#endif
}

void
Resample::out(float *inl, float *inr, float *outl, float *outr, int frames, double ratio)
{
#ifdef ZITA_SUPPORT
    if (frames <= 0)
        return;

    // Keep existing behavior: compute requested output frames from passed ratio.
    long int o_frames = lrint((double) frames * ratio);

    // Fill SRC_DATA for compatibility/diagnostics.
    srcinfol.data_in = inl;
    srcinfol.input_frames = frames;
    srcinfol.data_out = outl;
    srcinfol.output_frames = o_frames;
    srcinfol.src_ratio = ratio;
    srcinfol.end_of_input = 0;
    srcinfol.input_frames_used = 0;
    srcinfol.output_frames_gen = 0;

    srcinfor.data_in = inr;
    srcinfor.input_frames = frames;
    srcinfor.data_out = outr;
    srcinfor.output_frames = o_frames;
    srcinfor.src_ratio = ratio;
    srcinfor.end_of_input = 0;
    srcinfor.input_frames_used = 0;
    srcinfor.output_frames_gen = 0;

    // Caller's quantized period can be 0 for tiny blocks with heavy
    // downsampling; there is nothing to produce.
    if (o_frames <= 0)
        return;

    // The exact buffer-consistent ratio for this block. It varies slightly
    // with block size, so the pair's ratio is trimmed with set_rratio()
    // below instead of requiring a separate pair per block size.
    const double use_ratio = (double)o_frames / (double)frames;

    ZitaPair* p = _acquire_pair(use_ratio, frames);

    if (!p)
    {
        errorl = -1;
        errorr = -1;
        // Don't leave stale data in the caller's buffers.
        memset(outl, 0, (size_t)o_frames * sizeof(float));
        memset(outr, 0, (size_t)o_frames * sizeof(float));

#if RESAMPLE_ZITA_DEBUG
        fprintf(stderr,
                "Resample(ZITA): no resampler: in_ratio=%.15g use=%.15g "
                "(frames=%d o_frames=%ld prepared=%d rt_started=%d)\n",
                ratio, use_ratio, frames, (long)o_frames,
                _prepared ? 1 : 0, _rt_started ? 1 : 0);
        assert(!"Resample(ZITA): no resampler pair (setup() failed for this ratio?)");
#endif
        return;
    }

    if (_cur != p)
    {
        _cur = p;
        _reset_pair(_cur);
    }

    // Trim the pair to exactly o_frames/frames for this block. RT-safe.
    // Only very short blocks can fall outside the allowed range; those get
    // clamped and may leave a few samples zero-filled below.
    const double rr = clamp_rratio(use_ratio / _cur->ratio);
    _cur->l.set_rratio(rr);
    _cur->r.set_rratio(rr);

    // Left
    _cur->l.inp_data  = inl;
    _cur->l.inp_count = (unsigned int)frames;
    _cur->l.out_data  = outl;
    _cur->l.out_count = (unsigned int)o_frames;
    errorl = _cur->l.process();
    const long l_gen = o_frames - (long)_cur->l.out_count;

    // Right
    _cur->r.inp_data  = inr;
    _cur->r.inp_count = (unsigned int)frames;
    _cur->r.out_data  = outr;
    _cur->r.out_count = (unsigned int)o_frames;
    errorr = _cur->r.process();
    const long r_gen = o_frames - (long)_cur->r.out_count;

    srcinfol.input_frames_used  = frames - (long)_cur->l.inp_count;
    srcinfol.output_frames_gen  = l_gen;
    srcinfor.input_frames_used  = frames - (long)_cur->r.inp_count;
    srcinfor.output_frames_gen  = r_gen;

    // zita can legitimately generate fewer than requested frames at startup.
    // Your callers usually assume the full buffer is valid; zero-fill remainder to avoid garbage/static.
    if (l_gen < o_frames && l_gen >= 0)
        memset(outl + l_gen, 0, (size_t)(o_frames - l_gen) * sizeof(float));
    if (r_gen < o_frames && r_gen >= 0)
        memset(outr + r_gen, 0, (size_t)(o_frames - r_gen) * sizeof(float));
#else
    if(!statel)
        return;
    if(!stater)
        return;
    
    long int o_frames = lrint((double) frames * ratio);
    srcinfol.data_in = inl;
    srcinfol.input_frames = frames;
    srcinfol.data_out = outl;
    srcinfol.output_frames = o_frames;
    srcinfol.src_ratio = ratio;
    srcinfol.end_of_input = 0;

    srcinfor.data_in = inr;
    srcinfor.input_frames = frames;
    srcinfor.data_out = outr;
    srcinfor.output_frames = o_frames;
    srcinfor.src_ratio = ratio;
    srcinfor.end_of_input = 0;

    errorl = src_process(statel, &srcinfol);
    errorr = src_process(stater, &srcinfor);
#endif
}

void
Resample::mono_out(float *inl, float *outl, int frames, double ratio, int o_frames)
{
#ifdef ZITA_SUPPORT
    if (frames <= 0 || o_frames <= 0)
        return;

    srcinfol.data_in = inl;
    srcinfol.input_frames = frames;
    srcinfol.data_out = outl;
    srcinfol.output_frames = o_frames;
    srcinfol.src_ratio = ratio;
    srcinfol.end_of_input = 0;
    srcinfol.input_frames_used = 0;
    srcinfol.output_frames_gen = 0;

    // For mono_out, o_frames is explicit; use the exact buffer-consistent ratio.
    const double use_ratio = (double)o_frames / (double)frames;

    ZitaPair* p = _acquire_pair(use_ratio, frames);

    if (!p)
    {
        errorl = -1;
        memset(outl, 0, (size_t)o_frames * sizeof(float));

#if RESAMPLE_ZITA_DEBUG
        fprintf(stderr,
                "Resample(ZITA): mono: no resampler: in_ratio=%.15g use=%.15g "
                "(frames=%d o_frames=%d prepared=%d rt_started=%d)\n",
                ratio, use_ratio, frames, o_frames,
                _prepared ? 1 : 0, _rt_started ? 1 : 0);
        assert(!"Resample(ZITA): mono: no resampler pair (setup() failed for this ratio?)");
#endif
        return;
    }

    if (_cur != p)
    {
        _cur = p;
        _reset_pair(_cur);
    }

    const double rr = clamp_rratio(use_ratio / _cur->ratio);
    _cur->l.set_rratio(rr);

    _cur->l.inp_data  = inl;
    _cur->l.inp_count = (unsigned int)frames;
    _cur->l.out_data  = outl;
    _cur->l.out_count = (unsigned int)o_frames;
    errorl = _cur->l.process();
    const long gen = o_frames - (long)_cur->l.out_count;

    srcinfol.input_frames_used = frames - (long)_cur->l.inp_count;
    srcinfol.output_frames_gen = gen;

    // Zero-fill remainder to avoid garbage/static if fewer frames were generated.
    if (gen < o_frames && gen >= 0)
        memset(outl + gen, 0, (size_t)(o_frames - gen) * sizeof(float));

#else
    if(!statel)
        return;
    
    srcinfol.data_in = inl;
    srcinfol.input_frames = frames;
    srcinfol.data_out = outl;
    srcinfol.output_frames = o_frames;
    srcinfol.src_ratio = ratio;
    srcinfol.end_of_input = 0;

    errorl = src_process(statel, &srcinfol);
#endif
}




