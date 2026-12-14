plugins {
  id("com.android.application")
}

android {
  namespace = "it.melchior.prizrak.tablet"
  // I template scrivono compileSdk = 37, che non si risolve (la piattaforma è android-37.0).
  compileSdk { version = release(37) { minorApiLevel = 0 } }
  defaultConfig {
    applicationId = "it.melchior.prizrak.tablet"
    minSdk = 26
    targetSdk = 36
    versionCode = 1
    versionName = "1.0"
  }
  compileOptions {
    sourceCompatibility = JavaVersion.VERSION_17
    targetCompatibility = JavaVersion.VERSION_17
  }
  buildFeatures {
    buildConfig = false
    aidl = false
    shaders = false
  }
}
