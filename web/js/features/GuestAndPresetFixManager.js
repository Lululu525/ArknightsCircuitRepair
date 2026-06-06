class GuestAndPresetFixManager {
  constructor() {
    this.guestKey = 'arknights_circuit_guest_formal_progress_v1';
  }

  init() {
    this.installFreshGuestProgress();
    this.installUniversalSolveButton();
    this.patchModeSetters();
    this.refreshSolveButtonRepeatedly();
  }

  isLoggedIn() {
    try {
      return typeof getCurrentUser === 'function' && !!getCurrentUser();
    } catch (e) {
      return false;
    }
  }

  isFormalMode() {
    try {
      return currentPlayMode === 'formal' || window.currentPlayMode === 'formal';
    } catch (e) {
      return window.currentPlayMode === 'formal';
    }
  }

  installFreshGuestProgress() {
    // Guest should be treated as a brand-new player whenever the page is opened.
    // Logged-in users still keep their database progress.
    if (!this.isLoggedIn()) {
      try {
        localStorage.removeItem(this.guestKey);
      } catch (e) {}
    }

    // Use sessionStorage for guest progress so it works while the page is open,
    // but will not persist as a "saved player" next time the page is opened.
    const manager = this;

    window.loadGuestFormalProgress = function() {
      try {
        const data = JSON.parse(sessionStorage.getItem(manager.guestKey));
        if (data && typeof data === 'object') {
          return {
            formalUnlocked: Math.max(1, data.formalUnlocked || 1),
            formalCompleted: Math.max(0, data.formalCompleted || 0),
            formalSolveUsed: 0
          };
        }
      } catch (e) {}

      return { formalUnlocked: 1, formalCompleted: 0, formalSolveUsed: 0 };
    };

    window.saveGuestFormalProgress = function(data) {
      try {
        sessionStorage.setItem(manager.guestKey, JSON.stringify({
          formalUnlocked: Math.max(1, data.formalUnlocked || 1),
          formalCompleted: Math.max(0, data.formalCompleted || 0),
          formalSolveUsed: 0
        }));
      } catch (e) {}
    };
  }

  installUniversalSolveButton() {
    const button = document.getElementById('solveBtn');
    if (!button) return;

    const clone = button.cloneNode(true);
    clone.disabled = false;
    clone.removeAttribute('disabled');
    clone.classList.remove('locked-solve');
    clone.textContent = '自動解題';
    button.parentNode.replaceChild(clone, button);

    clone.addEventListener('click', (event) => {
      event.preventDefault();
      event.stopPropagation();
      event.stopImmediatePropagation();

      if (this.isFormalMode()) {
        if (window.app?.formalGameManager) {
          window.app.formalGameManager.showSolution();
        } else if (typeof showFormalSolutionFinalVerified === 'function') {
          showFormalSolutionFinalVerified();
        }
        return;
      }

      this.solveCurrentPresetOrCustomLevel();
    }, true);
  }

  solveCurrentPresetOrCustomLevel() {
    try {
      if (!level) {
        setStatus?.('尚未載入關卡');
        return;
      }

      setStatus?.('解題中…');

      setTimeout(() => {
        let answer = null;

        try {
          if (typeof solveLevel === 'function') {
            answer = solveLevel(30000);
          }
        } catch (e) {
          console.warn('solveLevel failed:', e);
        }

        if (!answer || !answer.length) {
          setStatus?.('目前找不到解答，請確認關卡是否有解或再試一次');
          return;
        }

        solutionCache = answer.map(piece => ({
          ...piece,
          shape: typeof cloneShape === 'function'
            ? cloneShape(piece.shape)
            : piece.shape.map(row => row.slice())
        }));

        placements.clear();
        solutionCache.forEach(piece => {
          placements.set(piece.id, {
            ...piece,
            shape: typeof cloneShape === 'function'
              ? cloneShape(piece.shape)
              : piece.shape.map(row => row.slice())
          });
        });

        selected = null;
        selectedBoardId = null;
        keyboardCursor = null;

        setStatus?.('已顯示自動解題結果', 'char');
        renderAll?.();
        checkWin?.();
      }, 10);
    } catch (error) {
      console.error('Preset solve failed:', error);
      setStatus?.('自動解題發生錯誤，請重新載入關卡');
    }
  }

  patchModeSetters() {
    const manager = this;

    // Any time a preset/custom level is loaded, make sure the solve button
    // returns to default mode instead of staying in formal-only binding.
    const presetLoaders = [
      'loadPresetLevel',
      'loadImportedStartLevel',
      'playDesignerLevel',
      'loadMyLevel',
      'loadLevelFromText'
    ];

    presetLoaders.forEach(name => {
      const original = window[name];
      if (typeof original !== 'function' || original.__guestPresetPatched) return;

      const wrapped = function(...args) {
        const result = original.apply(this, args);
        try {
          if (name !== 'loadFormalLevel') {
            currentPlayMode = 'preset';
            window.currentPlayMode = 'preset';
          }
        } catch (e) {}
        setTimeout(() => manager.installUniversalSolveButton(), 0);
        setTimeout(() => manager.installUniversalSolveButton(), 300);
        return result;
      };

      wrapped.__guestPresetPatched = true;
      window[name] = wrapped;
    });
  }

  refreshSolveButtonRepeatedly() {
    setTimeout(() => this.installUniversalSolveButton(), 0);
    setTimeout(() => this.installUniversalSolveButton(), 300);
    setTimeout(() => this.installUniversalSolveButton(), 1000);
  }
}

window.GuestAndPresetFixManager = GuestAndPresetFixManager;

window.addEventListener('DOMContentLoaded', () => {
  window.guestAndPresetFixManager = new GuestAndPresetFixManager();
  window.guestAndPresetFixManager.init();
});
