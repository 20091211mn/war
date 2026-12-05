package org.warzone.startio;

import android.app.Activity;
import java.util.HashSet;
import java.util.Set;
import org.godotengine.godot.Godot;
import org.godotengine.godot.plugin.GodotPlugin;
import org.godotengine.godot.plugin.SignalInfo;
import org.godotengine.godot.plugin.UsedByGodot;
import com.startapp.sdk.adsbase.Ad;
import com.startapp.sdk.adsbase.StartAppAd;
import com.startapp.sdk.adsbase.StartAppSDK;
import com.startapp.sdk.adsbase.adlisteners.AdEventListener;
import com.startapp.sdk.adsbase.adlisteners.VideoListener;

// إضافة Godot 4 (Android plugin v2) تغلّف Start.io: إعلان بيني + إعلان بمكافأة
public class StartioPlugin extends GodotPlugin {
    private StartAppAd rewarded;
    private volatile boolean rewardedReady = false;
    private boolean inited = false;

    public StartioPlugin(Godot godot) { super(godot); }

    @Override public String getPluginName() { return "StartioPlugin"; }

    @Override public Set<SignalInfo> getPluginSignals() {
        Set<SignalInfo> s = new HashSet<>();
        s.add(new SignalInfo("rewarded_completed"));
        s.add(new SignalInfo("rewarded_loaded"));
        s.add(new SignalInfo("rewarded_failed"));
        return s;
    }

    @UsedByGodot public void init(final String appId) {
        final Activity a = getActivity();
        if (a == null) return;
        a.runOnUiThread(() -> {
            try { StartAppSDK.init(a, appId, false); inited = true; } catch (Throwable t) { }
        });
    }

    @UsedByGodot public void show_interstitial() {
        final Activity a = getActivity();
        if (a == null || !inited) return;
        a.runOnUiThread(() -> { try { StartAppAd.showAd(a); } catch (Throwable t) { } });
    }

    @UsedByGodot public void load_rewarded() {
        final Activity a = getActivity();
        if (a == null || !inited) return;
        rewardedReady = false;
        a.runOnUiThread(() -> {
            try {
                rewarded = new StartAppAd(a);
                rewarded.setVideoListener(new VideoListener() {
                    @Override public void onVideoCompleted() { emitSignal("rewarded_completed"); }
                });
                rewarded.loadAd(StartAppAd.AdMode.REWARDED_VIDEO, new AdEventListener() {
                    @Override public void onReceiveAd(Ad ad) { rewardedReady = true; emitSignal("rewarded_loaded"); }
                    @Override public void onFailedToReceiveAd(Ad ad) { rewardedReady = false; emitSignal("rewarded_failed"); }
                });
            } catch (Throwable t) { emitSignal("rewarded_failed"); }
        });
    }

    @UsedByGodot public boolean rewarded_ready() { return rewardedReady; }

    @UsedByGodot public void show_rewarded() {
        final Activity a = getActivity();
        if (a == null || rewarded == null || !rewardedReady) return;
        rewardedReady = false;
        a.runOnUiThread(() -> { try { rewarded.showAd(); } catch (Throwable t) { } });
    }
}
