/* SoundFrames.cpp
 *
 * Copyright (C) 2025-2026 David Weenink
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
#include "NUMlapack.h"

Thing_implement (SoundFrames, Thing, 0);

void structSoundFrames :: init_phase1 (constSound input, double timeStep,
	double effectiveAnalysisWidth, kSound_windowShape windowShape)
{
	Melder_assert (timeStep > 0.0); // depends on the analysis!
	our timeStep = timeStep;
	our inputSound = input;
	our physicalAnalysisWidth = getPhysicalAnalysisWidth (effectiveAnalysisWidth, windowShape);
	our windowShape = windowShape;
	Sampled_shortTermAnalysis (inputSound, physicalAnalysisWidth, timeStep, & our numberOfFrames, & our firstTime);
}

void structSoundFrames :: init_phase1 (constSound input, constSampled sampled,
	double effectiveAnalysisWidth, kSound_windowShape windowShape)
{
	Melder_assert (input -> xmin == sampled -> xmin && input -> xmax == sampled -> xmax);
	our inputSound = input;
	our windowShape = windowShape;
	our physicalAnalysisWidth = getPhysicalAnalysisWidth (effectiveAnalysisWidth, windowShape);
	our timeStep = sampled -> dx;
	our firstTime = sampled -> x1;
	our numberOfFrames = sampled -> nx;
}

void structSoundFrames :: init_phase1_common (bool subtractChannelMean, integer interpolationFactor) {
	our subtractChannelMean = subtractChannelMean;
	our soundFrameSize = getSoundFrameSize (physicalAnalysisWidth, inputSound -> dx);
	our interpolationFactor = interpolationFactor;
	if (interpolationFactor < 0)
		return;
	Melder_require (interpolationFactor == 0 || interpolationFactor == 1 || interpolationFactor == 2 || interpolationFactor == 4,
		U"Interpolation factor should be one of 0, 1, 2, 4.");
	our numberOfFourierSamples = soundFrameSize;
	if (our interpolationFactor > 0) {
		our numberOfFourierSamples = Melder_iroundUpToPowerOfTwo (numberOfFourierSamples);
		our numberOfFourierSamples *= interpolationFactor;
	}
	our numberOfFrequencies = numberOfFourierSamples / 2 + 1;
		
	
}

void structSoundFrames :: init (constSound input, double timeStep, double effectiveAnalysisWidth,
 	kSound_windowShape windowShape, bool subtractChannelMean, integer interpolationFactor, bool allocate)
{
	init_phase1 (input, timeStep, effectiveAnalysisWidth, windowShape);
	init_phase1_common (subtractChannelMean, interpolationFactor);
	if (allocate)
		init_phase2 ();
}

void structSoundFrames :: init (constSound input, constSampled sampled, double effectiveAnalysisWidth,
 	kSound_windowShape windowShape, bool subtractChannelMean, integer interpolationFactor, bool allocate)
{
	init_phase1 (input, sampled, effectiveAnalysisWidth, windowShape);
	init_phase1_common (subtractChannelMean, interpolationFactor);
	if (allocate)
		init_phase2 ();
}
	
void structSoundFrames :: init_phase2 () {
	windowFunction = windowShape_VEC (windowShape, soundFrameSize);
	soundFrame = raw_VEC (soundFrameSize);
	frameAsSound = Sound_create (inputSound -> ny, 0.0, soundFrameSize * inputSound -> dx,
		soundFrameSize, inputSound -> dx, 0.5 * inputSound -> dx);
	Melder_assert (soundFrame.size == soundFrameSize);
	if (interpolationFactor < 0)
		return;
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
		/*
			if odd: the last bin is a (re, im) pair
		*/
		onesidedPowerSpectrum [numberOfFrequencies] += sqr (fourierSamples [numberOfFourierSamples]);
		if (numberOfFourierSamples % 2 == 1 && numberOfFourierSamples > 1)
			onesidedPowerSpectrum [numberOfFrequencies] += sqr (fourierSamples [numberOfFourierSamples - 1]);
	}
	const double onesidedPowerScaling = 2.0 * inputSound -> dx * inputSound -> dx; // = amplitude_scaling^2
	onesidedPowerSpectrum.get()  *=  onesidedPowerScaling / numberOfChannels; // scaling and averaging over channels
	return onesidedPowerSpectrum.get();
}

