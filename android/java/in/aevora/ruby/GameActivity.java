package in.aevora.ruby;

import android.app.Activity;
import android.content.Intent;
import android.content.pm.ActivityInfo;
import android.content.pm.PackageManager;
import android.content.res.AssetManager;
import android.graphics.Color;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.os.Build;
import android.os.Bundle;
import android.util.Log;
import android.util.TypedValue;
import android.view.Gravity;
import android.view.View;
import android.view.ViewGroup;
import android.view.Window;
import android.view.WindowInsets;
import android.view.WindowInsetsController;
import android.view.WindowManager;
import android.widget.FrameLayout;
import android.widget.LinearLayout;
import android.widget.TextView;
import android.widget.Toast;

import com.L.SwordigoRuntime.GameRenderer;
import com.L.SwordigoRuntime.GameView;
import com.touchfoo.swordigo.Native;

import java.io.File;

public class GameActivity extends Activity {
    private static final String TAG = "RubyGameActivity";

    private static GameActivity currentActivity = null;

    public static GameActivity getCurrentActivity() {
        return currentActivity;
    }

    private GameView glSurfaceView;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);

        requestWindowFeature(Window.FEATURE_NO_TITLE);
        getWindow().setFlags(WindowManager.LayoutParams.FLAG_FULLSCREEN, WindowManager.LayoutParams.FLAG_FULLSCREEN);
        configureFullscreenWindow();
        setRequestedOrientation(ActivityInfo.SCREEN_ORIENTATION_SENSOR_LANDSCAPE);

        String resourceDir = getIntent().getStringExtra("resource_dir");
        String bootScene = getIntent().getStringExtra("boot_scene");
        Log.i(TAG, "Starting GameActivity with resource_dir: " + resourceDir
                + (bootScene != null ? (", boot_scene: " + bootScene) : ""));

        currentActivity = this;

        try {
            System.loadLibrary("swordigo");
            Native.mainActivity = this;
            File files = new File(getFilesDir(), "recaver-preview");
            if (!files.isDirectory() && !files.mkdirs())
                throw new IllegalStateException("Could not create the preview save directory");
            Native.setFilesDir(files.getAbsolutePath());
            Native.setCacheDir(getCacheDir().getAbsolutePath());
            Native.setRubyMode(true);
            Native.setRubyResourceDir(resourceDir == null ? "" : resourceDir);
            Native.setRubyBootScene(bootScene == null ? "" : bootScene);
            Native.setVulkanEnabled(false);
            Native.setAssetManager(vanillaAssets());
            Native.handleApplicationLaunch();
            Log.i(TAG, "Bundled ReCaver initialized for " + (bootScene == null ? "menu" : bootScene));
        } catch (Throwable error) {
            Log.e(TAG, "Failed to start bundled ReCaver", error);
            Toast.makeText(this, "Could not start ReCaver: " + error.getMessage(), Toast.LENGTH_LONG).show();
            finish();
            return;
        }

        FrameLayout gameRoot = new FrameLayout(this);
        gameRoot.setLayoutParams(new ViewGroup.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));
        gameRoot.setBackgroundColor(Color.BLACK);

        glSurfaceView = new GameView(this);
        glSurfaceView.setEGLConfigChooser(5, 6, 5, 0, 16, 0);
        glSurfaceView.setPreserveEGLContextOnPause(true);
        glSurfaceView.setRenderer(new GameRenderer());
        gameRoot.addView(glSurfaceView, new FrameLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));

        // Floating top-center return overlay button
        addOverlayReturnButton(gameRoot);

        setContentView(gameRoot);
        enableImmersiveMode();
    }

    private void addOverlayReturnButton(FrameLayout parent) {
        int dp44 = (int) TypedValue.applyDimension(TypedValue.COMPLEX_UNIT_DIP, 44, getResources().getDisplayMetrics());
        int dp10 = (int) TypedValue.applyDimension(TypedValue.COMPLEX_UNIT_DIP, 10, getResources().getDisplayMetrics());
        int dp8 = (int) TypedValue.applyDimension(TypedValue.COMPLEX_UNIT_DIP, 8, getResources().getDisplayMetrics());

        LinearLayout btn = new LinearLayout(this);
        btn.setOrientation(LinearLayout.HORIZONTAL);
        btn.setGravity(Gravity.CENTER);
        btn.setPadding(dp10, dp8, dp10, dp8);

        GradientDrawable bg = new GradientDrawable();
        bg.setShape(GradientDrawable.RECTANGLE);
        bg.setCornerRadius(dp44 / 2.0f);
        bg.setColor(Color.parseColor("#D916181D"));
        bg.setStroke(1, Color.parseColor("#66FFFFFF"));
        btn.setBackground(bg);

        TextView icon = new TextView(this);
        icon.setText("<");
        icon.setTextColor(Color.parseColor("#61AFEF"));
        icon.setTextSize(TypedValue.COMPLEX_UNIT_SP, 15);
        icon.setTypeface(Typeface.DEFAULT_BOLD);
        btn.addView(icon);

        TextView label = new TextView(this);
        label.setText(" Ruby");
        label.setTextColor(Color.WHITE);
        label.setTextSize(TypedValue.COMPLEX_UNIT_SP, 12);
        label.setTypeface(Typeface.DEFAULT_BOLD);
        btn.addView(label);

        FrameLayout.LayoutParams lp = new FrameLayout.LayoutParams(
                ViewGroup.LayoutParams.WRAP_CONTENT,
                (int) TypedValue.applyDimension(TypedValue.COMPLEX_UNIT_DIP, 32, getResources().getDisplayMetrics())
        );
        lp.gravity = Gravity.TOP | Gravity.CENTER_HORIZONTAL;
        lp.topMargin = (int) TypedValue.applyDimension(TypedValue.COMPLEX_UNIT_DIP, 12, getResources().getDisplayMetrics());
        btn.setLayoutParams(lp);

        btn.setOnClickListener(v -> {
            Log.i(TAG, "Return overlay button pressed, finishing GameActivity");
            finish();
        });

        parent.addView(btn);
    }

    /**
     * Draw edge-to-edge, including behind the display cutout, before the first
     * frame. On API 30+ this is what prevents the black status-bar strip that
     * used to sit above the game surface.
     */
    private void configureFullscreenWindow() {
        Window window = getWindow();
        if (window == null) return;

        window.addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);

        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) {
            window.setDecorFitsSystemWindows(false);
        }

        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.P) {
            WindowManager.LayoutParams lp = window.getAttributes();
            if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) {
                lp.layoutInDisplayCutoutMode =
                        WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_ALWAYS;
            } else {
                lp.layoutInDisplayCutoutMode =
                        WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_SHORT_EDGES;
            }
            window.setAttributes(lp);
        }
    }

    /**
     * Sticky immersive mode. Applied to the window decor (not the GLSurfaceView)
     * so the status bar, gesture nav pill and cutout inset are all gone while
     * the game owns the full display.
     */
    private void enableImmersiveMode() {
        Window window = getWindow();
        if (window == null) return;

        View decor = window.getDecorView();
        if (decor == null) return;

        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) {
            window.setDecorFitsSystemWindows(false);
            // Use the decor view's controller: Window.getInsetsController()
            // dereferences mDecor, which is null if this runs before the first
            // setContentView (and throws on Samsung/One UI).
            WindowInsetsController controller = decor.getWindowInsetsController();
            if (controller != null) {
                controller.hide(
                        WindowInsets.Type.statusBars()
                        | WindowInsets.Type.navigationBars()
                        | WindowInsets.Type.captionBar()
                );
                controller.setSystemBarsBehavior(
                        WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE);
            }
        }

        decor.setSystemUiVisibility(
                View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY
                | View.SYSTEM_UI_FLAG_LAYOUT_STABLE
                | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION
                | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN
                | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION
                | View.SYSTEM_UI_FLAG_FULLSCREEN);
    }

    @Override
    public void onWindowFocusChanged(boolean hasFocus) {
        super.onWindowFocusChanged(hasFocus);
        if (hasFocus) {
            enableImmersiveMode();
        }
    }

    @Override
    public void onConfigurationChanged(android.content.res.Configuration newConfig) {
        super.onConfigurationChanged(newConfig);
        enableImmersiveMode();
    }

    private AssetManager vanillaAssets() {
        try {
            return createPackageContext("com.touchfoo.swordigo", 0).getAssets();
        } catch (PackageManager.NameNotFoundException ignored) {
            // The selected resource folder can supply the entire game.
            return getAssets();
        }
    }

    @Override
    protected void onPause() {
        super.onPause();
        if (glSurfaceView != null) {
            glSurfaceView.queueEvent(() -> {
                Native.applicationDidBecomeInactive();
                Native.applicationDidEnterBackground();
            });
            glSurfaceView.onPause();
        }
    }

    @Override
    protected void onResume() {
        super.onResume();
        if (glSurfaceView != null) {
            glSurfaceView.onResume();
            glSurfaceView.queueEvent(() -> {
                Native.applicationDidEnterForeground();
                Native.applicationDidBecomeActive();
            });
            enableImmersiveMode();
        }
    }

    @Override
    public void onBackPressed() {
        Log.i(TAG, "onBackPressed: finishing GameActivity");
        finish();
    }

    @Override
    protected void onDestroy() {
        super.onDestroy();
        if (currentActivity == this) {
            currentActivity = null;
        }
        if (glSurfaceView != null) {
            glSurfaceView.onPause();
            glSurfaceView = null;
        }
        // Dedicated process isolation (:game):
        // Cleanly terminate this engine process so subsequent launches always start
        // with pristine C++ static variables, clean singletons, and fresh EGL state.
        Log.i(TAG, "onDestroy: Terminating :game process for clean relaunch");
        android.os.Process.killProcess(android.os.Process.myPid());
    }
}
