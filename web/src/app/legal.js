// Legal text embedded at build time from the repository root.
//
// These identifiers are replaced by esbuild `define` values in
// tools/build-web.mjs, so the surface artifact carries the same LICENSE,
// NOTICE and generated third-party inventory that ship with the repository.
// Outside the bundle (for example a direct Node import) the text is empty.
export const LICENSE_TEXT =
  typeof __DRIFT_LICENSE_TEXT__ === "string" ? __DRIFT_LICENSE_TEXT__ : "";
export const NOTICE_TEXT =
  typeof __DRIFT_NOTICE_TEXT__ === "string" ? __DRIFT_NOTICE_TEXT__ : "";
export const THIRD_PARTY_NOTICES_TEXT =
  typeof __DRIFT_THIRD_PARTY_NOTICES__ === "string"
    ? __DRIFT_THIRD_PARTY_NOTICES__
    : "";
