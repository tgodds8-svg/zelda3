import java.io.File

plugins {
    id("com.android.application")
    id("org.jetbrains.kotlin.android")
}

// SDL2 comes from the release tarball (see ../README.md). CI extracts it to
// <repo root>/SDL2-2.32.10; override with -PsdlDir=<path> if yours is elsewhere.
val sdlDir: File = providers.gradleProperty("sdlDir").orNull?.let { File(it) }
    ?: File(rootDir, "../SDL2-2.32.10")
if (!sdlDir.resolve("android-project/app/src/main/java/org/libsdl/app/SDLActivity.java").isFile) {
    throw GradleException(
        "SDL2 not found at ${sdlDir.absolutePath} — download SDL2-2.32.10 " +
            "and extract it next to the android/ directory (see android/README.md)."
    )
}

android {
    namespace = "com.thekeeper.game"
    compileSdk = 34

    buildFeatures {
        buildConfig = true
    }

    defaultConfig {
        applicationId = "com.thekeeper.game"
        minSdk = 26
        targetSdk = 34
        versionCode = 2
        versionName = "0.1.1"

        // Baked into BuildConfig so the launcher can show exactly which
        // build is installed (CI passes -PkeeperCommit / -PkeeperBuildDate).
        val keeperCommit = providers.gradleProperty("keeperCommit").orNull ?: "unknown"
        val keeperBuildDate = providers.gradleProperty("keeperBuildDate").orNull ?: "unknown"
        buildConfigField("String", "KEEPER_COMMIT", "\"$keeperCommit\"")
        buildConfigField("String", "KEEPER_BUILD_DATE", "\"$keeperBuildDate\"")

        ndk {
            abiFilters += "arm64-v8a"
        }

        externalNativeBuild {
            cmake {
                arguments("-DSDL2_DIR=${sdlDir.absolutePath}")
            }
        }
    }

    buildTypes {
        getByName("debug") {
            isDebuggable = true
            isMinifyEnabled = false
        }
        getByName("release") {
            isMinifyEnabled = false
        }
    }

    externalNativeBuild {
        cmake {
            path = file("src/main/cpp/CMakeLists.txt")
            version = "3.22.1"
        }
    }

    // Pinned so CI and local builds use the same toolchain. Gradle
    // downloads the NDK/CMake automatically when they are missing.
    ndkVersion = "27.2.12479018"

    compileOptions {
        sourceCompatibility = JavaVersion.VERSION_17
        targetCompatibility = JavaVersion.VERSION_17
    }

    kotlinOptions {
        jvmTarget = "17"
    }

    sourceSets {
        getByName("main") {
            // Compile SDL's Android Java sources straight from the SDL tree,
            // the way SDL's own android-project does it. No SDL files are
            // copied into this repo.
            java.srcDirs(
                "src/main/java",
                "${sdlDir.absolutePath}/android-project/app/src/main/java"
            )
        }
    }
}

dependencies {
    // ActivityResultContracts (ROM picker) without pulling in appcompat.
    implementation("androidx.activity:activity-ktx:1.9.3")
    implementation("androidx.core:core-ktx:1.13.1")
}
