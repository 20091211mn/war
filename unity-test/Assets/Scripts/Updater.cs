using System.Collections;
using System.IO;
using UnityEngine;
using UnityEngine.Networking;

// تحديث داخل اللعبة: ينزّل APK من GitHub Releases ويفتح مثبّت أندرويد مباشرة بلا متصفح
public partial class Game
{
    string updApk = "";
    public int updState;          // 0 خامل، 1 تنزيل، 2 جاهز/تثبيت، 3 فشل
    public float updProg;

    public string UpdLabel
    {
        get
        {
            switch (updState)
            {
                case 1: return "Downloading update  " + Mathf.RoundToInt(updProg * 100f) + "%";
                case 2: return "Installing...  tap again if nothing opens";
                case 3: return "Update failed  (tap to retry)";
                default: return updMsg + "  (tap to update)";
            }
        }
    }

    void UpdTap()
    {
        if (updState == 1) return;
        if (updState == 2 && File.Exists(UpdPath())) { InstallApk(); return; }
        if (Application.platform != RuntimePlatform.Android || string.IsNullOrEmpty(updApk)) { Application.OpenURL(updLink); return; }
        StartCoroutine(DownloadApk());
    }

    string UpdPath() { return Path.Combine(Application.persistentDataPath, "warzone-update.apk"); }

    IEnumerator DownloadApk()
    {
        updState = 1; updProg = 0f;
        string path = UpdPath(), tmp = path + ".part";
        try { if (File.Exists(tmp)) File.Delete(tmp); if (File.Exists(path)) File.Delete(path); } catch { }
        using (var rq = UnityWebRequest.Get(updApk))
        {
            rq.downloadHandler = new DownloadHandlerFile(tmp) { removeFileOnAbort = true };
            rq.redirectLimit = 10;
            var op = rq.SendWebRequest();
            while (!op.isDone) { updProg = rq.downloadProgress; yield return null; }
            if (rq.result != UnityWebRequest.Result.Success || !File.Exists(tmp) || new FileInfo(tmp).Length < 1000000) { updState = 3; yield break; }
        }
        try { File.Move(tmp, path); } catch { updState = 3; yield break; }
        updState = 2; InstallApk();
    }

    void InstallApk()
    {
#if UNITY_ANDROID && !UNITY_EDITOR
        try
        {
            var up = new AndroidJavaClass("com.unity3d.player.UnityPlayer");
            var act = up.GetStatic<AndroidJavaObject>("currentActivity");
            string pkg = act.Call<string>("getPackageName");
            var pm = act.Call<AndroidJavaObject>("getPackageManager");
            // أندرويد 8+: يلزم إذن "تثبيت من هذا التطبيق" مرة واحدة
            if (!pm.Call<bool>("canRequestPackageInstalls"))
            {
                var uri0 = new AndroidJavaClass("android.net.Uri").CallStatic<AndroidJavaObject>("parse", "package:" + pkg);
                var st = new AndroidJavaObject("android.content.Intent", "android.settings.MANAGE_UNKNOWN_APP_SOURCES", uri0);
                act.Call("startActivity", st);
                return;
            }
            var file = new AndroidJavaObject("java.io.File", UpdPath());
            var uri = new AndroidJavaClass("androidx.core.content.FileProvider").CallStatic<AndroidJavaObject>("getUriForFile", act, pkg + ".updprovider", file);
            var it = new AndroidJavaObject("android.content.Intent", "android.intent.action.VIEW");
            it.Call<AndroidJavaObject>("setDataAndType", uri, "application/vnd.android.package-archive");
            it.Call<AndroidJavaObject>("addFlags", 1 | 268435456); // READ_URI_PERMISSION | NEW_TASK
            act.Call("startActivity", it);
        }
        catch (System.Exception e) { Debug.LogWarning("install: " + e.Message); updState = 3; if (!string.IsNullOrEmpty(updLink)) Application.OpenURL(updLink); }
#endif
    }
}
