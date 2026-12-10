// DEAD AIR — Procedural Web Audio API Sound Engine (Milestone M5 / M8).
//
// 100% local procedural Web Audio synthesis — zero remote audio files or CDNs.
// Provides:
//   * Subtle ~32ms electronic dialogue blips per revealed ~4-word chunk
//   * Quiet two-step evidence discovery chime
//   * Soft analog radio-static sweep on scene transitions
//   * Continuous, non-intrusive procedural ambience per location / screen
//   * Ending audio stings (warm resolution vs. fading dead-air static)
//   * Independent Global Mute, Master Volume, Dialogue Volume, & Ambient Volume
//
// Initializes and starts AudioContext strictly inside user gestures so
// browser autoplay rules are always respected cleanly.

const MIN_BLIP_GAP_MS = 50;

// Subtle procedural ambience profiles (always low-volume so dialogue leads).
const AMBIENCE_PROFILES = Object.freeze({
    menu: { noiseCutoff: 420, noiseGain: 0.016, droneHz: 58, droneGain: 0.014, harmonicHz: 116 },
    bg_station_exterior: {
        noiseCutoff: 920,
        noiseGain: 0.024,
        droneHz: 52,
        droneGain: 0.008,
        harmonicHz: 104,
    },
    bg_broadcasting_studio: {
        noiseCutoff: 340,
        noiseGain: 0.012,
        droneHz: 60,
        droneGain: 0.016,
        harmonicHz: 120,
    },
    bg_audio_archive: {
        noiseCutoff: 640,
        noiseGain: 0.015,
        droneHz: 68,
        droneGain: 0.012,
        harmonicHz: 136,
    },
    bg_basement: {
        noiseCutoff: 240,
        noiseGain: 0.018,
        droneHz: 46,
        droneGain: 0.022,
        harmonicHz: 92,
    },
    bg_records_office: {
        noiseCutoff: 520,
        noiseGain: 0.013,
        droneHz: 55,
        droneGain: 0.01,
        harmonicHz: 110,
    },
    accusation: {
        noiseCutoff: 300,
        noiseGain: 0.016,
        droneHz: 49,
        droneGain: 0.024,
        harmonicHz: 73.5,
    },
    ending_solved: {
        noiseCutoff: 360,
        noiseGain: 0.009,
        droneHz: 110,
        droneGain: 0.014,
        harmonicHz: 165,
    },
    ending_failed: {
        noiseCutoff: 780,
        noiseGain: 0.022,
        droneHz: 44,
        droneGain: 0.012,
        harmonicHz: 66,
    },
});

export class AudioController {
    constructor(settingsManager) {
        this.settings = settingsManager;
        this.context = null;
        this.lastBlipAt = 0;

        this.ambientKey = "";
        this.ambientNodes = null;
        this.noiseBuffer = null;

        // Atmospheric rain synthesis (active during opening narrator exterior scene).
        this.rainNodes = null;
        this.rainDropTimer = null;
        this.rainWanted = false;

        // Melancholic minor-key noir music (active during correct-culprit ending & credits).
        this.sadMusicWanted = false;
        this.sadMusicTimer = null;
        this.sadMusicStep = 0;
        this.sadMusicMasterGain = null;
    }

    isSupported() {
        return (
            typeof window !== "undefined" &&
            (typeof window.AudioContext === "function" ||
                typeof window.webkitAudioContext === "function")
        );
    }

    getEffectiveDialogueGain() {
        const prefs = this.settings.getAll();
        if (!prefs.soundEnabled) {
            return 0;
        }
        const master = prefs.masterVolume ?? 1.0;
        const dialogue = prefs.dialogueVolume ?? prefs.volume ?? 0.65;
        return Math.max(0, Math.min(1, master * dialogue));
    }

    getEffectiveAmbientGain() {
        const prefs = this.settings.getAll();
        if (!prefs.soundEnabled) {
            return 0;
        }
        const master = prefs.masterVolume ?? 1.0;
        const ambient = prefs.ambientVolume ?? 0.4;
        return Math.max(0, Math.min(1, master * ambient));
    }

