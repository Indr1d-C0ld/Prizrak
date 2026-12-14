// Nessuna libreria oltre alla piattaforma Android: l'unico plugin è quello di Android (Kotlin incluso in AGP 9).
buildscript {
  repositories {
    google()
    mavenCentral()
  }
  dependencies {
    // AGP 9.0.1 chiederebbe Kotlin 2.2.10; si fissa la 2.3.20, già nella cache di Gradle di Melchior
    // (così la build passa con --offline, senza scaricare nulla).
    classpath("org.jetbrains.kotlin:kotlin-gradle-plugin:2.3.20")
  }
}
plugins {
  id("com.android.application") version "9.0.1" apply false
}
