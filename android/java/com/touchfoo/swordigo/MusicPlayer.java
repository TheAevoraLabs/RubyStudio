package com.touchfoo.swordigo;

import android.app.Activity;
import android.content.res.AssetFileDescriptor;
import android.media.MediaPlayer;
import java.io.IOException;

/* loaded from: classes3.dex */
public class MusicPlayer implements MediaPlayer.OnErrorListener, MediaPlayer.OnPreparedListener {
    Activity activity;
    MediaPlayer mediaPlayer;
    boolean preparing = false;
    String currentFileName = "";
    String desiredFileName = "";
    boolean shouldPlayWhenPrepared = false;
    float volume = 1.0f;
    boolean looping = false;

    public MusicPlayer(Activity activity) {
        this.activity = activity;
        MediaPlayer mediaPlayer = new MediaPlayer();
        this.mediaPlayer = mediaPlayer;
        mediaPlayer.setAudioStreamType(3);
        this.mediaPlayer.setOnErrorListener(this);
        this.mediaPlayer.setOnPreparedListener(this);
        initMusicPlayer();
    }

    public native void initMusicPlayer();

    public boolean loadFile(String str) {
        Debug.Log("AudioPlayer.loadFile: " + str);
        this.desiredFileName = str;
        this.shouldPlayWhenPrepared = false;
        if (this.preparing) {
            return true;
        }
        return prepareDesiredFile();
    }

    @Override // android.media.MediaPlayer.OnErrorListener
    public boolean onError(MediaPlayer mediaPlayer, int i, int i2) {
        Debug.Log("MusicPlayer.onError: " + i + ", " + i2);
        return false;
    }

    @Override // android.media.MediaPlayer.OnPreparedListener
    public void onPrepared(MediaPlayer mediaPlayer) {
        this.preparing = false;
        if (!this.currentFileName.equals(this.desiredFileName)) {
            prepareDesiredFile();
            return;
        }
        if (this.shouldPlayWhenPrepared) {
            this.mediaPlayer.start();
            this.shouldPlayWhenPrepared = false;
        }
        updateLoopingSetting();
        updateVolumeSetting();
    }

    public void pause() {
        this.shouldPlayWhenPrepared = false;
        if (this.preparing || this.currentFileName.equals("")) {
            return;
        }
        this.mediaPlayer.pause();
    }

    public void play() {
        if (this.preparing) {
            this.shouldPlayWhenPrepared = true;
        } else {
            this.mediaPlayer.start();
        }
    }

    boolean prepareDesiredFile() {
        if (this.currentFileName.equals(this.desiredFileName)) {
            return true;
        }
        try {
            // The tracks ship as assets/music/<name>.mp3 (copied from the
            // original res/raw/music_*.mp3 files by tools/extract_assets.py).
            // The engine passes the resource suffix, so only the leading
            // "music_" is dropped here; '-' is normalised to '_' exactly as
            // the original getIdentifier lookup did.
            String str = "music/" + this.desiredFileName.replace('-', '_') + ".mp3";
            Debug.Log("Preparing music: " + str);
            AssetFileDescriptor assetFileDescriptor = this.activity.getAssets().openFd(str);
            if (assetFileDescriptor == null) {
                return false;
            }
            if (!this.currentFileName.equals("")) {
                this.mediaPlayer.stop();
                this.mediaPlayer.reset();
            }
            this.mediaPlayer.setDataSource(assetFileDescriptor.getFileDescriptor(), assetFileDescriptor.getStartOffset(), assetFileDescriptor.getLength());
            assetFileDescriptor.close();
            this.preparing = true;
            this.currentFileName = this.desiredFileName;
            this.mediaPlayer.prepareAsync();
            return true;
        } catch (IOException e) {
            Debug.Log("create failed:", e);
            return false;
        } catch (IllegalArgumentException e2) {
            Debug.Log("create failed:", e2);
            return false;
        } catch (SecurityException e3) {
            Debug.Log("create failed:", e3);
            return false;
        }
    }

    public void setLooping(boolean z) {
        this.looping = z;
        updateLoopingSetting();
    }

    public void setVolume(float f) {
        this.volume = f;
        updateVolumeSetting();
    }

    public void stop() {
        this.shouldPlayWhenPrepared = false;
        if (this.preparing || this.currentFileName.equals("")) {
            return;
        }
        this.mediaPlayer.stop();
        this.currentFileName = "";
    }

    void updateLoopingSetting() {
        if (this.preparing) {
            return;
        }
        this.mediaPlayer.setLooping(this.looping);
    }

    void updateVolumeSetting() {
        if (this.preparing) {
            return;
        }
        MediaPlayer mediaPlayer = this.mediaPlayer;
        float f = this.volume;
        mediaPlayer.setVolume(f, f);
    }
}
