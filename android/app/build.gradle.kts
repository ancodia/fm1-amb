plugins {
    id("com.android.application")
    id("org.jetbrains.kotlin.android")
}

android {
    namespace = "dev.ancodia.kharayo"
    compileSdk = 35
    defaultConfig {
        applicationId = "dev.ancodia.kharayo"
        minSdk = 29
        targetSdk = 35
        versionCode = 1
        versionName = "0.1"
    }
    buildTypes { release { isMinifyEnabled = false } }
    compileOptions { sourceCompatibility = JavaVersion.VERSION_17; targetCompatibility = JavaVersion.VERSION_17 }
    kotlinOptions { jvmTarget = "17" }
    // the editor is web/editor, served from the app's assets as /assets/editor/ (no copy is kept in the app's sources)
    sourceSets["main"].assets.srcDir(layout.buildDirectory.dir("editor-assets"))
}

val copyEditor by tasks.registering(Copy::class) {
    from("../../web/editor") { exclude("sw.js", "manifest.webmanifest") }
    into(layout.buildDirectory.dir("editor-assets/editor"))
}
tasks.matching { it.name.startsWith("merge") && it.name.endsWith("Assets") }.configureEach { dependsOn(copyEditor) }
tasks.matching { it.name.startsWith("lint") }.configureEach { dependsOn(copyEditor) }

dependencies {
    implementation("androidx.webkit:webkit:1.12.1")
}