    // Must be called inside a user click or keypress handler.
    // Never blocks gameplay if Chrome autoplay policy or missing audio device
    // keeps AudioContext.resume() suspended/pending.
    async unlock() {
        if (!this.isSupported()) {
            return false;
        }
        try {
            if (!this.context) {
                const AudioCtx = window.AudioContext || window.webkitAudioContext;
                this.context = new AudioCtx();
            }
            if (this.context.state === "suspended") {
                await Promise.race([
                    this.context.resume().catch(() => {}),
                    new Promise((resolve) => setTimeout(resolve, 120)),
                ]);
            }
            const running = this.context.state === "running";
            if (running && this.ambientKey && !this.ambientNodes) {
                this.startAmbienceGraph(this.ambientKey);
            } else if (running) {
                this.syncVolume();
            }
            if (running && this.rainWanted && !this.rainNodes) {
                this.startRainGraph();
            }
            if (running && this.sadMusicWanted && this.sadMusicTimer === null) {
                this.beginSadMusicLoop();
            }
            return running;
        } catch {
            return false;
        }
    }

    getNoiseBuffer() {
        if (this.noiseBuffer || !this.context) {
            return this.noiseBuffer;
        }
        try {
            const sampleRate = this.context.sampleRate || 44100;
            const length = sampleRate * 2; // 2-second seamless noise buffer
            const buffer = this.context.createBuffer(1, length, sampleRate);
            const data = buffer.getChannelData(0);
            // Soft pink-tinted noise (less harsh than raw white noise).
            let b0 = 0;
            let b1 = 0;
            let b2 = 0;
            for (let i = 0; i < length; i += 1) {
                const white = Math.random() * 2 - 1;
                b0 = 0.997 * b0 + white * 0.029;
                b1 = 0.985 * b1 + white * 0.032;
                b2 = 0.95 * b2 + white * 0.048;
                data[i] = Math.max(-1, Math.min(1, (b0 + b1 + b2 + white * 0.06) * 1.4));
            }
            this.noiseBuffer = buffer;
        } catch {
            this.noiseBuffer = null;
        }
        return this.noiseBuffer;
    }

    // Switches procedural background ambience cleanly when changing screen/location.
    setAmbience(contextKey) {
        const key = Object.prototype.hasOwnProperty.call(AMBIENCE_PROFILES, contextKey)
            ? contextKey
            : "bg_broadcasting_studio";

        const shouldRain = key === "bg_station_exterior";
        this.setRainActive(shouldRain);

        if (this.ambientKey === key && this.ambientNodes) {
            this.syncVolume();
            return;
        }
        this.ambientKey = key;

        if (!this.context || this.context.state !== "running") {
            return;
        }

        if (!this.ambientNodes) {
            this.startAmbienceGraph(key);
            return;
        }

        // Smoothly morph existing ambience graph to the new location profile.
        try {
            const profile = AMBIENCE_PROFILES[key];
            const now = this.context.currentTime;
            const ramp = 0.65;
            const level = this.getEffectiveAmbientGain();

            this.ambientNodes.noiseFilter.frequency.cancelScheduledValues(now);
            this.ambientNodes.noiseFilter.frequency.setTargetAtTime(profile.noiseCutoff, now, 0.25);

            this.ambientNodes.noiseGain.gain.cancelScheduledValues(now);
            this.ambientNodes.noiseGain.gain.linearRampToValueAtTime(
                profile.noiseGain * level,
                now + ramp
            );

            this.ambientNodes.droneOsc.frequency.cancelScheduledValues(now);
            this.ambientNodes.droneOsc.frequency.setTargetAtTime(profile.droneHz, now, 0.25);

            this.ambientNodes.harmonicOsc.frequency.cancelScheduledValues(now);
            this.ambientNodes.harmonicOsc.frequency.setTargetAtTime(profile.harmonicHz, now, 0.25);

            this.ambientNodes.droneGain.gain.cancelScheduledValues(now);
            this.ambientNodes.droneGain.gain.linearRampToValueAtTime(
                profile.droneGain * level,
                now + ramp
            );
        } catch {
            // Keep gameplay unaffected if Web Audio scheduling fails.
        }
    }

