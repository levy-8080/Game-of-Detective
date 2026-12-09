// DEAD AIR — Progressive ~4-word dialogue chunk revealer (Milestone M5).
//
// Consumes the chunk array already produced by C++ TextChunker (`view.line.chunks`).
// JavaScript controls ONLY reveal timing and instant skip; it never re-splits
// or alters canonical dialogue text.

export class DialogueController {
    constructor({ settings, audio, onTextUpdate, onComplete }) {
        this.settings = settings;
        this.audio = audio;
        this.onTextUpdate = onTextUpdate;
        this.onComplete = onComplete;

        this.timerId = null;
        this.currentLineKey = "";
        this.chunks = [];
        this.fullText = "";
        this.revealedCount = 0;
        this.activeLine = null;
    }

    isRevealing() {
        return this.chunks.length > 0 && this.revealedCount < this.chunks.length;
    }

    stopTimer() {
        if (this.timerId !== null) {
            clearTimeout(this.timerId);
            this.timerId = null;
        }
    }

    reset() {
        this.stopTimer();
        this.currentLineKey = "";
        this.chunks = [];
        this.fullText = "";
        this.revealedCount = 0;
        this.activeLine = null;
    }

    // Presents a C++ line object. If the exact same line is already displayed,
    // does nothing (preventing duplicate text reveals or repeated audio blips).
    presentLine(sceneId, line) {
        if (!line || typeof line.text !== "string") {
            this.reset();
            this.onTextUpdate("");
            return false;
        }

        const key = `${sceneId || ""}::${line.nodeId || ""}::${line.text}`;
        if (key === this.currentLineKey) {
            return false;
        }

        this.stopTimer();
        this.currentLineKey = key;
        this.activeLine = line;
        this.fullText = line.text;

        const providedChunks =
            Array.isArray(line.chunks) && line.chunks.length > 0
                ? line.chunks.map((c) => String(c))
                : line.text.length > 0
                  ? [line.text]
                  : [];

        this.chunks = providedChunks;
        this.revealedCount = 0;

        if (this.chunks.length === 0) {
            this.onTextUpdate("");
            if (this.onComplete) {
                this.onComplete("");
            }
            return true;
        }

        this.revealNextChunk();
        return true;
    }

    revealNextChunk() {
        if (this.revealedCount >= this.chunks.length) {
            this.stopTimer();
            return;
        }

        this.revealedCount += 1;
        const visibleText = this.chunks.slice(0, this.revealedCount).join(" ");
        this.onTextUpdate(visibleText);

        if (this.audio && this.activeLine) {
            const isNarrator = !this.activeLine.speakerId;
            this.audio.playDialogueBlip(this.activeLine.voicePitch ?? 1.0, isNarrator);
        }

        if (this.revealedCount >= this.chunks.length) {
            this.stopTimer();
            // Ensure final rendered string preserves exact C++ text.
            this.onTextUpdate(this.fullText);
            if (this.onComplete) {
                this.onComplete(this.fullText);
            }
            return;
        }

        const interval = this.settings.getAll().revealIntervalMs;
        this.timerId = setTimeout(() => {
            this.timerId = null;
            this.revealNextChunk();
        }, interval);
    }

    // Immediately displays the entire current dialogue and cancels pending timers.
    skipToEnd() {
        if (!this.isRevealing()) {
            return false;
        }
        this.stopTimer();
        this.revealedCount = this.chunks.length;
        this.onTextUpdate(this.fullText);
        if (this.onComplete) {
            this.onComplete(this.fullText);
        }
        return true;
    }
}
