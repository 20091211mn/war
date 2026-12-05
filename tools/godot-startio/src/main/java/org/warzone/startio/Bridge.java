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

    public static void initSdk(final Activity a, final String appId) {
        if (a == null) { events.add("init: no activity"); return; }
        a.runOnUiThread(() -> {
            try { StartAppSDK.init(a, appId, false); inited = true; ev(a, "init OK (app " + appId + ")"); }
            catch (Throwable t) { ev(a, "init ERROR: " + t); }
        });
    }

    public static void showInterstitial(final Activity a) {
        if (a == null) { events.add("interstitial: no activity"); return; }
        if (!inited) { ev(a, "interstitial: SDK not initialised"); return; }
        a.runOnUiThread(() -> {
            try {
                inter = new StartAppAd(a);
                ev(a, "interstitial: requested");
                boolean ok = inter.showAd(new AdDisplayListener() {
                    @Override public void adHidden(Ad ad) { ev(a, "interstitial: closed"); }
                    @Override public void adDisplayed(Ad ad) { ev(a, "interstitial: SHOWN"); }
                    @Override public void adClicked(Ad ad) { ev(a, "interstitial: clicked"); }
                    @Override public void adNotDisplayed(Ad ad) { ev(a, "interstitial: NOT displayed (" + ad.getNotDisplayedReason() + ")"); }
                });
                if (!ok) ev(a, "interstitial: not ready yet (no ad loaded)");
            } catch (Throwable t) { ev(a, "interstitial ERROR: " + t); }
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
}
