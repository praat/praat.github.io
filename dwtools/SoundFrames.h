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
		windowShape == kSound_windowShape::RECTANGULAR ||windowShape == kSound_windowShape::PARABOLIC ||
		windowShape == kSound_windowShape::TRIANGULAR || windowShape == kSound_windowShape::HAMMING ||
		windowShape == kSound_windowShape::HANNING ? effectiveAnalysisWidth : 2.0 * effectiveAnalysisWidth
	);
	return physicalAnalysisWidth;
}

/*
	This class hopefully covers all Sound_to_<someSampled> cases.
	A general analysis goes like this:
	1. We preprocess the Sound (e.g. downsampling, pre-emphasis, remove
		DC components etc.) Most of the time this results in a new
		preprocessed Sound 'sound'.
	2. We have to determine the parameters of the new <outputSampled> nx, dx and x1
		from the Sound 'sound' and the input analysis specification parameters.
	3. Create the <outputSampled> and fully initialise it (because
		we don't want to allocate memory during the multi-threaded analysis).
	4. In Sound_into_<someSampled> (constSound me, mutableSampled thee, ...)
		the multi-threaded analysis is run.
		
	A SoundFrames object can exist in two varieties/phases. 
	In the first phase no memory is allocated but only the parameters that are necessary
	to create and fully initialise the <outputSampled> are computed. This initialisation
	should only be used outside the multi-thread loop. 
	A partially initialised SoundFrames object like this can be created as:
		autoSoundFrames sf = SoundFrames_create (sound, timeStep, effectiveAnalysisWidth,
			windowShape, subtractChannelMean, interpolationFactor, false);
	All analysis need at least specify timeStep, effectiveAnalysisWidth and windowShape
	in one way or another.
	
	The second variety can be used in the actual multi-threaded analysis loop (when the 
	Sampled 'output' has already been created).
	In each thread a new SoundFrames object needs to be created that takes care of 
	accessing the right sound analysis frame(s).
		SoundFrames df = SoundFramesSoundFrames_create (sound, output, effectiveAnalysisWidth,
			windowShape, subtractChannelMean, interpolationFactor, true);
	The difference with the previous call is that the timing parameters nx, dx and x1
	don't need to be calculated again but cab ne read off from the Sampled 'output' and 
	now all the necessary memory will be be allocated.
	Inside each thread sf->getSoundFrame (iframe) provides the new analysis frame.
	
	Basically the user only needs to write a single function that converts a 
	sound frame into some type of Sampled frame.
	
	Some examples can be found in Sound_and_LPC.cpp and Sound_to_PowerCepstrogram.
*/

Thing_define (SoundFrames, Thing) {

	constSound inputSound;
	double timeStep;						// time between output frames
	double firstTime;						// centre of the first output frame
	integer numberOfFrames;					// for range checking: number of output frames
	double physicalAnalysisWidth;           // depends on the effectiveAnalysiswidth and the window shape
	integer soundFrameSize;                 // depends on physicalAnalysisWidth and samplingFrequency of the Sound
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
	integer interpolationFactor = 1;		// standard FFT, next power of 2
	integer numberOfFourierSamples;         // depends on interpolationFactor
	autoVEC fourierSamples;                 // size: numberOfFourierSamples
	autoVEC fourierSamples_channel;         // size: numberOfFourierSamples; buffer for multi-channel sounds
	autoNUMFourierTable fourierTable;       // size: numberOfFourierSamples;
	integer numberOfFrequencies;            // numberOfFourierSamples / 2 + 1;
	autoVEC onesidedPowerSpectrum;          // size: numberOfFrequencies

private:
	/*
		Initialisation can be done in two phases
		1. Calculate the needed memory
		2. Allocate the memory.
	*/
	void init_phase1 (constSound input, double timeStep,
		double effectiveAnalysisWidth, kSound_windowShape windowShape);
	void init_phase1 (constSound input, constSampled sampled,
		double effectiveAnalysisWidth, kSound_windowShape windowShape);
	void init_phase1_common (bool subtractChannelMean, integer interpolationFactor);

	void init_phase2 ();

	void soundFrameToPower_channelAveraged ();

public:
	/*
		windowShape, physicalAnalysisWidth & timeStep, firstTime, numberOfFrames
		and all sizes of data that has to be allocated.
	*/

	void init (constSound input, double timeStep, double effectiveAnalysisWidth,
 	kSound_windowShape windowShape, bool subtractChannelMean, integer interpolationFactor, bool allocate);
	void init (constSound input, constSampled, double effectiveAnalysisWidth,
 	kSound_windowShape windowShape, bool subtractChannelMean, integer interpolationFactor, bool allocate);
	/*
		Copy the sampling (timeStep, firstTime, numberOfFrames) from the output Sampled:
		Needed: e.g. FormantPath.
	*/

	Sound getSoundFrame (integer iframe);

	VEC getMonoSoundFrame (integer iframe);

	VEC getOneSidedPowerSpectrum (integer iframe);
};

autoSoundFrames SoundFrames_create (constSound input, mutableSampled output, double effectiveAnalysisWidth,
	kSound_windowShape windowShape, bool subtractChannelMean, integer interpolationFactor, bool allocate);

autoSoundFrames SoundFrames_create (constSound input, double timeStep, double effectiveAnalysisWidth,
	kSound_windowShape windowShape, bool subtractChannelMean, integer interpolationFactor, bool allocate);

autoVEC windowShape_VEC (kSound_windowShape windowShape, integer size);

void windowShape_into_VEC (kSound_windowShape windowShape, VEC inout_window);

autoVEC VEC_firstSlepianWindow (integer n, double samplingFrequency, double halfBandwidth);

autoEigen getDiscreteProlateSpheroidalSequences (integer numberOfDataPoints, double normalizedSpectralWidth, integer numberOfDPSS);

#endif /* _SoundFrames_h_ */
