package org.warzone.startio;

import android.app.Activity;
import java.io.File;
import java.io.FileWriter;
import java.util.concurrent.ConcurrentLinkedQueue;
import com.startapp.sdk.adsbase.Ad;
import com.startapp.sdk.adsbase.StartAppAd;
import com.startapp.sdk.adsbase.StartAppSDK;
import com.startapp.sdk.adsbase.adlisteners.AdDisplayListener;
import com.startapp.sdk.adsbase.adlisteners.AdEventListener;
import com.startapp.sdk.adsbase.adlisteners.VideoListener;
import com.startapp.sdk.ads.banner.Banner;
import com.startapp.sdk.ads.banner.BannerListener;
import android.view.Gravity;
import android.view.View;
import android.widget.FrameLayout;

// جسر ثابت (static) يُستدعى من GDScript عبر JavaClassWrapper (بدون تسجيل GodotPlugin).
public final class Bridge {
    private Bridge() {}
    private static StartAppAd rewarded, inter;
    private static volatile boolean rewardedReady = false, inited = false;
    private static final ConcurrentLinkedQueue<String> events = new ConcurrentLinkedQueue<>();

    private static void ev(Activity a, String m) {
        events.add(m);
        try {
            if (a == null) return;
            FileWriter w = new FileWriter(new File(a.getFilesDir(), "startio_java.log"), true);
            w.write(System.currentTimeMillis() + "|" + m + "\n"); w.close();
        } catch (Throwable t) { }
    }

    public static String ping() { return "pong"; }

    public static String pollEvents() {
        StringBuilder sb = new StringBuilder();
        String m;
        while ((m = events.poll()) != null) { if (sb.length() > 0) sb.append('\n'); sb.append(m); }
        return sb.toString();
    }

    public static String status() { return "inited=" + inited + " rewardedReady=" + rewardedReady; }

    private static volatile boolean interReady = false, interLoading = false, pendingShow = false;

    public static void initSdk(final Activity a, final String appId, final boolean test) {
        if (a == null) { events.add("init: no activity"); return; }
        a.runOnUiThread(() -> {
            try {
                ev(a, "init start (test=" + test + ")");
                StartAppSDK.init(a, appId, false); ev(a, "init() returned"); StartAppSDK.setTestAdsEnabled(test); inited = true; ev(a, "init OK (app " + appId + ", test=" + test + ")");
                preloadInter(a);
            } catch (Throwable t) { ev(a, "init ERROR: " + t); }
        });
    }

    // تحميل مسبق للإعلان البيني (يلزم قبل العرض، وإلا AD_NOT_READY)
    private static void preloadInter(final Activity a) {
        if (interLoading || interReady) return;
        interLoading = true;
        try {
            inter = new StartAppAd(a);
            ev(a, "interstitial: loading");
            inter.loadAd(StartAppAd.AdMode.AUTOMATIC, new AdEventListener() {
                @Override public void onReceiveAd(Ad ad) {
                    interLoading = false; interReady = true; ev(a, "interstitial: LOADED");
                    if (pendingShow) { pendingShow = false; displayInter(a); }
                }
                @Override public void onFailedToReceiveAd(Ad ad) {
                    interLoading = false; pendingShow = false; ev(a, "interstitial: load FAILED (" + ad.getErrorMessage() + ")");
                }
            });
        } catch (Throwable t) { interLoading = false; ev(a, "interstitial load ERROR: " + t); }
    }

    private static void displayInter(final Activity a) {
        try {
            interReady = false;
            boolean ok = inter.showAd(new AdDisplayListener() {
                @Override public void adHidden(Ad ad) { ev(a, "interstitial: closed"); preloadInter(a); }
                @Override public void adDisplayed(Ad ad) { ev(a, "interstitial: SHOWN"); }
                @Override public void adClicked(Ad ad) { ev(a, "interstitial: clicked"); }
                @Override public void adNotDisplayed(Ad ad) { ev(a, "interstitial: NOT displayed (" + ad.getNotDisplayedReason() + ")"); preloadInter(a); }
            });
            if (!ok) { ev(a, "interstitial: showAd returned false"); preloadInter(a); }
        } catch (Throwable t) { ev(a, "interstitial ERROR: " + t); }
    }

