package com.touchfoo.swordigo;

import android.annotation.SuppressLint;
import android.app.Activity;
import android.content.ActivityNotFoundException;
import android.content.ClipData;
import android.content.ClipboardManager;
import android.content.Context;
import android.content.Intent;
import android.content.SharedPreferences;
import android.content.res.AssetManager;
import android.net.Uri;
import android.text.Editable;
import android.text.TextWatcher;
import android.util.Log;
import android.view.Surface;
import android.view.View;
import android.view.ViewGroup;
import android.view.inputmethod.InputMethodManager;
import android.widget.EditText;

@SuppressLint("all")
@SuppressWarnings("all")
public class Native {

    public static Object mainActivity;

    public static native void setFilesDir(String path);
    public static native void setCacheDir(String path);
    public static native void setAssetManager(AssetManager assetManager);
    public static native void handleApplicationLaunch();
    public static native void setupNativeInterface();
    public static native void setupApplication();
    public static native void updateApplication(float dt);
    public static native void drawApplication();
    public static native void reloadContext();
    public static native void handleApplicationQuit();
    public static native void applicationDidBecomeActive();
    public static native void applicationDidBecomeInactive();
    public static native void applicationDidEnterBackground();
    public static native void applicationDidEnterForeground();
    public static native void handleBackButtonPress();
    public static native void handleMenuButtonPress();
    public static native void handleTouchEvent(int i, int i2, double d,
                                               float f, float f2,
                                               float f3, float f4, int i3);
    public static native String uniqueIdentifier();
    public static native void setApplicationViewSize(int width, int height,
                                                     boolean b, int i3, int i4);
    public static native void textInputTextDidChange(String text);
    public static native void textInputDidFinish();
    public static native void debugFunction();
    public static native void snapshotLoaded(String name, byte[] data);
    public static native void setVulkanEnabled(boolean enabled);
    public static native void setVulkanSurface(Surface surface);
    public static native void vulkanSurfaceDestroyed();
    public static native boolean vulkanPresentFrame();
    public static native boolean isVulkanActive();
    public static native void setRubyMode(boolean enabled);
    public static native boolean isRubyMode();
    public static native void setRubyResourceDir(String dirPath);
    public static native void setRubyBootScene(String sceneName);

    public static boolean isGoogleGameServicesAvailable() {
        return false;
    }

    public static void initiateGoogleSignIn() {
    }

    public static void loadSnapshot(String name, double unused) {
        // stub
    }

    public static void deleteSnapshot(String name) {
        // stub
        Log.i("SwordigoRuntime", "deleteSnapshot stub: " + name);
    }

    public static int getInterstitialAdInterval(String placement, int defaultValue) {
        return Integer.MAX_VALUE;
    }

    public static boolean showInterstitialAd(double delay) {
        return false;
    }

    public static void interstitialAdVisibilityChanged(boolean visible) { }
    public static void loadInterstitialAd() {
    }

    public static void productPurchased(String productId) { }
    public static void productPurchaseFailed(String productId, String error) { }
    public static void startedRestoringPurchases() { }
    public static void finishedRestoringPurchases() { }
    public static void storeProductFetched(String productId, String price, String title) { }
    public static void storeProductFetchFailed(String productId, String error) { }
    public static void purchaseStoreProduct(String identifier) { }
    public static void consumePurchasesForTesting() { }
    public static String getStoreName() {
        return "play_store";
    }

    public static void signInToGoogleGameServices() { }

    public static void showAchievements() { }

    public static void showLeaderboards() { }

    public static void saveSnapshot(String name, byte[] data, String description) { }

    public static void saveSnapshot(final String name, final byte[] data,
                                    final String description, final long size,
                                    final long timestamp) {
    }

    public static boolean checkPromotion(String identifier) {
        Debug.Log("Native.checkPromotion: " + identifier);
        return false;
    }

    public static void copyToClipboard(final String label, final String text) {
        if (!(mainActivity instanceof Activity))
            return;
        final Activity activity = (Activity) mainActivity;
        activity.runOnUiThread(() -> {
            ClipboardManager clipboard =
                (ClipboardManager) activity.getSystemService(Context.CLIPBOARD_SERVICE);
            if (clipboard != null)
                clipboard.setPrimaryClip(ClipData.newPlainText(label, text));
        });
    }

