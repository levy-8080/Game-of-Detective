// DEAD AIR — Save / Load Slots modal controller (Milestone M7).
//
// Presents the read-only Autosave status strip plus three manual save slots
// (Slot 1, Slot 2, Slot 3) with inline overwrite/delete confirmation.
// Manual-slot operations NEVER touch or overwrite the autosave slot.

function formatSaveTimestamp(isoString) {
    if (!isoString) {
        return "—";
    }
    const dt = new Date(isoString);
    if (Number.isNaN(dt.getTime())) {
        return "—";
    }
    try {
        return dt.toLocaleString(undefined, {
            year: "numeric",
            month: "short",
            day: "numeric",
            hour: "2-digit",
            minute: "2-digit",
        });
    } catch {
        return dt.toISOString().replace("T", " ").slice(0, 16);
    }
}

export class SavesUIController {
    constructor({ storage, elements, handlers }) {
        this.storage = storage;
        this.el = elements;
        this.handlers = handlers;

        this.mode = "load"; // "load" (from Main Menu) | "manage" (in-game Save & Load)
        this.pendingConfirm = null; // { action: "overwrite" | "delete", slotNumber }
        this.busy = false;

        this.bindEvents();
    }

    bindEvents() {
        if (this.el.btnCloseSaves) {
            this.el.btnCloseSaves.addEventListener("click", () => this.close());
        }
    }

    isOpen() {
        return Boolean(this.el.savesModal && !this.el.savesModal.hidden);
    }

    async open(mode = "load") {
        if (!this.el.savesModal) {
            return;
        }
        this.mode = mode === "manage" ? "manage" : "load";
        this.pendingConfirm = null;
        this.el.savesModal.hidden = false;

        if (this.el.savesModalTitle) {
            this.el.savesModalTitle.textContent =
                this.mode === "manage" ? "Save / Load Investigation" : "Load Investigation";
        }
        this.setStatus("", false);
        await this.refresh();
    }

    close() {
        this.pendingConfirm = null;
        if (this.el.savesModal) {
            this.el.savesModal.hidden = true;
        }
    }

    setStatus(message, isError = false) {
        if (!this.el.savesStatus) {
            return;
        }
        this.el.savesStatus.textContent = message || "";
        this.el.savesStatus.classList.toggle("is-error", Boolean(isError));
    }

    async refresh() {
        const res = await this.storage.listManualSlots();
        if (!res.ok) {
            this.setStatus(res.message || "Local browser storage is unavailable.", true);
        }
        this.renderAutosaveStrip(res.autosave);
        this.renderManualSlots(res.slots);
    }

    renderAutosaveStrip(autosave) {
        if (!this.el.autosaveSummary) {
            return;
        }
        this.el.autosaveSummary.innerHTML = "";

        const info = document.createElement("div");
        info.className = "save-slot-meta";

        const label = document.createElement("strong");
        label.className = "save-slot-name";
        label.textContent = "Autosave (Automatic)";
        info.appendChild(label);

        const detail = document.createElement("span");
        detail.className = "save-slot-detail";
        if (autosave) {
            detail.textContent =
                `${autosave.locationName || "Unknown"} · ${autosave.progressSummary || ""} · ` +
                `${formatSaveTimestamp(autosave.savedAt)}`;
        } else {
            detail.textContent = "No autosave recorded yet.";
        }
        info.appendChild(detail);
        this.el.autosaveSummary.appendChild(info);

        if (autosave) {
            const loadBtn = document.createElement("button");
            loadBtn.type = "button";
            loadBtn.className = "slot-btn slot-btn-primary";
            loadBtn.textContent = "Resume Autosave";
            loadBtn.disabled = this.busy;
            loadBtn.addEventListener("click", () => this.triggerLoadAutosave());
            this.el.autosaveSummary.appendChild(loadBtn);
        }
    }

