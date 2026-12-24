import java.io.File

plugins {
    id("com.android.application")
    id("org.jetbrains.kotlin.android")
}

// Every local/CI build gets a fresh versionCode so it installs over previous builds.
val runNumber = System.getenv("GITHUB_RUN_NUMBER")?.toIntOrNull()
val computedVersionCode = if (runNumber != null && runNumber > 0) 1000 + runNumber else 60001
val appVersionName = "5.0-test-http"

// Release signing comes from the environment (GitHub Secrets in CI).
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
    // EncryptedSharedPreferences for the ESP32 HTTP password.
    implementation("androidx.security:security-crypto:1.1.0-alpha06")

    testImplementation("junit:junit:4.13.2")
    // Real org.json in unit tests: the android.jar stub throws instead.
    testImplementation("org.json:json:20240303")
}