    public static String getAnalyticsId() {
        return "";
    }

    public static void showAnalyticsIdPopup() {
    }

    public static void startAdsAndAnalytics() {
    }

    public static void prepareReviewFlow() {
    }

    public static boolean startReviewFlow() {
        return false;
    }

    public static boolean getBooleanFromSP(String key) {
        if (!(mainActivity instanceof Activity))
            return false;
        return ((Activity) mainActivity).getApplicationContext()
            .getSharedPreferences("SwordigoPreferences", 0)
            .getBoolean(key, false);
    }

    public static int getIntFromSP(String key) {
        if (!(mainActivity instanceof Activity))
            return 0;
        return ((Activity) mainActivity).getApplicationContext()
            .getSharedPreferences("SwordigoPreferences", 0)
            .getInt(key, 0);
    }

    public static void saveBooleanInSP(String key, boolean value) {
        if (!(mainActivity instanceof Activity))
            return;
        SharedPreferences.Editor editor = ((Activity) mainActivity).getApplicationContext()
            .getSharedPreferences("SwordigoPreferences", 0)
            .edit();
        editor.putBoolean(key, value);
        editor.apply();
    }

    public static void saveIntInSP(String key, int value) {
        if (!(mainActivity instanceof Activity))
            return;
        SharedPreferences.Editor editor = ((Activity) mainActivity).getApplicationContext()
            .getSharedPreferences("SwordigoPreferences", 0)
            .edit();
        editor.putInt(key, value);
        editor.apply();
    }

    public static void enteredAge(int age) {
        saveIntInSP("knownAge", age);
        Debug.Log("Saved age: " + age);
    }

    public static int knownAge() {
        return getIntFromSP("knownAge");
    }

    public static boolean isAgeKnown() {
        return knownAge() != 0;
    }

    public static boolean isAgeOfConsent() {
        return knownAge() >= 16;
    }

    public static int getPlatformConsentState() {
        return 0;
    }

    public static boolean hasPrivacyConsent() {
        return getBooleanFromSP("privacyConsent");
    }

    public static boolean isExplicitPrivacyConsent() {
        return getBooleanFromSP("explicitConsent");
    }

    public static void receivedPrivacyConsent(boolean explicit) {
        Debug.Log("Received privacy consent");
        saveBooleanInSP("privacyConsent", true);
        if (explicit)
            saveBooleanInSP("explicitConsent", true);
    }

    public static void withdrawPrivacyConsent() {
        Debug.Log("Withdraw privacy consent");
        saveBooleanInSP("privacyConsent", false);
        saveBooleanInSP("explicitConsent", true);
    }

    public static void showPlatformConsentOptions() {
    }

    public static void quitApplication() {
        if (!(mainActivity instanceof Activity))
            return;
        final Activity activity = (Activity) mainActivity;
        activity.runOnUiThread(() -> {
            Debug.Log("quitApplication called from native");
            activity.moveTaskToBack(true);
        });
    }

    public static boolean preferVulkanBackend(Activity activity) {
        try {
            java.io.File file = new java.io.File(
                activity.getFilesDir(), "Documents/render_backend.txt");
            java.io.BufferedReader reader = new java.io.BufferedReader(
                new java.io.FileReader(file));
            String line = reader.readLine();
            reader.close();
            return "vulkan".equals(line != null ? line.trim() : null);
        } catch (Exception unused) {
            return false;
        }
    }


    public static void queueStoreProductFetch(String productId) {
        if (com.L.SwordigoRuntime.GameView.instance != null) {
            com.L.SwordigoRuntime.GameView.instance.queueEvent(() -> {
                try {
                    Native.storeProductFetchFailed(productId, "no_store_backend");
                } catch (Throwable t) {
                    Log.e("SwordigoRuntime", "storeProductFetchFailed failed", t);
                }
            });
        }
    }

    public static void processStoreQueue() {
    }

