/* SoundFrames.cpp
 *
 * Copyright (C) 2025 David Weenink
 *
 * This code is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or (at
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

#include "SoundFrames.h"

Thing_implement (SoundFrames, Thing, 0);

void structSoundFrames :: init (constSound input, double timeStep, double effectiveAnalysisWidth,
	kSound_windowShape windowShape, bool subtractChannelMean, integer interpolationFactor)
{
	our inputSound = input;
	our physicalAnalysisWidth = getPhysicalAnalysisWidth (effectiveAnalysisWidth, windowShape);
	Melder_assert (timeStep > 0.0); // depends on the analysis!
	output -> dx = timeStep;
	Sampled_shortTermAnalysis (inputSound, physicalAnalysisWidth, output -> dx, & output -> nx, & output -> x1);
	initCommon (windowShape, subtractChannelMean, interpolationFactor);
}
	
void structSoundFrames :: init_fixedSampling (constSound input, mutableSampled output, double effectiveAnalysisWidth,
	kSound_windowShape windowShape, bool subtractChannelMean, integer interpolationFactor)
{
	Melder_assert (input -> xmin == output -> xmin && input -> xmax == output -> xmax);
	our inputSound = input;
	our output = output;
	our physicalAnalysisWidth = getPhysicalAnalysisWidth (effectiveAnalysisWidth, windowShape);	
	initCommon (windowShape, subtractChannelMean, interpolationFactor);
}

void structSoundFrames :: initCommon (kSound_windowShape windowShape, bool subtractChannelMean, integer interpolationFactor)
{
	our windowShape = windowShape;
	our subtractChannelMean = subtractChannelMean;
	soundFrameSize = getSoundFrameSize (physicalAnalysisWidth, inputSound -> dx);
	windowFunction = raw_VEC (soundFrameSize);   // TODO: move out of thread repetition
	soundFrame = raw_VEC (soundFrameSize);
	windowShape_into_VEC (windowShape, windowFunction.get());
	frameAsSound = Sound_create (inputSound -> ny, 0.0, soundFrameSize * inputSound -> dx, soundFrameSize,
		inputSound -> dx, 0.5 * inputSound -> dx);
	Melder_assert (soundFrame.size == soundFrameSize);

	if (interpolationFactor < 0)
		return;
	Melder_require (interpolationFactor == 0 || interpolationFactor == 1 || interpolationFactor == 2 || interpolationFactor == 4,
		U"Interpolation factor should be one of 0, 1, 2, 4.");
	our numberOfFourierSamples = our frameAsSound -> nx;
	if (our interpolationFactor > 0) {
		our numberOfFourierSamples = Melder_iroundUpToPowerOfTwo (numberOfFourierSamples);
		our numberOfFourierSamples *= interpolationFactor;
	}
	our numberOfFrequencies = numberOfFourierSamples / 2 + 1;
	our fourierSamples = raw_VEC (numberOfFourierSamples);
	our fourierSamples_channel = raw_VEC (numberOfFourierSamples);
	our onesidedPowerSpectrum = raw_VEC (numberOfFrequencies);
	our fourierTable = NUMFourierTable_create (our numberOfFourierSamples);
}

VEC structSoundFrames :: getOneSidedPowerSpectrum (integer iframe) {
	Melder_assert (interpolationFactor >= 0);
	Sound sound = getSoundFrame (iframe);
	const integer numberOfChannels = sound -> ny;
	onesidedPowerSpectrum.get()  <<=  0.0;
	/*
		Get average power spectrum of channel(s)
		Let X(f) be the Fourier Transform, defined on the domain [-F,+F], of the real signal x(t).
		The power spectrum is defined as the Fourier transform of the autocorrelation of x(t) which
		equals |X(f)|^2
		The one-sided power spectrum is then P(f)= |X(f)|^2+|X(-f)|^2 = 2|X(f)|^2 for 0 <= f <= F
		The bin width of the first and last frequency in the onesidedPowerSpectrum is half the bin width at the other frequencies
		Do scaling and averaging together
	*/
	for (integer ichannel = 1; ichannel <= numberOfChannels; ichannel ++) {
		fourierSamples.part (1, soundFrameSize)  <<=  sound -> z.row (ichannel);
		fourierSamples.part (soundFrameSize + 1, numberOfFourierSamples)  <<=  0.0;
		NUMfft_forward (fourierTable.get(), fourierSamples.get());
		onesidedPowerSpectrum [1] += fourierSamples [1] * fourierSamples [1];
		for (integer i = 2; i < numberOfFrequencies; i ++) {
			double re = fourierSamples [2 * i - 2], im = fourierSamples [2 * i - 1];
			onesidedPowerSpectrum [i] += re * re + im * im;
		}
		onesidedPowerSpectrum [numberOfFrequencies] += fourierSamples [numberOfFourierSamples] * fourierSamples [numberOfFourierSamples];
	}
	const double onesidedPowerScaling = 2.0 * inputSound -> dx * inputSound -> dx; // = amplitude_scaling^2
	onesidedPowerSpectrum.get()  *=  onesidedPowerScaling / numberOfChannels; // scaling and averaging over channels
	return onesidedPowerSpectrum.get();
}

Sound structSoundFrames :: getSoundFrame (integer iframe) {
	const double midTime = Sampled_indexToX (output, iframe);
	integer startSample = Sampled_xToNearestIndex (inputSound, midTime - 0.5 * physicalAnalysisWidth); // approximation
	const integer numberOfChannels = inputSound -> ny;
	for (integer ichannel = 1; ichannel <= numberOfChannels; ichannel ++) {
		VEC soundChannel = inputSound -> z.row (ichannel), soundFrameChannel = frameAsSound -> z.row (ichannel);
		integer currentSample = startSample;
		for (integer i = 1; i <= soundFrame.size; i ++, currentSample ++)
			soundFrameChannel [i] = (( currentSample > 0 && currentSample <= inputSound -> nx) ? soundChannel [currentSample] : 0.0 );

		if (subtractChannelMean)
			centre_VEC_inout (soundFrameChannel, nullptr);

		soundFrameChannel  *=  windowFunction.get();
	}

	return frameAsSound.get();
}

VEC structSoundFrames :: getMonoFrame (integer iframe) {
	getSoundFrame (iframe);
	for (integer i = 1; i <= soundFrameSize; i ++)
		soundFrame [i] = Sampled_getValueAtSample (frameAsSound.get(), i, 0, 0); // average channels
	return soundFrame.get();
}

autoSoundFrames SoundFrames_create (constSound input, mutableSampled output, double effectiveAnalysisWidth,
	kSound_windowShape windowShape, bool subtractFrameMean, integer interpolationFactor)
{
	try {
		autoSoundFrames me = Thing_new (SoundFrames);
		my init_fixedSampling (input, output, effectiveAnalysisWidth, windowShape, subtractFrameMean, interpolationFactor);
		return me;
	} catch (MelderError) {
		Melder_throw (U"SoundFrames (with Sampled) could not be created.");
	}
}

autoSoundFrames SoundFrames_create (constSound input, double effectiveAnalysisWidth,
	double timeStep, kSound_windowShape windowShape,
	bool subtractFrameChannelMean)
{
	try {
		autoSoundFrames me = Thing_new (SoundFrames);
		my init (input, effectiveAnalysisWidth, timeStep, windowShape, subtractFrameChannelMean, -1);
		return me;
	} catch (MelderError) {
		Melder_throw (U"SoundFrames could not be created.");
	}
}

/* End of file SoundFrames.cpp */
