  // Project Zenith zaudio Web Audio backend (auto-injected via zaudio targets.wasm)
  (() => {
    let audioCtx = null;
    const tracks = [];
    const trackStates = [];
    let activeSources = [];
    let activeGains = [];
    let masterVolume = 1;
    let playStartCtxTime = 0;
    let playOffsetSec = 0;
    let totalDurationSec = 0;
    let playing = false;

    function ensureCtx() {
      if (!audioCtx) audioCtx = new (window.AudioContext || window.webkitAudioContext)({ sampleRate: 44100 });
      return audioCtx;
    }

    function applyGains() {
      const anySolo = trackStates.some((s) => s && s.solo);
      for (let i = 0; i < activeGains.length; i++) {
        if (!activeGains[i]) continue;
        const s = trackStates[i] || { muted: false, solo: false, volume: 1 };
        const audible = anySolo ? s.solo && !s.muted : !s.muted;
        activeGains[i].gain.value = audible ? s.volume * masterVolume : 0;
      }
    }

    function stopSources() {
      for (const src of activeSources) { try { src.stop(); } catch (_) {} }
      activeSources = [];
      activeGains = [];
      playing = false;
    }

    function startSources(offsetSec) {
      stopSources();
      const ctx = ensureCtx();
      if (ctx.state === 'suspended') ctx.resume();
      playOffsetSec = offsetSec;
      const startAt = ctx.currentTime + 0.02;
      playStartCtxTime = startAt;
      let primarySrc = null;
      for (let i = 0; i < tracks.length; i++) {
        if (!tracks[i]) continue;
        const src = ctx.createBufferSource();
        src.buffer = tracks[i];
        const gain = ctx.createGain();
        src.connect(gain);
        gain.connect(ctx.destination);
        src.start(startAt, offsetSec);
        activeSources[i] = src;
        activeGains[i] = gain;
        if (!primarySrc) primarySrc = src;
      }
      if (primarySrc) {
        primarySrc.onended = () => {
          if (playing && activeSources.includes(primarySrc)) {
            playing = false;
            playOffsetSec = 0;
            activeSources = [];
            activeGains = [];
          }
        };
      }
      applyGains();
      playing = true;
    }

    window.__zaudio = {
      pendingPcm: null,
      pendingFrames: 0,
      pickAndDecode(accept) {
        const input = document.createElement('input');
        input.type = 'file';
        input.accept = accept || 'audio/*';
        input.onchange = async () => {
          const file = input.files && input.files[0];
          if (!file) return;
          try {
            const ctx = ensureCtx();
            const buf = await file.arrayBuffer();
            const decoded = await ctx.decodeAudioData(buf);
            totalDurationSec = decoded.duration;
            const frames = decoded.length;
            const ch0 = decoded.getChannelData(0);
            const ch1 = decoded.numberOfChannels > 1 ? decoded.getChannelData(1) : ch0;
            const interleaved = new Float32Array(frames * 2);
            for (let i = 0; i < frames; i++) {
              interleaved[i * 2] = ch0[i];
              interleaved[i * 2 + 1] = ch1[i];
            }
            window.__zaudio.pendingPcm = interleaved;
            window.__zaudio.pendingFrames = frames;
            console.log('[zaudio] Decoded:', file.name, frames, 'frames @', decoded.sampleRate, 'Hz');
          } catch (err) {
            console.error('[zaudio] Decode error:', err);
          }
        };
        input.click();
      },
      copyDecodedPcm(dstPtr, numFloats) {
        if (!window.__zaudio.pendingPcm) return;
        const dst = new Float32Array(window.Module.HEAPF32.buffer, dstPtr, numFloats);
        dst.set(window.__zaudio.pendingPcm.subarray(0, numFloats));
        window.__zaudio.pendingPcm = null;
        window.__zaudio.pendingFrames = 0;
      },
      loadTrack(idx, ptr, numFrames, sr) {
        const ctx = ensureCtx();
        const audioBuf = ctx.createBuffer(2, numFrames, sr || 44100);
        const f32 = new Float32Array(window.Module.HEAPF32.buffer, ptr, numFrames * 2);
        const ch0 = audioBuf.getChannelData(0);
        const ch1 = audioBuf.getChannelData(1);
        for (let i = 0; i < numFrames; i++) {
          ch0[i] = f32[i * 2];
          ch1[i] = f32[i * 2 + 1];
        }
        tracks[idx] = audioBuf;
        if (!trackStates[idx]) trackStates[idx] = { muted: false, solo: false, volume: 1 };
        totalDurationSec = numFrames / (sr || 44100);
      },
      setPlaying(on) {
        if (on) startSources(playOffsetSec);
        else {
          if (playing && audioCtx) playOffsetSec += audioCtx.currentTime - playStartCtxTime;
          stopSources();
        }
      },
      seek(sec) {
        playOffsetSec = Math.max(0, sec);
        if (playing) startSources(playOffsetSec);
      },
      setTrack(idx, muted, solo, volPct) {
        trackStates[idx] = { muted, solo, volume: volPct / 100 };
        applyGains();
      },
      setMasterVolume(volPct) {
        masterVolume = volPct / 100;
        applyGains();
      },
      currentTime() {
        if (!playing || !audioCtx) return playOffsetSec;
        return Math.min(totalDurationSec || 1, playOffsetSec + (audioCtx.currentTime - playStartCtxTime));
      },
      isPlaying() { return playing; },
      getMasterVolume() { return Math.round(masterVolume * 100); },
      getTrackVolume(idx) { return trackStates[idx] ? Math.round(trackStates[idx].volume * 100) : 100; },
      getTrackMuted(idx) { return (trackStates[idx] && trackStates[idx].muted) ? 1 : 0; },
      getTrackSolo(idx) { return (trackStates[idx] && trackStates[idx].solo) ? 1 : 0; },
    };
  })();
