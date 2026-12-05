using System;
using UnityEngine;

// إعلانات Start.io (SDK أندرويد عبر Maven) تُستدعى بالانعكاس JNI. تعمل على أندرويد فقط؛
// أي فشل (صنف مفقود/لا إعلان) يُبتلع ولا يوقف اللعبة.
public static class Ads
{
    public const string AppId = "211166213";
    public static string Status = "ADS: off";
    static int deaths; static float lastShow = -999f; const float MinGap = 60f;
    static Action onReward; static volatile bool rewardFlag, loadedFlag, failedFlag;
    static bool ready;

    public static bool Enabled { get { return AppId != "" && Application.platform == RuntimePlatform.Android; } }
    public static bool RewardedReady { get { return ready && loadedFlag; } }

#if UNITY_ANDROID && !UNITY_EDITOR
    const string P = "com.startapp.sdk.adsbase.";
    static AndroidJavaObject act, rewardedAd;

    static AndroidJavaObject Activity()
    {
        if (act == null) act = new AndroidJavaClass("com.unity3d.player.UnityPlayer").GetStatic<AndroidJavaObject>("currentActivity");
        return act;
    }

    public static void Init()
    {
        if (!Enabled) return;
        try
        {
            var a = Activity();
            a.Call("runOnUiThread", new AndroidJavaRunnable(() =>
            {
                try
                {
                    new AndroidJavaClass(P + "StartAppSDK").CallStatic("init", a, AppId, false);
                    ready = true; Status = "ADS: init OK";
                }
                catch (Exception e) { Status = "ADS: init error: " + e.Message; }
            }));
        }
        catch (Exception e) { Status = "ADS: init error: " + e.Message; }
    }

    static void Ui(Action f)
    {
        try { Activity().Call("runOnUiThread", new AndroidJavaRunnable(() => { try { f(); } catch (Exception e) { Status = "ADS: " + e.Message; } })); }
        catch (Exception e) { Status = "ADS: " + e.Message; }
    }

    // إعلان بيني: يتجاهل إن لم يكن جاهزاً، ولا يتكرر أقل من دقيقة
    static void ShowInter()
    {
        if (!Enabled || !ready || Time.realtimeSinceStartup - lastShow < MinGap) return;
        lastShow = Time.realtimeSinceStartup;
        Ui(() => new AndroidJavaClass(P + "StartAppAd").CallStatic<bool>("showAd", Activity()));
    }

    class Cb : AndroidJavaProxy
    {
        public Cb(string iface) : base(iface) { }
        public void onReceiveAd(AndroidJavaObject ad) { loadedFlag = true; failedFlag = false; Status = "ADS: rewarded loaded"; }
        public void onFailedToReceiveAd(AndroidJavaObject ad) { failedFlag = true; Status = "ADS: rewarded load failed"; }
        public void onVideoCompleted() { rewardFlag = true; }
    }

    static AndroidJavaProxy Proxy(params string[] names)
    {
        foreach (var n in names) { try { return new Cb(n); } catch { } }
        return null;
    }

    static void LoadRewarded()
    {
        loadedFlag = false; failedFlag = false;
        Ui(() =>
        {
            rewardedAd = new AndroidJavaObject(P + "StartAppAd", Activity());
            var vl = Proxy(P + "VideoListener", P + "adlisteners.VideoListener");
            if (vl != null) rewardedAd.Call("setVideoListener", vl);
            var mode = new AndroidJavaClass(P + "StartAppAd$AdMode").GetStatic<AndroidJavaObject>("REWARDED_VIDEO");
            var el = Proxy(P + "adlisteners.AdEventListener", P + "AdEventListener");
            if (el != null) rewardedAd.Call<bool>("loadAd", mode, el); else rewardedAd.Call<bool>("loadAd", mode);
        });
    }

    public static void ShowRewarded(Action onDone)
    {
        if (!Enabled || !ready) return;
        if (!loadedFlag) { LoadRewarded(); return; }
        onReward = onDone; loadedFlag = false; lastShow = Time.realtimeSinceStartup;
        Ui(() => rewardedAd.Call<bool>("showAd"));
    }

    // تُستدعى كل إطار من اللعبة: تنفّذ المكافأة على خيط Unity وتجهّز التالي
    public static void Tick()
    {
        if (rewardFlag) { rewardFlag = false; var a = onReward; onReward = null; if (a != null) a(); LoadRewarded(); }
        if (ready && rewardedAd == null && !failedFlag) LoadRewarded();
    }
#else
    public static void Init() { Status = "ADS: disabled (not Android)"; }
    static void ShowInter() { }
    public static void ShowRewarded(Action onDone) { }
    public static void Tick() { }
#endif

    // إعلان بيني بعد كل 3 وفيات للاعب
    public static void PlayerDied() { deaths++; if (deaths % 3 == 0) ShowInter(); }
    // إعلان بيني عند نهاية الجولة
    public static void RoundEnded() { ShowInter(); }
}