    // wait=true (زر الاختبار): إن لم يكن جاهزاً يُحمَّل ثم يُعرض فور وصوله
    public static void showInterstitial(final Activity a, final boolean wait) {
        if (a == null) { events.add("interstitial: no activity"); return; }
        if (!inited) { ev(a, "interstitial: SDK not initialised"); return; }
        a.runOnUiThread(() -> {
            if (interReady) { ev(a, "interstitial: showing"); displayInter(a); }
            else {
                ev(a, wait ? "interstitial: not loaded yet, will show when loaded" : "interstitial: not loaded yet (skipped), loading for next time");
                pendingShow = wait; preloadInter(a);
            }
        });
    }

    public static void loadRewarded(final Activity a) {
        if (a == null || !inited) { events.add("rewarded load: SDK not ready"); return; }
        rewardedReady = false;
        a.runOnUiThread(() -> {
            try {
                rewarded = new StartAppAd(a);
                rewarded.setVideoListener(new VideoListener() {
                    @Override public void onVideoCompleted() { ev(a, "rewarded: completed -> reward"); }
                });
                ev(a, "rewarded: loading");
                rewarded.loadAd(StartAppAd.AdMode.REWARDED_VIDEO, new AdEventListener() {
                    @Override public void onReceiveAd(Ad ad) { rewardedReady = true; ev(a, "rewarded: LOADED"); }
                    @Override public void onFailedToReceiveAd(Ad ad) { rewardedReady = false; ev(a, "rewarded: load FAILED (" + ad.getErrorMessage() + ")"); }
                });
            } catch (Throwable t) { ev(a, "rewarded ERROR: " + t); }
        });
    }

    public static boolean isRewardedReady() { return rewardedReady; }

    public static void showRewarded(final Activity a) {
        if (a == null || rewarded == null || !rewardedReady) { events.add("rewarded show: not ready"); return; }
        rewardedReady = false;
        a.runOnUiThread(() -> { try { boolean ok = rewarded.showAd(); ev(a, "rewarded: show -> " + ok); } catch (Throwable t) { ev(a, "rewarded ERROR: " + t); } });
    }

    // ---- بانر سفلي (يُضاف فوق واجهة اللعبة) ----
    private static Banner banner;
    public static void showBanner(final Activity a) {
        if (a == null) { events.add("banner: no activity"); return; }
        if (!inited) { ev(a, "banner: SDK not initialised"); return; }
        a.runOnUiThread(() -> {
            try {
                if (banner != null) { banner.setVisibility(View.VISIBLE); ev(a, "banner: shown again"); return; }
                banner = new Banner(a, new BannerListener() {
                    @Override public void onReceiveAd(View v) { ev(a, "banner: LOADED"); }
                    @Override public void onFailedToReceiveAd(View v) { ev(a, "banner: load FAILED (no fill or error)"); }
                    @Override public void onImpression(View v) { ev(a, "banner: IMPRESSION (counted)"); }
                    @Override public void onClick(View v) { ev(a, "banner: clicked"); }
                });
                FrameLayout.LayoutParams lp = new FrameLayout.LayoutParams(
                    FrameLayout.LayoutParams.WRAP_CONTENT, FrameLayout.LayoutParams.WRAP_CONTENT,
                    Gravity.BOTTOM | Gravity.CENTER_HORIZONTAL);
                a.addContentView(banner, lp);
                ev(a, "banner: requested");
            } catch (Throwable t) { ev(a, "banner ERROR: " + t); }
        });
    }
    public static void hideBanner(final Activity a) {
        if (a == null) return;
        a.runOnUiThread(() -> { try { if (banner != null) { banner.setVisibility(View.GONE); ev(a, "banner: hidden"); } } catch (Throwable t) { } });
    }
}