Sound structSoundFrames :: getSoundFrame (integer iframe) {
	Melder_assert (frameAsSound);
	Melder_assert (iframe >= 1 && iframe <= numberOfFrames);
	const double midTime = firstTime + (iframe - 1) * timeStep;
	integer startSample = Sampled_xToNearestIndex (inputSound, midTime -
		0.5 * (soundFrameSize - 1) * inputSound -> dx); // approximation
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

VEC structSoundFrames :: getMonoSoundFrame (integer iframe) {
	getSoundFrame (iframe);
	for (integer i = 1; i <= soundFrameSize; i ++)
		soundFrame [i] = Sampled_getValueAtSample (frameAsSound.get(), i, 0, 0); // average channels
	return soundFrame.get();
}

autoSoundFrames SoundFrames_create (constSound input, mutableSampled output, double effectiveAnalysisWidth,
	kSound_windowShape windowShape, bool subtractFrameMean, integer interpolationFactor, bool allocate)
{
	try {
		autoSoundFrames me = Thing_new (SoundFrames);
		my init (input, output, effectiveAnalysisWidth, windowShape, subtractFrameMean, 
				interpolationFactor, allocate);
		return me;
	} catch (MelderError) {
		Melder_throw (U"SoundFrames (with Sampled) could not be created.");
	}
}

autoSoundFrames SoundFrames_create (constSound input, double timeStep, double effectiveAnalysisWidth,
	kSound_windowShape windowShape, bool subtractChannelMean, integer interpolationFactor, bool allocate)
{
	try {
		autoSoundFrames me = Thing_new (SoundFrames);
		my init (input, timeStep, effectiveAnalysisWidth, windowShape,
			subtractChannelMean, interpolationFactor, allocate);
		return me;
	} catch (MelderError) {
		Melder_throw (U"SoundFrames (with timeStep) could not be created.");
	}
}

autoVEC windowShape_VEC (kSound_windowShape windowShape, integer size) {
	Melder_assert (size > 0);
	autoVEC window = raw_VEC (size);
	windowShape_into_VEC (windowShape, window.get());
	return window;
}

void windowShape_into_VEC (kSound_windowShape windowShape, VEC inout_window) {
	const integer size = inout_window.size;
	const double imid = 0.5 * (double) (size + 1);
	double edge, onebyedge, factor;
	switch (windowShape) {
		case kSound_windowShape::RECTANGULAR:
			inout_window  <<=  1.0;
			break;
		case kSound_windowShape::TRIANGULAR:	// "Bartlett"
			for (integer i = 1; i <= size; i ++) {
				const double phase = (double) (i - 0.5) / size;
				inout_window [i] = 1.0 - fabs ((2.0 * phase - 1.0));
			}
			break;
		case kSound_windowShape::PARABOLIC:		// "Welch"
			for (integer i = 1; i <= size; i ++) { 
				const double phase = (double) (i - 0.5) / size;
				inout_window [i] = 1.0 - (2.0 * phase - 1.0) * (2.0 * phase - 1.0);
			}
			break;
		case kSound_windowShape::HANNING:
			for (integer i = 1; i <= size; i ++) {
				const double phase = (double) (i - 0.5) / size;
				inout_window [i] = 0.5 * (1.0 - cos (NUM2pi * phase));
			}
			break;
		case kSound_windowShape::HAMMING:
			for (integer i = 1; i <= size; i ++) { 
				const double phase = (double) (i - 0.5) / size;
				inout_window [i] = 0.54 - 0.46 * cos (NUM2pi * phase);
			}
			break;
		case kSound_windowShape::GAUSSIAN_1:
			edge = exp (-3.0);
			onebyedge = 1.0 / (1.0 - edge);   // -0.5..+0.5
			for (integer i = 1; i <= size; i ++) {
				const double phase = ((double) i - imid) / size;
				inout_window [i] = (exp (-12.0 * phase * phase) - edge) * onebyedge;
			}
			break;
		case kSound_windowShape::GAUSSIAN_2:
			edge = exp (-12.0);
			onebyedge = 1.0 / (1.0 - edge);
			for (integer i = 1; i <= size; i ++) {
				const double phase = ((double) i - imid) / size;
				inout_window [i] = (exp (-48.0 * phase * phase) - edge) * onebyedge;
			}
			break;
		case kSound_windowShape::GAUSSIAN_3:
			edge = exp (-27.0);
			onebyedge = 1.0 / (1.0 - edge);
			for (integer i = 1; i <= size; i ++) {
				const double phase = ((double) i - imid) / size;
				inout_window [i] = (exp (-108.0 * phase * phase) - edge) * onebyedge;
			}
			break;
		case kSound_windowShape::GAUSSIAN_4:
			edge = exp (-48.0);
			onebyedge = 1.0 / (1.0 - edge);
			for (integer i = 1; i <= size; i ++) { 
				const double phase = ((double) i - imid) / size;
				inout_window [i] = (exp (-192.0 * phase * phase) - edge) * onebyedge; 
			}
			break;
		case kSound_windowShape::GAUSSIAN_5:
			edge = exp (-75.0);
			onebyedge = 1.0 / (1.0 - edge);
			for (integer i = 1; i <= size; i ++) {
				const double phase = ((double) i - imid) / size;
				inout_window [i] = (exp (-300.0 * phase * phase) - edge) * onebyedge;
			}
			break;
		case kSound_windowShape::KAISER_1:
			factor = 1.0 / NUMbessel_i0_f (NUM2pi);
			for (integer i = 1; i <= size; i ++) {
				const double phase = 2.0 * ((double) i - imid) / size;   // -1..+1
				const double root = 1.0 - phase * phase;
				inout_window [i] = ( root <= 0.0 ? 0.0 : factor * NUMbessel_i0_f (NUM2pi * sqrt (root)) );
			}
			break;
		case kSound_windowShape::KAISER_2:
			factor = 1.0 / NUMbessel_i0_f (NUM2pi * NUMpi + 0.5);
			for (integer i = 1; i <= size; i ++) {
				const double phase = 2.0 * ((double) i - imid) / size;   // -1..+1
				const double root = 1.0 - phase * phase;
				inout_window [i] = ( root <= 0.0 ? 0.0 : factor * NUMbessel_i0_f ((NUM2pi * NUMpi + 0.5) * sqrt (root)) ); 
			}
			break;
		default:
			inout_window  <<=  1.0;
	}
}
/*
	The first Slepian window (DPSS order 0) is the time-limited sequence with the most energy in the band |f| ≤ W.
	The first Slepian window of length n with half bandwidth W (cycles per sample),
	computed as the eigenvector belonging to the largest eigenvalue of the symmetric tridiagonal
	matrix T that commutes with the time-and-band-limiting operator (Slepian 1978, Percival & Walden 1993, 8.3):
		T [i] [i]     = ((n + 1 - 2 i) / 2)^2 cos (2 pi W),	i = 1 .. n
		T [i] [i + 1] = T [i + 1] [i] = i (n - i) / 2,		i = 1 .. n - 1
	The first sequence is even, h [i] = h [n + 1 - i], so we only solve for the first m = (n + 1) / 2 elements (Sanchez 1977);
	the largest eigenvalue of the folded m x m matrix belongs to the first DPSS:
		n even (m = n / 2): Te [m] [m] = T [m] [m] + T [m] [m + 1]
		n odd  (m = (n + 1) / 2, centre sample): Te [m - 1] [m] = sqrt (2) T [m - 1] [m],
			with eigenvector element z [m] = h [m] / sqrt (2)
	NUMlapack_dstevr with range "I" and il = iu = m (m > 1) does bisection (dstebz) for that single eigenvalue
	followed by inverse iteration (dstein) for its eigenvector: O(m) memory and O(m) time per iteration.
	Result is symmetric, positive and has peak 1.
 */
autoVEC VEC_firstSlepianWindow (integer numberOfSamples, double samplingFrequency, double halfBandwidth) {
	Melder_assert (numberOfSamples > 0);
	Melder_assert (halfBandwidth > 0.0 && halfBandwidth < 0.5 * samplingFrequency);
	autoVEC window = raw_VEC (numberOfSamples);
	if (numberOfSamples == 1) {
		window [1] = 1.0;
		return window;
 	}
	const double w = halfBandwidth / samplingFrequency;   // cycles per sample
	const double cos2piw = cos (2.0 * NUMpi * w);
	const bool nIsOdd = ( numberOfSamples % 2 == 1 );
	const integer m = (numberOfSamples + 1) / 2;
	autoVEC d = raw_VEC (m), e = zero_VEC (m);   // e [1 .. m - 1] is the off-diagonal, e [m] is only workspace
	for (integer i = 1; i <= m; i ++) {
		const double x = 0.5 * double (numberOfSamples + 1 - 2 * i);
		d [i] = x * x * cos2piw;
	}
	for (integer i = 1; i < m; i ++)
		e [i] = 0.5 * double (i) * double (numberOfSamples - i);
	if (nIsOdd)
		e [m - 1] *= NUMsqrt2;   // d [m] is already 0
	else
		d [m] += 0.5 * double (m) * double (numberOfSamples - m);   // + T [m] [m + 1]

	autoVEC z = raw_VEC (m), eigenvalue = raw_VEC (m);
	autoVEC work = raw_VEC (20 * m);
	autoINTVEC iwork = raw_INTVEC (10 * m), isuppz = raw_INTVEC (2 * m);
	integer numberOfEigenvaluesFound, info;
	const double abstol = 2.0 * NUMlapack_dlamch_ ("Safe minimum");   // most accurate bisection
	NUMlapack_dstevr ("V", "I", m, & d [1], & e [1], 0.0, 0.0, m, m, abstol, & numberOfEigenvaluesFound,
		& eigenvalue [1], & z [1], m, & isuppz [1], & work [1], 20 * m, & iwork [1], 10 * m, & info);
	Melder_require (info == 0 && numberOfEigenvaluesFound == 1,
		U"VEC_firstSlepianWindow: dstevr failed (info = ", info, U").");
	if (nIsOdd)
		z [m] *= NUMsqrt2;

	
	/*
		Unfold, and scale such that the peak (at the centre for the first DPSS) is +1; this also fixes the sign.
	*/
	double peak = 0.0;
	for (integer i = 1; i <= m; i ++)
		if (fabs (z [i]) > fabs (peak))
			peak = z [i];
	Melder_require (peak != 0.0,
		U"VEC_firstSlepianWindow: degenerate eigenvector.");
	for (integer i = 1; i <= m; i ++)
		window [i] = window [numberOfSamples + 1 - i] = z [i] / peak;
	return window;
}

/*
	The first numberOfDPSS discrete prolate spheroidal sequences (Slepian tapers) of length numberOfSamples
	with half bandwidth normalizedSpectralWidth = W (cycles per sample, 0 < W < 0.5).
	Result: numberOfDPSS x numberOfSamples, row k + 1 is taper k (k = 0, 1, ...), orthonormal (sum h^2 = 1).
	Sign convention (Percival & Walden 1993, as in scipy.signal.windows.dpss):
		even tapers (k = 0, 2, ...) have a positive sum,
		odd tapers (k = 1, 3, ...), and even tapers whose sum is numerically zero, start with a positive lobe.

	The tapers are eigenvectors of the symmetric tridiagonal n x n matrix T (Slepian 1978),
	with i = 1 .. n:
		T [i] [i]     = ((n + 1 - 2 i) / 2)^2 cos (2 pi W)
		T [i] [i + 1] = i (n - i) / 2
	ordered by decreasing eigenvalue. Taper k has parity (-1)^k: even tapers satisfy h [i] = h [n + 1 - i],
	odd tapers h [i] = - h [n + 1 - i]. Following Sanchez (1977) we therefore solve two independent folded
	problems of about half the size (m = (n + 1) / 2, the centre index for odd n):
		even tapers, n even (size n/2):      d [m] += T [m] [m + 1]
		even tapers, n odd  (size (n+1)/2):  e [m - 1] *= sqrt (2), and afterwards h [m] = sqrt (2) z [m]
		odd tapers,  n even (size n/2):      d [m] -= T [m] [m + 1]
		odd tapers,  n odd  (size (n-1)/2):  h [m] = 0, just drop the centre row and column
	and interleave: taper 2j from the (j+1)-th largest even solution, taper 2j+1 from the (j+1)-th largest odd one.
	Each folded problem is solved with dstevr (bisection + inverse iteration for a subset of indices).
*/
autoEigen getDiscreteProlateSpheroidalSequences (integer numberOfSamples, double normalizedSpectralWidth, integer numberOfDPSS) {
	try {
		Melder_require (numberOfSamples >= 1,
			U"The number of data points should be at least 1.");
		Melder_require (normalizedSpectralWidth > 0.0 && normalizedSpectralWidth < 0.5,
			U"The normalized spectral width should be in the interval (0, 0.5).");
		Melder_require (numberOfDPSS >= 1 && numberOfDPSS <= numberOfSamples,
			U"The number of sequences should be between 1 and the number of data points ("
			, numberOfSamples, U").");
		const double cos2piw = cos (2.0 * NUMpi * normalizedSpectralWidth);
		const bool nIsOdd = ( numberOfSamples % 2 == 1 );
		const integer m = (numberOfSamples + 1) / 2;
		const integer numberOfEven = (numberOfDPSS + 1) / 2, numberOfOdd = numberOfDPSS / 2;
		auto diagonal = [&] (integer i) { 
			const double x = 0.5 * double (numberOfSamples + 1 - 2 * i);
			return x * x * cos2piw;
		};
		auto offDiagonal = [&] (integer i) {
			return 0.5 * double (i) * double (numberOfSamples - i);
		};   // T [i] [i + 1]

		autoEigen dpss = Eigen_create (numberOfDPSS, numberOfSamples);
		VEC eigenvalues = dpss -> eigenvalues.get();
		/*
			Even tapers.
		*/
		{
			autoVEC d = raw_VEC (m), e = zero_VEC (m);
			for (integer i = 1; i <= m; i ++)
				d [i] = diagonal (i);
			for (integer i = 1; i < m; i ++)
				e [i] = offDiagonal (i);
			if (nIsOdd) {
				if (m > 1)
					e [m - 1] *= NUMsqrt2;
			} else
				d [m] += offDiagonal (m);
			autoEigen z = Eigen_create (numberOfEven, m);
			Eigen_initFromSymmetricTridiagonal  (z.get(), d.get(), e.get(), false);
			for (integer j = 1; j <= numberOfEven; j ++) {
				VEC h = dpss -> eigenvectors.row (2 * j - 1);
				for (integer i = 1; i <= m; i ++)
					h [i] = h [numberOfSamples + 1 - i] = z -> eigenvectors [j] [i];
				if (nIsOdd)
					h [m] *= NUMsqrt2;
				eigenvalues [2 * j - 1] = z -> eigenvalues [j];
			}
		}
		/*
			Odd tapers (centre sample is zero for odd n).
		*/
		const integer mOdd = numberOfSamples / 2;
		if (numberOfOdd > 0) {
			Melder_assert (mOdd >= numberOfOdd);
			autoVEC d = raw_VEC (mOdd), e = zero_VEC (mOdd);
			for (integer i = 1; i <= mOdd; i ++)
				d [i] = diagonal (i);
			for (integer i = 1; i < mOdd; i ++)
				e [i] = offDiagonal (i);
			if (! nIsOdd)
				d [mOdd] -= offDiagonal (mOdd);
			autoEigen z = Eigen_create (numberOfOdd, mOdd);
			Eigen_initFromSymmetricTridiagonal  (z.get(), d.get(), e.get(), false);
			for (integer j = 1; j <= numberOfOdd; j ++) {
				VEC h = dpss -> eigenvectors.row (2 * j);
				for (integer i = 1; i <= mOdd; i ++) {
					h [i] = z -> eigenvectors [j] [i];
					h [numberOfSamples + 1 - i] = - z -> eigenvectors [j] [i];
				}
				// for odd numberOfSamples, h [m] stays 0 ()
				eigenvalues [2 * j] = z -> eigenvalues [j];
			}
		}
		/*
			Unit energy and sign convention.
		*/
		const double threshold = std::max (1e-7, 1.0 / numberOfSamples);   // as in Percival & Walden / scipy
		for (integer k = 1; k <= numberOfDPSS; k ++) {
			VEC h = dpss -> eigenvectors.row (k);
			h  /=  NUMnorm (h, 2.0);
			const bool isEvenTaper = ( k % 2 == 1 );   // row k is taper k - 1
			/*
				For higher even tapers (k > 2NW) the sum is numerically zero and its sign is noise;
				then we fall back on the odd-taper rule so that the result is deterministic.
			*/
			const double sum = NUMsum (h);
			bool flip = false;
			if (isEvenTaper && fabs (sum) > 1e-10 * sqrt (double (numberOfSamples)))
				flip = ( sum < 0.0 );
			else
				for (integer i = 1; i <= numberOfSamples; i ++)
					if (h [i] * h [i] > threshold) {
						flip = ( h [i] < 0.0 );
						break;
					}
			if (flip)
				h  *=  -1.0;
		}
		return dpss;
	} catch (MelderError) {
		Melder_throw (U"Cannot determine the discrete prolate spheroidal sequences.");
	}
}

/* End of file SoundFrames.cpp */
