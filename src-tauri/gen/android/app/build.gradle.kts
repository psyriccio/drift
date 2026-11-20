import java.util.Properties
import org.gradle.api.GradleException
import org.jetbrains.kotlin.gradle.dsl.JvmTarget

plugins {
    id("com.android.application")
    id("org.jetbrains.kotlin.android")
    id("rust")
}

val tauriProperties = Properties().apply {
    val propFile = file("tauri.properties")
    if (propFile.exists()) {
        propFile.inputStream().use { load(it) }
    }
}

// Ignored local file, never committed. CI supplies the same values as
// environment variables instead. See README "Android release signing".
val keystoreProperties = Properties().apply {
    val propFile = rootProject.file("keystore.properties")
    if (propFile.exists()) {
        propFile.inputStream().use { load(it) }
    }
}

fun signingValue(envName: String, key: String): String? {
    val fromEnv = System.getenv(envName)?.trim()
    if (!fromEnv.isNullOrEmpty()) {
        return fromEnv
    }
    return keystoreProperties.getProperty(key)?.trim()?.takeIf { it.isNotEmpty() }
}

android {
    compileSdk = 36
    namespace = "dev.drift.controller"
    defaultConfig {
        manifestPlaceholders["usesCleartextTraffic"] = "false"
        applicationId = "dev.drift.controller"
        minSdk = 26
        targetSdk = 36
        versionCode = tauriProperties.getProperty("tauri.android.versionCode", "1").toInt()
        versionName = tauriProperties.getProperty("tauri.android.versionName", "1.0")
    }
    signingConfigs {
        // Release credentials come from CI environment variables first, then
        // from the ignored keystore.properties file. Without either, the
        // release build stays unsigned and the release step must supply them.
        val releaseStoreFile = signingValue("DRIFT_ANDROID_KEYSTORE_PATH", "storeFile")
        if (releaseStoreFile != null) {
            val storePassword = signingValue("DRIFT_ANDROID_KEYSTORE_PASSWORD", "storePassword")
            val keyAlias = signingValue("DRIFT_ANDROID_KEY_ALIAS", "keyAlias")
            val keyPassword = signingValue("DRIFT_ANDROID_KEY_PASSWORD", "keyPassword")
            if (storePassword == null || keyAlias == null || keyPassword == null) {
                throw GradleException(
                    "Android release signing is partially configured. Set " +
                        "DRIFT_ANDROID_KEYSTORE_PASSWORD, DRIFT_ANDROID_KEY_ALIAS and " +
                        "DRIFT_ANDROID_KEY_PASSWORD, or use the same keys in " +
                        "src-tauri/gen/android/keystore.properties."
                )
            }
            create("release") {
                storeFile = file(releaseStoreFile)
                this.storePassword = storePassword
                this.keyAlias = keyAlias
                this.keyPassword = keyPassword
            }
        }
    }
    buildTypes {
        getByName("debug") {
            manifestPlaceholders["usesCleartextTraffic"] = "true"
            isDebuggable = true
            isJniDebuggable = true
            isMinifyEnabled = false
            packaging {
                jniLibs.keepDebugSymbols.add("*/arm64-v8a/*.so")
                jniLibs.keepDebugSymbols.add("*/armeabi-v7a/*.so")
                jniLibs.keepDebugSymbols.add("*/x86/*.so")
                jniLibs.keepDebugSymbols.add("*/x86_64/*.so")
            }
        }
        getByName("release") {
            signingConfig = signingConfigs.findByName("release")
            optimization {
               enable = true
            }
            proguardFiles(
                *fileTree(".") {
                  include("**/*.pro")
                  exclude("build/**")
                }.files.toTypedArray()
            )
        }
    }
    compileOptions {
        sourceCompatibility = JavaVersion.VERSION_1_8
        targetCompatibility = JavaVersion.VERSION_1_8
    }
    buildFeatures {
        buildConfig = true
    }
}

kotlin {
    compilerOptions {
        jvmTarget = JvmTarget.JVM_1_8
    }
}

rust {
    rootDirRel = "../../../"
}

dependencies {
    implementation("androidx.webkit:webkit:1.14.0")
    implementation("androidx.appcompat:appcompat:1.7.1")
    implementation("androidx.activity:activity-ktx:1.10.1")
    implementation("com.google.android.material:material:1.12.0")
    implementation("androidx.lifecycle:lifecycle-process:2.10.0")
    testImplementation("junit:junit:4.13.2")
    androidTestImplementation("androidx.test.ext:junit:1.1.4")
    androidTestImplementation("androidx.test.espresso:espresso-core:3.5.0")
}

apply(from = file("tauri.build.gradle.kts"))
