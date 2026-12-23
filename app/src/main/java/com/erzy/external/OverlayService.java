package com.erzy.external;
import android.app.Service; import android.content.Intent; import android.graphics.PixelFormat;
import android.os.Handler; import android.os.IBinder; import android.os.Looper;
import android.view.Gravity; import android.view.SurfaceHolder; import android.view.SurfaceView;
import android.view.WindowManager; import java.io.BufferedReader; import java.io.FileReader;
public class OverlayService extends Service {
    static { System.loadLibrary("erzy"); }
    private SurfaceView surface; private WindowManager wm;
    private Handler handler = new Handler(Looper.getMainLooper());
    private boolean attached = false;
    private static final String GAME_PKG = "com.ScarletWork.CounterFlame";
    @Override public void onCreate() {
        super.onCreate();
        wm = (WindowManager) getSystemService(WINDOW_SERVICE);
        surface = new SurfaceView(this);
        surface.getHolder().setFormat(PixelFormat.TRANSLUCENT);
        surface.getHolder().addCallback(new SurfaceHolder.Callback() {
            public void surfaceCreated(SurfaceHolder h) { nativeSetSurface(h.getSurface()); }
            public void surfaceChanged(SurfaceHolder h, int f, int w, int ht) {}
            public void surfaceDestroyed(SurfaceHolder h) { nativeDestroySurface(); }
        });
        handler.post(checkGameLoop);
    }
    private final Runnable checkGameLoop = new Runnable() {
        @Override public void run() {
            if (!attached && isGameReady()) { attachOverlay(); attached = true; }
            handler.postDelayed(this, 1000);
        }
    };
    private boolean isGameReady() {
        int pid = getPid(GAME_PKG);
        if (pid <= 0) return false;
        try (BufferedReader br = new BufferedReader(new FileReader("/proc/" + pid + "/maps"))) {
            String line;
            while ((line = br.readLine()) != null) {
                if (line.contains("libil2cpp.so") || line.contains("libunity.so")) return true;
            }
        } catch (Exception ignored) {}
        return false;
    }
    private int getPid(String pkg) {
        try {
            for (java.io.File f : new java.io.File("/proc").listFiles()) {
                if (!f.isDirectory() || !f.getName().matches("\\d+")) continue;
                String cmd = readFile(f.getAbsolutePath() + "/cmdline").trim();
                if (cmd.equals(pkg)) return Integer.parseInt(f.getName());
            }
        } catch (Exception ignored) {}
        return -1;
    }
    private String readFile(String path) {
        try (BufferedReader br = new BufferedReader(new FileReader(path))) {
            StringBuilder sb = new StringBuilder(); String line;
            while ((line = br.readLine()) != null) sb.append(line);
            return sb.toString();
        } catch (Exception e) { return ""; }
    }
    private void attachOverlay() {
        WindowManager.LayoutParams lp = new WindowManager.LayoutParams(
            WindowManager.LayoutParams.MATCH_PARENT, WindowManager.LayoutParams.MATCH_PARENT,
            WindowManager.LayoutParams.TYPE_APPLICATION_OVERLAY,
            WindowManager.LayoutParams.FLAG_NOT_FOCUSABLE
                | WindowManager.LayoutParams.FLAG_NOT_TOUCH_MODAL
                | WindowManager.LayoutParams.FLAG_LAYOUT_IN_SCREEN,
            PixelFormat.TRANSLUCENT);
        lp.gravity = Gravity.TOP | Gravity.START;
        wm.addView(surface, lp);
    }
    @Override public void onDestroy() {
        handler.removeCallbacksAndMessages(null);
        if (attached && surface != null) { try { wm.removeView(surface); } catch (Exception ignored) {} }
        super.onDestroy();
    }
    private native void nativeSetSurface(android.view.Surface s);
    private native void nativeDestroySurface();
    @Override public IBinder onBind(Intent i) { return null; }
}
