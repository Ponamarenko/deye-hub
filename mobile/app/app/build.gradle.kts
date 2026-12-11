plugins {
    id("com.android.application")
    id("org.jetbrains.kotlin.android")
}

android {
    namespace = "ua.deyehub.shell"
    compileSdk = 34

    defaultConfig {
        applicationId = "ua.deyehub.shell"
        minSdk = 24
        targetSdk = 34
        versionCode = 13
        versionName = "0.11.0"
    }

    buildTypes {
        release {
            isMinifyEnabled = false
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
}
