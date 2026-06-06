class GameApp {
  constructor() {
    this.repository = new FormalLevelRepository();
    this.eventBinder = new EventBinder();
    this.modalManager = new ModalManager();
    this.audioManager = new AudioManager();
    this.authManager = new AuthManager(this.modalManager, this.eventBinder);
    this.formalGameManager = new FormalGameManager(this.repository, this.audioManager, this.eventBinder);
  }

  init() {
    this.modalManager.bind();
    this.authManager.init();
    this.formalGameManager.init();
    this.bindDesignerBackButtons();

    window.app = this;
  }

  bindDesignerBackButtons() {
    ['designerBackBtn', 'designerBackBottomBtn'].forEach((id) => {
      const button = document.getElementById(id);

      this.eventBinder.replaceAndBind(button, 'oopDesignerBack', 'click', (event) => {
        event.preventDefault();
        event.stopPropagation();
        this.backToDashboardFromDesigner();
      }, true);
    });
  }

  backToDashboardFromDesigner() {
    this.audioManager.playDashboardOnly();

    const fade = document.getElementById('screenFade');
    if (fade) {
      fade.dataset.startedAt = String(Date.now());
      fade.classList.add('active');
    }

    setTimeout(() => {
      document.getElementById('designerOverlay')?.classList.add('hide');
      document.getElementById('dashboard')?.classList.remove('hide');
      document.querySelector('.app-shell')?.classList.add('hide');

      requestAnimationFrame(() => requestAnimationFrame(() => {
        if (fade) {
          fade.classList.remove('active');
          fade.dataset.startedAt = '';
        }
      }));
    }, 300);
  }
}

window.GameApp = GameApp;

window.addEventListener('DOMContentLoaded', () => {
  window.app = new GameApp();
  window.app.init();
});
