package cc.vzid.shortsmaker

object NativeBridge {
    init { System.loadLibrary("vz_shorts_jni") }
    external fun coreVersion(): String
}
