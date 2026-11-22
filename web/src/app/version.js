// Single source of the application version in the frontend.
//
// The About view renders this value and the build verifies it against
// package.json and src-tauri/tauri.conf.json, so an application version is
// never hard-coded in several unrelated places.
export const APP_VERSION = "0.1.2";