    startAmbienceGraph(key) {
        if (!this.context || this.context.state !== "running") {
            return;
        }
        const profile = AMBIENCE_PROFILES[key] || AMBIENCE_PROFILES.menu;
        const buffer = this.getNoiseBuffer();
        if (!buffer) {
            return;
        }

        try {
            const now = this.context.currentTime;
            const level = this.getEffectiveAmbientGain();

            const noiseSrc = this.context.createBufferSource();
            noiseSrc.buffer = buffer;
            noiseSrc.loop = true;

            const noiseFilter = this.context.createBiquadFilter();
            noiseFilter.type = "lowpass";
            noiseFilter.frequency.setValueAtTime(profile.noiseCutoff, now);

            const noiseGain = this.context.createGain();
            noiseGain.gain.setValueAtTime(0.0001, now);
            noiseGain.gain.linearRampToValueAtTime(profile.noiseGain * level, now + 0.6);

            noiseSrc.connect(noiseFilter);
            noiseFilter.connect(noiseGain);
            noiseGain.connect(this.context.destination);

            const droneOsc = this.context.createOscillator();
            droneOsc.type = "sine";
            droneOsc.frequency.setValueAtTime(profile.droneHz, now);

            const harmonicOsc = this.context.createOscillator();
            harmonicOsc.type = "triangle";
            harmonicOsc.frequency.setValueAtTime(profile.harmonicHz, now);

            const droneFilter = this.context.createBiquadFilter();
            droneFilter.type = "lowpass";
            droneFilter.frequency.setValueAtTime(220, now);

            const droneGain = this.context.createGain();
            droneGain.gain.setValueAtTime(0.0001, now);
            droneGain.gain.linearRampToValueAtTime(profile.droneGain * level, now + 0.7);

            droneOsc.connect(droneFilter);
            harmonicOsc.connect(droneFilter);
            droneFilter.connect(droneGain);
            droneGain.connect(this.context.destination);

            noiseSrc.start(now);
            droneOsc.start(now);
            harmonicOsc.start(now);

            this.ambientNodes = {
                noiseSrc,
                noiseFilter,
                noiseGain,
                droneOsc,
                harmonicOsc,
                droneFilter,
                droneGain,
            };
        } catch {
            this.ambientNodes = null;
        }
    }

    // Updates continuous ambient, rain, and sad ending music gain immediately when user adjusts sliders or mute.
    syncVolume() {
        if (!this.context) {
            return;
        }
        try {
            const now = this.context.currentTime;
            const level = this.getEffectiveAmbientGain();
            if (this.ambientNodes && this.ambientKey) {
                const profile = AMBIENCE_PROFILES[this.ambientKey] || AMBIENCE_PROFILES.menu;
                this.ambientNodes.noiseGain.gain.cancelScheduledValues(now);
                this.ambientNodes.noiseGain.gain.setTargetAtTime(profile.noiseGain * level, now, 0.08);
                this.ambientNodes.droneGain.gain.cancelScheduledValues(now);
                this.ambientNodes.droneGain.gain.setTargetAtTime(profile.droneGain * level, now, 0.08);
            }
            if (this.rainNodes) {
                this.rainNodes.masterGain.gain.cancelScheduledValues(now);
                this.rainNodes.masterGain.gain.setTargetAtTime(0.24 * level, now, 0.12);
            }
            if (this.sadMusicMasterGain) {
                this.sadMusicMasterGain.gain.cancelScheduledValues(now);
                this.sadMusicMasterGain.gain.setTargetAtTime(this.getEffectiveMusicGain(), now, 0.12);
            }
        } catch {
            // Ignore audio scheduling failures.
        }
    }

