#ifndef _SoundFrames_h_
#define _SoundFrames_h_
/* SoundFrames.h
 *
 * Copyright (C) 2024-2026 David Weenink
 *
 * This code is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 3 of the License, or (at
 * your option) any later version.
 *
 * This code is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this work. If not, see <http://www.gnu.org/licenses/>.
 */

#include "Eigen.h"
#include "NUMFourier.h"
#include "Sound_extensions.h"
#include "Spectrum.h"

inline integer getSoundFrameSize_odd (double approximatePhysicalAnalysisWidth, double samplingPeriod) {
	const double halfFrameDuration = 0.5 * approximatePhysicalAnalysisWidth;
	const integer halfFrameSamples = Melder_ifloor (halfFrameDuration / samplingPeriod);
	return 2 * halfFrameSamples + 1;
}

inline integer getSoundFrameSize (double physicalAnalysisWidth, double samplingPeriod) {
	Melder_assert (physicalAnalysisWidth > 0.0);
	Melder_assert (samplingPeriod > 0.0);
	return Melder_iround (physicalAnalysisWidth / samplingPeriod);
}

inline double getPhysicalAnalysisWidth (double effectiveAnalysisWidth, kSound_windowShape windowShape) {
	const double physicalAnalysisWidth = (
		windowShape == kSound_windowShape::RECTANGULAR ||
		windowShape == kSound_windowShape::TRIANGULAR || windowShape == kSound_windowShape::HAMMING ||
		windowShape == kSound_windowShape::HANNING ? effectiveAnalysisWidth : 2.0 * effectiveAnalysisWidth
	);
	return physicalAnalysisWidth;
}

Thing_define (SoundFrames, Thing) {

	constSound inputSound;
	mutableSampled output;                  // needed for the x1, dx, nx
	double physicalAnalysisWidth;           // depends on the effectiveAnalysiswidth and the window shape
	integer soundFrameSize;                 // depends on the physicalAnalysisWidth and the samplingFrequency of the Sound
	autoSound frameAsSound;                 // the (possibly multichannel) frame
	autoVEC windowFunction;                 // the actual window used of size soundFrameSize
	autoVEC soundFrame;                     // convenience: average of the channels
	kSound_windowShape windowShape;         // Type: Rectangular, Triangular, Hamming, etc..
	bool subtractChannelMean = true;        // if true: frame mean of channel will be subtracted before windowing
	/*
		Many analyses also need the one-sided power spectrum.
		The type of spectrum is determined by the interpolationFactor:
			interpolationFactor < 0 : no spectrum needed
			interpolationFactor = 0 : DFT power spectrum
			interpolationFactor = 1 : FFT power spectrum: nfft1 = next power of 2
		Larger interpolationFactors add even more zero's:
			interpolationFactor = 2 : FFT power spectrum: nfft2 = 2 * nfft1
			interpolationFactor = 4 : FFT power spectrum: nfft3 = 4 * nfft1
	*/
	integer interpolationFactor = 1;
	integer numberOfFourierSamples;         // depends on interpolationFactor
	autoVEC fourierSamples;                 // size: numberOfFourierSamples
	autoVEC fourierSamples_channel;         // size: numberOfFourierSamples; buffer for multi-channel sounds
	autoNUMFourierTable fourierTable;       // size: numberOfFourierSamples;
	integer numberOfFrequencies;            // numberOfFourierSamples / 2 + 1;
	autoVEC onesidedPowerSpectrum;          // size: numberOfFrequencies

private:

	void initCommon (kSound_windowShape windowShape, bool subtractFrameMean, integer interpolationFactor);

	void soundFrameToPower_channelAveraged ();

public:
	/*
		In normal cases we need the sampling (x1, dx, nx) of the output Sampled:
		like for the FormantPath.
	*/
	void init_fixedSampling (constSound input, mutableSampled output, double effectiveAnalysisWidth,
		kSound_windowShape windowShape, bool subtractChannelMean, integer interpolationFactor);

	/*
		For special cases the output sampling from the input parameters,
	*/
	void init (constSound input, double timeStep, double effectiveAnalysisWidth,
		kSound_windowShape windowShape, bool subtractChannelMean, integer interpolationFactor);

	Sound getSoundFrame (integer iframe);

	VEC getMonoSoundFrame (integer iframe);

	VEC getOneSidedPowerSpectrum (integer iframe);
};

autoSoundFrames SoundFrames_create (constSound input, mutableSampled output, double effectiveAnalysisWidth,
	kSound_windowShape windowShape, bool subtractChannelMean, integer interpolationFactor);

autoSoundFrames SoundFrames_create (constSound input, double timeStep, double effectiveAnalysisWidth,
	kSound_windowShape windowShape, bool subtractChannelMean);

autoVEC windowShape_VEC (kSound_windowShape windowShape, integer size);

void windowShape_into_VEC (kSound_windowShape windowShape, VEC inout_window);

autoVEC VEC_firstSlepianWindow (integer n, double samplingFrequency, double halfBandwidth);

autoEigen getDiscreteProlateSpheroidalSequences (integer numberOfDataPoints, double normalizedSpectralWidth, integer numberOfDPSS);

#endif /* _SoundFrames_h_ */
