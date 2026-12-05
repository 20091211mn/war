package org.warzone.startio;

import android.app.Activity;
import java.io.File;
import java.io.FileWriter;
import java.util.HashSet;
import java.util.concurrent.ConcurrentLinkedQueue;
import java.util.Set;
import org.godotengine.godot.Godot;
import org.godotengine.godot.plugin.GodotPlugin;
import org.godotengine.godot.plugin.SignalInfo;
import org.godotengine.godot.plugin.UsedByGodot;
import com.startapp.sdk.adsbase.Ad;
import com.startapp.sdk.adsbase.StartAppAd;
import com.startapp.sdk.adsbase.StartAppSDK;
import com.startapp.sdk.adsbase.adlisteners.AdDisplayListener;
import com.startapp.sdk.adsbase.adlisteners.AdEventListener;
import com.startapp.sdk.adsbase.adlisteners.NotDisplayedReason;
import com.startapp.sdk.adsbase.adlisteners.VideoListener;

// إضافة Godot 4 (Android plugin v2) تغلّف Start.io: إعلان بيني + إعلان بمكافأة + سجل أحداث (ad_event)
public class StartioPlugin extends GodotPlugin {
    private StartAppAd rewarded, inter;
    private volatile boolean rewardedReady = false;
    private volatile boolean inited = false;
    private final ConcurrentLinkedQueue<String> events = new ConcurrentLinkedQueue<>();

    public StartioPlugin(Godot godot) { super(godot); }

    @Override public String getPluginName() { return "StartioPlugin"; }

    @Override public Set<SignalInfo> getPluginSignals() {
        Set<SignalInfo> s = new HashSet<>();
        s.add(new SignalInfo("rewarded_completed"));
        s.add(new SignalInfo("rewarded_loaded"));
        s.add(new SignalInfo("rewarded_failed"));
        s.add(new SignalInfo("ad_event", String.class));
        return s;
    }

    // الأحداث تُخزَّن في قائمة ويسحبها GDScript دورياً (أضمن من الإشارات عبر الخيوط)
    private void ev(String m) {
        events.add(m);
        try {   // نسخة في ملف داخل مجلد التطبيق: تقرؤه اللعبة حتى لو فشلت استدعاءات JNI
            Activity a = getActivity();
            if (a == null) return;
            FileWriter w = new FileWriter(new File(a.getFilesDir(), "startio_java.log"), true);
            w.write(System.currentTimeMillis() + "|" + m + "\n"); w.close();
        } catch (Throwable t) { }
    }

    @Override public void onGodotSetupCompleted() { super.onGodotSetupCompleted(); ev("plugin: godot setup completed"); }
    @Override public void onGodotMainLoopStarted() { super.onGodotMainLoopStarted(); ev("plugin: main loop started"); }

    @UsedByGodot public int ping() { ev("ping called"); return 42; }

    @UsedByGodot public String poll_events() {
        StringBuilder sb = new StringBuilder();
        String m;
        while ((m = events.poll()) != null) { if (sb.length() > 0) sb.append('\n'); sb.append(m); }
        return sb.toString();
    }

    @UsedByGodot public String status() {
        return "inited=" + inited + " activity=" + (getActivity() != null) + " rewardedReady=" + rewardedReady;
    }

    @UsedByGodot public void init(final String appId) {
        final Activity a = getActivity();
        if (a == null) { ev("init: no activity"); return; }
        a.runOnUiThread(() -> {
            try { StartAppSDK.init(a, appId, false); inited = true; ev("init OK (app " + appId + ")"); }
            catch (Throwable t) { ev("init ERROR: " + t); }
        });
    }

    @UsedByGodot public void show_interstitial() {
        final Activity a = getActivity();
        if (a == null) { ev("interstitial: no activity"); return; }
        if (!inited) { ev("interstitial: SDK not initialised"); return; }
        a.runOnUiThread(() -> {
            try {
                inter = new StartAppAd(a);
                ev("interstitial: requested");
                boolean ok = inter.showAd(new AdDisplayListener() {
                    @Override public void adHidden(Ad ad) { ev("interstitial: closed"); }
                    @Override public void adDisplayed(Ad ad) { ev("interstitial: SHOWN"); }
                    @Override public void adClicked(Ad ad) { ev("interstitial: clicked"); }
                    @Override public void adNotDisplayed(Ad ad) { ev("interstitial: NOT displayed (" + ad.getNotDisplayedReason() + ")"); }
                });
                if (!ok) ev("interstitial: not ready yet (no ad loaded)");
            } catch (Throwable t) { ev("interstitial ERROR: " + t); }
        });
    }

    @UsedByGodot public void load_rewarded() {
        final Activity a = getActivity();
        if (a == null || !inited) { ev("rewarded load: SDK not ready"); return; }
        rewardedReady = false;
        a.runOnUiThread(() -> {
            try {
                rewarded = new StartAppAd(a);
                rewarded.setVideoListener(new VideoListener() {
                    @Override public void onVideoCompleted() { ev("rewarded: completed -> reward"); }
                });
                ev("rewarded: loading");
                rewarded.loadAd(StartAppAd.AdMode.REWARDED_VIDEO, new AdEventListener() {
                    @Override public void onReceiveAd(Ad ad) { rewardedReady = true; ev("rewarded: LOADED"); emitSignal("rewarded_loaded"); }
                    @Override public void onFailedToReceiveAd(Ad ad) { rewardedReady = false; ev("rewarded: load FAILED (" + ad.getErrorMessage() + ")"); emitSignal("rewarded_failed"); }
                });
            } catch (Throwable t) { ev("rewarded ERROR: " + t); emitSignal("rewarded_failed"); }
        });
    }

    @UsedByGodot public boolean rewarded_ready() { return rewardedReady; }

    @UsedByGodot public void show_rewarded() {
        final Activity a = getActivity();
        if (a == null || rewarded == null || !rewardedReady) { ev("rewarded show: not ready"); return; }
        rewardedReady = false;
        a.runOnUiThread(() -> { try { boolean ok = rewarded.showAd(); ev("rewarded: show -> " + ok); } catch (Throwable t) { ev("rewarded ERROR: " + t); } });
    }
}
