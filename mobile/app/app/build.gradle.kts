import java.io.File

plugins {
    id("com.android.application")
    id("org.jetbrains.kotlin.android")
}

// versionCode = CI run number + offset, so every build installs over the old app.
// A local build without GITHUB_RUN_NUMBER falls back to 16.
val runNumber = System.getenv("GITHUB_RUN_NUMBER")?.toIntOrNull()
val computedVersionCode = if (runNumber != null && runNumber > 0) 1000 + runNumber else 16
val appVersionName = "0.12.0"

// Release signing comes from the environment (GitHub Secrets in CI):
//   ANDROID_KEYSTORE_FILE (path to the .jks), ANDROID_KEYSTORE_PASSWORD,
//   ANDROID_KEY_ALIAS, ANDROID_KEY_PASSWORD.
// The key itself is never in this repository. Without these values the build
// falls back to the debug key, as before.
val keystorePath = System.getenv("ANDROID_KEYSTORE_FILE").orEmpty()
val keystorePassword = System.getenv("ANDROID_KEYSTORE_PASSWORD").orEmpty()
val keyAliasName = System.getenv("ANDROID_KEY_ALIAS").orEmpty()
val keyPasswordValue = System.getenv("ANDROID_KEY_PASSWORD").orEmpty().ifEmpty { keystorePassword }
val hasReleaseKey = keystorePath.isNotEmpty() && File(keystorePath).exists() &&
    keystorePassword.isNotEmpty() && keyAliasName.isNotEmpty()

android {
    namespace = "ua.deyehub.shell"
    compileSdk = 34

    defaultConfig {
        applicationId = "ua.deyehub.shell"
        minSdk = 24
        targetSdk = 34
        versionCode = computedVersionCode
        versionName = appVersionName
        testInstrumentationRunner = "androidx.test.runner.AndroidJUnitRunner"
    }

    signingConfigs {
        if (hasReleaseKey) {
            create("release") {
                storeFile = File(keystorePath)
                storePassword = keystorePassword
                keyAlias = keyAliasName
                keyPassword = keyPasswordValue
            }
        }
    }

    buildTypes {
        release {
            isMinifyEnabled = false
            if (hasReleaseKey) signingConfig = signingConfigs.getByName("release")
        }
        debug {
            // With the secrets present the debug APK gets the same key as the
            // release one, so an update installs over the previous build.
            if (hasReleaseKey) signingConfig = signingConfigs.getByName("release")
        }
    }

    compileOptions {
        sourceCompatibility = JavaVersion.VERSION_17
        targetCompatibility = JavaVersion.VERSION_17
    }

    kotlinOptions {
        jvmTarget = "17"
    }
}

dependencies {
    // WebViewAssetLoader: serves assets on an https origin so ES modules load.
    implementation("androidx.webkit:webkit:1.12.1")
    // Own camera scanner: CameraX preview + bundled ML Kit model.
    // No Google Play services needed, so the camera opens on any phone.
    implementation("androidx.activity:activity:1.9.0")
    implementation("androidx.camera:camera-camera2:1.3.4")
    implementation("androidx.camera:camera-lifecycle:1.3.4")
    implementation("androidx.camera:camera-view:1.3.4")
    implementation("com.google.mlkit:barcode-scanning:17.2.0")
    // EncryptedSharedPreferences for the MQTT password and the pairing token.
    implementation("androidx.security:security-crypto:1.1.0-alpha06")

    testImplementation("junit:junit:4.13.2")
    // Real org.json in unit tests: the android.jar stub throws instead.
    testImplementation("org.json:json:20240303")
}
