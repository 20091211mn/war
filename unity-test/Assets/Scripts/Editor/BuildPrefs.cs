#if UNITY_EDITOR
using UnityEditor;
using UnityEditor.Build;
using UnityEditor.Build.Reporting;
using UnityEngine;

// إعدادات البناء قبل كل بناء: اتجاه أفقي فقط (لتفادي شاشة البداية العمودية) وإخفاء شعار Unity إن سمح الإصدار
public class BuildPrefs : IPreprocessBuildWithReport
{
    public int callbackOrder => -800;
    public void OnPreprocessBuild(BuildReport report) { Apply(); }
    [InitializeOnLoadMethod] static void OnLoad() { EditorApplication.delayCall += Apply; }
    static void Apply()
    {
        try
        {
            PlayerSettings.defaultInterfaceOrientation = UIOrientation.AutoRotation;
            PlayerSettings.allowedAutorotateToPortrait = false; PlayerSettings.allowedAutorotateToPortraitUpsideDown = false;
            PlayerSettings.allowedAutorotateToLandscapeLeft = true; PlayerSettings.allowedAutorotateToLandscapeRight = true;
        }
        catch (System.Exception e) { Debug.LogWarning("[BuildPrefs] orientation: " + e.Message); }
        try { PlayerSettings.SplashScreen.show = false; PlayerSettings.SplashScreen.showUnityLogo = false; }
        catch (System.Exception e) { Debug.LogWarning("[BuildPrefs] splash: " + e.Message); }
        // متطلبات Google Play: IL2CPP + ARM64 + أحدث API مستهدف
        try
        {
            PlayerSettings.SetScriptingBackend(NamedBuildTarget.Android, ScriptingImplementation.IL2CPP);
            PlayerSettings.Android.targetArchitectures = AndroidArchitecture.ARM64;
            PlayerSettings.Android.targetSdkVersion = AndroidSdkVersions.AndroidApiLevelAuto;
            if (PlayerSettings.Android.minSdkVersion < AndroidSdkVersions.AndroidApiLevel24) PlayerSettings.Android.minSdkVersion = AndroidSdkVersions.AndroidApiLevel24;
        }
        catch (System.Exception e) { Debug.LogWarning("[BuildPrefs] android: " + e.Message); }
    }
}
#endif