    getEffectiveMusicGain() {
        const prefs = this.settings.getAll();
        if (!prefs.soundEnabled) {
            return 0;
        }
        const master = prefs.masterVolume ?? 0.75;
        const ambient = prefs.ambientVolume ?? 0.4;
        const dialogue = prefs.dialogueVolume ?? 0.65;
        // Blend ambient slider with gentle floor from dialogue if ambient isn't zeroed.
        const musicalWeight = ambient > 0 ? Math.max(ambient, dialogue * 0.55) : 0;
        return Math.max(0, Math.min(1, master * musicalWeight));
    }

    // ----- Procedural Night Rain Soundscape (Opening / Narrator Sequence) ----
    setRainActive(active) {
        const want = Boolean(active);
        if (want === this.rainWanted && (!want || this.rainNodes)) {
            return;
        }
        this.rainWanted = want;
        if (!want) {
            this.stopRainGraph();
            return;
        }
        if (this.context && this.context.state === "running" && !this.rainNodes) {
            this.startRainGraph();
        }
    }

    startRainGraph() {
        if (!this.context || this.context.state !== "running" || this.rainNodes) {
            return;
        }
        const buffer = this.getNoiseBuffer();
        if (!buffer) {
            return;
        }
        try {
            const now = this.context.currentTime;
            const level = this.getEffectiveAmbientGain();

            const masterGain = this.context.createGain();
            masterGain.gain.setValueAtTime(0.0001, now);
            masterGain.gain.linearRampToValueAtTime(0.24 * level, now + 0.75);
            masterGain.connect(this.context.destination);

            // Layer 1: Steady rain shower wash (band-shaped with gentle wind-swell LFO).
            const washSrc = this.context.createBufferSource();
            washSrc.buffer = buffer;
            washSrc.loop = true;

            const washHp = this.context.createBiquadFilter();
            washHp.type = "highpass";
            washHp.frequency.setValueAtTime(380, now);

            const washLp = this.context.createBiquadFilter();
            washLp.type = "lowpass";
            washLp.frequency.setValueAtTime(2900, now);

            const washGain = this.context.createGain();
            washGain.gain.setValueAtTime(0.68, now);

            const swellLfo = this.context.createOscillator();
            swellLfo.type = "sine";
            swellLfo.frequency.setValueAtTime(0.16, now);
            const swellDepth = this.context.createGain();
            swellDepth.gain.setValueAtTime(0.14, now);
            swellLfo.connect(swellDepth);
            swellDepth.connect(washGain.gain);

            washSrc.connect(washHp);
            washHp.connect(washLp);
            washLp.connect(washGain);
            washGain.connect(masterGain);

            // Layer 2: Higher crisp rainfall hiss on glass & studio roof.
            const patterSrc = this.context.createBufferSource();
            patterSrc.buffer = buffer;
            patterSrc.loop = true;
            patterSrc.playbackRate.setValueAtTime(1.18, now);

            const patterBp = this.context.createBiquadFilter();
            patterBp.type = "bandpass";
            patterBp.frequency.setValueAtTime(4200, now);
            patterBp.Q.setValueAtTime(0.75, now);

            const patterGain = this.context.createGain();
            patterGain.gain.setValueAtTime(0.24, now);

            patterSrc.connect(patterBp);
            patterBp.connect(patterGain);
            patterGain.connect(masterGain);

            // Layer 3: Soft distant night storm rumble underneath.
            const rumbleSrc = this.context.createBufferSource();
            rumbleSrc.buffer = buffer;
            rumbleSrc.loop = true;

            const rumbleLp = this.context.createBiquadFilter();
            rumbleLp.type = "lowpass";
            rumbleLp.frequency.setValueAtTime(125, now);

            const rumbleGain = this.context.createGain();
            rumbleGain.gain.setValueAtTime(0.55, now);

            rumbleSrc.connect(rumbleLp);
            rumbleLp.connect(rumbleGain);
            rumbleGain.connect(masterGain);

            washSrc.start(now);
            patterSrc.start(now);
            rumbleSrc.start(now);
            swellLfo.start(now);

            this.rainNodes = {
                masterGain,
                washSrc,
                patterSrc,
                rumbleSrc,
                swellLfo,
            };

            this.scheduleRainDroplet();
        } catch {
            this.rainNodes = null;
        }
    }

