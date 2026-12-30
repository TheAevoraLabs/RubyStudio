# Keep explicit JNI bridge entry points and native library loader class.
-keep class in.aevora.rubylight.nativebridge.RubyNativeBridge { *; }
-keepclasseswithmembernames,includedescriptorclasses class * {
    native <methods>;
}
# Preserve line numbers for clean crash diagnostics.
-keepattributes SourceFile,LineNumberTable
