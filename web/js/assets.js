// DEAD AIR — Central asset manifest (Milestone M6 full production cast & locations).
//
// Maps C++ presentation asset IDs to local relative paths so UI code never
// hardcodes scattered filenames. Distinct expression portrait variants can be
// dropped into the "characterId:expression" entries during Milestone M7 without
// touching C++ or UI rendering code.

export const FALLBACK_BACKGROUND = "./assets/ui/fallback-bg.svg";
export const FALLBACK_PORTRAIT = "./assets/ui/fallback-portrait.svg";

export const BACKGROUNDS = Object.freeze({
    bg_main_menu: "./assets/backgrounds/main_menu.jpg",
    bg_station_exterior: "./assets/backgrounds/station_exterior.jpg",
    bg_broadcasting_studio: "./assets/backgrounds/broadcasting_studio.jpg",
    bg_audio_archive: "./assets/backgrounds/audio_archive.jpg",
    bg_basement: "./assets/backgrounds/basement.jpg",
    bg_records_office: "./assets/backgrounds/records_office.jpg",
});

// Expression keys ("characterId:expression") allow per-expression artwork to be
// swapped in independently; missing keys fall back cleanly to the character's
// base portrait, then to FALLBACK_PORTRAIT.
export const CHARACTER_PORTRAITS = Object.freeze({
    nora_vale: "./assets/characters/nora_vale.jpg",
    "nora_vale:normal": "./assets/characters/nora_vale.jpg",
    "nora_vale:calm": "./assets/characters/nora_vale.jpg",
    "nora_vale:suspicious": "./assets/characters/nora_vale.jpg",
    "nora_vale:nervous": "./assets/characters/nora_vale.jpg",
    "nora_vale:shocked": "./assets/characters/nora_vale.jpg",

    felix_marr: "./assets/characters/felix_marr.jpg",
    "felix_marr:normal": "./assets/characters/felix_marr.jpg",
    "felix_marr:nervous": "./assets/characters/felix_marr.jpg",
    "felix_marr:impatient": "./assets/characters/felix_marr.jpg",
    "felix_marr:suspicious": "./assets/characters/felix_marr.jpg",
    "felix_marr:shocked": "./assets/characters/felix_marr.jpg",
    "felix_marr:tense": "./assets/characters/felix_marr.jpg",

    saira_rahman: "./assets/characters/saira_rahman.jpg",
    "saira_rahman:normal": "./assets/characters/saira_rahman.jpg",
    "saira_rahman:calm": "./assets/characters/saira_rahman.jpg",
    "saira_rahman:suspicious": "./assets/characters/saira_rahman.jpg",
    "saira_rahman:nervous": "./assets/characters/saira_rahman.jpg",
    "saira_rahman:shocked": "./assets/characters/saira_rahman.jpg",

    jonah_pike: "./assets/characters/jonah_pike.jpg",
    "jonah_pike:normal": "./assets/characters/jonah_pike.jpg",
    "jonah_pike:calm": "./assets/characters/jonah_pike.jpg",
    "jonah_pike:nervous": "./assets/characters/jonah_pike.jpg",
    "jonah_pike:suspicious": "./assets/characters/jonah_pike.jpg",
    "jonah_pike:shocked": "./assets/characters/jonah_pike.jpg",

    arthur_hale: "./assets/characters/arthur_hale.jpg",
    "arthur_hale:normal": "./assets/characters/arthur_hale.jpg",
    "arthur_hale:calm": "./assets/characters/arthur_hale.jpg",
    "arthur_hale:suspicious": "./assets/characters/arthur_hale.jpg",
    "arthur_hale:shocked": "./assets/characters/arthur_hale.jpg",
    "arthur_hale:angry": "./assets/characters/arthur_hale.jpg",

    evelyn_voss: "./assets/characters/evelyn_voss.jpg",
    "evelyn_voss:normal": "./assets/characters/evelyn_voss.jpg",
});

export function resolveBackgroundUrl(backgroundId) {
    if (backgroundId && Object.prototype.hasOwnProperty.call(BACKGROUNDS, backgroundId)) {
        return BACKGROUNDS[backgroundId];
    }
    return FALLBACK_BACKGROUND;
}

export function resolvePortraitUrl(characterId, expression = "") {
    if (!characterId) {
        return null;
    }
    const exprKey = expression ? `${characterId}:${expression}` : "";
    if (exprKey && Object.prototype.hasOwnProperty.call(CHARACTER_PORTRAITS, exprKey)) {
        return CHARACTER_PORTRAITS[exprKey];
    }
    if (Object.prototype.hasOwnProperty.call(CHARACTER_PORTRAITS, characterId)) {
        return CHARACTER_PORTRAITS[characterId];
    }
    return FALLBACK_PORTRAIT;
}

// Preloads an image URL so scene transitions fade in only after artwork is
// ready. Always resolves (falling back gracefully if the image cannot load).
export function preloadImage(url) {
    return new Promise((resolve) => {
        if (!url || typeof Image === "undefined") {
            resolve(false);
            return;
        }
        const img = new Image();
        img.onload = () => resolve(true);
        img.onerror = () => resolve(false);
        img.src = url;
    });
}