    scheduleRainDroplet() {
        if (this.rainDropTimer !== null) {
            clearTimeout(this.rainDropTimer);
            this.rainDropTimer = null;
        }
        if (!this.rainWanted || !this.rainNodes || !this.context || this.context.state !== "running") {
            return;
        }

        const nextDelayMs = 85 + Math.floor(Math.random() * 195);
        this.rainDropTimer = setTimeout(() => {
            this.rainDropTimer = null;
            if (!this.rainWanted || !this.rainNodes || !this.context || this.context.state !== "running") {
                return;
            }
            this.playSingleRaindrop();
            this.scheduleRainDroplet();
        }, nextDelayMs);
    }

    playSingleRaindrop() {
        if (!this.context || !this.rainNodes || this.context.state !== "running") {
            return;
        }
        const level = this.getEffectiveAmbientGain();
        if (level <= 0) {
            return;
        }
        try {
            const now = this.context.currentTime;
            const osc = this.context.createOscillator();
            const gain = this.context.createGain();
            const startFreq = 950 + Math.random() * 1400;
            const dur = 0.022 + Math.random() * 0.02;

            osc.type = "sine";
            osc.frequency.setValueAtTime(startFreq, now);
            osc.frequency.exponentialRampToValueAtTime(startFreq * 0.58, now + dur);

            const peak = (0.045 + Math.random() * 0.045);
            gain.gain.setValueAtTime(0.0001, now);
            gain.gain.linearRampToValueAtTime(peak, now + 0.003);
            gain.gain.exponentialRampToValueAtTime(0.0001, now + dur);

            osc.connect(gain);
            gain.connect(this.rainNodes.masterGain);
            osc.start(now);
            osc.stop(now + dur + 0.005);
        } catch {
            // Keep gameplay unaffected on audio glitch.
        }
    }

    stopRainGraph() {
        if (this.rainDropTimer !== null) {
            clearTimeout(this.rainDropTimer);
            this.rainDropTimer = null;
        }
        if (!this.rainNodes) {
            return;
        }
        const nodes = this.rainNodes;
        this.rainNodes = null;
        try {
            if (this.context && this.context.state === "running") {
                const now = this.context.currentTime;
                nodes.masterGain.gain.cancelScheduledValues(now);
                nodes.masterGain.gain.setValueAtTime(
                    Math.max(0.0001, nodes.masterGain.gain.value),
                    now
                );
                nodes.masterGain.gain.exponentialRampToValueAtTime(0.0001, now + 0.65);
                const stopAt = now + 0.7;
                nodes.washSrc.stop(stopAt);
                nodes.patterSrc.stop(stopAt);
                nodes.rumbleSrc.stop(stopAt);
                nodes.swellLfo.stop(stopAt);
            } else {
                nodes.washSrc.stop();
                nodes.patterSrc.stop();
                nodes.rumbleSrc.stop();
                nodes.swellLfo.stop();
            }
        } catch {
            // Ignore already-stopped nodes.
        }
    }

    // ----- Melancholic Noir Sad Ending Music (Correct Culprit + Credits) -----
    startSadEndingMusic() {
        if (this.sadMusicWanted && this.sadMusicTimer !== null) {
            return;
        }
        this.sadMusicWanted = true;
        this.sadMusicStep = 0;
        if (this.context && this.context.state === "running") {
            this.beginSadMusicLoop();
        }
    }

