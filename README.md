# zaudio

Cross-platform audio decoding, multi-track synced playback/mixing, and stereo waveform DSP helpers for **Z** (`macos`, `linux`, `windows`, `android`, `wasm`).

On WASM, `zaudio` uses the Web Audio API via [`native/wasm/zaudio_init.js`](native/wasm/zaudio_init.js) paired with C DSP kernels in [`native/wasm/zaudio_wasm.c`](native/wasm/zaudio_wasm.c).

## Exports (`package zaudio`)

- **`AudioDecoder`** (`src/Audio.z`)
  - `pickAndDecode(accept)` — Prompt for an audio file and decode asynchronously
  - `pollDecodedFrames()` — Poll decoded frame count when ready
  - `takeDecodedPcm(numFrames)` — Copy interleaved stereo `Float32Buffer` PCM
  - `encodeWav16(stereoSamples, sampleRate)` — Encode stereo float PCM to 16-bit WAV via `zfft.encodeWavPcm16`
- **`AudioMixer`** (`src/Audio.z`)
  - `loadTrack(trackIdx, stereoPcm, sampleRate)`, `play()`, `pause()`, `seek(seconds)`
  - `setTrack(trackIdx, muted, solo, volumePct)`, `setMasterVolume(volumePct)`
  - `currentTimeSec()`, `isPlaying()`, `masterVolume()`, `trackVolume(idx)`, `trackMuted(idx)`, `trackSolo(idx)`
- **`Waveform`** (`src/Audio.z`)
  - `computePeaks(stereoPcm, numBars)` — Pure-Z normalized peak amplitudes in `[0, 1]`
  - `overlapAddStereo(...)`, `normalizeStereo(...)`, `copyInPlace(dst, src)`, `deinterleaveStereo(...)` — Native-backed stereo buffer DSP helpers

## Dependencies

- `std` (`../zstd`)
- `zfft` (`../zfft`)

## Commands

```bash
z check z-package.json
```

## Installation

```bash
z add zenith:zaudio
```
