# RideDial proguard rules.
# Kotlinx Serialization keeps its generated serializers via @Serializable;
# see https://github.com/Kotlin/kotlinx.serialization for canonical R8 rules.
-keepattributes *Annotation*, InnerClasses
-dontnote kotlinx.serialization.AnnotationsKt

-keepclasseswithmembers class com.ridedial.domain.model.** {
    *** Companion;
}
-keepclasseswithmembers class com.ridedial.domain.model.** {
    kotlinx.serialization.KSerializer serializer(...);
}
-keep,includedescriptorclasses class com.ridedial.domain.model.**$$serializer { *; }
-keepclassmembers class com.ridedial.domain.model.** {
    ** Companion;
}

# Room
-keep class * extends androidx.room.RoomDatabase
