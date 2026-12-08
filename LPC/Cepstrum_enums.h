/* Cepstrum_enums.h
 *
 * Copyright (C) 2020, 2026 David Weenink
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

enums_begin (kCepstrum_peakInterpolation, 0)
	enums_add (kCepstrum_peakInterpolation, 0, NONE, U"none")
	enums_add (kCepstrum_peakInterpolation, 1, PARABOLIC, U"parabolic")
	enums_add (kCepstrum_peakInterpolation, 2, CUBIC, U"cubic")
enums_end (kCepstrum_peakInterpolation, 2, PARABOLIC)

enums_begin (kCepstrum_trendType, 1)
	enums_add (kCepstrum_trendType, 1, LINEAR, U"Straight")
	enums_add (kCepstrum_trendType, 2, EXPONENTIAL_DECAY, U"Exponential decay")
enums_end (kCepstrum_trendType, 2, LINEAR)

/*
	Repair the CPP mess:
	"Robust" again means Theil's incomplete method, as in Praat 6.0.48 up to 6.4.38 (NUMlineFit method 2).
	"Robust slow" is the complete Theil method, as before.
	Siegel's repeated medians ("Robust" in 6.4.39 - 7.0.x) gets its own name.
*/
enums_begin (kCepstrum_trendFit, 1)
	enums_add (kCepstrum_trendFit, 1, ROBUST_THEIL_INCOMPLETE, U"Robust")
	enums_add (kCepstrum_trendFit, 2, LEAST_SQUARES, U"Least squares")
	enums_add (kCepstrum_trendFit, 3, ROBUST_THEIL_COMPLETE, U"Robust slow")
	enums_add (kCepstrum_trendFit, 4, ROBUST_SIEGEL, U"Robust (Siegel)")
enums_end (kCepstrum_trendFit, 4, ROBUST_THEIL_COMPLETE)

/*
	Algorithmic compatibility of trend fitting, peak search and smoothing.
	Set with "Set cepstral peak prominence compatibility..." (no extra form fields,
	so that the argument lists of 6.0.48 scripts stay valid).
*/
enums_begin (kCepstrum_CPPcompatibility, 1)
	enums_add (kCepstrum_CPPcompatibility, 1, CURRENT, U"current")
	enums_add (kCepstrum_CPPcompatibility, 2, PRAAT_6_0_48, U"6.0.48")
enums_end (kCepstrum_CPPcompatibility, 2, CURRENT)

/* End of file Cepstrum_enums.h */
