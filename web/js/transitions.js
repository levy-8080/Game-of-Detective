// DEAD AIR — Cinematic scene transition controller (Milestone M5).
//
// Enforces the exact agreed transition cadence when scene/location changes:
//   1. Lock player input.
//   2. Fade current scene to black (~450ms; ~140ms under reduced motion).
//   3. Hold fully black for 2000ms (intentional atmospheric pause) while
//      preloading the next background artwork.
//   4. Render the preserved next C++ view snapshot.
//   5. Fade back into the new scene and restore player input.
//
// Prevents overlapping transition timers and never triggers on simple dialogue
// text updates within the same location/background.

import { preloadImage, resolveBackgroundUrl } from "./assets.js";

export const BLACK_HOLD_MS = 2000;
const FADE_NORMAL_MS = 450;
const FADE_REDUCED_MS = 140;
const MENU_ENTRY_FADE_MS = 420;

function sleep(ms) {
    return new Promise((resolve) => setTimeout(resolve, ms));
}

export function getViewBackgroundId(view) {
    if (!view) {
        return "";
    }
    if (view.scene && view.scene.background) {
        return view.scene.background;
    }
    if (view.currentLocation && view.currentLocation.background) {
        return view.currentLocation.background;
    }
    return "";
}

// Determines whether two consecutive C++ snapshots require a full scene
// transition (location change or background change) versus an in-place update.
export function shouldTriggerSceneTransition(prevView, nextView) {
    if (!prevView || !prevView.started || !nextView || !nextView.started) {
        return false;
    }

    const prevLoc = prevView.currentLocation ? prevView.currentLocation.id : "";
    const nextLoc = nextView.currentLocation ? nextView.currentLocation.id : "";
    if (prevLoc && nextLoc && prevLoc !== nextLoc) {
        return true;
    }

    const prevBg = getViewBackgroundId(prevView);
    const nextBg = getViewBackgroundId(nextView);
    if (prevBg && nextBg && prevBg !== nextBg) {
        return true;
    }

    // Dramatic fade-to-black curtain when transitioning into the final ending.
    if (prevView.phase !== nextView.phase && nextView.phase === "ending") {
        return true;
    }

    return false;
}

export class TransitionController {
    constructor({ curtainEl, settings, onTransitionStart = null }) {
        this.curtainEl = curtainEl;
        this.settings = settings;
        this.onTransitionStart = onTransitionStart;
        this.active = false;
        this.sequenceId = 0;
    }

    isTransitioning() {
        return this.active;
    }

    getFadeDuration() {
        return this.settings.getAll().reducedMotion ? FADE_REDUCED_MS : FADE_NORMAL_MS;
    }

    setCurtain(visible, durationMs) {
        if (!this.curtainEl) {
            return;
        }
        this.curtainEl.style.setProperty("--fade-duration", `${durationMs}ms`);
        this.curtainEl.classList.toggle("is-black", visible);
        this.curtainEl.setAttribute("aria-hidden", visible ? "false" : "true");
    }

    // Shorter, crisp fade-in when entering gameplay from the main menu.
    async enterFromMenu(nextView, renderFn) {
        const mySeq = ++this.sequenceId;
        this.active = true;
        const fadeMs = this.settings.getAll().reducedMotion ? FADE_REDUCED_MS : MENU_ENTRY_FADE_MS;

        try {
            this.setCurtain(true, 160);
            const bgUrl = resolveBackgroundUrl(getViewBackgroundId(nextView));
            await Promise.all([sleep(180), preloadImage(bgUrl)]);
            if (mySeq !== this.sequenceId) {
                return;
            }
            renderFn(nextView);
            // Allow one animation frame so the DOM commits before fading out curtain.
            await new Promise((r) => requestAnimationFrame(() => r()));
            this.setCurtain(false, fadeMs);
            await sleep(fadeMs);
        } finally {
            if (mySeq === this.sequenceId) {
                this.active = false;
            }
        }
    }

    // Full agreed scene transition: fade-to-black -> 2000ms hold -> render -> fade-in.
    async runSceneTransition(nextView, renderFn) {
        const mySeq = ++this.sequenceId;
        this.active = true;
        const fadeMs = this.getFadeDuration();

        try {
            if (typeof this.onTransitionStart === "function") {
                this.onTransitionStart(nextView);
            }
            // 1. Fade current scene to black while keeping old visual underneath.
            this.setCurtain(true, fadeMs);
            await sleep(fadeMs);
            if (mySeq !== this.sequenceId) {
                return;
            }

            // 2. Hold fully black for 2000ms AND preload next background concurrently.
            const bgUrl = resolveBackgroundUrl(getViewBackgroundId(nextView));
            await Promise.all([sleep(BLACK_HOLD_MS), preloadImage(bgUrl)]);
            if (mySeq !== this.sequenceId) {
                return;
            }

            // 3. Swap DOM to the preserved next C++ snapshot while hidden behind black.
            renderFn(nextView);
            await new Promise((r) => requestAnimationFrame(() => r()));
            if (mySeq !== this.sequenceId) {
                return;
            }

            // 4. Fade back into the new scene.
            this.setCurtain(false, fadeMs);
            await sleep(fadeMs);
        } finally {
            if (mySeq === this.sequenceId) {
                this.active = false;
            }
        }
    }

    cancel() {
        this.sequenceId += 1;
        this.active = false;
        this.setCurtain(false, 0);
    }
}