    beginSadMusicLoop() {
        if (!this.sadMusicWanted || !this.context || this.context.state !== "running") {
            return;
        }
        if (!this.sadMusicMasterGain) {
            const now = this.context.currentTime;
            this.sadMusicMasterGain = this.context.createGain();
            this.sadMusicMasterGain.gain.setValueAtTime(0.0001, now);
            this.sadMusicMasterGain.gain.linearRampToValueAtTime(
                this.getEffectiveMusicGain(),
                now + 1.1
            );
            this.sadMusicMasterGain.connect(this.context.destination);
        }

        // Slow, haunting minor-key noir piano + low string pad progression (A minor).
        const progression = [
            // Bar 1: Am9
            { bass: 110.0, pad: [220.0, 261.63, 329.63], melody: 493.88 },
            { melody: 440.0 },
            { melody: 392.0 },
            { melody: 329.63 },
            // Bar 2: Fmaj7
            { bass: 87.31, pad: [174.61, 220.0, 261.63], melody: 329.63 },
            { melody: 392.0 },
            { melody: 329.63 },
            { melody: 261.63 },
            // Bar 3: Dm9
            { bass: 73.42, pad: [146.83, 220.0, 261.63], melody: 329.63 },
            { melody: 293.66 },
            { melody: 261.63 },
            { melody: 220.0 },
            // Bar 4: E7sus4 -> Em (lingering sorrowful resolution)
            { bass: 82.41, pad: [164.81, 220.0, 246.94], melody: 246.94 },
            { melody: 220.0 },
            { bass: 82.41, pad: [164.81, 196.0, 246.94], melody: 196.0 },
            { melody: 246.94 },
        ];

        const playStep = () => {
            if (!this.sadMusicWanted || !this.context || this.context.state !== "running") {
                return;
            }
            const beat = progression[this.sadMusicStep % progression.length];
            this.sadMusicStep += 1;

            if (beat.bass && beat.pad) {
                this.playSadPadChord(beat.bass, beat.pad, 4.4);
            }
            if (beat.melody) {
                this.playSadPianoNote(beat.melody, 2.5);
            }

            this.sadMusicTimer = setTimeout(playStep, 1120);
        };

        if (this.sadMusicTimer !== null) {
            clearTimeout(this.sadMusicTimer);
        }
        playStep();
    }

    playSadPianoNote(freq, durSec) {
        if (!this.context || !this.sadMusicMasterGain || this.context.state !== "running") {
            return;
        }
        try {
            const now = this.context.currentTime;
            const oscMain = this.context.createOscillator();
            const oscWarm = this.context.createOscillator();
            const filter = this.context.createBiquadFilter();
            const gain = this.context.createGain();

            oscMain.type = "sine";
            oscMain.frequency.setValueAtTime(freq, now);

            oscWarm.type = "triangle";
            oscWarm.frequency.setValueAtTime(freq * 2, now);

            const overtoneGain = this.context.createGain();
            overtoneGain.gain.setValueAtTime(0.14, now);

            filter.type = "lowpass";
            filter.frequency.setValueAtTime(1150, now);
            filter.frequency.exponentialRampToValueAtTime(420, now + durSec);

            gain.gain.setValueAtTime(0.0001, now);
            gain.gain.linearRampToValueAtTime(0.16, now + 0.04);
            gain.gain.exponentialRampToValueAtTime(0.0001, now + durSec);

            oscMain.connect(filter);
            oscWarm.connect(overtoneGain);
            overtoneGain.connect(filter);
            filter.connect(gain);
            gain.connect(this.sadMusicMasterGain);

            oscMain.start(now);
            oscWarm.start(now);
            oscMain.stop(now + durSec + 0.04);
            oscWarm.stop(now + durSec + 0.04);
        } catch {
            // Ignore audio scheduling errors.
        }
    }

