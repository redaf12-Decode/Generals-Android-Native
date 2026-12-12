pluginManagement {
    repositories {
        google()
        gradlePluginPortal()
        // Google's mirror of Maven Central; repo.maven.apache.org rate-limits shared CI
        // runners with HTTP 429. Keep mavenCentral() as the fallback.
        maven("https://maven-central.storage-download.googleapis.com/maven2/")
        mavenCentral()
    }
}

dependencyResolutionManagement {
    repositoriesMode.set(RepositoriesMode.FAIL_ON_PROJECT_REPOS)
    repositories {
        google()
        maven("https://maven-central.storage-download.googleapis.com/maven2/")
        mavenCentral()
    }
}

rootProject.name = "GeneralsXAndroid"
include(":app")
