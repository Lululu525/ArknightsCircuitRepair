class AudioManager {
  playDashboardOnly() {
    try {
      bgmWanted = true;
      soundPrefs.bgmEnabled = true;
      saveSoundPrefs();
      currentBgmMode = 'dashboard';

      document.querySelectorAll('audio').forEach((audio) => {
        if (audio.id !== 'bgmAudio_dashboard') {
          audio.pause();
          try { audio.currentTime = 0; } catch (e) {}
        }
      });

      const dashboard = document.getElementById('bgmAudio_dashboard');
      if (dashboard) {
        dashboard.loop = true;
        dashboard.volume = (soundPrefs.bgmVolume ?? 45) / 100;

        if (!dashboard.getAttribute('src') || !dashboard.getAttribute('src').endsWith('bgm_dashboard.mp3')) {
          dashboard.setAttribute('src', 'assets/bgm_dashboard.mp3');
          dashboard.load();
        }

        if (dashboard.paused) {
          const playTask = dashboard.play();
          if (playTask && typeof playTask.catch === 'function') playTask.catch(() => {});
        }
      }

      if (typeof updateBgmButtons === 'function') updateBgmButtons();
    } catch (error) {
      console.warn('AudioManager.playDashboardOnly failed:', error);
    }
  }
}

window.AudioManager = AudioManager;