    playSadPadChord(bassFreq, padFreqs, durSec) {
        if (!this.context || !this.sadMusicMasterGain || this.context.state !== "running") {
            return;
        }
        try {
            const now = this.context.currentTime;
            const allFreqs = [bassFreq, ...padFreqs];
            for (let i = 0; i < allFreqs.length; i += 1) {
                const freq = allFreqs[i];
                const osc = this.context.createOscillator();
                const filter = this.context.createBiquadFilter();
                const gain = this.context.createGain();

                osc.type = i === 0 ? "sine" : "triangle";
                osc.frequency.setValueAtTime(freq, now);

                filter.type = "lowpass";
                filter.frequency.setValueAtTime(i === 0 ? 240 : 480, now);

                const peak = i === 0 ? 0.11 : 0.048;
                gain.gain.setValueAtTime(0.0001, now);
                gain.gain.linearRampToValueAtTime(peak, now + 0.85);
                gain.gain.exponentialRampToValueAtTime(0.0001, now + durSec);

                osc.connect(filter);
                filter.connect(gain);
                gain.connect(this.sadMusicMasterGain);

                osc.start(now);
                osc.stop(now + durSec + 0.05);
            }
        } catch {
            // Ignore audio scheduling errors.
        }
    }

    stopSadEndingMusic() {
        this.sadMusicWanted = false;
        if (this.sadMusicTimer !== null) {
            clearTimeout(this.sadMusicTimer);
            this.sadMusicTimer = null;
        }
        if (this.sadMusicMasterGain) {
            const gainNode = this.sadMusicMasterGain;
            this.sadMusicMasterGain = null;
            try {
                if (this.context && this.context.state === "running") {
                    const now = this.context.currentTime;
                    gainNode.gain.cancelScheduledValues(now);
                    gainNode.gain.setValueAtTime(Math.max(0.0001, gainNode.gain.value), now);
                    gainNode.gain.exponentialRampToValueAtTime(0.0001, now + 0.55);
                }
            } catch {
                // Ignore audio fade errors.
            }
        }
    }

    stopAmbience() {
        if (!this.ambientNodes) {
            return;
        }
        try {
            this.ambientNodes.noiseSrc.stop();
            this.ambientNodes.droneOsc.stop();
            this.ambientNodes.harmonicOsc.stop();
        } catch {
            // Ignore already-stopped nodes.
        }
        this.ambientNodes = null;
    }

    dispose() {
        this.stopSadEndingMusic();
        this.stopRainGraph();
        this.rainWanted = false;
        this.stopAmbience();
        if (this.context && typeof this.context.close === "function") {
            try {
                this.context.close();
            } catch {
                // Ignore close failures on page unload.
            }
        }
        this.context = null;
    }

    // Subtle analog-tinted electronic blip (~32ms) per revealed dialogue chunk.
    playDialogueBlip(voicePitch = 1.0, isNarrator = false) {
        const level = this.getEffectiveDialogueGain();
        if (level <= 0 || !this.context || this.context.state !== "running") {
            return;
        }

        const nowMs = performance.now();
        if (nowMs - this.lastBlipAt < MIN_BLIP_GAP_MS) {
            return;
        }
        this.lastBlipAt = nowMs;

        try {
            const now = this.context.currentTime;
            const duration = 0.032;

            const safePitch = Number.isFinite(voicePitch)
                ? Math.min(1.4, Math.max(0.7, voicePitch))
                : 1.0;
            const baseFreq = isNarrator ? 275 : 335;
            const frequency = baseFreq * safePitch;

            const osc = this.context.createOscillator();
            const filter = this.context.createBiquadFilter();
            const gain = this.context.createGain();

            osc.type = "triangle";
            osc.frequency.setValueAtTime(frequency, now);
            osc.frequency.exponentialRampToValueAtTime(frequency * 0.94, now + duration);

            filter.type = "lowpass";
            filter.frequency.setValueAtTime(1150, now);

            const peakGain = 0.075 * level;
            gain.gain.setValueAtTime(0.0001, now);
            gain.gain.linearRampToValueAtTime(peakGain, now + 0.005);
            gain.gain.exponentialRampToValueAtTime(0.0001, now + duration);

            osc.connect(filter);
            filter.connect(gain);
            gain.connect(this.context.destination);

            osc.start(now);
            osc.stop(now + duration + 0.004);
        } catch {
            // Never allow audio failure to interrupt gameplay.
        }
    }

