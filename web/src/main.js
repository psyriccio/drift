// Entry point for the DRIFT surface bundle.
//
// The application entry imports core, controls and every workspace module.
// esbuild compiles the module graph into one script, so the built artifact
// keeps exposing DriftCore and DriftControls.
import "./app/index.js";
