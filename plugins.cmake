# One line per standalone meter plugin:
#   terameters_add_plugin(<Target> "<Product Name>" <4-char unique code> <meter id>)
# Codes must be unique and contain at least one uppercase letter.
terameters_add_plugin(TmScope       "TM Scope"       Tm01 scope)
terameters_add_plugin(TmSpectrum    "TM Spectrum"    Tm02 spectrum)
terameters_add_plugin(TmWaveform    "TM Waveform"    Tm03 waveform)
terameters_add_plugin(TmLoudness    "TM Loudness"    Tm04 loudness)
terameters_add_plugin(TmStereo      "TM Stereo"      Tm05 stereo)
terameters_add_plugin(TmSpectrogram "TM Spectrogram" Tm06 spectrogram)