    // Quiet two-step chime when new evidence is logged.
    playEvidenceCue() {
        const level = this.getEffectiveDialogueGain();
        if (level <= 0 || !this.context || this.context.state !== "running") {
            return;
        }

        try {
            const now = this.context.currentTime;
            const tones = [
                { offset: 0.0, freq: 392, dur: 0.055 },
                { offset: 0.075, freq: 494, dur: 0.08 },
            ];
            for (const tone of tones) {
                const osc = this.context.createOscillator();
                const gain = this.context.createGain();
                osc.type = "sine";
                osc.frequency.setValueAtTime(tone.freq, now + tone.offset);

                const peak = 0.052 * level;
                gain.gain.setValueAtTime(0.0001, now + tone.offset);
                gain.gain.linearRampToValueAtTime(peak, now + tone.offset + 0.008);
                gain.gain.exponentialRampToValueAtTime(0.0001, now + tone.offset + tone.dur);

                osc.connect(gain);
                gain.connect(this.context.destination);
                osc.start(now + tone.offset);
                osc.stop(now + tone.offset + tone.dur + 0.005);
            }
        } catch {
            // Ignore audio errors gracefully.
        }
    }

    // Soft analog radio-static wash when transitioning between locations/scenes.
    playTransitionCue() {
        const level = this.getEffectiveAmbientGain();
        if (level <= 0 || !this.context || this.context.state !== "running") {
            return;
        }
        const buffer = this.getNoiseBuffer();
        if (!buffer) {
            return;
        }

        try {
            const now = this.context.currentTime;
            const dur = 0.34;
            const src = this.context.createBufferSource();
            src.buffer = buffer;

            const filter = this.context.createBiquadFilter();
            filter.type = "bandpass";
            filter.Q.setValueAtTime(2.2, now);
            filter.frequency.setValueAtTime(1100, now);
            filter.frequency.exponentialRampToValueAtTime(420, now + dur);

            const gain = this.context.createGain();
            const peak = 0.06 * level;
            gain.gain.setValueAtTime(0.0001, now);
            gain.gain.linearRampToValueAtTime(peak, now + 0.06);
            gain.gain.exponentialRampToValueAtTime(0.0001, now + dur);

            src.connect(filter);
            filter.connect(gain);
            gain.connect(this.context.destination);

            src.start(now);
            src.stop(now + dur + 0.01);
        } catch {
            // Ignore audio errors gracefully.
        }
    }

    // Atmospheric ending cue: warm dark chord for solved endings vs. fading dead-air drop.
    playEndingCue(isSolved) {
        const level = this.getEffectiveDialogueGain();
        if (level <= 0 || !this.context || this.context.state !== "running") {
            return;
        }

        try {
            const now = this.context.currentTime;
            const freqs = isSolved ? [220, 277.18, 329.63] : [146.83, 138.59];
            const dur = isSolved ? 1.4 : 0.9;
            for (const freq of freqs) {
                const osc = this.context.createOscillator();
                const filter = this.context.createBiquadFilter();
                const gain = this.context.createGain();

                osc.type = "triangle";
                osc.frequency.setValueAtTime(freq, now);
                filter.type = "lowpass";
                filter.frequency.setValueAtTime(isSolved ? 900 : 420, now);

                const peak = 0.032 * level;
                gain.gain.setValueAtTime(0.0001, now);
                gain.gain.linearRampToValueAtTime(peak, now + 0.14);
                gain.gain.exponentialRampToValueAtTime(0.0001, now + dur);

                osc.connect(filter);
                filter.connect(gain);
                gain.connect(this.context.destination);
                osc.start(now);
                osc.stop(now + dur + 0.02);
            }
        } catch {
            // Ignore audio errors gracefully.
        }
    }
}