    // social stuff
    public static void googleSignInCompleted(boolean success) { }
    public static void reviewFlowCompleted() { }
    public static void reportAchievementProgress(String achievementId, int progress, boolean completed) {
    }
    public static void openURL(String url) {



        if (mainActivity != null && mainActivity instanceof Activity) {
            Activity activity = (Activity) mainActivity;
            activity.runOnUiThread(() -> {
                try {
                    android.content.Intent intent = new android.content.Intent(android.content.Intent.ACTION_VIEW);
                    intent.setData(android.net.Uri.parse(url));
                    activity.startActivity(intent);
                } catch (Exception e) {
                    android.util.Log.e("SwordigoRuntime", "Failed to open URL: " + url, e);
                }
            });
        } else {
            android.util.Log.e("SwordigoRuntime", "Cannot open URL: mainActivity is null or not an Activity.");
        }
    }

    public static void startTextInput(String initialText) {
        Activity activity = (Activity) mainActivity;
        if (activity == null || com.L.SwordigoRuntime.GameView.instance == null) {
            Log.w("SwordigoRuntime", "Cant start text input");
            return;
        }

        activity.runOnUiThread(() -> {
            EditText editText = new EditText(activity);

            // 1. Prevent Android from opening the full-screen landscape text box (Extract UI)
            editText.setImeOptions(android.view.inputmethod.EditorInfo.IME_FLAG_NO_EXTRACT_UI
                    | android.view.inputmethod.EditorInfo.IME_ACTION_DONE);

            // 2. Disable autocorrect/suggestions bar if you want only the keyboard keys showing
            editText.setInputType(android.text.InputType.TYPE_CLASS_TEXT
                    | android.text.InputType.TYPE_TEXT_FLAG_NO_SUGGESTIONS);

            // 3. Make text, background, and cursor invisible
            editText.setBackground(null);
            editText.setTextColor(android.graphics.Color.TRANSPARENT);
            editText.setCursorVisible(false);
            editText.setAlpha(0.0f);

            editText.setText(initialText != null ? initialText : "");
            editText.setFocusable(true);
            editText.setFocusableInTouchMode(true);

            ViewGroup root = activity.findViewById(android.R.id.content);
            root.addView(editText, new ViewGroup.LayoutParams(1, 1));

            editText.requestFocus();

            InputMethodManager imm = (InputMethodManager) activity.getSystemService(Context.INPUT_METHOD_SERVICE);
            editText.postDelayed(() -> {
                imm.showSoftInput(editText, InputMethodManager.SHOW_FORCED);
            }, 100);

            editText.addTextChangedListener(new TextWatcher() {
                @Override public void beforeTextChanged(CharSequence s, int start, int count, int after) {}
                @Override public void onTextChanged(CharSequence s, int start, int before, int count) {
                    final String text = s.toString();
                    com.L.SwordigoRuntime.GameView.instance.queueEvent(() -> {
                        try {
                            Native.textInputTextDidChange(text);
                        } catch (Throwable t) {
                            Log.e("SwordigoRuntime", "textInputTextDidChange failed", t);
                        }
                    });
                }
                @Override public void afterTextChanged(Editable s) {}
            });

            editText.setOnEditorActionListener((v, actionId, event) -> {
                if (actionId == android.view.inputmethod.EditorInfo.IME_ACTION_DONE ||
                        (event != null && event.getAction() == android.view.KeyEvent.ACTION_DOWN &&
                                event.getKeyCode() == android.view.KeyEvent.KEYCODE_ENTER)) {
                    imm.hideSoftInputFromWindow(editText.getWindowToken(), 0);
                    root.removeView(editText);
                    com.L.SwordigoRuntime.GameView.instance.queueEvent(() -> {
                        try {
                            Native.textInputDidFinish();
                        } catch (Throwable t) {
                            Log.e("SwordigoRuntime", "textInputDidFinish failed", t);
                        }
                    });
                    return true;
                }
                return false;
            });
        });
    }

    public static void stopTextInput() {
        Activity activity = (Activity) mainActivity;
        if (activity == null) {
            Log.w("SwordigoRuntime", "cant stop text input");
            return;
        }

        activity.runOnUiThread(() -> {
            InputMethodManager imm = (InputMethodManager) activity.getSystemService(Context.INPUT_METHOD_SERVICE);
            View currentFocus = activity.getCurrentFocus();
            if (currentFocus instanceof EditText) {
                imm.hideSoftInputFromWindow(currentFocus.getWindowToken(), 0);
                ViewGroup root = activity.findViewById(android.R.id.content);
                root.removeView(currentFocus);
            }
        });
    }
}