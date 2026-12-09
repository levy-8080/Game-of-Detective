// DEAD AIR — Keyboard & focus input controller (Milestone M5).
//
// Implements ArrowUp / ArrowDown choice navigation, Enter / Space reveal-or-
// advance/select, and Escape overlay dismissal while preventing page scrolling,
// duplicate activation, and interference with form inputs or transitions.

function isEditableElement(target) {
    if (!target || !(target instanceof HTMLElement)) {
        return false;
    }
    const tag = target.tagName;
    return tag === "INPUT" || tag === "TEXTAREA" || tag === "SELECT" || target.isContentEditable;
}

export class InputController {
    constructor({
        getState,
        onChoiceIndexChange,
        onSkipReveal,
        onChoose,
        onAdvance,
        onEscape,
        onUserGesture,
    }) {
        this.getState = getState;
        this.onChoiceIndexChange = onChoiceIndexChange;
        this.onSkipReveal = onSkipReveal;
        this.onChoose = onChoose;
        this.onAdvance = onAdvance;
        this.onEscape = onEscape;
        this.onUserGesture = onUserGesture;

        this.selectedIndex = 0;
        this.boundKeyDown = this.handleKeyDown.bind(this);
    }

    attach() {
        window.addEventListener("keydown", this.boundKeyDown);
    }

    detach() {
        window.removeEventListener("keydown", this.boundKeyDown);
    }

    resetChoiceIndex() {
        this.selectedIndex = 0;
    }

    setChoiceIndex(index, choiceCount, shouldFocus = false) {
        if (choiceCount <= 0) {
            this.selectedIndex = 0;
            return;
        }
        const wrapped = ((index % choiceCount) + choiceCount) % choiceCount;
        this.selectedIndex = wrapped;
        this.onChoiceIndexChange(this.selectedIndex, shouldFocus);
    }

    handleKeyDown(event) {
        if (this.onUserGesture) {
            this.onUserGesture();
        }

        if (event.key === "Escape") {
            if (this.onEscape && this.onEscape()) {
                event.preventDefault();
            }
            return;
        }

        // Never hijack keys while typing or adjusting settings inputs.
        if (isEditableElement(event.target)) {
            return;
        }

        const state = this.getState();
        if (!state || state.screen !== "game" || state.modalOpen || state.locked) {
            return;
        }

        const view = state.view;
        if (!view || view.phase !== "scene") {
            return;
        }

        const choices = Array.isArray(view.choices) ? view.choices : [];

        if (event.key === "ArrowUp") {
            if (choices.length > 0) {
                event.preventDefault();
                this.setChoiceIndex(this.selectedIndex - 1, choices.length, true);
            }
            return;
        }

        if (event.key === "ArrowDown") {
            if (choices.length > 0) {
                event.preventDefault();
                this.setChoiceIndex(this.selectedIndex + 1, choices.length, true);
            }
            return;
        }

        if (event.key === "Enter" || event.key === " " || event.code === "Space") {
            // Avoid browser scrolling on Space and prevent synthetic button click
            // double-firing when a choice button currently holds focus.
            event.preventDefault();
            if (event.repeat) {
                return;
            }

            if (state.isRevealing) {
                this.onSkipReveal();
                return;
            }

            if (choices.length > 0) {
                const safeIndex = Math.min(this.selectedIndex, choices.length - 1);
                this.onChoose(choices[safeIndex].id);
                return;
            }

            if (view.canAdvance) {
                this.onAdvance();
            }
        }
    }
}