    renderManualSlots(slots) {
        if (!this.el.manualSlotsList) {
            return;
        }
        this.el.manualSlotsList.innerHTML = "";

        const canSaveNow = this.mode === "manage" && this.handlers.canSaveCurrentGame();

        for (const entry of slots) {
            const { slotNumber, record } = entry;
            const card = document.createElement("article");
            card.className = "save-slot-card";
            if (!record) {
                card.classList.add("is-empty");
            }

            const info = document.createElement("div");
            info.className = "save-slot-meta";

            const heading = document.createElement("strong");
            heading.className = "save-slot-name";
            heading.textContent = record
                ? `Slot ${slotNumber} — ${record.locationName || "Unknown Location"}`
                : `Slot ${slotNumber} — Empty`;
            info.appendChild(heading);

            const detail = document.createElement("span");
            detail.className = "save-slot-detail";
            detail.textContent = record
                ? `${record.progressSummary || "Saved state"} · Saved ${formatSaveTimestamp(record.savedAt)}`
                : "No investigation saved in this slot.";
            info.appendChild(detail);

            card.appendChild(info);

            const actions = document.createElement("div");
            actions.className = "save-slot-actions";

            const confirmMatch =
                this.pendingConfirm && this.pendingConfirm.slotNumber === slotNumber
                    ? this.pendingConfirm
                    : null;

            if (confirmMatch) {
                const confirmBtn = document.createElement("button");
                confirmBtn.type = "button";
                confirmBtn.className =
                    confirmMatch.action === "delete"
                        ? "slot-btn slot-btn-danger"
                        : "slot-btn slot-btn-primary";
                confirmBtn.disabled = this.busy;
                confirmBtn.textContent =
                    confirmMatch.action === "delete" ? "Confirm Delete" : "Confirm Overwrite";
                confirmBtn.addEventListener("click", () => {
                    if (confirmMatch.action === "delete") {
                        this.executeDelete(slotNumber);
                    } else {
                        this.executeSave(slotNumber);
                    }
                });

                const cancelBtn = document.createElement("button");
                cancelBtn.type = "button";
                cancelBtn.className = "slot-btn";
                cancelBtn.textContent = "Cancel";
                cancelBtn.addEventListener("click", () => {
                    this.pendingConfirm = null;
                    this.refresh();
                });

                actions.appendChild(confirmBtn);
                actions.appendChild(cancelBtn);
            } else {
                if (canSaveNow) {
                    const saveBtn = document.createElement("button");
                    saveBtn.type = "button";
                    saveBtn.className = "slot-btn slot-btn-primary";
                    saveBtn.disabled = this.busy;
                    saveBtn.textContent = record ? "Overwrite" : "Save";
                    saveBtn.addEventListener("click", () => {
                        if (record) {
                            this.pendingConfirm = { action: "overwrite", slotNumber };
                            this.refresh();
                        } else {
                            this.executeSave(slotNumber);
                        }
                    });
                    actions.appendChild(saveBtn);
                }

                if (record) {
                    const loadBtn = document.createElement("button");
                    loadBtn.type = "button";
                    loadBtn.className = "slot-btn";
                    loadBtn.disabled = this.busy;
                    loadBtn.textContent = "Load";
                    loadBtn.addEventListener("click", () => this.executeLoad(slotNumber));
                    actions.appendChild(loadBtn);

                    const delBtn = document.createElement("button");
                    delBtn.type = "button";
                    delBtn.className = "slot-btn slot-btn-danger";
                    delBtn.disabled = this.busy;
                    delBtn.textContent = "Delete";
                    delBtn.addEventListener("click", () => {
                        this.pendingConfirm = { action: "delete", slotNumber };
                        this.refresh();
                    });
                    actions.appendChild(delBtn);
                }
            }

            card.appendChild(actions);
            this.el.manualSlotsList.appendChild(card);
        }
    }

    async executeSave(slotNumber) {
        if (this.busy) {
            return;
        }
        this.busy = true;
        this.pendingConfirm = null;
        try {
            const res = await this.handlers.onSaveManualSlot(slotNumber);
            if (!res.ok) {
                this.setStatus(res.message || "Failed to save slot.", true);
            } else {
                this.setStatus(`Saved investigation to Slot ${slotNumber}.`, false);
            }
            await this.refresh();
        } finally {
            this.busy = false;
        }
    }

    async executeLoad(slotNumber) {
        if (this.busy) {
            return;
        }
        this.busy = true;
        this.pendingConfirm = null;
        try {
            const res = await this.handlers.onLoadManualSlot(slotNumber);
            if (!res.ok) {
                this.setStatus(res.message || "Failed to load save slot.", true);
            } else {
                this.close();
            }
        } finally {
            this.busy = false;
        }
    }

    async triggerLoadAutosave() {
        if (this.busy) {
            return;
        }
        this.busy = true;
        try {
            const res = await this.handlers.onLoadAutosave();
            if (!res.ok) {
                this.setStatus(res.message || "Autosave could not be loaded.", true);
            } else {
                this.close();
            }
        } finally {
            this.busy = false;
        }
    }

    async executeDelete(slotNumber) {
        if (this.busy) {
            return;
        }
        this.busy = true;
        this.pendingConfirm = null;
        try {
            const res = await this.storage.deleteManualSlot(slotNumber);
            if (!res.ok) {
                this.setStatus(res.message || "Failed to delete save slot.", true);
            } else {
                this.setStatus(`Deleted Slot ${slotNumber}.`, false);
            }
            await this.refresh();
        } finally {
            this.busy = false;
        }
    }
}
