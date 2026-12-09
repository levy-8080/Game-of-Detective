// DEAD AIR — Example Supabase browser configuration (SAFE TO COMMIT).
//
// Setup instructions (see docs/SUPABASE_SETUP.md):
//   1. Copy this file to: web/js/supabase-config.local.js (git-ignored).
//   2. Replace url with your Supabase Project URL.
//   3. Replace publishableKey with your Supabase Publishable API key
//      (modern format: sb_publishable_...).
//
// SECURITY WARNING:
//   NEVER place a Supabase secret key (sb_secret_...) or legacy service_role
//   key in browser code. Only the public publishable key may exist here.

export const SUPABASE_CONFIG = Object.freeze({
    url: "https://YOUR_PROJECT_REF.supabase.co",
    publishableKey: "sb_publishable_YOUR_PUBLISHABLE_KEY_HERE",
});
